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

namespace CMDARGS_AUTOENCODER_DECODE {

    std::string  inp_path;
    std::string  out_path;

    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    int   batchSize         = 512;
    bool  useCPU            = false;
    bool  skip              = false;
    bool  tck               = false;
    bool  vtk               = false;
    float resampleStepSize  = 0.0;
    
    int   numberOfThreads   =  0;
    std::string verbose     = "info";
    bool  force             = false;

}

using namespace CMDARGS_AUTOENCODER_DECODE; 
 
void run_autoencoder_decode()
{ 

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_path,force)) return;

    bool isFile = false;
    
    std::string ext = getFileExtension(inp_path);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == "bin" || ext == "clc")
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
        decodeAndSave(inp_path,out_path,!skip,model,batchSize,resampleStepSize);
        return;
    }

    
    if(!makeFolder(out_path)) return;

    std::vector<std::string> binFiles = getMatchingFiles(inp_path + "/*.bin");
    std::vector<std::string> clcFiles = getMatchingFiles(inp_path + "/*.clc");

    std::vector<std::string> files = binFiles;
    files.insert(files.end(),clcFiles.begin(),clcFiles.end());

    for (auto& t : files) {

        std::string filename = std::filesystem::path(t).filename().string();

        auto out = out_path + "/" + removeFileExtension(filename) + ((tck)?".tck":((vtk)?".vtk":".trx"));

        if (!skip && !parseForceOutput(out,force)) return;
    }

    for (auto& t : files) {

        std::string filename = std::filesystem::path(t).filename().string();
        auto out = out_path + "/" + removeFileExtension(filename) + ((tck)?".tck":((vtk)?".vtk":".trx"));

        if (existsFile(out) && skip) {
            disp(MSG_INFO, "Skipping %s -> %s", filename.c_str(),out.c_str());    
        } else {
            disp(MSG_INFO, "Processing %s -> %s", filename.c_str(),out.c_str());
            decodeAndSave(t,out,!skip,model,batchSize,resampleStepSize);
        }
    }

    return;
       
}          
    
     
void autoencoder_decode(CLI::App* app)   
{ 

    app->formatter(std::make_shared<CustomHelpFormatter>());

    app->description("decodes latent space representations and output a tractogram");

    app->add_option("<input>",               inp_path,           "Input path. Either latent space representations of streamlines (.bin) or a folder containing laten representations.")
        ->required();
     
    app->add_option("<output>",              out_path,           "Output path. Either a tractogram file (.trx, .vtk, .tck) or a folder.")
        ->required();

    app->add_option("--resampleStepSize,-r", resampleStepSize,   "Resample step size. If no value is provided, no resampling is done, and the output streamlines will have the number of points determined by the model.");

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float");
    
    app->add_flag("--skip, -s",              skip,               "Skip if the output exists.");
    app->add_flag("--tck",                   tck,                "Write .tck files instead of the default .trx");
    app->add_flag("--vtk",                   vtk,                "Write .vtk files instead of the default .trx");

    app->add_option("--batchSize, -b",       batchSize,          "Batch size. Default: 512.");
    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_autoencoder_decode);  
     
}

                       