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
    std::string  closest    = "";
    bool         histogram  = false;

    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    float  maxDist;
    float  distScaler;
    int    maxIteration     = 0;
    size_t maxCenterCount   = std::numeric_limits<size_t>::max();
    size_t minCenterSize    = 1;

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

    if ((closest != "") && (getFileExtension(closest) != "bin")) {
        disp(MSG_ERROR,"Output closest streamline mask must have .bin extension.");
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
    modelDef.distScaler = distScaler;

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

    int dim = (model.getAeType() == ModelType::SAE_FINSR) ? model.getFinDim() : latDimMultiplier * model.getLatDim();

    auto getBatch = [&]() -> std::vector<Eigen::VectorXf> {
        disp(MSG_DETAIL,"Getting batch of size %d ...", batchSize);

        std::vector<Eigen::VectorXf> batch;
        batch.reserve(batchSize);

        for (size_t i = 0; i < scnt_batch.size(); ++i) {
            int streamlinesToRead = std::min(scnt_batch[i], batchSize - int(batch.size()));
            if (streamlinesToRead <= 0) break;

            std::vector<float> fileBatch(streamlinesToRead * latDimMultiplier * model.getLatDim());
            file[i]->read(reinterpret_cast<char*>(fileBatch.data()), sizeof(float) * latDimMultiplier * model.getLatDim() * streamlinesToRead);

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
    float adjMaxDist = maxDist / distScaler;

    int initialBatchSize = batchSize;

    // Clusterer
    NIBR::Clusterer clusterer(dim, adjMaxDist, maxCenterCount, minCenterSize, shuffle);

    resetReaders();
    batchSize = initialBatchSize; 
    
    for (int iter = 0; iter < maxIteration; iter++) {
        auto batch = getBatch();
        clusterer.process(batch);
        disp(MSG_DETAIL,"Iteration %d", iter);
    }
    clusterer.updateCenters();

    disp(MSG_INFO,"Clustering completed. Final cluster center count: %d", clusterer.getClusterCenterCount());

    // Prepare output
    std::vector<Eigen::VectorXf> clusterCenters = clusterer.getClusterCenters();

    if (closest != "") {

        disp(MSG_INFO, "Finding closest streamlines for %zu clusters...", clusterCenters.size());

        std::vector<int>    closestStreamlineIdx(clusterCenters.size(), -1);
        std::vector<float>  closestStreamlineDst(clusterCenters.size(), std::numeric_limits<float>::max());

        resetReaders();
        batchSize       = initialBatchSize;

        int currRead = 0;

        std::vector<std::mutex> centerMutexes(clusterCenters.size());
        
        for (int iter = 0; iter < maxIteration; iter++) {
            
            auto batch = getBatch(); 

            auto assign_task = [&](const NIBR::MT::TASK& task) {

                auto [centerIdx, sqDist] = clusterer.assign(batch[task.no]);
                
                if (centerIdx != -1) {
                    std::lock_guard<std::mutex> lock(centerMutexes[centerIdx]);
                    if (sqDist < closestStreamlineDst[centerIdx]) {
                        closestStreamlineDst[centerIdx] = sqDist;
                        closestStreamlineIdx[centerIdx] = currRead + task.no;
                    }
                }
            };
            MT::MTRUN(batch.size(), assign_task);
            
            currRead += batch.size();
            disp(MSG_DETAIL, "Assignment pass: %d / %d", iter + 1, maxIteration);
        }

        // Write the binary mask marking closestStreamlineIdx as 1 
        std::vector<uint8_t> mask(totalCnt, 0);
        int closeStreamlineFound = 0;
        for (size_t k = 0; k < clusterCenters.size(); ++k) {
            if (closestStreamlineIdx[k] != -1) {
                int globalIdx = closestStreamlineIdx[k];
                if (globalIdx >= 0 && globalIdx < totalCnt) {
                    mask[globalIdx] = 1;
                    closeStreamlineFound++;
                }
            }
        }

        // Determine output filename
        std::ofstream maskOfs(closest, std::ios::binary);
        
        if (maskOfs) {
            maskOfs.write(reinterpret_cast<const char*>(mask.data()), mask.size());
            maskOfs.close();
            disp(MSG_INFO, "Wrote %d streamlines: %s", closeStreamlineFound, closest.c_str());
        } else {
            disp(MSG_ERROR, "Failed to open mask output file: %s", closest.c_str());
        }
        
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

    // Compute and plot clustering histogram
    if (histogram) {
        disp(MSG_DETAIL,"Computing and plotting cluster size histogram.");
        auto counts = clusterer.getNumberOfElementsInEachCluster();
        std::vector<float> count_flt;
        count_flt.reserve(counts.size());

        for (size_t i = 0; i < counts.size(); i++) {
            count_flt.push_back(std::log(float(counts[i])));
        }

        auto bins = create_histogram(count_flt,20);
        for (auto& b : bins.first) {
            b = std::exp(b);
        }
        NIBR::plot_histogram("Number of streamlines in each cluster vs number of clusters", bins.first, bins.second);
    }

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

    app->add_option("--closestStreamlines",  closest,            "Return a binary file (uint8_t) that marks the closest streamlines to the cluster centers with 1 and others with 0. (This can later be used with \"select\" command to get the streamlines.)");
    app->add_flag("--histogram",             histogram,          "Plot cluster size histogram.");

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float");
    
    app->add_option("--maxDist, -d",         maxDist,            "Maximum distance from any cluster center.")->required();
    app->add_option("--distScaler, -x",      distScaler,         "Distance scale for the model, which can be obtained using the modelTest command.")->required();
    app->add_option("--maxCenterCount, -k",  maxCenterCount,     "Limits the maximum number of cluster centers by outputing the largest clusters first. Default: INFINITY");
    app->add_option("--minCenterSize, -l",   minCenterSize,      "Limits the minimum number of streamlines per cluster. Default: 1");

    app->add_option("--maxIteration, -i",    maxIteration,       "Limits maximum number of iterations in constrast to the default, which iterates until all streamlines processed.");
    
    app->add_option("--batchSize, -b",       batchSize,          "Batch size. Number of streamlines to process at each iteration. Default: 1000000");
    app->add_flag("--shuffle, -s",           shuffle,            "Shuffles streamlines within batches that leads to different cluster centers at each run.");

    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_autoencoder_findClusterCenters);  
     
}
       