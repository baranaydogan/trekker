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

namespace CMDARGS_AUTOENCODER_FINDCLUSTERCENTERS {

    std::string  inp_path;
    std::string  out_path;

    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    float  maxDist;
    int    maxIteration     = 0;

    int    batchSize        = 1000000;
    int    miniBatchSize    = 1000;
    bool   randomize        = false;
    bool   shuffle          = false;
    bool   useCPU           = false;
    
    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_AUTOENCODER_FINDCLUSTERCENTERS;

void run_autoencoder_findClusterCenters()
{ 

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_path,force)) return;

    if (getFileExtension(out_path) != "clc") {
        disp(MSG_ERROR,"Output cluster center file must have .clc extension.");
        return;
    }

    bool isFile = false;
    
    std::string ext = getFileExtension(inp_path);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == "bin") isFile = true;
    

    bool isFolder = existsFolder(inp_path);

    if (!isFile && !isFolder) {
        disp(MSG_ERROR,"Unknown input");
        return;
    }

    // Check input limits
    if (batchSize < 1) {
        disp(MSG_ERROR,"Minimum batchSize is 1");
        return;
    }

    if (miniBatchSize < 1) {
        disp(MSG_ERROR,"Minimum miniBatchSize is 1");
        return;
    }

    if (miniBatchSize > batchSize) {
        disp(MSG_ERROR,"Max miniBatchSize is batchSize");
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

    int latDimMultiplier = model.getLatDimMultiplier();

    // Open binary files to read encoded streamlines
    std::vector<std::ifstream*> file;
    std::vector<int> scnt;
    std::vector<int> scnt_cumSum;
    int totalCnt = 0;
     
    // Add files to the list to process
    // keeps the count of streamlines
    auto addToProcess = [&](std::string fname) -> bool {
        std::ifstream* ifs = new std::ifstream(fname, std::ios::binary | std::ios::ate | std::ios::in);
        if (!ifs->is_open()) {
            disp(MSG_ERROR,"Failed to open file: %s", fname.c_str());
            return false;
        }
        std::streampos fileSize = ifs->tellg();
        int streamlineCount     = fileSize / (sizeof(float) * latDimMultiplier * model.getLatDim());
        totalCnt               += streamlineCount;
        ifs->seekg(0, std::ios::beg);  // Move the file pointer back to the beginning
        
        file.push_back(ifs);
        scnt.push_back(streamlineCount);
        scnt_cumSum.push_back(totalCnt);

        disp(MSG_DETAIL,"Including encoded streamlines from: %s", fname.c_str());
        return true;
    };

    if (isFile) { // If the input is a single file
        if(!addToProcess(inp_path)) return;
    } else { // If the input is a directory
        std::vector<std::string> binFiles = getMatchingFiles(inp_path + "/*.bin");
        for (auto& b : binFiles) {
            if(!addToProcess(b)) return;
        }
    }
    // ------

    if (totalCnt < batchSize) batchSize = totalCnt;

    // Compute number of streamlines to fetch from each file for each batch
    std::vector<int> scnt_batch;
    int tmpTotal = 0;
    for (auto& c : scnt) {
        float ratio = float(c) / float(totalCnt);
        int cnt = ratio * float(batchSize);
        if (cnt == 0) cnt = 1;
        tmpTotal += cnt;
        scnt_batch.push_back(cnt);
    }

    // Adjust the scnt_batch to ensure the total number is exactly batchSize
    int currentTotal = tmpTotal;
    while (currentTotal != batchSize) {
        if (currentTotal < batchSize) {
            // Add streamlines to the files
            for (size_t i = 0; i < scnt_batch.size(); ++i) {
                if (currentTotal == batchSize) break;
                if (scnt_batch[i] < scnt[i]) {  // Ensure we do not exceed the number of available streamlines
                    scnt_batch[i]++;
                    currentTotal++;
                }
            }
        } else if (currentTotal > batchSize) {
            // Remove streamlines from the files with higher counts
            for (size_t i = 0; i < scnt_batch.size(); ++i) {
                if (currentTotal == batchSize) break;
                if (scnt_batch[i] > 1) {  // Ensure that we keep at least one streamline per file
                    scnt_batch[i]--;
                    currentTotal--;
                }
            }
        }
    }
    // ------

    // Readers for latent representation of streamlines
    NIBR::RandomDoer rand;
    rand.init_uniform_int(totalCnt-1);

    std::function<std::vector<Eigen::VectorXf>(int)> getRandomBatch = [&](int readCnt) -> std::vector<Eigen::VectorXf> {

        int startInd = rand.uniform_int();

        // Find the file to start reading from
        int fileIndex = 0;
        while (fileIndex < int(scnt_cumSum.size()) && startInd >= scnt_cumSum[fileIndex]) {
            fileIndex++;
        }
        if (fileIndex == int(scnt_cumSum.size())) return std::vector<Eigen::VectorXf>();

        // Calculate local start index in the selected file
        int localStartInd = startInd - (fileIndex == 0 ? 0 : scnt_cumSum[fileIndex - 1]);

        // Determine how many streamlines we can read from this file
        int streamlinesToRead = std::min(readCnt, scnt[fileIndex] - localStartInd);

        // Create the output vector
        std::vector<Eigen::VectorXf> out;
        out.reserve(readCnt);

        // Read streamlines from the selected file
        std::vector<float> fileBatch(streamlinesToRead * latDimMultiplier * model.getLatDim());
        file[fileIndex]->seekg(localStartInd * sizeof(float) * latDimMultiplier * model.getLatDim(), std::ios::beg);
        file[fileIndex]->read(reinterpret_cast<char*>(fileBatch.data()), sizeof(float) * latDimMultiplier * model.getLatDim() * streamlinesToRead);

        for (int i = 0; i < streamlinesToRead; ++i) {
            Eigen::VectorXf eigenVec = Eigen::VectorXf::Map(fileBatch.data() + i * 2 * model.getLatDim(), latDimMultiplier * model.getLatDim());
            out.push_back(std::move(eigenVec));
        }

        // If we could not read enough streamlines, read the remaining from another random file
        if (streamlinesToRead < readCnt) {
            int remaining = readCnt - streamlinesToRead;
            auto remainingBatch = getRandomBatch(remaining);  // Recursively read remaining batch

            if (int(remainingBatch.size()) != remaining) return std::vector<Eigen::VectorXf>();
            out.insert(out.end(), remainingBatch.begin(), remainingBatch.end());
        }

        return (int(out.size()) == readCnt) ? out : std::vector<Eigen::VectorXf>();
    };


    std::function<std::vector<Eigen::VectorXf>(int)> getRegularBatch = [&](int readCnt) -> std::vector<Eigen::VectorXf> {
        std::vector<Eigen::VectorXf> out;
        out.reserve(readCnt);

        for (size_t i = 0; i < scnt_batch.size(); ++i) {
            int streamlinesToRead = std::min(scnt_batch[i], readCnt - int(out.size()));
            if (streamlinesToRead <= 0) break;

            std::vector<float> fileBatch(streamlinesToRead * latDimMultiplier * model.getLatDim());
            file[i]->read(reinterpret_cast<char*>(fileBatch.data()), sizeof(float) * latDimMultiplier * model.getLatDim() * streamlinesToRead);

            for (int s = 0; s < streamlinesToRead; s++) {
                Eigen::VectorXf eigenVec = Eigen::VectorXf::Map(fileBatch.data() + s * latDimMultiplier * model.getLatDim(), latDimMultiplier * model.getLatDim());
                out.push_back(std::move(eigenVec));
            }
        }

        return out;
    };

    int totRead = 0;

    auto resetReaders = [&]() {
        totRead = 0;
        for (auto f : file) {
            f->clear();
            f->seekg(0, std::ios::beg);
        }
    };


    auto getBatch = [&]() -> std::vector<Eigen::VectorXf> {

        std::vector<Eigen::VectorXf> batch;
        
        if (randomize) {
            int curTot = 0;
            while (curTot < batchSize) {
                disp(MSG_DETAIL,"Getting random batch of size %d ...", batchSize);
                auto miniBatch = getRandomBatch(batchSize - curTot);
                curTot += miniBatch.size();
                batch.insert(batch.end(), miniBatch.begin(), miniBatch.end());
                disp(MSG_DETAIL,"Done");
            }
        } else {
            disp(MSG_DETAIL,"Getting regular batch of size %d ...", batchSize);
            batch = getRegularBatch(batchSize);
            totRead += batch.size();
            if (totRead > totalCnt) batchSize = totalCnt - totRead;
            disp(MSG_DETAIL,"Done");
        }

        disp(MSG_DETAIL,"Current batchSize: %d", batchSize);

        return batch;
    };


    // Compute maxIteration if needed
    if (randomize) {
        if (maxIteration < 1) maxIteration = 1;
    } else {
        if (maxIteration < 1) maxIteration = std::ceil(float(totalCnt) / float(batchSize));    
    }

    // Adjust maxDist based on model's distance scaling factor
    float adjMaxDist = (maxDist/model.getDistScaler()) * (maxDist/model.getDistScaler());

    // Clusterer
    NIBR::Clusterer clusterer(adjMaxDist, miniBatchSize, shuffle);

    for (int clusteringStep = 1; clusteringStep <= 3; clusteringStep++) {

        switch (clusteringStep) {
            case 1:
                disp(MSG_INFO,"Starting clustering pass 1: Discovery...");
                clusterer.setMode(NIBR::Clusterer::Mode::DISCOVERY);
                break;
            case 2:
                disp(MSG_INFO,"Starting clustering pass 2: Refinement...");
                clusterer.setMode(NIBR::Clusterer::Mode::REFINEMENT);
                break;
            case 3:
                disp(MSG_INFO,"Starting clustering pass 3: Coverage...");
                clusterer.setMode(NIBR::Clusterer::Mode::COVERAGE);
                break;
        }

        resetReaders();
        for (int iter = 0; iter < maxIteration; iter++) {
            auto batch = getBatch();
            clusterer.process(batch);
            disp(MSG_DETAIL,"Iteration %d", iter);
        }
        clusterer.updateCenters();

        if (clusteringStep == 1) {
            disp(MSG_INFO,"Initial centers count: %d", clusterer.getClusterCenterCount());
        }

    }
    disp(MSG_INFO,"Clustering complete. Final centers count: %d", clusterer.getClusterCenterCount());

    auto clusterCenters = clusterer.getClusterCenters();

    // Close all the files
    for (auto f : file) {
        f->close();
        delete f;
    }

    // Open binary file for writing the latent representation of the cluster centers
    std::ofstream ofs(out_path, std::ios::binary);
    if (!ofs) {
        disp(MSG_ERROR,"Failed to open output file.");
        return;
    }
    
    for (const auto& c : clusterCenters) {
        ofs.write(reinterpret_cast<const char*>(c.data()), latDimMultiplier * model.getLatDim() * sizeof(float));
    }
    ofs.close();


    return;
       
}          
    
     
void autoencoder_findClusterCenters(CLI::App* app)   
{ 

    app->formatter(std::make_shared<CustomHelpFormatter>());

    app->description("finds streamline cluster centers based on their latent space representation");

    app->add_option("<input>",               inp_path,           "Input path. Either a file (.bin) or a folder.")
        ->required();
     
    app->add_option("<output>",              out_path,           "Output latent representations of cluster centers (.clc).")
        ->required();

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float");
    
    app->add_option("--maxDist, -d",         maxDist,            "Maximum distance from any cluster center.")
        ->required();

    app->add_option("--maxIteration, -i",    maxIteration,       "Limits maximum number of iterations in constrast to the default, which iterates until all streamlines processed.");
    
    app->add_option("--batchSize, -b",       batchSize,          "Batch size. Number of streamlines to process at each iteration. Default: 1000000");
    app->add_flag("--shuffle, -s",           shuffle,            "Shuffles streamlines within batches that leads to different cluster centers at each run.");
    
    app->add_flag("--randomize, -r",         randomize,          "Cluster using randomized batches instead of the default, regularly fetched, batches.");
    app->add_option("--miniBatchSize",       miniBatchSize,      "When using random batches, each batch is split into mini batches fetched contigously from a single file, miniBatchSize sets that value. Default: 1000");

    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_autoencoder_findClusterCenters);  
     
}
       