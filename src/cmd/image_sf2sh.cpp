#include "cmd.h"
#include "image/image_operators.h"
#include "image/sf_image.h"
#include "math/sphericalHarmonics_aux.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_SF2SH {
    std::string inp_image;
    std::string inp_dirs;
    std::string out_image;

    float smoothing         = 0;
    float power             = 1;
    int   shOrder           = 8;
    bool  normalizeData     = false;
    bool  ignoreOddCoefs    = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_SF2SH;

void run_image_sf2sh()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureIMG(out_image)) return;
    if (!parseForceOutput(out_image,force,{inp_image, inp_dirs})) return;

    if ((shOrder < 0) || (shOrder > 33)) {
        disp(MSG_ERROR,"Spherical harmonics order must be between 0 and 33.");
        return;
    }

    if (ignoreOddCoefs && (shOrder % 2 != 0)) {
        disp(MSG_ERROR,"Spherical harmonics order must be an even number when odd coefficients are ignored.");
        return;
    }

    std::vector<Point3D> dirs;
    if (!readDirections(inp_dirs,dirs)) return;

    // Header is checked first, since it is a fatal error to read a spherical function from other images
    NIBR::Image<float> header;
    NIBR::DATATYPE     type;
    if (!readImageHeader(header,inp_image,type)) return;

    if (header.numberOfDimensions != 4) {
        disp(MSG_ERROR,"Input image must have 4 dimensions.");
        return;
    }

    if (int64_t(dirs.size()) != header.imgDims[3]) {
        disp(MSG_ERROR,"Number of volumes (%d) and number of directions (%d) do not match.", int(header.imgDims[3]), int(dirs.size()));
        return;
    }

    auto convert = [&](NIBR::Image<float>& img)->void {

        NIBR::Image<float> out;
        sf2sh(&out,&img,dirs,shOrder,ignoreOddCoefs);
        out.spaceUnit = img.spaceUnit;
        writeImageAs(out,FLOAT32_DT,out_image);

    };

    auto prepare = [&](NIBR::Image<float>& img)->void {

        if (power != 1.0f) imgPow(img,power);

        if (normalizeData) {
            float maxVal = 0;
            for (int64_t n = 0; n < img.numel; n++) maxVal = std::max(maxVal,std::fabs(img.data[n]));
            if (maxVal > 0) imgMult(img,1.0f/maxVal);
        }

    };

    if (smoothing > 0) {
        SF_Image img(inp_image,inp_dirs,true);
        if (!img.read()) return;
        prepare(img);
        img.smooth(smoothing);
        convert(img);
    } else {
        NIBR::Image<float> img(inp_image);
        if (!img.read()) return;
        prepare(img);
        convert(img);
    }

}

void image_sf2sh(CLI::App* app)
{

    app->description("converts a spherical function image to a spherical harmonics image");

    setInfo(app,"Each volume of the input has the values of the spherical function along one direction. The optional processing steps are done in the following order: power, normalization, smoothing.");

    app->add_option("<input_image>",         inp_image,          "Input image with 4 dimensions (.nii, .nii.gz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<list_of_directions>",  inp_dirs,           "Text file with the x, y and z components of one direction on each line")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_image>",        out_image,          "Output image (.nii, .nii.gz)")
        ->required();

    app->add_option("--smoothing, -s",       smoothing,          "Spherical smoothing in degrees. Opposite directions are assumed to be the same. Default=0");
    app->add_option("--power, -p",           power,              "Power to apply on the values. Default=1");
    app->add_option("--shOrder, -o",         shOrder,            "Order of spherical harmonics expansion. Default=8");
    app->add_flag("--normalize",             normalizeData,      "Divides the image with its largest absolute value");
    app->add_flag("--ignoreOddCoefs, -i",    ignoreOddCoefs,     "Ignores the odd coefficients");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_sf2sh);

}
