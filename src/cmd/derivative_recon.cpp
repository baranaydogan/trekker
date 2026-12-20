#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_DERIVATIVE_RECON {
    std::string             inp_fname;
    std::string             out_prefix;
    std::string             dir_fname;
    std::vector<int>        dirRange;
    std::string             surfIndex;
    std::string             finiteDiff = "central";
    std::string             sumMode;
    float                   step = 0;
    CLI::Option*            step_option;

    std::string             template_image;
    std::string             mask_image;
    std::vector<float>      bbox;
    std::vector<float>      voxDim;

    int                     split = 0;
    CLI::Option*            split_option;
    std::vector<int>        splitRange;
    bool                    resume = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

    // Converts a range that starts from 1 to a list of indices that start from 0
    bool range2list(const std::string& name, const std::vector<int>& range, int count, std::vector<int>& list)
    {
        if (!range.empty() && ((range[0] < 1) || (range[1] < range[0]) || (range[1] > count))) {
            disp(MSG_ERROR,"%s must be given in ascending order, with values between 1 and %d.", name.c_str(), count);
            return false;
        }
        const int beg = range.empty() ? 1     : range[0];
        const int end = range.empty() ? count : range[1];
        for (int n = beg; n <= end; n++) list.push_back(n-1);
        return true;
    }
}

using namespace CMDARGS_DERIVATIVE_RECON;

void run_derivative_recon()
{

    parseCommon(numberOfThreads,verbose);

    if ((finiteDiff != "central") && (finiteDiff != "forward")) {
        disp(MSG_ERROR,"Unknown --finiteDiff option: %s. Options are \"central\" and \"forward\".", finiteDiff.c_str());
        return;
    }

    if (*step_option && !(step > 0)) {
        disp(MSG_ERROR,"--step must be larger than 0.");
        return;
    }

    // Set mode
    if (sumMode=="") sumMode = (surfIndex=="") ? "weighted-direct" : "all";

    NIBR::DirDerMode mode;
    std::vector<std::string> outputs;
    if      (sumMode=="weighted-direct")    {mode = DIRDER_WEIGHTED_DIRECT;     outputs = {"weighted-direct"};}
    else if (sumMode=="weighted-magnitude") {mode = DIRDER_WEIGHTED_MAGNITUDE;  outputs = {"weighted-magnitude"};}
    else if (sumMode=="binary-direct")      {mode = DIRDER_BINARY_DIRECT;       outputs = {"binary-direct"};}
    else if (sumMode=="binary-magnitude")   {mode = DIRDER_BINARY_MAGNITUDE;    outputs = {"binary-magnitude"};}
    else if (sumMode=="weighted")           {mode = DIRDER_WEIGHTED;            outputs = {"weighted-direct","weighted-magnitude"};}
    else if (sumMode=="binary")             {mode = DIRDER_BINARY;              outputs = {"binary-direct","binary-magnitude"};}
    else if (sumMode=="all")                {mode = DIRDER_ALL;                 outputs = {"weighted-direct","weighted-magnitude","binary-direct","binary-magnitude"};}
    else {
        disp(MSG_ERROR,"Unknown --sumMode option: %s", sumMode.c_str());
        return;
    }

    if (surfIndex=="") {
        if (mode != DIRDER_WEIGHTED_DIRECT) {
            disp(MSG_ERROR,"--surfIndex is required for this --sumMode. Only \"weighted-direct\" can be used without it.");
            return;
        }
        if (*split_option || !splitRange.empty() || resume) {
            disp(MSG_ERROR,"--split, --splitRange and --continue can only be used with --surfIndex.");
            return;
        }
    } else if (!existsFile(surfIndex+"_idx.bin") || !existsFile(surfIndex+"_pos.bin")) {
        disp(MSG_ERROR,"Surface index, %s_idx.bin and %s_pos.bin, does not exist. It can be created with \"derivative index2surface\".", surfIndex.c_str(), surfIndex.c_str());
        return;
    }

    // Read directions
    auto [dirsRead,dirs] = NIBR::readTripletsFromTextFile(dir_fname);
    if (!dirsRead) return;

    if (dirs.empty()) {
        disp(MSG_ERROR,"There are no directions in %s", dir_fname.c_str());
        return;
    }

    bool areUnit = true;
    for (auto& dir : dirs) {
        const float len = norm(dir);
        if (!(len > 0) || !std::isfinite(len)) {
            disp(MSG_ERROR,"Directions in %s can't be zero.", dir_fname.c_str());
            return;
        }
        if (std::fabs(len-1.0f) > 1e-3f) {
            areUnit = false;
            for (int i = 0; i < 3; i++) dir[i] /= len;
        }
    }
    if (!areUnit) disp(MSG_WARN,"Directions are normalized to have unit length.");

    std::vector<int> dirList;
    if (!range2list("--dirRange", dirRange, dirs.size(), dirList)) return;

    // Check splits. splitList is empty when all the splits are computed.
    std::vector<int> splitList;
    if (*split_option && (split < 1)) {
        disp(MSG_ERROR,"--split must be larger than 0.");
        return;
    }
    if (!splitRange.empty()) {
        if (!*split_option) {
            disp(MSG_ERROR,"--splitRange requires --split.");
            return;
        }
        if (!range2list("--splitRange", splitRange, split, splitList)) return;
    }

    // Check outputs
    if (!resume) {
        for (const auto& n : dirList) {
            for (const auto& output : outputs) {
                if (!parseForceOutput(out_prefix + "_" + output + "_dir-" + std::to_string(n+1) + ".nii.gz", force, {template_image, mask_image})) return;
            }
        }
    }

    // Check output grid
    if ((template_image!="") + (!bbox.empty()) + (!voxDim.empty()) > 1) {
        disp(MSG_ERROR,"Only one of --template, --bbox or --voxDim must be defined.");
        return;
    }
    if (!bbox.empty() && (bbox.size()!=6) && (bbox.size()!=7) && (bbox.size()!=9)) {
        disp(MSG_ERROR,"--bbox must have 6, 7 or 9 values.");
        return;
    }
    if (!voxDim.empty() && (voxDim.size()!=1) && (voxDim.size()!=3)) {
        disp(MSG_ERROR,"--voxDim must have either 1 or 3 values.");
        return;
    }
    if (((template_image!="") && !ensureIMG(template_image)) || ((mask_image!="") && !ensureIMG(mask_image))) return;

    // Initialize tractogram
    NIBR::TractogramReader tractogram(inp_fname, true);
    if (!tractogram.isReady()) return;

    if (tractogram.numberOfStreamlines<1) {
        disp(MSG_ERROR,"Empty tractogram. No output is written.");
        return;
    }

    // Create the output grid
    NIBR::Image<float> img;
    if (template_image!="") {
        NIBR::Image<float> tempImg(template_image);
        if (!tempImg.readHeader()) {
            disp(MSG_ERROR,"Can't read %s", template_image.c_str());
            return;
        }
        img.create(3, tempImg.imgDims, tempImg.pixDims, tempImg.ijk2xyz, false);
    } else {
        if (bbox.empty() && voxDim.empty()) {
            disp(MSG_INFO,"Using the bounding box of the tractogram with 1 mm isotropic voxels.");
            voxDim.push_back(1.0f);
        }
        std::vector<float> bb = bbox.empty() ? getTractogramBBox(&tractogram) : std::vector<float>(bbox.begin(), bbox.begin()+6);
        std::vector<float> pd = bbox.empty() ? voxDim                         : std::vector<float>(bbox.begin()+6, bbox.end());
        for (const auto& p : pd) {
            if (!(p > 0)) {
                disp(MSG_ERROR,"Voxel dimensions must be larger than 0.");
                return;
            }
        }
        for (int i = 0; i < 3; i++) {
            if (!(bb[2*i+1] >= bb[2*i])) {
                disp(MSG_ERROR,"Minimum values of the bounding box can't be larger than the maximum values.");
                return;
            }
        }
        img.createFromBoundingBox(3,bb,pd,false);
    }

    // Read mask
    NIBR::Image<int8_t> mask;
    if (mask_image!="") {
        mask.setFilePath(mask_image);
        if (!mask.read()) {
            disp(MSG_ERROR,"Can't read %s", mask_image.c_str());
            return;
        }
    }

    // Compute
    bool success;
    if (surfIndex=="") {
        auto f  = (finiteDiff=="central") ? structuralConnectivityCentralDiff_nosurf_weighted_direct : structuralConnectivityForwardDiff_nosurf_weighted_direct;
        success = f(out_prefix,img,mask,tractogram,dirs,dirList,step);
    } else if (finiteDiff=="central") {
        success = structuralConnectivityCentralDiff_mem(out_prefix,img,mask,tractogram,surfIndex,dirs,dirList,step,mode,split,splitList,resume);
    } else {
        success = structuralConnectivityForwardDiff_mem(out_prefix,img,mask,tractogram,surfIndex,dirs,dirList,step,mode,split,splitList,resume);
    }

    if (!success) disp(MSG_ERROR,"Derivative computation failed.");

}


void derivative_recon(CLI::App* app)
{

    app->description("computes directional derivatives of structural connectivity");

    app->add_option("<input_tractogram>", inp_fname, "Input tractogram (.trx, .vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_prefix>", out_prefix, "Output prefix. An image is written for each direction, e.g., <output_prefix>_weighted-direct_dir-1.nii.gz.")
        ->required();

    app->add_option("--dir,-d", dir_fname, "A text file that has the x, y, z components of a direction in each line")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("--dirRange,-r", dirRange, "Range of directions to compute, e.g., --dirRange 4 6 computes only the 4th, 5th and 6th directions.")
        ->expected(2);

    app->add_option("--surfIndex", surfIndex, "Prefix of the surface index, which is created with \"derivative index2surface\" for the same tractogram. If not used, then only the \"weighted-direct\" derivatives are computed, and each streamline is counted once.");

    app->add_option("--sumMode", sumMode, "Options are: \"weighted-direct\", \"weighted-magnitude\", \"binary-direct\", \"binary-magnitude\", \"weighted\", \"binary\" and \"all\". \"weighted\" options use the connectivity weights on the surface. \"binary\" options only use whether a vertex is connected or not. \"direct\" options sum the connectivity changes of vertices, and \"magnitude\" options sum their absolute values. Default: \"all\" with --surfIndex, \"weighted-direct\" otherwise.");

    app->add_option("--finiteDiff", finiteDiff, "Options are: \"central\" and \"forward\". Default: central.");

    step_option = app->add_option("--step", step, "Distance used for finite differences (mm). Default: 25% of the voxel dimension.");

    app->add_option("--template,-t", template_image, "Template for the output images (.nii, .nii.gz)")
        ->check(CLI::ExistingFile);

    app->add_option("--bbox,-b", bbox, "Bounding box for the output images. \nOptions are: \n    (i) \"x_min x_max y_min y_max z_min z_max\" (an isotropic voxel dimension of 1 will be assumed.)\n   (ii) \"x_min x_max y_min y_max z_min z_max voxDim\" (an isotropic voxel dimension of voxDim will be assumed.)\n  (iii) \"x_min x_max y_min y_max z_min z_max xVoxDim yVoxDim zVoxDim\" ");

    app->add_option("--voxDim", voxDim, "Voxel dimension of the output images. \nOptions are: \n    (i) a single value that will be used for all dimensions \n   (ii) one value for each three dimensions separated with spaces");

    app->add_option("--mask", mask_image, "Derivatives are computed only inside this mask (.nii, .nii.gz). It must have the same dimensions and coordinate space as the output. Default: voxels with streamlines.")
        ->check(CLI::ExistingFile);

    split_option = app->add_option("--split", split, "Computes the mask in this many pieces to save memory. Default: 100, or the previous value if --continue is used.");

    app->add_option("--splitRange,-s", splitRange, "Range of splits to compute, e.g., --splitRange 4 6 computes only the 4th, 5th and 6th splits.")
        ->expected(2);

    app->add_flag("--continue,-c", resume, "Continues a previous computation. Splits that are in the _log files are skipped. Other options must be the same as before.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.")->check(CLI::Range(0, INT32_MAX));
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Computes how much structural connectivity changes when each voxel is moved along the given directions. To run directions in parallel, e.g., on a cluster, use --dirRange. Do not run different --splitRange values at the same time with the same output prefix, because all splits of a direction are written in the same image.");

    app->callback(run_derivative_recon);
    
}
