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


// Reads latent vectors stored as type T, and converts them to float, which is what the clusterer uses
template <typename T>
bool readLatents(std::ifstream& ifs, size_t count, int recordDim, int dim, std::vector<Eigen::VectorXf>& out)
{
    std::vector<T> buffer(count * recordDim);

    if (!ifs.read(reinterpret_cast<char*>(buffer.data()), buffer.size() * sizeof(T))) return false;

    for (size_t n = 0; n < count; n++) {
        Eigen::VectorXf latent(dim);
        for (int d = 0; d < dim; d++) latent[d] = static_cast<float>(buffer[n * recordDim + d]);
        out.push_back(std::move(latent));
    }

    return true;
}

// Writes latent vectors as type T
template <typename T>
bool writeLatents(std::ofstream& ofs, const std::vector<Eigen::VectorXf>& latents)
{
    for (const auto& latent : latents) {
        std::vector<T> buffer(latent.size());
        for (Eigen::Index d = 0; d < latent.size(); d++) buffer[d] = static_cast<T>(latent[d]);
        ofs.write(reinterpret_cast<const char*>(buffer.data()), buffer.size() * sizeof(T));
    }

    return ofs.good();
}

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

    const torch::Dtype dType = model.getDType();
    if ((dType != torch::kFloat) && (dType != torch::kDouble) && (dType != torch::kHalf)) {
        disp(MSG_ERROR,"Unsupported data type: %s", c10::toString(dType));
        return;
    }

    // Each streamline is stored as recordDim values, the first dim of which are used for clustering
    const int    recordDim  = model.getLatDimMultiplier() * model.getLatDim();
    const int    dim        = (model.getAeType() == ModelType::SAE_FINSR) ? model.getFinDim() : recordDim;
    const size_t recordSize = recordDim * c10::elementSize(dType);

    if ((dim < 1) || (dim > recordDim)) {
        disp(MSG_ERROR,"Invalid model dimensions.");
        return;
    }

    // Prepare the list of input files. These are always processed in this order.
    std::vector<std::string> files;
    if (isFile) {
        files.push_back(inp_path);
    } else {
        files = getMatchingFiles(inp_path + "/*.bin");
        std::sort(files.begin(), files.end());
    }

    // Count the streamlines in each file
    std::vector<size_t> scnt;
    size_t totalCnt = 0;

    for (const auto& fname : files) {
        std::ifstream ifs(fname, std::ios::binary | std::ios::ate);
        if (!ifs.is_open()) {
            disp(MSG_ERROR,"Failed to open file: %s", fname.c_str());
            return;
        }
        const size_t fileSize = static_cast<size_t>(ifs.tellg());
        if (fileSize % recordSize != 0) {
            disp(MSG_ERROR,"Size of %s does not match the model dimensions and data type.", fname.c_str());
            return;
        }
        scnt.push_back(fileSize / recordSize);
        totalCnt += scnt.back();
        disp(MSG_DETAIL,"Including %zu encoded streamlines from: %s", scnt.back(), fname.c_str());
    }

    if (totalCnt == 0) {
        disp(MSG_ERROR,"No encoded streamlines found in the input.");
        return;
    }

    // Batch reader. Goes through the files in order, so the n^th streamline that is read is the n^th streamline in the input.
    std::ifstream currFile;
    size_t        currFileNo    = 0;    // Index of the file that is being read
    size_t        currFileRead  = 0;    // Number of streamlines read from the current file

    auto resetReader = [&]() {
        currFile.close();
        currFileNo   = 0;
        currFileRead = 0;
    };

    // Reads up to batchSize streamlines. Batch is empty when all the streamlines are read. Returns false if reading fails.
    auto getBatch = [&](std::vector<Eigen::VectorXf>& batch) -> bool {

        batch.clear();

        while ((batch.size() < size_t(batchSize)) && (currFileNo < files.size())) {

            // Move on to the next file
            if (currFileRead == scnt[currFileNo]) {
                currFile.close();
                currFileNo++;
                currFileRead = 0;
                continue;
            }

            if (!currFile.is_open()) {
                currFile.clear();
                currFile.open(files[currFileNo], std::ios::binary);
            }

            const size_t count = std::min(size_t(batchSize) - batch.size(), scnt[currFileNo] - currFileRead);

            bool success = false;
            if      (dType == torch::kFloat)  success = readLatents<float>   (currFile, count, recordDim, dim, batch);
            else if (dType == torch::kDouble) success = readLatents<double>  (currFile, count, recordDim, dim, batch);
            else                              success = readLatents<at::Half>(currFile, count, recordDim, dim, batch);

            if (!success) {
                disp(MSG_ERROR,"Failed to read file: %s", files[currFileNo].c_str());
                return false;
            }

            currFileRead += count;
        }

        disp(MSG_DETAIL,"Read a batch of %zu streamlines", batch.size());
        return true;
    };

    // Number of batches needed to process all the streamlines
    const size_t batchCount     = (totalCnt + batchSize - 1) / batchSize;
    const size_t iterationCount = (maxIteration < 1) ? batchCount : std::min(batchCount, size_t(maxIteration));

    // Adjust maxDist based on model's distance scaling factor
    float adjMaxDist = maxDist / distScaler;

    // Clusterer
    NIBR::Clusterer clusterer(dim, adjMaxDist, maxCenterCount, minCenterSize, shuffle);

    std::vector<Eigen::VectorXf> batch;

    for (size_t iter = 0; iter < iterationCount; iter++) {
        if (!getBatch(batch)) return;
        clusterer.process(batch);
        disp(MSG_DETAIL,"Iteration: %zu / %zu", iter + 1, iterationCount);
    }
    clusterer.updateCenters();

    disp(MSG_INFO,"Clustering completed. Final cluster center count: %zu", clusterer.getClusterCenterCount());

    // Prepare output
    std::vector<Eigen::VectorXf> clusterCenters = clusterer.getClusterCenters();

    if (closest != "") {

        disp(MSG_INFO, "Finding closest streamlines for %zu clusters...", clusterCenters.size());

        std::vector<size_t> closestStreamlineIdx(clusterCenters.size(), totalCnt); // totalCnt means not found
        std::vector<float>  closestStreamlineDst(clusterCenters.size(), std::numeric_limits<float>::max());

        resetReader();

        size_t currRead = 0;

        std::vector<std::mutex> centerMutexes(clusterCenters.size());
        
        for (size_t iter = 0; iter < iterationCount; iter++) {
            
            if (!getBatch(batch)) return;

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
            disp(MSG_DETAIL, "Assignment pass: %zu / %zu", iter + 1, iterationCount);
        }

        // Write the binary mask marking closestStreamlineIdx as 1 
        std::vector<uint8_t> mask(totalCnt, 0);
        int closeStreamlineFound = 0;
        for (size_t k = 0; k < clusterCenters.size(); ++k) {
            if (closestStreamlineIdx[k] < totalCnt) {
                mask[closestStreamlineIdx[k]] = 1;
                closeStreamlineFound++;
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
    

    // Write the latent representation of the cluster centers using the data type of the model, which is what decode expects
    std::ofstream ofs(out_path, std::ios::binary);
    if (!ofs) {
        disp(MSG_ERROR,"Failed to open output file.");
        return;
    }
    
    bool written = false;
    if      (dType == torch::kFloat)  written = writeLatents<float>   (ofs, clusterCenters);
    else if (dType == torch::kDouble) written = writeLatents<double>  (ofs, clusterCenters);
    else                              written = writeLatents<at::Half>(ofs, clusterCenters);
    ofs.close();

    if (!written || !ofs) {
        disp(MSG_ERROR,"Failed to write output file: %s", out_path.c_str());
        return;
    }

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

    app->add_option("--closestStreamlines",  closest,            "Return a binary file (.bin, uint8_t) that marks the closest streamlines to the cluster centers with 1 and others with 0. (This can later be used with \"select\" command to get the streamlines.)");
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
       