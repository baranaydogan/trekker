#include "base/fileOperations.h"
#include "base/verbose.h"
#include "cmd.h"
#include "conf/CLI11.hpp"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/io/tractogramWriter.h"
#include "dMRI/tractography/tractogram.h"
#include "dMRI/tractography/utility/streamline_operators.h"
#include "math/pointCloud.h"
#include "math/pointCloud_transformations.h"
#include <chrono>
#include <limits>
#include <string>
#include <tuple>
#include "autoencoder_helper.h"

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

namespace CMDARGS_AUTOENCODER_FINDER {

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

    int ref_amount          = 0;
    int input_amount        = 0;
    std::string input_vtk   = "";
    std::string ref_vtk     = "";
    std::string input_vtk_out   = "";
    std::string ref_vtk_out     = "";


}

using namespace CMDARGS_AUTOENCODER_FINDER;


std::vector<std::vector<float>>
computePairwiseDistances(const Eigen::MatrixXf& X)
{
    const int n = X.rows();

    std::vector<std::vector<float>> distances(
        n, std::vector<float>(n, 0.0f));

    for (int i = 0; i < n; ++i)
    {
        for (int j = i + 1; j < n; ++j)
        {
            float dist = (X.row(i) - X.row(j)).norm();

            distances[i][j] = dist;
            distances[j][i] = dist; // symmetry
        }
    }

    return distances;
}

Eigen::MatrixXf reorderFromMostIsolated(
    const Eigen::MatrixXf& X,
    const std::vector<std::vector<float>>& distances,
    std::vector<int> &ind)
{
    const int n = X.rows();

    // Find most isolated item (largest average distance)
    int seedIdx = 0;
    float bestAvg = -1.0f;

    for (int i = 0; i < n; ++i)
    {
        float sum = 0.0f;

        for (int j = 0; j < n; ++j)
        {
            if (i != j)
                sum += distances[i][j];
        }

        float avg = sum / (n - 1);

        std::cout << i << " avg: " << avg << std::endl;

        if (avg > bestAvg)
        {
            bestAvg = avg;
            seedIdx = i;
        }
    }

    // Create list of all other indices
    std::vector<int> indices;
    indices.reserve(n - 1);

    for (int i = 0; i < n; ++i)
    {
        if (i != seedIdx)
            indices.push_back(i);
    }

    // Sort by distance from the isolated item
    std::sort(indices.begin(), indices.end(),
        [&](int a, int b)
        {
            return distances[seedIdx][a] < distances[seedIdx][b];
        });

    // Build output matrix
    Eigen::MatrixXf result(n, X.cols());

    result.row(0) = X.row(seedIdx);

    std::cout << "Final reordered sequence:\n";
    std::cout << seedIdx << " ";

    for (int i = 0; i < static_cast<int>(indices.size()); ++i)
    {
        result.row(i + 1) = X.row(indices[i]);
        std::cout << indices[i] << " ";
        ind[i+1] = indices[i];
    }

    std::cout << "\n\n";
    std::cout << ind.size() << std::endl;

    return result;
}

void run_autoencoder_finder()
{
    parseCommon(numberOfThreads,verbose);

    Eigen::MatrixXf X = load_bin(inp_path1, ref_amount, findim, filedim);
    Eigen::MatrixXf big = load_bin(inp_path2, input_amount, findim, filedim);


    auto distances = computePairwiseDistances(X);

    std::vector<int> ind(10, 0);

    auto X_sorted = reorderFromMostIsolated(X, distances, ind);

    PointCloudMatcher matcher(X_sorted, big);

    std::vector<int> bestIdxs = matcher.runMatcherSmall();



    std::vector<uint8_t> mask(input_amount, 0);

    for (int i = 0; i < ref_amount; ++i) {
        mask[bestIdxs[i]] = 1;
    }

    std::ofstream maskOfs(outputFname, std::ios::binary);
        
    if (maskOfs) {
        maskOfs.write(reinterpret_cast<const char*>(mask.data()), mask.size());
        maskOfs.close();
        disp(MSG_INFO, "Wrote %d streamlines: %s", bestIdxs.size(), outputFname.c_str());
    } else {
        disp(MSG_ERROR, "Failed to open mask output file: %s", outputFname.c_str());
    }

    if(input_vtk != "" && input_vtk_out != "") {
        std::cout << "writing input"<< std::endl;
        TractogramReader reader(input_vtk, true);
        NIBR::Tractogram filteredTract(10);
        for(size_t i = 0; i < bestIdxs.size(); ++i){
            auto thisStreamline = reader.getStreamline(bestIdxs[i]);
            std::cout << bestIdxs[i] << " ";
            filteredTract[i] = thisStreamline;
        }
        std::cout << "\n\n";

        TractogramWriter writer(input_vtk_out);
        writer.open();
        writer.writeBatch(filteredTract);
        writer.close();
    }

    if(ref_vtk != "" && ref_vtk_out != "") {
        std::cout << "writing ref" << std::endl;
        TractogramReader reader(ref_vtk, true);
        NIBR::Tractogram filteredTract(10);
        for(size_t i = 0; i < ind.size(); ++i){
            auto thisStreamline = reader.getStreamline(ind[i]);
            std::cout << ind[i] << " ";
            filteredTract[i] = thisStreamline;
        }
        std::cout << "\n\n";
        TractogramWriter writer(ref_vtk_out);
        writer.open();
        writer.writeBatch(filteredTract);
        writer.close();
    }

}
  
  
void autoencoder_finder(CLI::App* app) 
{  
    app->description("Finds the streamlines given as input 1 in input 2");

    app->add_option("<ref_bin>",    inp_path1,           "Ref")
        ->required();

    app->add_option("<input_bin>",    inp_path2,           "input")
        ->required();
      
    app->add_option("<ref_amount>",    ref_amount,           "How many streamlines in ref")
        ->required();
    
    app->add_option("<input_amount>",    input_amount,           "How many streamlines in input")
        ->required();

    app->add_option("<input_filedim>",    filedim,           "How many values per streamline in the file")
        ->required();
    
    app->add_option("<input_findim>",    findim,           "How many values to read from the file per streamline")
        ->required();
    
    app->add_option("<output_file>", outputFname, "Output .bin filename.")
        ->required();

    app->add_option("--input_vtk", input_vtk, "");

    app->add_option("--ref_vtk", ref_vtk, "");

    app->add_option("--input_vtk_out", input_vtk_out, "");

    app->add_option("--ref_vtk_out", ref_vtk_out, "");

    app->callback(run_autoencoder_finder);
} 
