#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_DERIVATIVE_INDEX2SURFACE {

    std::string inp_fname;
    std::string inp_surface;
    std::string out_prefix;
    float sigma = 0;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

}

using namespace CMDARGS_DERIVATIVE_INDEX2SURFACE;

void run_derivative_index2surface()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_prefix+"_idx.bin",force)) return;
    if (!parseForceOutput(out_prefix+"_pos.bin",force)) return;
    if (!ensureSURF(inp_surface)) return;

    if (sigma<0) {
        disp(MSG_ERROR,"Sigma can't be negative.");
        return;
    }

    // Initialize tractogram
    NIBR::TractogramReader tractogram(inp_fname);
    if (!tractogram.isReady()) return;

    if (tractogram.numberOfStreamlines<1) {
        disp(MSG_ERROR,"Empty tractogram. No output is written.");
        return;
    }
    
    // Read surface mesh
    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    index2surface(tractogram,surf,sigma,out_prefix);

    if (!existsFile(out_prefix+"_idx.bin") || !existsFile(out_prefix+"_pos.bin")) {
        disp(MSG_ERROR,"Can't write the surface index: %s", out_prefix.c_str());
    }

}


void derivative_index2surface(CLI::App* app)
{

    app->description("indexes the streamlines of a tractogram on a surface mesh");

    app->add_option("<input_tractogram>", inp_fname, "Input tractogram (.trx, .vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);
    
    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_prefix>", out_prefix, "Output prefix. The index is written in two files: <output_prefix>_idx.bin and <output_prefix>_pos.bin.")
        ->required();
    
    app->add_option("--sigma,-s", sigma, "Standard deviation of the Gaussian kernel, which spreads each crossing on the surface. Default: average edge length of the surface mesh.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.")->check(CLI::Range(0, INT32_MAX));
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Finds where each streamline crosses the surface mesh, and the vertices around each crossing. The output is used with the --surfIndex option of the \"derivative recon\" command. It can only be used with the same tractogram.");

    app->callback(run_derivative_index2surface);

}
