#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_FIELDREMOVE {
    std::string inp_surface;
    std::string field_name;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
}

using namespace CMDARGS_SURFACE_FIELDREMOVE;

void run_surface_fieldRemove()
{

    parseCommon(numberOfThreads,verbose);

    if (!ensureVTK(inp_surface)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    const size_t fieldCount = surf.fields.size();
    surf.deleteField(field_name);

    if (surf.fields.size() == fieldCount) {
        disp(MSG_ERROR,"Field %s was not found", field_name.c_str());
        return;
    }

    surf.write(inp_surface);
}

void surface_fieldRemove(CLI::App* app)
{

    app->description("removes a field from a surface mesh (.vtk only)");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk). The file is modified in place.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<field_name>", field_name, "Name of the field to remove")
        ->required();

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");

    app->callback(run_surface_fieldRemove);

}
