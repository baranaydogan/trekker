#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_FIELDIMPORT {
    std::string inp_surface;
    std::string inp_field;
    std::string field_owner;
    std::string field_type;
    std::string field_name;
    std::string inp_LUT     = "";
    int field_dimension;
    bool isASCII            = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_FIELDIMPORT;

void run_surface_fieldImport()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTK(inp_surface)) return;

    if ((field_owner != "VERTEX") && (field_owner != "FACE")) {
        disp(MSG_ERROR,"Unknown field owner: %s. Owner can be either \"VERTEX\" or \"FACE\".", field_owner.c_str());
        return;
    }

    if ((field_type != "float") && (field_type != "int")) {
        disp(MSG_ERROR,"Unknown field data type: %s. Data type can be either \"float\" or \"int\".", field_type.c_str());
        return;
    }

    if (field_dimension < 1) {
        disp(MSG_ERROR,"Field dimension can't be smaller than 1");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    for (const auto& field : surf.fields) {
        if ((field.name == field_name) && !force) {
            disp(MSG_ERROR,"Field \"%s\" already exists in the surface mesh. Use --force or -f to overwrite it.", field_name.c_str());
            return;
        }
    }

    NIBR::SurfaceField field;
    const std::string ext = getFileExtension(inp_field);

    if (ext == "annot") {
        if (!ensureAnnotMatchesSurface(inp_field,surf)) return;
        field = std::get<0>(NIBR::Surface::readFreesurferAnnot(inp_field,inp_LUT));
    } else if (ext == "label") {
        field = surf.readFreesurferLabel(inp_field);
    } else {
        // Both float and int are 4 bytes
        const size_t N = (field_owner == "VERTEX") ? surf.nv : surf.nf;
        if (!isASCII && (std::filesystem::file_size(inp_field) != (N * size_t(field_dimension) * 4))) {
            disp(MSG_ERROR,"Size of the field data does not match the surface mesh. Expected %lu values with 4 bytes each.", N * size_t(field_dimension));
            return;
        }
        field = surf.makeFieldFromFile(inp_field,field_name,field_owner,field_type,field_dimension,inp_LUT,isASCII);
    }

    surf.deleteField(field_name);
    field.name = field_name;
    surf.fields.push_back(field);
    surf.write(inp_surface);
}

void surface_fieldImport(CLI::App* app)
{

    app->description("adds a new field to a surface mesh with values read from a file (.vtk only)");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk). The file is modified in place.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_field_data>", inp_field, "Input field data. Can be a Freesurfer .annot or .label file, or a file with the values of the field.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_field_owner>", field_owner, "Can be either \"VERTEX\" or \"FACE\"")
        ->required();

    app->add_option("<input_field_data_type>", field_type, "Can be either \"float\" or \"int\"")
        ->required();

    app->add_option("<input_field_data_dimension>", field_dimension, "Dimension of the field data")
        ->required();

    app->add_option("<field_name>", field_name, "Field name to write in the surface")
        ->required();

    app->add_option("--LUT,-L",              inp_LUT,            "Look-up-table to convert the field values. Each row has an input and an output value.")
        ->check(CLI::ExistingFile);

    app->add_flag("--isASCII,-A",            isASCII,            "Use this flag if the field data is in ASCII format");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing field");

    setInfo(app, "Owner, data type and dimension are ignored for Freesurfer .annot and .label files, which always have one integer for each vertex.");

    app->callback(run_surface_fieldImport);

}
