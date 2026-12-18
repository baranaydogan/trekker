#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_REPLACEVERTICES {
    std::string inp_surface_1;
    std::string inp_surface_2;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_REPLACEVERTICES;

void run_surface_replaceVertices()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTK(inp_surface_1)) return;
    if (!parseForceOutput(inp_surface_1,force)) return; // The first surface is modified in place

    NIBR::Surface surf1, surf2;
    if (!readSurface(surf1,inp_surface_1,true)) return;
    if (!readSurface(surf2,inp_surface_2)) return;

    if (surf1.nv != surf2.nv) {
        disp(MSG_ERROR,"Surfaces must have the same number of vertices (%d and %d)", surf1.nv, surf2.nv);
        return;
    }

    for (int n = 0; n < surf1.nv; n++) {
        for (int i = 0; i < 3; i++) surf1.vertices[n][i] = surf2.vertices[n][i];
    }

    surf1.write(inp_surface_1);
}

void surface_replaceVertices(CLI::App* app)
{

    app->description("replaces vertices of the first surface mesh with those of the second one");

    app->add_option("<input_surface_1>", inp_surface_1, "First surface mesh (.vtk). The file is modified in place, which requires the --force option.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_surface_2>", inp_surface_2, "Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of the first surface mesh");

    setInfo(app, "Faces and fields of the first surface mesh are kept.");

    app->callback(run_surface_replaceVertices);

}
