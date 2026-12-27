#include "cmd.h"
#include "report/writeReport.h"

using namespace NIBR;

namespace CMDARGS_REPORT {

    std::string inp_fname;
    std::string out_fname;
    std::string inp_json;
    std::string out_metrics;

    NIBR::TractogramReport::Options options;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

}

using namespace CMDARGS_REPORT;

void run_report()
{

    parseCommon(numberOfThreads,verbose);

    if (getFileExtension(out_fname) != "html") {
        disp(MSG_ERROR,"Output report must be an .html file.");
        return;
    }

    // The file written by the track command is next to the tractogram
    if (inp_json == "") {
        const std::string fname = replaceFileExtension(inp_fname, ".json");
        if (existsFile(fname)) {
            inp_json = fname;
            disp(MSG_INFO,"Using the tracking details in %s", fname.c_str());
        }
    }

    const std::vector<std::string> inputs = {inp_fname, inp_json, options.harp, options.cortex, options.subcortex, options.outline};
    if (!parseForceOutput(out_fname, force, inputs)) return;
    if ((out_metrics != "") && !parseForceOutput(out_metrics, force, inputs)) return;

    std::string details;
    if (inp_json != "") {
        std::ifstream in(inp_json, std::ios::binary);
        details.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }

    writeReport(inp_fname, out_fname, options, details, out_metrics);

}


void report(CLI::App* app)
{

    app->formatter(std::make_shared<CustomHelpFormatter>());

    setInfo(app,
        "Writes a report for the quality control of a tractogram. The report is one .html file that opens in a web browser, and it doesn't need anything else, e.g. an internet connection."
        "\n\nThe report always has the number and lengths of the streamlines, their density along three directions, and a 3D view. The other parts are shown when their inputs are given:"
        "\n\n  \033[1m--harp\033[0m: HARP categories, i.e. plausible connections between regions, and the rules broken by implausible streamlines. If this is a surface, streamline density and crossing angles are also shown on the cortex and subcortex."
        "\n\n  \033[1m--cortex\033[0m: uses this surface for the cortex. This must be the surface between white and gray matter, e.g. from \033[1mprepSuperpeaks --out_WM_surf\033[0m."
        "\n\n  \033[1m--json\033[0m: options and results of tracking, and why streamlines were discarded."
        "\n\nAll measurements use the original files, and they are not changed in any way. For example, values on surfaces are the same as those of the \033[1mtrack2surf\033[0m command. Streamlines and surfaces are simplified only for showing them: the 3D view has a random sample, which is always the same for the same tractogram, and each triangle that is shown has the mean of the original ones that it covers."
        "\n\nThe fraction of the surface area that has streamlines depends on the sizes of the triangles and the number of streamlines, so it can be compared only if these are similar."
        "\n\nReports have the names of the files, but not their folders.");

    app->description("writes a report for quality control (.html)");

    app->add_option("<input_tractogram>",    inp_fname,              "Input tractogram (.trx, .vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_report>",       out_fname,              "Output report (.html)")
        ->required();

    app->add_option("--harp",                options.harp,           "Anatomical segmentation created with prepHarp (.vtk, .nii, .nii.gz)")
        ->check(CLI::ExistingFile);
    app->add_option("--cortex",              options.cortex,         "Surface between cortical white and gray matter (.vtk, .gii). By default, this is taken from the --harp surface.")
        ->check(CLI::ExistingFile);
    app->add_option("--subcortex",           options.subcortex,      "Surface of the subcortex (.vtk, .gii). By default, the subcortex in the --harp surface is used.")
        ->check(CLI::ExistingFile);
    app->add_option("--outline",             options.outline,        "Surface to draw around the streamlines in the 3D view (.vtk, .gii). By default, the white matter and brain stem in the --harp surface are used, or the --cortex surface.")
        ->check(CLI::ExistingFile);
    app->add_option("--json",                inp_json,               "Tracking details written by the track command (.json). By default, the .json file next to the tractogram is used if there is one with the same name.")
        ->check(CLI::ExistingFile);
    app->add_option("--voxDim",              options.voxDim,         "Voxel dimension of the density images. Default: 2 mm")
        ->check(CLI::PositiveNumber);
    app->add_option("--out_metrics",         out_metrics,            "Output file that only has the measurements (.json)");
    app->add_flag  ("--useFastInsideTest",   options.fastInsideTest, "If used, a faster test finds whether points are inside the closed surfaces of the HARP segmentation. By default, the winding number is computed for each point near the surface. Default: off.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,        "Number of threads.");
    app->add_option("--verbose, -v",         verbose,                "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,                  "Force overwriting of existing file");

    app->callback(run_report);

}
