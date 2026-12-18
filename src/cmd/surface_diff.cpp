#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_DIFF {
    std::string inp_surface_1;
    std::string inp_surface_2;
    std::string out_surface;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_DIFF;

void run_surface_diff()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf1, surf2;
    if (!readSurface(surf1,inp_surface_1)) return;
    if (!readSurface(surf2,inp_surface_2)) return;

    surfDiff(surf1,surf2).write(out_surface);
}

void surface_diff(CLI::App* app)
{

    app->description("removes the second surface mesh from the first one");

    app->add_option("<input_surface_1>", inp_surface_1, "First surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_surface_2>", inp_surface_2, "Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Vertices of the first surface mesh that overlap with those of the second one are removed.");

    app->callback(run_surface_diff);

}
