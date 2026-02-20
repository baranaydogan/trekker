#include "cmd.h"
#include "dMRI/tractography/io/tractogramWriter.h"
#include "dMRI/tractography/tractogram.h"
#include <algorithm>
#include <limits>

using namespace NIBR;

namespace CMDARGS_LEFTMOST {
    std::string inp_fname;
    std::string out_fname;

    int   amount;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_LEFTMOST;


void run_leftMostStreamlines()
{

    parseCommon(numberOfThreads, verbose);
    if (!parseForceOutput(out_fname, force)) return;
    if (!ensureVTKorTCK(out_fname)) return;


    NIBR::TractogramReader reader(inp_fname);
    if (!reader.isReady()) return;

    auto tract = reader.getTractogram();

    std::vector<size_t> idx(amount, 0);
    std::vector<float> xCoord(amount, std::numeric_limits<float>::max());

    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        auto thisStreamline = tract[i];
        auto first = thisStreamline[0];
        auto last = thisStreamline[thisStreamline.size() - 1];
        auto smaller = first[0] < last[0] ? first[0] : last[0];
        auto biggestIndex = std::distance(xCoord.begin(), std::max_element(xCoord.begin(), xCoord.end()));
        if (smaller < xCoord[biggestIndex]) { 
            xCoord[biggestIndex] = smaller;
            idx[biggestIndex] = i;
        }
    }

    NIBR::Tractogram outputTract;

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[idx[i]]);
    }
    

    writeTractogram(out_fname, outputTract);

    return;
}
  
  
void leftMostStreamlines(CLI::App* app) 
{  

    app->description("resamples streamlines in a tractogram");

    app->add_option("<input_tractogram>",            inp_fname,          "Input tractogram (.vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_tractogram>",           out_fname,          "Output tractogram (.vtk, .tck)")
        ->required();  
        
    app->add_option("-a, --amount", amount, "how many streamlines you want to select");
    
    app->add_option("--numberOfThreads, -n",        numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",                verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",                    force,              "Force overwriting of existing file");

    app->callback(run_leftMostStreamlines);
    
} 

