#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_EXTRACTFSANNOTTABLE {
    std::string inp_annot;
    std::string out_fname;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_EXTRACTFSANNOTTABLE;

void run_surface_extractFSannotTable()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_fname,force,{inp_annot})) return;

    if (getFileExtension(inp_annot) != "annot") {
        disp(MSG_ERROR,"Input must be a .annot file");
        return;
    }

    auto annot = NIBR::Surface::readFreesurferAnnot(inp_annot,"");

    std::ofstream table(out_fname);
    if (!table) {
        disp(MSG_ERROR,"Can't write output file: %s", out_fname.c_str());
        return;
    }

    // Labels are <name,R,G,B,code>, where code = R + G*2^8 + B*2^16
    for (const auto& [name,R,G,B,code] : std::get<1>(annot)) {
        table << code << " " << name << " " << R << " " << G << " " << B << std::endl;
    }
}

void surface_extractFSannotTable(CLI::App* app)
{

    app->description("extracts the color table and anatomical labels from a Freesurfer .annot file");

    app->add_option("<input_annot>", inp_annot, "Input .annot file")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_file>", out_fname, "Output text file. Each row has the code, name, and the red, green and blue values of a label, separated with spaces.")
        ->required();

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_surface_extractFSannotTable);

}
