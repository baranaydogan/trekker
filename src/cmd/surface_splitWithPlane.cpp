#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_SPLITWITHPLANE {
    std::string inp_surface;
    std::string out_surface_1;
    std::string out_surface_2;

    std::vector<float> planePoint;
    std::vector<float> planeNormal;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_SPLITWITHPLANE;

void run_surface_splitWithPlane()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface_1) || !ensureSURF(out_surface_2)) return;
    if (!parseForceOutput(out_surface_1,force)) return;
    if (!parseForceOutput(out_surface_2,force)) return;

    if (norm(planeNormal.data()) == 0) {
        disp(MSG_ERROR,"Plane normal can't be zero");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    auto [front,behind] = splitWithPlane(surf,planePoint.data(),planeNormal.data());

    if (front.nv < 1 || behind.nv < 1) disp(MSG_WARN,"Surface is entirely on one side of the plane. One of the outputs is empty.");

    front.write(out_surface_1);
    behind.write(out_surface_2);
}

void surface_splitWithPlane(CLI::App* app)
{

    app->description("splits a surface mesh into two with a plane");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface_1>", out_surface_1, "Output surface mesh that is in front of the plane (.vtk, .gii)")
        ->required();

    app->add_option("<output_surface_2>", out_surface_2, "Output surface mesh that is behind the plane (.vtk, .gii)")
        ->required();

    app->add_option("--point",               planePoint,         "A point on the plane, e.g., --point 10 -5 20")->required()->expected(3);
    app->add_option("--normal",              planeNormal,        "Plane normal, e.g., --normal 0 0 1")->required()->expected(3);

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_splitWithPlane);

}
