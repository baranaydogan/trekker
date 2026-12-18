#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_SPLITCONNECTEDCOMPONENTS {
    std::string inp_surface;
    std::string out_prefix;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_SPLITCONNECTEDCOMPONENTS;

void run_surface_splitConnectedComponents()
{

    parseCommon(numberOfThreads,verbose);

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    const std::string ext = (surf.extension == "gii") ? "gii" : "vtk";
    const std::string pattern = out_prefix + "_*." + ext;

    if (!force && !getMatchingFiles(pattern).empty()) {
        disp(MSG_ERROR,"Output files, %s, already exist. Use --force or -f to overwrite them.", pattern.c_str());
        return;
    }

    surf.getConnectedComponents();

    int count = 0;
    for (auto& comp : surf.comp) {
        if (comp.nf < 1) continue; // Vertices that don't belong to any face
        comp.write(out_prefix + "_" + std::to_string(++count) + "." + ext);
    }

    disp(MSG_INFO,"Number of connected components: %d", count);
}

void surface_splitConnectedComponents(CLI::App* app)
{

    app->description("splits a surface mesh into its connected components");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_prefix>", out_prefix, "Output prefix. Files are named as <output_prefix>_1.vtk, <output_prefix>_2.vtk, etc. If the input is a .gii file, then the outputs are also .gii files.")
        ->required();

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_splitConnectedComponents);

}
