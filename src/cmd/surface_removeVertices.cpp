#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_REMOVEVERTICES {
    std::string inp_surface;
    std::string out_surface;
    std::string inp_mask    = "";
    std::string field_name  = "";

    CLI::Option* opt_label;
    CLI::Option* opt_range;
    int label;
    std::tuple<float,float> range;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_REMOVEVERTICES;

void run_surface_removeVertices()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    if ((opt_label->count()>0) && (opt_range->count()>0)) {
        disp(MSG_ERROR,"Only one of the --label and --range options can be used.");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    auto isSelected = [&](float val)->bool {
        if (opt_label->count()>0) return val == label;
        if (opt_range->count()>0) return (val >= std::get<0>(range)) && (val <= std::get<1>(range));
        return val != 0;
    };

    NIBR::SurfaceField mask;
    if (!makeVertexMask(surf,inp_mask,field_name,isSelected,mask)) return;

    NIBR::Surface out;
    removeVertices(&out,&surf,&mask);
    surf.clearField(mask);

    if (out.nv < 1) {
        disp(MSG_ERROR,"There are no vertices left. Output is not written.");
        return;
    }

    out.write(out_surface);
}

void surface_removeVertices(CLI::App* app)
{

    app->description("removes vertices from a surface mesh");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_option("--mask",                inp_mask,           "Mask file. Can be a Freesurfer .annot file, or a binary file with one 32-bit integer for each vertex.")
        ->check(CLI::ExistingFile);

    app->add_option("--field",               field_name,         "Name of the field to use as mask (.vtk only)");

    opt_label = app->add_option("--label,-l", label,             "Label to remove from the mask or the field");

    opt_range = app->add_option("--range,-r", range,             "Value range to remove from the mask or the field, e.g., --range 0.5 1");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Either the --mask or the --field option is required. If neither --label nor --range is used, then all the vertices with non-zero values are removed. Faces are kept only if all their vertices are kept. If the field belongs to faces, then the selection is averaged on the vertices.");

    app->callback(run_surface_removeVertices);

}
