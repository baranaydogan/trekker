#include "base/verbose.h"
#include "cmd.h"
#include "dMRI/tractography/io/tractogramWriter.h"
#include "math/randomThings.h"
#include <algorithm>

using namespace NIBR;

namespace CMDARGS_SHUFFLE {
    std::string  inp_fname;
    std::string  out_fname;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    int flip_amount         = 0;
    bool force              = false;
}

using namespace CMDARGS_SHUFFLE;


void run_shuffle()
{
    parseCommon(numberOfThreads, verbose);
    if (!parseForceOutput(out_fname, force)) return;
    if (!ensureVTKorTCK(out_fname)) return;


    NIBR::TractogramReader reader(inp_fname);
    if (!reader.isReady()) return;
    NIBR::Tractogram tract = reader.getTractogram();

    NIBR::RandomDoer rng;

    std::shuffle(tract.begin(), tract.end(), rng.getGen());


    if(flip_amount > 0){

        if(flip_amount > 100){
            disp(MSG_WARN, "--flip over 100. Setting to 100"); 
            flip_amount = 100;
        }
            

        size_t count = (tract.size() * flip_amount + 99) / 100;
        for(size_t i = 0; i < count; ++i) {
            auto thisStreamline = tract[i];
            std::reverse(thisStreamline.begin(), thisStreamline.end());
            tract[i] = thisStreamline;
        }
    }
    
    NIBR::TractogramWriter writer(out_fname);
    writer.open();
    writer.writeBatch(tract);
    writer.close();
}


void shuffle_tract(CLI::App* app)
{

    app->description("Shuffles a tractogram and flips streamlines");

    app->add_option("<input_tractogram>",            inp_fname,          "Input tractogram (.vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_tractogram>",           out_fname,          "Output tractogram (.vtk, .tck)")
        ->required();  

    app->add_option("--flip", flip_amount, "Percentage of streamlines to flip 0 - 100. [Default: 0]");


    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    
    app->add_flag("--force, -f",                    force,              "Force overwriting of existing file");
    app->callback(run_shuffle);
    
}

