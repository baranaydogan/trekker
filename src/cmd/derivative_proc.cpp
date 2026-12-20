#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_DERIVATIVE_PROC {
    std::string  inp_fname;
    std::string  out_fname;
    std::string  dir_fname;
    std::string  mode;
    float        power = 1.0f;
    CLI::Option* power_option;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

    // Reads a 4D image, or the <prefix>_dir-<N>.nii.gz images that are written by "derivative recon"
    bool readDerivatives(Image<float>& img, int dirCount)
    {
        if (existsFile(inp_fname)) {
            if (!ensureIMG(inp_fname)) return false;
            img.setFilePath(inp_fname);
            if (!img.read()) {
                disp(MSG_ERROR,"Can't read %s", inp_fname.c_str());
                return false;
            }
            return true;
        }

        auto getName = [&](int n) {return inp_fname + "_dir-" + std::to_string(n) + ".nii.gz";};

        // All images of the given directions are needed. Without directions, images are read until there is no next one.
        int count = dirCount;
        if (count == 0) {
            while (existsFile(getName(count+1))) count++;
        }

        for (int n = 0; n < std::max(count,1); n++) {

            if (!existsFile(getName(n+1))) {
                disp(MSG_ERROR,"%s does not exist.", getName(n+1).c_str());
                return false;
            }

            Image<float> inp(getName(n+1));
            if (!inp.read()) {
                disp(MSG_ERROR,"Can't read %s", inp.filePath.c_str());
                return false;
            }

            if (n == 0) {
                int64_t dims[4] = {inp.imgDims[0],inp.imgDims[1],inp.imgDims[2],count};
                img.create(4, &dims[0], inp.pixDims, inp.ijk2xyz, true);
            }

            if ((inp.valCnt != 1) || !hasSameGrid(inp,img)) {
                disp(MSG_ERROR,"%s does not have the same dimensions and coordinate space as the other images.", inp.filePath.c_str());
                return false;
            }

            std::copy(inp.data, inp.data + inp.voxCnt, img.data + n*img.voxCnt);
        }

        disp(MSG_INFO,"Read %d images", count);
        return true;
    }
}

using namespace CMDARGS_DERIVATIVE_PROC;

void run_derivative_proc()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_fname,force,{inp_fname})) return;
    if (!ensureIMG(out_fname)) return;

    const bool isDEC = (mode=="DEC_max") || (mode=="DEC_min") || (mode=="DEC_meanAbs");

    if (!isDEC && (mode!="max") && (mode!="min") && (mode!="meanAbs") && (mode!="std") && (mode!="SF")) {
        disp(MSG_ERROR,"Unknown --mode option: %s", mode.c_str());
        return;
    }

    if (*power_option) {
        if (mode!="SF") {
            disp(MSG_ERROR,"--power can only be used with the \"SF\" mode.");
            return;
        }
        if (!(power > 0)) {
            disp(MSG_ERROR,"--power must be larger than 0.");
            return;
        }
    }

    // Read directions
    std::vector<Point3D> dirs;
    if (dir_fname!="") {
        auto dirRead = NIBR::readTripletsFromTextFile(dir_fname);
        if (!std::get<0>(dirRead)) return;
        dirs = std::get<1>(dirRead);
        if (dirs.empty()) {
            disp(MSG_ERROR,"There are no directions in %s", dir_fname.c_str());
            return;
        }
        for (auto& dir : dirs) {
            const float len = norm(dir);
            if (!(len > 0) || !std::isfinite(len)) {
                disp(MSG_ERROR,"Directions in %s can't be zero.", dir_fname.c_str());
                return;
            }
            for (int i = 0; i < 3; i++) dir[i] /= len;
        }
    } else if (isDEC || (mode=="SF")) {
        disp(MSG_ERROR,"--dir is required for this mode.");
        return;
    }

    // Read derivatives
    NIBR::Image<float> img;
    if (!readDerivatives(img, dirs.size())) return;

    const int64_t N = img.valCnt;

    if (!dirs.empty() && (N != int64_t(dirs.size()))) {
        disp(MSG_ERROR,"Number of directions, %d, does not match the number of derivatives, %d.", int(dirs.size()), int(N));
        return;
    }

    // All modes use absolute values
    for (int64_t n = 0; n < img.numel; n++) img.data[n] = std::fabs(img.data[n]);

    NIBR::Image<float> out;

    if (mode=="SF") {

        float maxVal = 0;
        for (int64_t n = 0; n < img.numel; n++) maxVal = std::max(maxVal,img.data[n]);
        if (!(maxVal > 0)) disp(MSG_WARN,"All derivatives are zero.");

        // Directions with small changes will have high values. Background remains 0.
        auto f = [&](const NIBR::MT::TASK& task)->void {

            bool isBackground = true;
            for (int64_t t = 0; t < N; t++) {
                if (*img.at(task.no,t) != 0) isBackground = false;
            }
            if (isBackground) return;

            for (int64_t t = 0; t < N; t++) {
                *img.at(task.no,t) = std::pow(1.0f - *img.at(task.no,t)/maxVal, power);
            }

        };
        NIBR::MT::MTRUN(img.voxCnt,f);

        sf2sh(&out,&img,dirs,8,true);

    } else {

        int64_t dims[4] = {img.imgDims[0],img.imgDims[1],img.imgDims[2],3};
        out.create(isDEC ? 4 : 3, &dims[0], img.pixDims, img.ijk2xyz, true);

        auto f = [&](const NIBR::MT::TASK& task)->void {

            const int64_t v = task.no;

            if ((mode=="max") || (mode=="DEC_max") || (mode=="min") || (mode=="DEC_min")) {

                const bool isMax = (mode=="max") || (mode=="DEC_max");
                int64_t best = 0;
                for (int64_t t = 1; t < N; t++) {
                    if (isMax ? (*img.at(v,t) > *img.at(v,best)) : (*img.at(v,t) < *img.at(v,best))) best = t;
                }

                if (isDEC) {
                    for (int i = 0; i < 3; i++) *out.at(v,i) = std::fabs(dirs[best][i]) * (*img.at(v,best));
                } else {
                    out.data[v] = *img.at(v,best);
                }

                return;
            }

            if (mode=="DEC_meanAbs") {
                float sum[3] = {0,0,0};
                for (int64_t t = 0; t < N; t++) {
                    for (int i = 0; i < 3; i++) sum[i] += std::fabs(dirs[t][i]) * (*img.at(v,t));
                }
                for (int i = 0; i < 3; i++) *out.at(v,i) = sum[i]/float(N);
                return;
            }

            float mean = 0;
            for (int64_t t = 0; t < N; t++) mean += *img.at(v,t);
            mean /= float(N);

            if (mode=="meanAbs") {
                out.data[v] = mean;
                return;
            }

            // Standard deviation
            float var = 0;
            for (int64_t t = 0; t < N; t++) var += (*img.at(v,t)-mean)*(*img.at(v,t)-mean);
            out.data[v] = std::sqrt(var/float(N));

        };
        NIBR::MT::MTRUN(img.voxCnt,f);

    }

    out.write(out_fname);
    if (!existsFile(out_fname)) disp(MSG_ERROR,"Can't write %s", out_fname.c_str());

}


void derivative_proc(CLI::App* app)
{

    app->description("combines directional derivatives into a single image");

    app->add_option("<input>", inp_fname, "Output prefix and mode used with \"derivative recon\", e.g., out_weighted-direct reads out_weighted-direct_dir-1.nii.gz, out_weighted-direct_dir-2.nii.gz, etc. Can also be a 4D image that has one volume for each direction (.nii, .nii.gz).")
        ->required();

    app->add_option("<output_image>", out_fname, "Output image (.nii, .nii.gz)")
        ->required();

    app->add_option("--mode,-m", mode, "Options are: \"max\", \"min\", \"meanAbs\", \"std\", \"DEC_max\", \"DEC_min\", \"DEC_meanAbs\" and \"SF\". Absolute values of derivatives are used in all modes. \"max\", \"min\", \"meanAbs\" and \"std\" are the maximum, minimum, mean and standard deviation across directions. \"DEC\" options are the same values encoded with the colors of directions. \"SF\" scales the derivatives between 0 and 1, subtracts them from 1, and writes the spherical harmonics coefficients (order 8) of the result.")
        ->required();

    app->add_option("--dir,-d", dir_fname, "The text file with directions that was used for \"derivative recon\". Required for the \"DEC\" and \"SF\" modes.")
        ->check(CLI::ExistingFile);

    power_option = app->add_option("--power,-p", power, "Values are raised to this power in the \"SF\" mode. Default: 1.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.")->check(CLI::Range(0, INT32_MAX));
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "If the --dir option is used, then there must be one derivative for each direction. Otherwise, images are read starting from direction 1 until there is no next one.");

    app->callback(run_derivative_proc);
    
}
