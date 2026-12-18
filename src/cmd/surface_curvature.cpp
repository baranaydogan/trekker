#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_CURVATURE {
    std::string inp_surface;
    std::string field_name;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_CURVATURE;

void run_surface_curvature()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTK(inp_surface)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    const std::string name_1 = field_name + "_K";
    const std::string name_2 = field_name + "_H";

    for (const auto& field : surf.fields) {
        if (!force && ((field.name == name_1) || (field.name == name_2))) {
            disp(MSG_ERROR,"Field \"%s\" already exists in the surface mesh. Use --force or -f to overwrite it.", field.name.c_str());
            return;
        }
    }

    surf.calcGaussianCurvature();
    surf.calcMeanCurvature();

    surf.deleteField(name_1);
    surf.deleteField(name_2);
    surf.fields.push_back(surf.makeVertField(name_1,std::vector<float>(surf.gaussianCurvature,surf.gaussianCurvature+surf.nv)));
    surf.fields.push_back(surf.makeVertField(name_2,std::vector<float>(surf.meanCurvature,surf.meanCurvature+surf.nv)));
    surf.write(inp_surface);
}

void surface_curvature(CLI::App* app)
{

    app->description("computes Gaussian and mean curvatures of a surface mesh (.vtk only)");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk). The file is modified in place.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<field_name>", field_name, "Name to use for the curvature fields. Gaussian and mean curvatures are written as <field_name>_K and <field_name>_H.")
        ->required();

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing fields");

    app->callback(run_surface_curvature);

}
