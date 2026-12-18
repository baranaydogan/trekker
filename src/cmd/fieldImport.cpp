#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_FIELDIMPORT {
    std::string inp_fname;
    std::string inp_field_fname;

    std::string inp_field_owner;
    std::string inp_field_type;
    int         inp_field_dimension;
    std::string inp_field_name;
    std::string inp_LUT     = "";

    bool isASCII = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_FIELDIMPORT;

static void importSurfaceField()
{

    if ((inp_field_owner != "VERTEX") && (inp_field_owner != "FACE")) {
        disp(MSG_ERROR,"Unknown field owner: %s. For surface meshes, owner can be either \"VERTEX\" or \"FACE\".", inp_field_owner.c_str());
        return;
    }

    if ((inp_field_type != "float") && (inp_field_type != "int")) {
        disp(MSG_ERROR,"Unknown field data type: %s. Data type can be either \"float\" or \"int\".", inp_field_type.c_str());
        return;
    }

    if (inp_field_dimension < 1) {
        disp(MSG_ERROR,"Field dimension can't be smaller than 1");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_fname,true)) return;

    for (const auto& field : surf.fields) {
        if ((field.name == inp_field_name) && !force) {
            disp(MSG_ERROR,"Field \"%s\" already exists in the surface mesh. Use --force or -f to overwrite it.", inp_field_name.c_str());
            return;
        }
    }

    NIBR::SurfaceField field;
    const std::string ext = getFileExtension(inp_field_fname);

    if (ext == "annot") {
        if (!ensureAnnotMatchesSurface(inp_field_fname,surf)) return;
        field = std::get<0>(NIBR::Surface::readFreesurferAnnot(inp_field_fname,inp_LUT));
    } else if (ext == "label") {
        field = surf.readFreesurferLabel(inp_field_fname);
    } else {
        // Both float and int are 4 bytes
        const size_t N = (inp_field_owner == "VERTEX") ? surf.nv : surf.nf;
        if (!isASCII && (std::filesystem::file_size(inp_field_fname) != (N * size_t(inp_field_dimension) * 4))) {
            disp(MSG_ERROR,"Size of the field data does not match the surface mesh. Expected %lu values with 4 bytes each.", N * size_t(inp_field_dimension));
            return;
        }
        field = surf.makeFieldFromFile(inp_field_fname,inp_field_name,inp_field_owner,inp_field_type,inp_field_dimension,inp_LUT,isASCII);
    }

    if ((field.idata == NULL) && (field.fdata == NULL)) {
        disp(MSG_ERROR,"Field could not be imported. The surface mesh is not changed.");
        return;
    }

    surf.deleteField(inp_field_name);
    field.name = inp_field_name;
    surf.fields.push_back(field);
    surf.write(inp_fname);
}

void run_fieldImport()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTKorTRX(inp_fname)) return;

    if (!isASCII && (getFileExtension(inp_field_fname) == "csv")) {
        disp(MSG_ERROR,"Please use --isASCII to import values from a text file. Values must be separated by white space.");
        return;
    }

    if (isSurfaceFile(inp_fname)) {
        importSurfaceField();
        return;
    }

    if (!inp_LUT.empty()) {
        disp(MSG_ERROR,"The --LUT option is only available for surface meshes.");
        return;
    }

    bool isTrx = (getFileExtension(inp_fname) == "trx");
    NIBR::TractogramReader tractogram(inp_fname, false, isTrx);
    if (!tractogram.isReady()) return;

    disp(MSG_DEBUG,"Streamline count: %d", tractogram.numberOfStreamlines);

    // Check if this field already exists
    int fieldId = -1;
    std::vector<NIBR::TractogramField> tmpFields = findTractogramFields(tractogram);
    for (size_t i=0; i<tmpFields.size(); i++) {
        disp(MSG_DEBUG,"Found field: %s", tmpFields[i].name.c_str());
        if (tmpFields[i].name == inp_field_name) {
            fieldId = i;
        }
    }
    
    if ((force==false) && (fieldId>-1)) {
        disp(MSG_ERROR,"A field with name \"%s\" already exists in the tractogram. Use --force or -f to overwrite.", inp_field_name.c_str());
        return;
    }

    auto fields = readTractogramFields(tractogram);

    if ((force==true) && (fieldId>-1)) {
        clearField(fields[fieldId],tractogram);
        fields.erase(fields.begin()+fieldId);
    }    

    auto field = makeTractogramFieldFromFile(tractogram,inp_field_fname,inp_field_name,inp_field_owner,inp_field_type,inp_field_dimension,isASCII);

    if (field.data == NULL) {
        disp(MSG_ERROR,"Field could not be imported. The tractogram is not changed.");
        for (auto& f : fields) clearField(f,tractogram);
        return;
    }

    fields.push_back(field);

    NIBR::disp(MSG_DETAIL,"Writing %d fields", fields.size());

    auto groups = isTrx ? tractogram.getGroups() : std::map<std::string,std::vector<uint32_t>>{};
    writeTractogram(inp_fname, tractogram.getTractogram(), fields, groups);

    for (size_t i=0; i< fields.size(); i++) {
        NIBR::disp(MSG_DETAIL,"Deleting field %d: %s", i, fields[i].name.c_str());
        clearField(fields[i],tractogram);
    }
    
}

void fieldImport(CLI::App* app)
{
    app->description("adds a new field to a tractogram (.trx or .vtk) or a surface mesh (.vtk) with values read from a file");
    
    app->add_option("<input>",                      inp_fname,              "Input tractogram (.trx, .vtk) or surface mesh (.vtk). The file is modified in place.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_field_data>",           inp_field_fname,        "Input field data. For surface meshes, it can also be a Freesurfer .annot or .label file.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_field_owner>",          inp_field_owner,        "Can be either \"POINT\" or \"STREAMLINE\" for tractograms, and either \"VERTEX\" or \"FACE\" for surface meshes")
        ->required();
        
    app->add_option("<input_field_data_type>",      inp_field_type,         "Can be either \"float\" or \"int\"")
        ->required();
        
    app->add_option("<input_field_data_dimension>", inp_field_dimension,    "Dimension of the field data")
        ->required();
        
    app->add_option("<field_name>",                 inp_field_name,         "Field name to write in the output")
        ->required();

    app->add_option("--LUT,-L",                     inp_LUT,                "Look-up-table to convert the field values. Each row has an input and an output value. Only available for surface meshes.")
        ->check(CLI::ExistingFile);

    app->add_flag("--isASCII, -A",                  isASCII,                "Use this flag if the field data is in ASCII format, with values separated by white space");

    app->add_option("--verbose, -v",                verbose,                "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",                    force,                  "Force overwriting of existing field");

    setInfo(app, "Owner, data type and dimension are ignored for Freesurfer .annot and .label files, which always have one integer for each vertex.");
    
    app->callback(run_fieldImport);

}
