#include "cmd.h"
#include "image/image_operators.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_CROP {
    std::string inp_image;
    std::string out_image;

    // First and last slices for each dimension
    std::vector<int64_t> slices[4];

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_CROP;

void run_image_crop()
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
        const int64_t last = header.imgDims[d];
        if (slices[d].empty()) slices[d] = {1,last};
        if ((slices[d][0] < 1) || (slices[d][1] > last) || (slices[d][0] > slices[d][1])) {
            disp(MSG_ERROR,"Extent of -%c must be between 1 and %d, and the first value can't be larger than the second.", "ijkt"[d], int(last));
            return;
        }
        extents.push_back(uint(slices[d][0]));
        extents.push_back(uint(slices[d][1]));
    }

    withImageType(type, [&](auto val)->bool {
        using T = decltype(val);
        NIBR::Image<T> inp(inp_image);
        NIBR::Image<T> out;
        if (!inp.read()) return false;
        imgCrop(&out,&inp,extents);
        out.spaceUnit = inp.spaceUnit;
        return writeImageAs(out,type,out_image);
    });

}

void image_crop(CLI::App* app)
{

    app->description("crops an image");

    setInfo(app,"Slices are selected for each dimension with the first and the last slice, which start from 1. For example, \"-j 11 20\" selects from the 11th to the 20th slice of the second dimension. All slices are selected for dimensions that are not specified. Voxels stay at the same position in real space.");

    app->add_option("<input_image>",         inp_image,          "Input image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_image>",        out_image,          "Output image (.nii, .nii.gz)")
        ->required();

    app->add_option("-i",                    slices[0],          "First and last slices for the first dimension")->expected(2);
    app->add_option("-j",                    slices[1],          "First and last slices for the second dimension")->expected(2);
    app->add_option("-k",                    slices[2],          "First and last slices for the third dimension")->expected(2);
    app->add_option("-t",                    slices[3],          "First and last volumes for the fourth dimension")->expected(2);

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_crop);

}
