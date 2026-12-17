#include "cmd.h"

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

namespace CMDARGS_AUTOENCODER_ENCODE {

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

}

using namespace CMDARGS_AUTOENCODER_ENCODE; 

void run_autoencoder_encode()
{ 

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_path,force)) return;

    bool isFile = false;
    
    std::string ext = getFileExtension(inp_path);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == "trx" || ext == "vtk" || ext == "tck")
        isFile = true;

    bool isFolder = existsFolder(inp_path);

    if (!isFile && !isFolder) {
        disp(MSG_ERROR,"Unknown input");
        return;
    }

    // Set model
    StreamlineAutoencoderDefinition modelDef;
    modelDef.moduleFile = std::get<0>(model_spec);
    modelDef.inpDim     = std::get<1>(model_spec);
    modelDef.latDim     = std::get<2>(model_spec);
    modelDef.finDim     = std::get<3>(model_spec);
    modelDef.dType      = to_dType(std::get<4>(model_spec));
    modelDef.aeType     = (modelDef.finDim == 0) ? ModelType::SAE_1D : ModelType::SAE_FINSR;
    modelDef.distScaler = 1.0;

    StreamlineAutoencoder model = StreamlineAutoencoder(modelDef, useCPU);
    if (!model.isReady()) return;

    if (isFile) {
        encodeAndSave(inp_path,out_path,!skip,model,batchSize,!noResample);
        return;
    }

    
    if(!makeFolder(out_path)) return;

    std::vector<std::string> trxFiles = getMatchingFiles(inp_path + "/*.trx");
    std::vector<std::string> vtkFiles = getMatchingFiles(inp_path + "/*.vtk");
    std::vector<std::string> tckFiles = getMatchingFiles(inp_path + "/*.tck");

    std::vector<std::string> tractogramFiles = tckFiles;
    tractogramFiles.insert(tractogramFiles.end(),vtkFiles.begin(),vtkFiles.end());
    tractogramFiles.insert(tractogramFiles.end(),trxFiles.begin(),trxFiles.end());

    for (auto& t : tractogramFiles) {
        std::string filename = std::filesystem::path(t).filename().string();
        auto out = out_path+"/"+removeFileExtension(filename)+".bin";
        if (!skip && !parseForceOutput(out,force)) return;
    }

    for (auto& t : tractogramFiles) {
        std::string filename = std::filesystem::path(t).filename().string();
        auto out = out_path+"/"+removeFileExtension(filename)+".bin";

        if (existsFile(out) && skip) {
            disp(MSG_INFO, "Skipping %s -> %s", std::filesystem::path(t).c_str(),out.c_str());    
        } else {
            disp(MSG_INFO, "Processing %s -> %s", std::filesystem::path(t).c_str(),out.c_str());
            encodeAndSave(t,out,!skip,model,batchSize,!noResample);
        }
    }

    return;
       
}          
    
     
void autoencoder_encode(CLI::App* app)   
{ 

    app->formatter(std::make_shared<CustomHelpFormatter>());

    app->description("encodes tractograms and saves their latent space representation");

    app->add_option("<input>",               inp_path,           "Input path. Either a tractogram (.trx, .vtk, .tck) or a folder containing tractograms.")
        ->required();
     
    app->add_option("<output>",              out_path,           "Output path. Either a file (.bin) or a folder.")
        ->required();

    app->add_flag("--noResample, -r",        noResample,         "Do not resample the input tractograms.");

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float");
   
    app->add_flag("--skip, -s",              skip,               "Skip if the output exists.");

    app->add_option("--batchSize, -b",       batchSize,          "Batch size. Default: 512.");
    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_autoencoder_encode);  
     
}
