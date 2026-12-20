#include "cmd.h"
#include "image/image_operators.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_PAD {
    std::string inp_image;
    std::string out_image;

    // Number of slices to add before the first slice and after the last one for each dimension
    std::vector<int64_t> slices[4];

    double padValue         = 0;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_PAD;

void run_image_pad()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureIMG(out_image)) return;
    if (!parseForceOutput(out_image,force,{inp_image})) return;

    if (slices[0].empty() && slices[1].empty() && slices[2].empty() && slices[3].empty()) {
        disp(MSG_ERROR,"Please use at least one of the -i, -j, -k and -t options.");
        return;
    }

    NIBR::Image<float> header;
    NIBR::DATATYPE     type;
    if (!readImageHeader(header,inp_image,type)) return;

    const int ndims = header.numberOfDimensions;

    if ((ndims != 3) && (ndims != 4)) {
        disp(MSG_ERROR,"Only 3 and 4 dimensional images are supported.");
        return;
    }

    if ((ndims == 3) && !slices[3].empty()) {
        disp(MSG_ERROR,"The -t option is only available for 4 dimensional images.");
        return;
    }

    std::vector<uint> extents;

    for (int d = 0; d < ndims; d++) {
        if (slices[d].empty()) slices[d] = {0,0};
        for (auto s : slices[d]) {
            // Dimensions of nifti images are 16-bit integers
            if ((s < 0) || (s > INT16_MAX)) {
                disp(MSG_ERROR,"Padding of -%c must be between 0 and %d.", "ijkt"[d], INT16_MAX);
                return;
            }
            extents.push_back(uint(s));
        }
        if ((header.imgDims[d] + slices[d][0] + slices[d][1]) > INT16_MAX) {
            disp(MSG_ERROR,"Image dimensions can't be larger than %d.", INT16_MAX);
            return;
        }
    }

    withImageType(type, [&](auto val)->bool {
        using T = decltype(val);

        const T pad = convertImageValue<T>(padValue);

        if (std::is_integral_v<T> && (static_cast<double>(pad) != padValue)) {
            disp(MSG_ERROR,"Padding value can't be used since it is not within the datatype of the image.");
            return false;
        }

        NIBR::Image<T> inp(inp_image);
        NIBR::Image<T> out;
        if (!inp.read()) return false;
        imgPad(&out,&inp,extents,pad);
        out.spaceUnit = inp.spaceUnit;
        return writeImageAs(out,type,out_image);
    });

}

void image_pad(CLI::App* app)
{

    app->description("pads an image");

    setInfo(app,"Adds slices around an image. For example, \"-p NAN -j 1 4\" adds one slice before the first slice of the second dimension, and four slices after the last one. Values of these slices are NAN. Voxels of the input stay at the same position in real space.");

    app->add_option("<input_image>",         inp_image,          "Input image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_image>",        out_image,          "Output image (.nii, .nii.gz)")
        ->required();

    app->add_option("-i",                    slices[0],          "Number of slices to add before and after the first dimension")->expected(2);
    app->add_option("-j",                    slices[1],          "Number of slices to add before and after the second dimension")->expected(2);
    app->add_option("-k",                    slices[2],          "Number of slices to add before and after the third dimension")->expected(2);
    app->add_option("-t",                    slices[3],          "Number of volumes to add before and after the fourth dimension")->expected(2);

    app->add_option("--padValue, -p",        padValue,           "Padding value. Default=0");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_pad);

}
