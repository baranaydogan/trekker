#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_PREPSUPERPEAKS {

    std::string fsPath;

    std::string inp_surface;
    std::string inp_labels;
    std::string inp_ref_image;
    std::string template_image = "";

    std::string out_label_image     = "";
    std::string out_dist_image      = "";
    std::string out_depth_image     = "";
    std::string out_peaks_image     = "";
    std::string out_openWm_surf     = "";
    std::string out_openDeepWm_surf = "";

    float sulcalDepth                   = 5;  // determines WM_SULCAL_FUNDUS, e.g., 5 mm
    float wallDepth                     = 1;  // determines WM_SULCAL_WALL and WM_GYRAL_CROWN, e.g., 1 mm
    float minThicknessOfSuperficialWM   = 1;  // superficialWM will be at least this thick, e.g., 1 mm
    float maxThicknessOfSuperficialWM   = 5;  // superficialWM will be at most this thick, e.g., 5 mm
    
    float voxDim = 0;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_PREPSUPERPEAKS;

void run_prepSuperpeaks()
{

    // Parse common options
    parseCommon(numberOfThreads,verbose);
    if ( (out_label_image == "") && (out_dist_image == "") && (out_depth_image == "") && (out_peaks_image == "") && (out_openWm_surf == "") && (out_openDeepWm_surf == "")) {
        NIBR::disp(MSG_ERROR,"No output specified");
        return;
    }

    if ( (fsPath == "") && ( (inp_surface == "") || (inp_ref_image == "") || (inp_labels == "") ) ) {
        NIBR::disp(MSG_ERROR,"Requires either Freesurfer directory, or input surface, with reference image and labels.");
        return;
    }

    if ( (fsPath != "") && ( (inp_surface != "") || (inp_ref_image != "") || (inp_labels != "") ) ) {
        NIBR::disp(MSG_WARN,"Using Freesurfer directory (ignoring other input files)");
    }

    if (fsPath != "") {

        for (const std::string f : {"/mri/orig.mgz", "/surf/lh.white", "/surf/rh.white", "/label/lh.cortex.label", "/label/rh.cortex.label"}) {
            if (!existsFile(fsPath + f)) {
                NIBR::disp(MSG_ERROR,"Required file not found: %s", (fsPath + f).c_str());
                return;
            }
        }

        inp_ref_image = fsPath + "/mri/orig.mgz";
    }

    const std::vector<std::string> inputs = {inp_surface, inp_ref_image, inp_labels, template_image};

    for (const auto& out : {out_label_image, out_dist_image, out_depth_image, out_peaks_image}) {
        if ((out != "") && (!ensureIMG(out) || !parseForceOutput(out, force, inputs))) return;
    }

    for (const auto& out : {out_openWm_surf, out_openDeepWm_surf}) {
        if ((out != "") && (!ensureVTK(out) || !parseForceOutput(out, force, inputs))) return;
    }

    if (voxDim < 0) {
        NIBR::disp(MSG_ERROR,"Voxel dimension can't be negative");
        return;
    }

    // The transform from Freesurfer's surface coordinates is only available in .mgz and .mgh images
    if ((getFileExtension(inp_ref_image) != "mgz") && (getFileExtension(inp_ref_image) != "mgh")) {
        NIBR::disp(MSG_ERROR,"Reference image must be a .mgz or .mgh file, such as /mri/orig.mgz");
        return;
    }

    NIBR::Image<int8_t> tempImg;
    tempImg.setFilePath((template_image!="") ? template_image : inp_ref_image);
    if (!tempImg.readHeader()) return;

    if (tempImg.getDimension() != 3) {
        NIBR::disp(MSG_ERROR,"Template image must have 3 dimensions");
        return;
    }

    // Prepare output objects
    NIBR::Image<int8_t> out_label_left;
    NIBR::Image<float>  out_dist_left;
    NIBR::Image<float>  out_depth_left;
    NIBR::Image<float>  out_peaks_left;
    NIBR::Surface       out_openWmSurface_left;
    NIBR::Surface       out_openDeepWmSurface_left;

    NIBR::Image<int8_t> out_label_right;
    NIBR::Image<float>  out_dist_right;
    NIBR::Image<float>  out_depth_right;
    NIBR::Image<float>  out_peaks_right;
    NIBR::Surface       out_openWmSurface_right;
    NIBR::Surface       out_openDeepWmSurface_right;

    typedef enum {left, right} Side;

    auto process = [&](Side side)->bool {

        // Check surface mesh
        if (NIBR::getFileExtension(inp_surface) != "white") {
            NIBR::disp(MSG_ERROR,"This function only works with .white files");
            return false;
        }

        // Check label
        if (NIBR::getFileExtension(inp_labels) != "label") {
            NIBR::disp(MSG_ERROR,"Requires FreeSurfer .label info");
            return false;
        }
        
        NIBR::disp(MSG_DETAIL,"Reading surface mesh");
        NIBR::Surface closedWmSurf;
        if (!readSurface(closedWmSurf,inp_surface)) return false;
        NIBR::disp(MSG_DETAIL,"Converting to RAS mm");
        closedWmSurf.convertFreesurferSurface2RASmm(inp_ref_image);

        NIBR::disp(MSG_DETAIL,"Reading Freesurfer labels");
        NIBR::SurfaceField closedWmSurfLabels = closedWmSurf.readFreesurferLabel(inp_labels);
        if (closedWmSurfLabels.idata == NULL) return false;

        bool success = false;

        if (side == left) {
            NIBR::disp(MSG_DETAIL,"Labelling left white matter");
            success = NIBR::wmSurf2wmLabel(
                out_label_left,
                out_dist_left,
                out_depth_left,
                ((out_openWm_surf!= "") || (out_openDeepWm_surf != "")),
                out_openWmSurface_left,
                out_openDeepWmSurface_left,
                closedWmSurf, 
                closedWmSurfLabels,
                tempImg,
                voxDim,
                sulcalDepth,                  // determines WM_SULCAL_FUNDUS, e.g., 5 mm
                wallDepth,                    // determines WM_SULCAL_WALL and WM_GYRAL_CROWN, e.g., 1 mm
                minThicknessOfSuperficialWM,  // superficialWM will be at least this thick, e.g., 1 mm
                maxThicknessOfSuperficialWM); // superficialWM will be at most this thick, e.g., 5 mm 
        } else {
            NIBR::disp(MSG_DETAIL,"Labelling right white matter");
            success = NIBR::wmSurf2wmLabel(
                out_label_right,
                out_dist_right,
                out_depth_right,
                ((out_openWm_surf!= "") || (out_openDeepWm_surf != "")),
                out_openWmSurface_right,
                out_openDeepWmSurface_right,
                closedWmSurf, 
                closedWmSurfLabels,
                tempImg,
                voxDim,
                sulcalDepth,                  // determines WM_SULCAL_FUNDUS, e.g., 5 mm
                wallDepth,                    // determines WM_SULCAL_WALL and WM_GYRAL_CROWN, e.g., 1 mm
                minThicknessOfSuperficialWM,  // superficialWM will be at least this thick, e.g., 1 mm
                maxThicknessOfSuperficialWM); // superficialWM will be at most this thick, e.g., 5 mm 
        }

        closedWmSurf.clearField(closedWmSurfLabels);
        if (!success) return false;

        if (out_peaks_image != "") {
            NIBR::Image<double> solution;
            if (side == left) {
                NIBR::disp(MSG_DETAIL,"Computing left superpeaks");
                success = NIBR::superpeaks(out_label_left,  solution, out_peaks_left);
            } else {
                NIBR::disp(MSG_DETAIL,"Computing right superpeaks");
                success = NIBR::superpeaks(out_label_right, solution, out_peaks_right);
            }
        }

        return success;

    };

    // Both sides are processed with a Freesurfer folder. Otherwise, there is a single surface, for which the left side objects are used.
    const bool bothSides = (fsPath != "");

    if (bothSides) {

        inp_surface     = fsPath + "/surf/lh.white";
        inp_labels      = fsPath + "/label/lh.cortex.label";
        NIBR::disp(MSG_INFO,"Processing left side");
        if (!process(left)) return;

        inp_surface     = fsPath + "/surf/rh.white";
        inp_labels      = fsPath + "/label/rh.cortex.label";
        NIBR::disp(MSG_INFO,"Processing right side");
        if (!process(right)) return;

    } else {
        if (!process(left)) return;
    }

    // Write output images
    NIBR::Image<int8_t>& out_label  = out_label_left;
    NIBR::Image<float>&  out_dist   = out_dist_left;
    NIBR::Image<float>&  out_depth  = out_depth_left;

    for (int64_t n = 0; bothSides && (n < out_label_left.numel); n++) {
        out_dist.data[n]  = std::max(out_dist.data[n], out_dist_right.data[n]);
        out_depth.data[n] = std::max(out_depth.data[n],out_depth_right.data[n]);
        if (out_label.data[n] == 0) out_label.data[n] += out_label_right.data[n]; // Only if label is 0 then add these values otherwise assume the left side
    }

    if (out_label_image != "") out_label.write(out_label_image);
    if ( out_dist_image != "")  out_dist.write( out_dist_image);
    if (out_depth_image != "") out_depth.write(out_depth_image);
    
    // Write output surfaces
    NIBR::Surface out_openWmSurface     = NIBR::surfMerge(out_openWmSurface_left,       out_openWmSurface_right);
    NIBR::Surface out_openDeepWmSurface = NIBR::surfMerge(out_openDeepWmSurface_left,   out_openDeepWmSurface_right);
    
    if (out_openWm_surf     != "") out_openWmSurface.write(out_openWm_surf);
    if (out_openDeepWm_surf != "") out_openDeepWmSurface.write(out_openDeepWm_surf);
    
    // Write peaks
    NIBR::Image<float>&  out_peaks  = out_peaks_left;
    if (out_peaks_image != "") {
        for (int64_t n = 0; bothSides && (n < out_peaks.numel); n++) {
            out_peaks.data[n] += out_peaks_right.data[n];
        }
        out_peaks.write(out_peaks_image);
    }

    return;

}

void prepSuperpeaks(CLI::App* app)
{

    app->formatter(std::make_shared<CustomHelpFormatter>());

    const std::string info = "prepSuperpeaks output can be used for improved superficial fiber tracking using the \033[1mtrack\033[0m command.";

    setInfo(app,info);

    app->description("generates surface based priors for superficial fiber tracking (experimental)");

    app->add_option("<Freesurfer_folder>", fsPath, "Path to Freesurfer folder of the subject")
        ->check(CLI::ExistingDirectory);
    
    app->add_option("--inp_surface", inp_surface, "If Freesurfer directory can't be provided, define Freesurfer white matter surface, e.g., /surf/lh.white")
        ->check(CLI::ExistingFile);
    
    app->add_option("--inp_ref_image", inp_ref_image, "If Freesurfer directory can't be provided, define Freesurfer reference image for space conversion, e.g., /mri/orig.mgz")
        ->check(CLI::ExistingFile);

    app->add_option("--inp_labels", inp_labels, "If Freesurfer directory can't be provided, define Freesurfer surface labels, e.g., /label/lh.cortex.label")
        ->check(CLI::ExistingFile);

    app->add_option("--out_labels",             out_label_image,     "Output white matter labels (.nii, .nii.gz)");
    app->add_option("--out_dist",               out_dist_image,      "Output white matter distance (.nii, .nii.gz)");
    app->add_option("--out_depth",              out_depth_image,     "Output white matter depth (.nii, .nii.gz)");
    app->add_option("--out_superpeaks",         out_peaks_image,     "Output superpeaks (.nii, .nii.gz)");
    app->add_option("--out_WM_surf",            out_openWm_surf,     "Output white matter surface with removed middle sagittal portion (.vtk)");
    app->add_option("--out_deepWM_surf",        out_openDeepWm_surf, "Output deep white matter surface with removed middle sagittal portion (.vtk)");

    app->add_option("--sulcalDepth", sulcalDepth, "determines WM_SULCAL_FUNDUS. Default: 5 mm");
    app->add_option("--wallDepth",   wallDepth,   "determines WM_SULCAL_WALL and WM_GYRAL_CROWN. Default: 1 mm");
    app->add_option("--minSup", minThicknessOfSuperficialWM, "superficial WM will be at least this thick. Default: 1 mm");
    app->add_option("--maxSup", maxThicknessOfSuperficialWM, "superficial WM will be at most this thick. Default: 5 mm");

    app->add_option("--template,-t", template_image, "Input template image (.nii/.nii.gz). Default: Freesurfer reference image, or /mri/orig.mgz if Freesurfer directory is defined.")
        ->check(CLI::ExistingFile);
    
    app->add_option("--voxDim", voxDim, "Isotropic voxel dimension of the output images. Default: Voxel dimension of the template image.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.")->check(CLI::Range(0, INT32_MAX));
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");
    
    app->callback(run_prepSuperpeaks);

}
