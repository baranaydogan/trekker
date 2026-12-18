#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_FIELDEXPORT {
    std::string inp_surface;
    std::string out_fname;
    std::vector<std::string> field_names;
    bool skipFieldNames     = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_FIELDEXPORT;

void run_surface_fieldExport()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTK(inp_surface)) return;
    if (!parseForceOutput(out_fname,force,{inp_surface})) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    // Find the requested fields
    std::vector<const NIBR::SurfaceField*> fields;

    for (const auto& name : field_names) {

        const NIBR::SurfaceField* found = NULL;
        for (const auto& field : surf.fields) {
            if (field.name == name) found = &field;
        }

        if (found == NULL) {
            disp(MSG_ERROR,"Field \"%s\" was not found", name.c_str());
            return;
        }

        if (!fields.empty() && (fields[0]->owner != found->owner)) {
            disp(MSG_ERROR,"All fields should belong either to vertices or to faces");
            return;
        }

        fields.push_back(found);
    }

    FILE* out = fopen(out_fname.c_str(),"wb");
    if (out == NULL) {
        disp(MSG_ERROR,"Can't write output file: %s", out_fname.c_str());
        return;
    }

    if (!skipFieldNames) {
        for (const auto* field : fields) {
            if (field->dimension == 1) {
                fprintf(out, "%s ", field->name.c_str());
            } else {
                for (int d = 0; d < field->dimension; d++) fprintf(out, "%s_dim_%d ", field->name.c_str(), d);
            }
        }
        fprintf(out, "\n");
    }

    const int N = (fields[0]->owner == NIBR::FACE) ? surf.nf : surf.nv;

    for (int n = 0; n < N; n++) {
        for (const auto* field : fields) {
            for (int d = 0; d < field->dimension; d++) {
                if (field->fdata != NULL) fprintf(out, "%6.6f ", field->fdata[n][d]);
                if (field->idata != NULL) fprintf(out, "%d ",    field->idata[n][d]);
            }
        }
        fprintf(out, "\n");
    }

    fclose(out);
}

void surface_fieldExport(CLI::App* app)
{

    app->description("exports fields from a surface mesh (.vtk only)");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_file>", out_fname, "Output text file. Each row has the values of a vertex or a face, separated with spaces.")
        ->required();

    app->add_option("--fields",              field_names,        "Names of the fields to export, separated with commas, e.g., field1,field2,field4")
        ->required()
        ->delimiter(',');

    app->add_flag("--skipFieldNames,-s",     skipFieldNames,     "Skip writing of field names in the first row of the output");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_fieldExport);

}
