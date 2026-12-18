#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_SHIFTVERTICES {
    std::string inp_surface_1;
    std::string inp_surface_2;
    std::string out_surface;
    float shift             = 0.0f;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_SHIFTVERTICES;

void run_surface_shiftVerticesBetweenSurfaces()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf1, surf2, out;
    if (!readSurface(surf1,inp_surface_1)) return;
    if (!readSurface(surf2,inp_surface_2)) return;

    if (!shiftVerticesBetweenSurfaces(&out,&surf1,&surf2,shift)) {
        disp(MSG_ERROR,"Surfaces must have the same number of vertices and faces");
        return;
    }

    out.write(out_surface);
}

void surface_shiftVerticesBetweenSurfaces(CLI::App* app)
{

    app->description("shifts vertices of the first surface towards the second surface");

    app->add_option("<input_surface_1>", inp_surface_1, "First surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_surface_2>", inp_surface_2, "Second surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_option("--shift,-s",            shift,              "Shift amount. 0 gives the first surface, 1 gives the second surface, and values in between give surfaces that are proportionally between them. Shift can also be negative or larger than 1.")
        ->required();

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_shiftVerticesBetweenSurfaces);

}
