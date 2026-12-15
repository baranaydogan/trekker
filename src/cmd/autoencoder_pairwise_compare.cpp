#include "cmd.h"
#include "cmd/autoencoder_helper.h"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/utility/streamline_operators.h"


using namespace NIBR;

// struct StreamlineAutoencoderDefinition {
//     std::string  moduleFile; // Path to the torch script module
//     ModelType    aeType;     // Model type
//     int          inpDim;     // Input dimension
//     int          latDim;     // Latent dimension
//     int          finDim;     // FINSR dimension
//     torch::Dtype dType;      // Data type
//     double       distScaler; // Scaling factor to match real-space distance (this value can be obtained with the modelTest command)
// };

namespace CMDARGS_AUTOENCODER_PAIRWISE {

    std::string  inp_path;
    std::string  out_path;

    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    int  batchSize          = 512;
    bool useCPU             = false;
    bool skip               = false;
    bool noResample         = false;
    
    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

    std::string method      = "mdf"; 

    size_t numberOfStreamlines = 10000;
}

using namespace CMDARGS_AUTOENCODER_PAIRWISE; 

float euclideanDistance(const std::vector<float>& a, const std::vector<float>& b)
{

    float sum = 0.0f;

    for (size_t i = 0; i < a.size(); ++i) {
        float diff = a[i] - b[i];
        sum += diff * diff;
    }

    return std::sqrt(sum);
}

void run_autoencoder_pairwise()
{ 

    parseCommon(numberOfThreads,verbose);

    std::string ext = getFileExtension(inp_path);

    NIBR::Tractogram nakki;


    if(method == "mdf" || method == "hau") {
        NIBR::TractogramReader tractogram(inp_path, false);

        if(!tractogram.isReady()){
            disp(MSG_ERROR, "Failed opening tractogram.");
            return;
        }

        nakki = tractogram.getTractogram();
        numberOfStreamlines = tractogram.getNumberOfStreamlines();
    }

    std::vector<std::vector<float>> latti;

    if(method == "lat") {
        latti = load_bin_vec(inp_path, numberOfStreamlines, 16, 18);
    }


    std::vector<std::vector<float>> res(numberOfStreamlines, std::vector<float>(numberOfStreamlines, 0.0));

    auto start = std::chrono::high_resolution_clock::now();

    std::cout << "Using method: " << method << std::endl;


    auto mdfDist = [&](NIBR::MT::TASK task) -> void {
        for(size_t j = 0; j < numberOfStreamlines; ++j){
            res[task.no][j] = getMDFDistance(nakki[task.no], nakki[j]);
        }
    };
    auto hauDist = [&](NIBR::MT::TASK task) -> void {
        for(size_t j = 0; j < numberOfStreamlines; ++j){
            res[task.no][j] = getHausdorffDistance(nakki[task.no], nakki[j]);
        }
    };
    auto latDist = [&](NIBR::MT::TASK task) -> void {
        for(size_t j = 0; j < numberOfStreamlines; ++j){
            res[task.no][j] = euclideanDistance(latti[task.no], latti[j]);
        }
    };
    

    if(method == "mdf"){
        NIBR::MT::MTRUN(numberOfStreamlines, "Computing MDF distances", mdfDist);
    }

    if(method == "hau"){
        NIBR::MT::MTRUN(numberOfStreamlines, "Computing Hausdorff distances", hauDist);
    }

    if(method=="lat"){
        NIBR::MT::MTRUN(numberOfStreamlines, "Computing latent distances", latDist);
    }

    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << "Time taken: "<< duration.count() << " microseconds" << std::endl;

    
    return;
       
}          
    
     
void autoencoder_pairwise(CLI::App* app)   
{ 

    app->formatter(std::make_shared<CustomHelpFormatter>());

    app->description("Times the creation of a pairwise matrix");

    app->add_option("<input>",               inp_path,           "vtk tck or bin")
        ->required();

    app->add_option("--type", method, "mdf/hau/lat");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");

    app->callback(run_autoencoder_pairwise);  
     
}
