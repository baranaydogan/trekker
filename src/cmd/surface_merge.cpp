#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_MERGE {
    std::string inp_surface_1;
    std::string inp_surface_2;
    std::string out_surface;
    bool glue               = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_MERGE;

void run_surface_merge()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf1, surf2;
    if (!readSurface(surf1,inp_surface_1)) return;
    if (!readSurface(surf2,inp_surface_2)) return;

    NIBR::Surface out = glue ? surfGlueBoundaries(surf1,surf2) : surfMerge(surf1,surf2);
    out.write(out_surface);
}

void surface_merge(CLI::App* app)
{

    app->description("merges two surface meshes");

    app->add_option("<input_surface_1>", inp_surface_1, "First surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_surface_2>", inp_surface_2, "Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_flag("--glue,-g",               glue,               "Glues the boundaries of two open surfaces");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_merge);

}
