#include "cmd.h"
#include "image/image_operators.h"
#include "math/sphericalHarmonics_aux.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_SH2SF {
    std::string inp_image;
    std::string inp_dirs;
    std::string out_image;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_SH2SF;

void run_image_sh2sf()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureIMG(out_image)) return;
    if (!parseForceOutput(out_image,force,{inp_image, inp_dirs})) return;

    std::vector<Point3D> dirs;
    if (!readDirections(inp_dirs,dirs)) return;

    NIBR::Image<float> img(inp_image);
    if (!img.headerIsRead) return;

    auto [order, ignoreOddCoefs] = getSHOrderFromNumberOfCoeffs(img.imgDims[3]);

    if ((img.numberOfDimensions != 4) || (getNumberOfSHCoeffs(order,ignoreOddCoefs) != img.imgDims[3])) {
        disp(MSG_ERROR,"Input is not a spherical harmonics image. It has %d dimensions and %d volumes.", img.numberOfDimensions, int(img.imgDims[3]));
        return;
    }

    if (!img.read()) return;

    NIBR::Image<float> out;
    sh2sf(&out,&img,dirs);
    out.spaceUnit = img.spaceUnit;
    writeImageAs(out,FLOAT32_DT,out_image);

}

void image_sh2sf(CLI::App* app)
{

    app->description("converts a spherical harmonics image to a spherical function image");

    setInfo(app,"Each volume of the output has the values of the spherical function along one direction. Values are multiplied with the area of each direction, i.e., 4*pi divided by the number of directions.");

    app->add_option("<input_image>",         inp_image,          "Input image with 4 dimensions (.nii, .nii.gz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<list_of_directions>",  inp_dirs,           "Text file with the x, y and z components of one direction on each line")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_image>",        out_image,          "Output image (.nii, .nii.gz)")
        ->required();

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_sh2sf);

}
