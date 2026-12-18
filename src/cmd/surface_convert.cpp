#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_CONVERT {
    std::string inp_surface;
    std::string out_surface;
    std::string mode        = "format";
    std::string reference   = "";

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_CONVERT;

void run_surface_convert()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    if ((mode!="format") && (mode!="FSLtoRASmm") && (mode!="Freesurfer2RASmm")) {
        disp(MSG_ERROR,"Unknown conversion mode: %s. Mode can be \"FSLtoRASmm\", \"Freesurfer2RASmm\" or \"format\".", mode.c_str());
        return;
    }

    if ((mode!="format") && reference.empty()) {
        disp(MSG_ERROR,"Conversion to RASmm requires a reference image. Please use the --reference option to specify one.");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    if (mode == "FSLtoRASmm")       surf.convertFSLsurface2RASmm(reference);
    if (mode == "Freesurfer2RASmm") surf.convertFreesurferSurface2RASmm(reference);

    surf.write(out_surface);
}

void surface_convert(CLI::App* app)
{

    app->description("converts surface mesh file formats and coordinates");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_option("--mode,-m",             mode,               "Mode can be \"FSLtoRASmm\", \"Freesurfer2RASmm\" or \"format\". Default is \"format\", which only converts the file format.");

    app->add_option("--reference,-r",        reference,          "Reference image, which is required for the \"FSLtoRASmm\" and \"Freesurfer2RASmm\" modes. For \"Freesurfer2RASmm\", use the orig.mgz image under the Freesurfer /mri directory.")
        ->check(CLI::ExistingFile);

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Only the mesh is converted. Fields of the input surface are not written to the output.");

    app->callback(run_surface_convert);

}
