#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_FLIPNORM {
    std::string inp_surface;
    std::string out_surface = "";

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_FLIPNORM;

void run_surface_flipNorm()
{

    parseCommon(numberOfThreads,verbose);
    if (out_surface.empty()) out_surface = inp_surface;
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    surf.flipNormalsOfFaces();
    surf.write(out_surface);
}

void surface_flipNorm(CLI::App* app)
{

    app->description("flips the directions of the normal vectors of a surface mesh");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii). If it is not given, the input is overwritten, which requires the --force option.");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_flipNorm);

}
