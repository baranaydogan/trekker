#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_PREPHARP {

    std::string fsFolder        = "";
    std::string out             = "";

    int         level           = 2;
    std::string type            = "surface";
    std::string abnormality     = "";

    // Only for surfaces
    std::string fslFirstFolder  = "";
    float cereDistThresh        = 0.5;
    float enlargeBrainStem      = 5;
    float faceArea              = 0.25;
    std::vector<CLI::Option*> surfaceOptions;

    int numberOfThreads     = 0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_PREPHARP;

void run_prepHarp()
{

    parseCommon(numberOfThreads,verbose);

    const bool isImage = (type == "image");

    if (isImage ? !ensureIMG(out) : !ensureVTK(out)) return;
    if (!parseForceOutput(out,force,{abnormality})) return;

    if (isImage) {
        for (const auto* option : surfaceOptions) {
            if (option->count() > 0) {
                disp(MSG_ERROR,"%s can only be used with --type surface", option->get_name().c_str());
                return;
            }
        }
    }

    Surface abn_surf;
    if (!abnormality.empty()) {
        if (!readAbnormality(abn_surf, abnormality, faceArea)) return;
        if (abn_surf.nv == 0) {
            disp(MSG_ERROR,"Abnormality is empty: %s", abnormality.c_str());
            return;
        }
    }

    if (isImage) {

        Image<int> img;
        if (!((level == 1) ? prepHarpL1img(img, fsFolder, &abn_surf) : prepHarpL2img(img, fsFolder, &abn_surf))) {
            disp(MSG_ERROR,"Failed to prepare the HARP image. No output is written.");
            return;
        }
        if (!img.write(out)) disp(MSG_ERROR,"Failed to write %s", out.c_str());

    } else {

        HarpSurfOptions options;
        options.fslFirstFolder   = fslFirstFolder;
        options.abnormality      = &abn_surf;
        options.cereDistThresh   = cereDistThresh;
        options.enlargeBrainStem = enlargeBrainStem;
        options.meanFaceArea     = faceArea;

        Surface surf;
        if (!((level == 1) ? prepHarpL1surf(surf, fsFolder, options) : prepHarpL2surf(surf, fsFolder, options))) {
            disp(MSG_ERROR,"Failed to prepare the HARP surface. No output is written.");
            return;
        }
        if (!surf.write(out)) disp(MSG_ERROR,"Failed to write %s", out.c_str());

    }

}

void prepHarp(CLI::App* app)
{

    app->formatter(std::make_shared<CustomHelpFormatter>());

    // The list of regions is made from the HARP dictionary, so it is always up to date
    std::string regions;
    for (const auto& r : getHarpDictionary().regions) {
        if (getHarpLevel(r.region) > 2) continue;
        std::string number = std::to_string(int64_t(r.region));
        regions += "\n  \033[1m" + std::string(3 - std::min<std::size_t>(3, number.size()), ' ') + number + "\033[0m: " + r.name + " (" + r.description + ")";
    }

    const std::string info = "Prepares an anatomical segmentation that has the regions of HARP (Hierarchical Anatomical Refinement of Pathways), from a Freesurfer folder."
        "\n\nThe output is either a surface or an image, which is selected with \033[1m--type\033[0m:"
        "\n\n  \033[1msurface\033[0m: One .vtk file with the closed surfaces of all regions. The vertex field \'harp\' has the number of the region."
        "\n\n  \033[1mimage\033[0m: Integer image, where each voxel has the number of its region. It is made from the voxels of mri/aparc+aseg.mgz and has the same grid. This is much faster but less accurate, because regions can not be finer than the voxels."
        "\n\nThe regions are selected with \033[1m--level\033[0m. Level 1 has the tissue types, which have numbers with one digit. At level 2, GM, SUB and WM are replaced with their parts, which have numbers with three digits:\n"
        + regions +
        "\n\nABN is available only with the \033[1m--abnormality\033[0m option. OTH is available only in images, for vessels and for hypointensities outside of white matter. In images, voxels that are not in any region are 0.";

    setInfo(app,info);

    app->description("prepares the anatomical segmentation for HARP (experimental)");

    app->add_option("<Freesurfer_folder>", fsFolder, "Path to Freesurfer folder")
        ->required()
        ->check(CLI::ExistingDirectory);

    app->add_option("<output>", out, "Output segmentation. This must be a .vtk file for surfaces, and a .nii or .nii.gz file for images.")
        ->required()->type_name("FILE");

    app->add_option("--level",       level,       "HARP level of the regions. It can be 1 (tissue types) or 2 (parts of the tissues, e.g. left and right). Default: 2")->check(CLI::Range(1, 2));
    app->add_option("--type",        type,        "Type of the output. It can be \"surface\" or \"image\". Default: surface")->check(CLI::IsMember({"surface", "image"}));
    app->add_option("--abnormality", abnormality, "Path to abnormality mask/surface to include in the output (.nii, .nii.gz, .vtk, .gii). In images, it does not replace gray matter, subcortex and brain stem.")->check(CLI::ExistingFile);

    surfaceOptions = {
        app->add_option("--fslFirst",         fslFirstFolder,   "Use FSL First results for subcortical and brainstem surfaces. Only for surfaces.")->check(CLI::ExistingDirectory),
        app->add_option("--cereDistThresh",   cereDistThresh,   "Distance threshold from the brain stem to separate cerebellar white matter. Only for surfaces. Default: 0.5 mm"),
        app->add_option("--enlargeBrainStem", enlargeBrainStem, "Enlarge or shrink brain stem. Only for surfaces. Default: 5 mm"),
        app->add_option("--faceArea",         faceArea,         "Average area of output triangles. Only for surfaces. Default: 0.25 mm^2")
    };

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.")->check(CLI::Range(0, INT32_MAX));
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_prepHarp);

}
