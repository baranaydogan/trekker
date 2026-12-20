#include "cmd.h"
#include "image/image_operators.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_RESAMPLE {
    std::string inp_image;
    std::string out_image;

    std::string        inp_template = "";
    float              upsample     = 1;
    std::vector<float> bbox;
    std::vector<float> voxDim;

    std::string dataType    = "";
    std::string interp      = "LINEAR";

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_RESAMPLE;

// Changes the voxel dimensions, and keeps the center and the orientation. The grid covers at least the same region.
static void changeVoxelDimensions(NIBR::Image<float>& grid, const std::vector<float>& newPixDims)
{
    int64_t imgDims[3];
    float   pixDims[3];
    float   ijk2xyz[3][4];

    float center[3] = {(grid.imgDims[0]-1)*0.5f, (grid.imgDims[1]-1)*0.5f, (grid.imgDims[2]-1)*0.5f};
    for (int i = 0; i < 3; i++) {
        ijk2xyz[i][3] = grid.ijk2xyz[i][3];
        for (int d = 0; d < 3; d++) ijk2xyz[i][3] += grid.ijk2xyz[i][d]*center[d];
    }

    for (int d = 0; d < 3; d++) {

        const float length = grid.imgDims[d]*grid.pixDims[d];

        pixDims[d] = newPixDims[d];
        imgDims[d] = std::max(int64_t(1), int64_t(std::ceil(length/pixDims[d] - 1e-3f))); // Tolerance is for numerical errors

        for (int i = 0; i < 3; i++) {
            ijk2xyz[i][d]  = grid.ijk2xyz[i][d] * pixDims[d] / grid.pixDims[d];
            ijk2xyz[i][3] -= ijk2xyz[i][d]*(imgDims[d]-1)*0.5f;
        }
    }

    grid.create(3,imgDims,pixDims,ijk2xyz,false);
}

template <typename T>
static bool resampleImage(NIBR::Image<float>& grid, NIBR::DATATYPE type)
{
    NIBR::Image<T> inp(inp_image);
    if (!inp.headerIsRead) return false;

    const bool is4D = (inp.numberOfDimensions == 4);

    int64_t imgDims[4] = {grid.imgDims[0],grid.imgDims[1],grid.imgDims[2],is4D ? inp.imgDims[3] : 1};
    float   pixDims[4] = {grid.pixDims[0],grid.pixDims[1],grid.pixDims[2],is4D ? inp.pixDims[3] : 1};

    NIBR::Image<T> out;
    out.create(is4D ? 4 : 3, imgDims, pixDims, grid.ijk2xyz, true);
    out.spaceUnit = inp.spaceUnit;

    if (!inp.read()) return false;
    inp.setInterpolationMethod((interp == "NEAREST") ? NIBR::NEAREST : NIBR::LINEAR);

    imgResample(&out,&inp);

    return writeImageAs(out,type,out_image);
}

void run_image_resample()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureIMGorMGH(out_image)) return;
    if (!parseForceOutput(out_image,force,{inp_image, inp_template})) return;

    if ((int(!inp_template.empty()) + int(!bbox.empty()) + int(!voxDim.empty())) > 1) {
        disp(MSG_ERROR,"Only one of the --template, --bbox and --voxDim options can be used.");
        return;
    }

    if (inp_template.empty() && bbox.empty() && voxDim.empty()) voxDim.push_back(1);

    if (!(upsample > 0)) {
        disp(MSG_ERROR,"Upsampling factor must be larger than 0.");
        return;
    }

    if ((upsample != 1) && inp_template.empty()) {
        disp(MSG_ERROR,"The --templateUpsample option can only be used together with --template.");
        return;
    }

    if ((interp != "LINEAR") && (interp != "NEAREST")) {
        disp(MSG_ERROR,"Unknown interpolation method: %s. Options are: NEAREST, LINEAR.", interp.c_str());
        return;
    }

    if (!bbox.empty() && (bbox.size() != 6) && (bbox.size() != 7) && (bbox.size() != 9)) {
        disp(MSG_ERROR,"--bbox must have 6, 7 or 9 values.");
        return;
    }

    if (!voxDim.empty() && (voxDim.size() != 1) && (voxDim.size() != 3)) {
        disp(MSG_ERROR,"--voxDim must have 1 or 3 values.");
        return;
    }

    NIBR::Image<float> header;
    NIBR::DATATYPE     type;
    if (!readImageHeader(header,inp_image,type)) return;

    const NIBR::DATATYPE inpType = type;
    if (!parseImageType(dataType,type)) return;

    if ((header.numberOfDimensions != 3) && (header.numberOfDimensions != 4)) {
        disp(MSG_ERROR,"Only 3 and 4 dimensional images are supported.");
        return;
    }

    // Prepare the voxel grid of the output
    NIBR::Image<float> grid;
    std::vector<float> pixDims;

    if (!bbox.empty()) {

        pixDims.assign(bbox.begin()+6,bbox.end());
        if (pixDims.empty())     pixDims.push_back(1);
        if (pixDims.size() == 1) pixDims.resize(3,pixDims[0]);

        for (int d = 0; d < 3; d++) {
            if (!(bbox[d*2] < bbox[d*2+1])) {
                disp(MSG_ERROR,"Minimum values must be smaller than the maximum values of the bounding box.");
                return;
            }
        }

    } else if (!voxDim.empty()) {

        pixDims = voxDim;
        if (pixDims.size() == 1) pixDims.resize(3,pixDims[0]);
        grid.createFromTemplate(header,false);

    } else {

        NIBR::Image<float> temp;
        NIBR::DATATYPE     tempType;
        if (!readImageHeader(temp,inp_template,tempType)) return;
        for (int d = 0; d < 3; d++) pixDims.push_back(temp.pixDims[d]/upsample);
        grid.createFromTemplate(temp,false);

    }

    for (int d = 0; d < 3; d++) {
        if (!(pixDims[d] > 0)) {
            disp(MSG_ERROR,"Voxel dimensions must be larger than 0.");
            return;
        }
        // Dimensions of nifti images are 16-bit integers
        const float length = bbox.empty() ? grid.imgDims[d]*grid.pixDims[d] : (bbox[d*2+1] - bbox[d*2]);
        if (!(length/pixDims[d] < INT16_MAX)) {
            disp(MSG_ERROR,"Output image is too large. Dimensions can't be larger than %d.", INT16_MAX);
            return;
        }
    }

    if (!bbox.empty())                              grid.createFromBoundingBox(3,std::vector<float>(bbox.begin(),bbox.begin()+6),pixDims,false);
    else if (!voxDim.empty() || (upsample != 1))    changeVoxelDimensions(grid,pixDims);

    // Values are interpolated with floating point numbers, and they are converted when the image is written
    const bool useDouble = (inpType != FLOAT32_DT) && (inpType != UINT8_DT) && (inpType != INT8_DT) && (inpType != UINT16_DT) && (inpType != INT16_DT);

    if (useDouble) resampleImage<double>(grid,type);
    else           resampleImage<float> (grid,type);

}

void image_resample(CLI::App* app)
{

    app->description("resamples an image");

    setInfo(app,"The voxel grid of the output can be defined with a template image, with a bounding box, or with the voxel dimensions. Values are 0 outside the input image.");

    app->add_option("<input_image>",         inp_image,          "Input image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_image>",        out_image,          "Output image (.nii, .nii.gz, .mgh, .mgz)")
        ->required();

    app->add_option("--template, -t",        inp_template,       "Template image. Output has the same voxel grid, i.e., dimensions, position and orientation.")
        ->check(CLI::ExistingFile);

    app->add_option("--templateUpsample",    upsample,           "Upsampling factor for the voxel grid of the template image. Default=1");

    app->add_option("--bbox, -b",            bbox,               "Bounding box of the output: <x_min x_max y_min y_max z_min z_max>. The voxel dimensions can be added with one value for isotropic voxels, or with three values. Default is 1 mm isotropic.")
        ->expected(6,9);

    app->add_option("--voxDim",              voxDim,             "Voxel dimensions of the output. Can be one value for isotropic voxels, or three values. This is the default option with 1 mm isotropic voxels.")
        ->expected(1,3);

    app->add_option("--dataType, -d",        dataType,           "Output datatype. Options are: UINT8, INT8, UINT16, INT16, UINT32, INT32, UINT64, INT64, FLOAT32, FLOAT64, FLOAT128. Default is the datatype of the input. Values are rounded for integer types.");

    app->add_option("--interp, -i",          interp,             "Interpolation method. Options are: NEAREST, LINEAR. Default=LINEAR. Use NEAREST for label images.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_resample);

}
