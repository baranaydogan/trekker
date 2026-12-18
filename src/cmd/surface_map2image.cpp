#include "cmd.h"
#include "surface/surface2imageMapper.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_MAP2IMAGE {
    std::string inp_surface;
    std::string out_image;
    std::string inp_template = "";
    std::string field_name  = "";
    std::string mode        = "";

    float voxDim            = 0;
    bool is2D               = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_MAP2IMAGE;

void run_surface_map2image()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureIMG(out_image)) return;
    if (!parseForceOutput(out_image,force,{inp_surface, inp_template})) return;

    if (!field_name.empty() && !mode.empty()) {
        disp(MSG_ERROR,"--fieldName and --mode options can't be used together.");
        return;
    }

    if (field_name.empty() && mode.empty()) mode = "mask+boundary";

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;
    if (is2D) surf.make2D();

    NIBR::Image<int> temp;
    if (!inp_template.empty()) {
        temp.setFilePath(inp_template);
        if (!temp.readHeader()) return;
    }

    auto run = [&](auto&& img, NIBR::SurfaceField* field, VOXELIZE_MODE voxelizeMode) {
        if (!inp_template.empty()) img.createFromTemplate(temp,false);
        if (mapSurface2Image(&surf,&img,voxDim,field,NULL,voxelizeMode)) img.write(out_image);
    };

    if      (mode=="mask")          run(NIBR::Image<bool>(),   NULL, NIBR::MASK);
    else if (mode=="boundary")      run(NIBR::Image<bool>(),   NULL, NIBR::ONLY_BOUNDARY);
    else if (mode=="mask+boundary") run(NIBR::Image<int8_t>(), NULL, NIBR::MASK_WITH_BOUNDARY);
    else if (mode=="pvf")           run(NIBR::Image<float>(),  NULL, NIBR::PARTIAL_VOLUME);
    else if (mode=="edt")           run(NIBR::Image<float>(),  NULL, NIBR::EDT);
    else if (mode=="mat")           run(NIBR::Image<float>(),  NULL, NIBR::MAT);
    else if (mode=="mis")           run(NIBR::Image<float>(),  NULL, NIBR::MIS);
    else if (!mode.empty())         disp(MSG_ERROR,"Unknown mode: %s", mode.c_str());
    else {

        if (!ensureVTK(inp_surface)) return;

        NIBR::SurfaceField field = surf.readField(field_name);

        if ((field.idata == NULL) || (field.dimension != 1)) {
            if ((field.idata == NULL) && (field.fdata == NULL))
                disp(MSG_ERROR,"Field \"%s\" was not found", field_name.c_str());
            else
                disp(MSG_ERROR,"Only 1 dimensional integer fields can be mapped");
        } else {
            run(NIBR::Image<int>(), &field, NIBR::FIELD_LABEL);
        }

        surf.clearField(field);
    }
}

void surface_map2image(CLI::App* app)
{

    app->description("maps a surface mesh on an image");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_image>", out_image, "Output image (.nii, .nii.gz)")
        ->required();

    app->add_option("--template,-t",         inp_template,       "Template image (.nii, .nii.gz), which must have isotropic voxels")
        ->check(CLI::ExistingFile);

    app->add_option("--mode,-m",             mode,               "Options are: \"mask\", \"boundary\", \"mask+boundary\", \"pvf\" (partial volume fractions), \"edt\" (Euclidean distance transform), \"mat\" (medial axis transform), \"mis\" (the radius of maximal inscribed sphere). Default=\"mask+boundary\".");
    app->add_option("--fieldName",           field_name,         "Name of the field to write on the image (.vtk only). Field must be 1 dimensional and have integer values.");
    app->add_option("--voxDim",              voxDim,             "Isotropic voxel dimension of the output image, if a template is not used. Default=1.");
    app->add_flag("--is2D",                  is2D,               "Ignore the 3D region covered by the surface and use only the mesh");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_map2image);

}
