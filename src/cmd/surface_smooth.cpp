#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_SMOOTH {
    std::string inp_surface;
    std::string out_surface;
    int iterations          = 1;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_SMOOTH;

void run_surface_smooth()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    surfSmooth(surf,iterations).write(out_surface);
}

void surface_smooth(CLI::App* app)
{

    app->description("smooths a surface mesh");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_option("--iterations,-i",       iterations,         "Number of Laplacian smoothing iterations. Default=1.")
        ->check(CLI::NonNegativeNumber);

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_smooth);

}
