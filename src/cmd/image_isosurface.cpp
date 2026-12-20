#include "cmd.h"
#include "image/image_marchingCubes.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_ISOSURFACE {
    std::string inp_image;
    std::string out_surface;

    CLI::Option* isoValue_option = NULL;
    CLI::Option* label_option    = NULL;

    float isoValue          = 0.5;
    int   label             = 1;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_ISOSURFACE;

void run_image_isosurface()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    if (bool(*isoValue_option) == bool(*label_option)) {
        disp(MSG_ERROR,"Please use either the --isovalue or the --label option.");
        return;
    }

    NIBR::Image<float> img(inp_image);
    if (!img.read()) return;

    if (img.numel != img.voxCnt) {
        disp(MSG_ERROR,"Only 3 dimensional images are supported.");
        return;
    }

    NIBR::Surface surf;

    if (*label_option) surf = label2surface(img,label,0);
    else               isosurface(&img,isoValue,&surf);

    if ((surf.nv < 1) || (surf.nf < 1)) {
        disp(MSG_ERROR,"There is no surface with the given value. No output is written.");
        return;
    }

    if (surf.write(out_surface)) disp(MSG_INFO,"Surface mesh written to: %s", out_surface.c_str());

}

void image_isosurface(CLI::App* app)
{

    app->description("creates a surface mesh from an image");

    setInfo(app,"The surface is created with the marching cubes algorithm. It either passes through the points where the image has the value given with --isovalue, or surrounds the voxels that have the label given with --label.");

    app->add_option("<input_image>",         inp_image,          "Input image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>",      out_surface,        "Output surface mesh (.vtk, .gii)")
        ->required();

    isoValue_option = app->add_option("--isovalue, -i", isoValue, "Value of the image on the surface, e.g., 0.5");
    label_option    = app->add_option("--label, -l",    label,    "Label to create the surface for, e.g., 1. The surface is smooth and closed, and only covers the largest connected component.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_isosurface);

}
