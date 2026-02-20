#include "base/fileOperations.h"
#include "base/verbose.h"
#include "cmd.h"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/tractogram.h"
#include "dMRI/tractography/utility/streamline_operators.h"
#include "math/pointCloud.h"
#include <chrono>
#include <limits>
#include <string>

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

namespace CMDARGS_AUTOENCODER_MATCHER_SELECT {

    std::string  inp_path1;
    std::string  inp_path2;
    
    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    int  batchSize          = 512;
    bool useCPU             = false;
    
    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

    size_t amount           = 0;
    size_t filedim          = 0;
    size_t findim           = 0;

    std::string outputFname = "";
    std::string inputFname = "";

    std::string matrixBinary = "";

}

using namespace CMDARGS_AUTOENCODER_MATCHER_SELECT;

std::vector<size_t> getIndicesFromFile() {
    std::vector<size_t> outputVector;
    std::string ext = getFileExtension(inputFname);

    if(ext == "txt") {
        std::ifstream file(inputFname);
        if (!file) {
            disp(MSG_ERROR, "Failed to open file: %s", inputFname.c_str());
            return outputVector;
        }
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty())
                continue;
            size_t value = std::stoull(line);
            outputVector.push_back(value);
        }

    } else if (ext == "bin") {
        std::uintmax_t fileSize = std::filesystem::file_size(inputFname);
        if (fileSize % sizeof(int) != 0) {
            disp(MSG_ERROR, "Binary input file is not valid.");
            return outputVector;
        }
        size_t count = fileSize / sizeof(int);
        std::vector<int> temp(count);
        std::ifstream file(inputFname, std::ios::binary);
        if (!file) {
            disp(MSG_ERROR, "Failed to open file: %s", inputFname.c_str());
            return outputVector;
        }
        file.read(reinterpret_cast<char*>(temp.data()), fileSize);
        outputVector.reserve(count);
        for (int value : temp)
        {
            outputVector.push_back(static_cast<size_t>(value));
        }

    } else {
        disp(MSG_ERROR, "Non supported file: %s", ext.c_str());
    }

    return outputVector;
}



void run_autoencoder_matcherSelect()
{

    parseCommon(numberOfThreads,verbose);

    LatentTransformer transformer(inp_path1, inp_path2, amount, filedim, findim);

    std::vector<size_t> indicesToGet = getIndicesFromFile();

    auto matrixVector = transformer.loadTransformFromFile(matrixBinary, findim + 1);
    auto streamlines_matches_tuple = transformer.matchStreamlines(matrixVector, indicesToGet);

    auto nearestIdx = std::get<0>(streamlines_matches_tuple);
    auto nearestDist = std::get<1>(streamlines_matches_tuple);
   
    std::string ext = getFileExtension(outputFname);

    if(ext == "txt") {
        std::ofstream out(outputFname);
        if (!out) {
            disp(MSG_ERROR, "Failed to open file: %s", outputFname.c_str());
            return;
        }
        for (int value : nearestIdx) {
            out << value << "\n";
        }

    } else if (ext == "bin") {
        std::ofstream out(outputFname, std::ios::binary);
        if (!out) {
            disp(MSG_ERROR, "Failed to open file: %s", outputFname.c_str());
            return;
        }
        size_t size = nearestIdx.size();
        out.write(reinterpret_cast<const char*>(nearestIdx.data()), size * sizeof(int));

    } else {
        disp(MSG_ERROR, "Non supported file: %s", ext.c_str());
    }

    return;
}
  
  
void autoencoder_matcherSelect(CLI::App* app) 
{  
    app->description("Matches the selected streamlines from the input tractogram to the reference tractogram using the given transformation matrix.");

    app->add_option("<input_bin1>",    inp_path1,           "Input latent tractogram.")
        ->required();

    app->add_option("<input_bin2>",    inp_path2,           "Reference latent tractogram.")
        ->required();

    app->add_option("<input_amount>",    amount,           "Amount of streamlines in the input files.")
        ->required();

    app->add_option("<input_filedim>",    filedim,           "How many values per streamline in the file.")
        ->required();
    
    app->add_option("<input_findim>",    findim,           "How many values to read from the file per streamline.")
        ->required();

    app->add_option("<matrix_binary>", matrixBinary, "Transform matrix binary file.")
        ->required();
    
    app->add_option("<input_file>", inputFname, "A txt or bin file with indices of streamlines you want to match.")
        ->required();
    
    app->add_option("<output_file>", outputFname, "Output txt or bin filename.")
        ->required();

    

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");
    app->callback(run_autoencoder_matcherSelect);
} 
