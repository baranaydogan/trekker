#include "cmd.h"
#include <optional>

using namespace NIBR;

namespace CMDARGS_SURFACE_REPAIR {
    std::string inp_surface;
    std::string out_surface;

    CLI::Option* opt_minConnCompArea;
    CLI::Option* opt_maxHoleArea;
    std::optional<float> minConnCompArea;
    std::optional<float> maxHoleArea;

    float minFaceArea       = 0;
    bool watertight         = false;
    bool singleOpen         = false;
    bool singleClosed       = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_REPAIR;

void run_surface_repair()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    surf = surfRepair(surf);

    if (minFaceArea > 0) surf = surfRemoveSmallFaces(surf,minFaceArea);

    if (opt_minConnCompArea->count() > 0) {
        surf = minConnCompArea.has_value() ? surfRemoveSmallConnectedComponents(surf,minConnCompArea.value()) : surfRemoveAllButLargestComponent(surf);
    }

    if (opt_maxHoleArea->count() > 0) {
        surf = maxHoleArea.has_value() ? surfFillHoles(surf,maxHoleArea.value()) : surfFillAllButLargestHole(surf);
    }

    if (singleOpen)   surf = surfMakeItSingleOpen(surf);
    if (watertight)   surf = surfMakeItWatertight(surf);
    if (singleClosed) surf = surfMakeItSingleClosed(surf);

    surf.write(out_surface);
}

void surface_repair(CLI::App* app)
{

    app->description("repairs a surface mesh");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    opt_minConnCompArea = app->add_option("--removeSmallConnectedComponents", minConnCompArea, "Removes connected components whose areas are smaller than the given value. If no value is given, all components except the largest are removed.")
        ->expected(0,1);

    opt_maxHoleArea = app->add_option("--fillHoles", maxHoleArea, "Fills all holes whose areas are smaller than the given value. If no value is given, all holes except the largest are filled.")
        ->expected(0,1);

    app->add_option("--removeSmallFaces",    minFaceArea,        "Removes faces whose areas are smaller than this value. Default=0.");
    app->add_flag("--watertight,-w",         watertight,         "Iteratively fills the mesh to enforce a watertight surface");
    app->add_flag("--singleOpen,-o",         singleOpen,         "Keeps the largest component with a single hole");
    app->add_flag("--singleClosed,-c",       singleClosed,       "Keeps the largest component and closes all the holes");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_repair);

}
