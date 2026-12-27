#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_TRACK2SURFACE {

    std::string inp_fname;
    std::string inp_surface;
    std::string out_surface;

    std::string feature;
    std::string field_name;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

}

using namespace CMDARGS_TRACK2SURFACE;

void run_track2surf()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_surface,force)) return;

    if ((feature!="streamlineDensity") && (feature!="streamlineCount") && (feature!="contactAngle") && (feature!="contactDirection")) {
        disp(MSG_ERROR,"Feature can be \"streamlineDensity\", \"streamlineCount\", \"contactAngle\" and \"contactDirection\"");
        return;
    }
    
    // Initialize tractogram
    NIBR::TractogramReader tractogram(inp_fname);
    if(!tractogram.isReady()) return;
    
    if (tractogram.numberOfStreamlines<1) {
        disp(MSG_ERROR,"Empty tractogram. No output is written.");
        return;
    }
    
    // Read surface mesh
    if(!ensureVTK(out_surface)) return;

    NIBR::Surface* surf = new NIBR::Surface();
    surf->readHeader(inp_surface);

    if ((surf->extension != "vtk") && (surf->extension != "gii")) {
        disp(MSG_ERROR,"Unsupported file format: %s (only vtk/gii are supported)", inp_surface.c_str());
        return;
    }
    
    // Check if this field already exists in the input surface mesh
    int fieldId = -1;
    std::vector<NIBR::SurfaceField> tmpFields = surf->findFields();
    for (size_t i=0; i<tmpFields.size(); i++) {
        if ((tmpFields[i].name == ("vertex_" + field_name)) ||  (tmpFields[i].name == ("face_" + field_name)) ) {
            fieldId = i;
        }
    }
    
    if ((force==false) && (fieldId>-1)) {
        disp(MSG_ERROR,"A field with name \"%s\" already exists in the input surface mesh. Use --force or -f to overwrite.", field_name.c_str());
        return;
    }
    
    surf->readMesh();
    surf->readFields();
    surf->deleteField("vertex_" + field_name);
    surf->deleteField("face_"   + field_name);

    surf->calcNormalsOfFaces();
    surf->calcCentersOfFaces();
    surf->calcTriangleVectors();
    surf->getNeighboringFaces();

    // Create tractogram to surface map
    std::vector<std::vector<streamline2faceMap>> mapping;    
    tractogram2surfaceMapper(&tractogram, surf, mapping, true);

    // Prepare and write selected feature on surface

    NIBR::SurfaceField field  = surf->makeFaceField("face_" + field_name, getFaceFeature(surf, mapping, feature));
    surf->fields.push_back(field);

    NIBR::SurfaceField vfield = NIBR::convert2VertField(surf, &field);
    vfield.name = "vertex_" + field_name;
    surf->fields.push_back(vfield);

    // Write output
    surf->write(out_surface);
    delete surf;

}


void track2surf(CLI::App* app)
{

    app->description("maps tractogram features on a surface");

    app->add_option("<input_tractogram>",    inp_fname,          "Input tractogram (.trx, .vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);
    
    app->add_option("<input_surface_mesh>",  inp_surface,        "Input surface mesh (.vtk, .gii)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface_mesh>", out_surface,        "Output surface mesh (.vtk)")
        ->required();
        
    app->add_option("<field_name>",          field_name,         "Field name to use when writing the feature on the surface mesh")
        ->required();
        
    app->add_option("--feature",             feature,            "Name of output feature. Options are: \"streamlineDensity\", \"streamlineCount\", \"contactAngle\" and \"contactDirection\".")
        ->required();

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_track2surf);

}
