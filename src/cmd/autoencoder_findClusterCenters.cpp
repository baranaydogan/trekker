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
    bool         return_medoid = false;

    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    float  maxDist;
    int    maxIteration     = 0;

    int    batchSize        = 1000000;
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

    // Get next batch
    int totRead = 0;

    auto resetReaders = [&]() {
        totRead = 0;
        for (auto f : file) {
            f->clear();
            f->seekg(0, std::ios::beg);
        }
    };


    auto getBatch = [&](bool returnMedoids) -> std::vector<Eigen::VectorXf> {
        disp(MSG_DETAIL,"Getting batch of size %d ...", batchSize);

        std::vector<Eigen::VectorXf> batch;
        batch.reserve(batchSize);

        for (size_t i = 0; i < scnt_batch.size(); ++i) {
            int streamlinesToRead = std::min(scnt_batch[i], batchSize - int(batch.size()));
            if (streamlinesToRead <= 0) break;

            std::vector<float> fileBatch(streamlinesToRead * latDimMultiplier * model.getLatDim());
            file[i]->read(reinterpret_cast<char*>(fileBatch.data()), sizeof(float) * latDimMultiplier * model.getLatDim() * streamlinesToRead);

            int dim;
            if (returnMedoids) {
                dim = latDimMultiplier * model.getLatDim();
            } else {
                dim = (model.getAeType() == ModelType::SAE_FINSR) ? model.getFinDim() : latDimMultiplier * model.getLatDim();
            }

            for (int s = 0; s < streamlinesToRead; s++) {
                Eigen::VectorXf eigenVec = Eigen::VectorXf::Map(fileBatch.data() + s * latDimMultiplier * model.getLatDim(), dim);
                batch.push_back(std::move(eigenVec));
            }
        }
        
        totRead += batch.size();
        if (totRead > totalCnt) batchSize = totalCnt - totRead;
        disp(MSG_DETAIL,"Current batchSize: %d", batchSize);
        return batch;
    };


    // Compute maxIteration if needed
    if (maxIteration < 1) maxIteration = std::ceil(float(totalCnt) / float(batchSize));    

    // Adjust maxDist based on model's distance scaling factor
    float adjMaxDist = (maxDist/model.getDistScaler()) * (maxDist/model.getDistScaler());

    int initialBatchSize = batchSize;

    // Clusterer
    NIBR::Clusterer clusterer(model.getLatDim(), adjMaxDist, shuffle);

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
        batchSize = initialBatchSize; 
        
        for (int iter = 0; iter < maxIteration; iter++) {
            auto batch = getBatch(false);
            clusterer.process(batch);
            disp(MSG_DETAIL,"Iteration %d", iter);
        }
        clusterer.updateCenters();

        if (clusteringStep == 1) {
            disp(MSG_INFO,"Initial centers count: %d", clusterer.getClusterCenterCount());
        }

    }
    disp(MSG_INFO,"Clustering complete. Final centers count: %d", clusterer.getClusterCenterCount());

    // Prepare output
    std::vector<Eigen::VectorXf> clusterCenters;

    if (return_medoid) {
        /*
        std::vector<size_t> cumulativeIndicesOfMedoids = clusterer.getClusterMedoids();
        disp(MSG_DETAIL,"Medoids count: %d", cumulativeIndicesOfMedoids.size());

        clusterCenters.resize(cumulativeIndicesOfMedoids.size());

        std::map<size_t, std::vector<size_t>> medoidMap;
        size_t maxIdx = 0;
        for (size_t i = 0; i < cumulativeIndicesOfMedoids.size(); ++i) {
            if (cumulativeIndicesOfMedoids[i] > maxIdx) maxIdx = cumulativeIndicesOfMedoids[i];
            medoidMap[cumulativeIndicesOfMedoids[i] % totalCnt].push_back(i);
        }

        resetReaders();
        batchSize = initialBatchSize;

        int currRead = 0;
        for (int iter = 0; iter < maxIteration; iter++) {
            auto batch = getBatch(true);
            
            for (size_t i = 0; i < batch.size(); ++i) {
                size_t globalIndex = currRead + i;
                if (medoidMap.count(globalIndex)) {
                    // disp(MSG_DEBUG, "Found medoid for globalIndex %d", globalIndex);
                    for (size_t centerIdx : medoidMap[globalIndex]) {
                        clusterCenters[centerIdx] = batch[i];
                    }
                }
            }
            
            currRead += batch.size();
        }
        */
    } else {
        clusterCenters = clusterer.getClusterCenters();
    }
    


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
        ofs.write(reinterpret_cast<const char*>(c.data()), c.size() * sizeof(float));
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

    app->add_flag("--snapToClosest",         return_medoid,      "Returns the closest streamline to the cluster center instead of the cluster center itself.");

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float");
    
    app->add_option("--maxDist, -d",         maxDist,            "Maximum distance from any cluster center.")
        ->required();

    app->add_option("--maxIteration, -i",    maxIteration,       "Limits maximum number of iterations in constrast to the default, which iterates until all streamlines processed.");
    
    app->add_option("--batchSize, -b",       batchSize,          "Batch size. Number of streamlines to process at each iteration. Default: 1000000");
    app->add_flag("--shuffle, -s",           shuffle,            "Shuffles streamlines within batches that leads to different cluster centers at each run.");

    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_autoencoder_findClusterCenters);  
     
}
       