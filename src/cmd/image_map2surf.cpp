#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_MAP2SURF {
    std::string inp_image;
    std::string inp_surface;
    std::string out_surface;
    std::string field_name;

    float inflate           = 0;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_MAP2SURF;

void run_image_map2surf()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTK(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    // Check if this field already exists in the input surface mesh
    for (const auto& field : surf.fields) {
        if ((field.name == field_name) && !force) {
            disp(MSG_ERROR,"A field with name \"%s\" already exists in the input surface mesh. Use --force or -f to overwrite.", field_name.c_str());
            return;
        }
    }
    surf.deleteField(field_name);

    NIBR::Image<float> img(inp_image);
    if (!img.read()) return;

    if (inflate != 0) surf = surfMoveVerticesAlongNormal(surf,inflate);

    float** mapping = new float*[surf.nv];

    NIBR::MT::MTRUN(surf.nv, "Mapping values on vertices", [&](const NIBR::MT::TASK& task)->void {
        mapping[task.no] = new float[img.valCnt];
        for (int64_t t = 0; t < img.valCnt; t++) mapping[task.no][t] = img(surf.vertices[task.no],t);
    });

    NIBR::SurfaceField field;
    field.name      = field_name;
    field.datatype  = "float";
    field.dimension = img.valCnt;
    field.owner     = NIBR::VERTEX;
    field.fdata     = mapping;
    field.idata     = NULL;

    surf.fields.push_back(field);

    if (surf.write(out_surface)) disp(MSG_INFO,"Surface mesh written to: %s", out_surface.c_str());

}

void image_map2surf(CLI::App* app)
{

    app->description("maps image values on a surface mesh");

    setInfo(app,"Image values are linearly interpolated at the vertices of the surface mesh, and written as a field. The field has one value for each volume of 4 dimensional images. Values are zero outside the image.");

    app->add_option("<input_image>",         inp_image,          "Input image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_surface_mesh>",  inp_surface,        "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface_mesh>", out_surface,        "Output surface mesh (.vtk)")
        ->required();

    app->add_option("<field_name>",          field_name,         "Field name to use when writing the values on the surface mesh")
        ->required();

    app->add_option("--inflate, -i",         inflate,            "Moves the vertices along the surface normals by this distance (mm) before mapping. Vertices are also moved in the output. Use negative values to move inwards. Default=0");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_map2surf);

}
