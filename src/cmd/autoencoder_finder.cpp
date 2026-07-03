#include "base/dataTypeHandler.h"
#include "base/fileOperations.h"
#include "base/verbose.h"
#include "cmd.h"
#include "conf/CLI11.hpp"
#include "dMRI/tractography/io/tractogramField.h"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/io/tractogramWriter.h"
#include "dMRI/tractography/tractogram.h"
#include "dMRI/tractography/utility/streamline_operators.h"
#include "math/pointCloud.h"
#include "math/pointCloud_transformations.h"
#include <chrono>
#include <limits>
#include <numeric>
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
    bool skipSort               = false;
    int addFields               = 0;
    bool affineBool             = false;
    int iters                   = 10;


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
    ind[0] = seedIdx;

    for (int i = 0; i < static_cast<int>(indices.size()); ++i)
    {
        result.row(i + 1) = X.row(indices[i]);
        ind[i+1] = indices[i];
    }

    return result;
}

void run_autoencoder_finder()
{
    parseCommon(numberOfThreads,verbose);

    Eigen::MatrixXf small = load_bin(inp_path1, ref_amount, findim, filedim);
    Eigen::MatrixXf big = load_bin(inp_path2, input_amount, findim, filedim);

    Eigen::MatrixXf X_sorted;
    std::vector<int> refSortedIdx(ref_amount);
    std::iota(refSortedIdx.begin(), refSortedIdx.end(), 0);
    

    if(!skipSort) {
        auto distances = computePairwiseDistances(small);

        for(size_t i = 0; i < small.rows(); ++i) {
            Eigen::RowVectorXf this_row = small.row(i);
            float totalDist = 0.0f;
            for(size_t j = 0; j < small.rows(); ++j) {
                float dist = (small.row(i) - small.row(j)).norm();
                totalDist += dist;
            }
            std::cout << i << ": " << totalDist << std::endl;
        }

        X_sorted = reorderFromMostIsolated(small, distances, refSortedIdx);
    } else {
        X_sorted = small.eval();
    }
    PointCloudMatcher::MatchStreamlineOpts theseOpts;
    theseOpts.matchingType = "rigid";
    theseOpts.icpIters = iters;
    if(affineBool)
        theseOpts.matchingType = "affine";

    PointCloudMatcher matcher(X_sorted, big, theseOpts);

    std::vector<int> bestIdxs = matcher.runMatcherSmallCombined();



    std::vector<uint8_t> mask(input_amount, 0);

    for (int i = 0; i < ref_amount; ++i) {
        mask[bestIdxs[i]] = 1;
    }

    //Write mask
    if(outputFname != "") {
        std::ofstream maskOfs(outputFname, std::ios::binary);
        
        if (maskOfs) {
            maskOfs.write(reinterpret_cast<const char*>(mask.data()), mask.size());
            maskOfs.close();
            disp(MSG_INFO, "Wrote %d streamlines: %s", bestIdxs.size(), outputFname.c_str());
        } else {
            disp(MSG_ERROR, "Failed to open mask output file: %s", outputFname.c_str());
        }
    }


    std::vector<TractogramField> fields(ref_amount);
    bool fieldsSuccesful = false;
    if(addFields > 0) {
        if(ref_amount % addFields == 0) {

            float** bundleIds = new float*[ref_amount];

            std::vector<int> bundleIdsVec;
            for(int i = 0; i < ref_amount; ++i) {
                bundleIdsVec.push_back(i / addFields + 1);
            }

            for (std::size_t l = 0; l < bundleIdsVec.size(); l++) {
                bundleIds[l]    = new float[1];
                bundleIds[l][0] = bundleIdsVec[l];
            }

            TractogramField bundleField;
            bundleField.owner     = NIBR::STREAMLINE_OWNER;
            bundleField.name      = "BUNDLEID";
            bundleField.datatype  = NIBR::INT32_DT;
            bundleField.dimension = 1;
            bundleField.data      = reinterpret_cast<void*>(bundleIds);

            fields.push_back(bundleField);
            fieldsSuccesful = true;

        } else {
            disp(MSG_ERROR, "%d (ref_amount) isn't divisible by %d (addFields). Skipping fields", ref_amount, addFields);
        }
    }
    

    //Write ordered input
    if(input_vtk != "" && input_vtk_out != "") {
        disp(MSG_DEBUG, "Writing ordered input.");
        TractogramReader reader(input_vtk, true);
        NIBR::Tractogram filteredTract(ref_amount);
        for(size_t i = 0; i < bestIdxs.size(); ++i){
            auto thisStreamline = reader.getStreamline(bestIdxs[i]);
            std::cout << bestIdxs[i] << " ";
            filteredTract[i] = thisStreamline;
        }
        std::cout << "\n\n";
        if(fieldsSuccesful) {
            std::cout << "starting write" << std::endl;
            writeTractogram(input_vtk_out, filteredTract, fields);
            std::cout << "wrote succesfyully" << std::endl;
        } else {
            writeTractogram(input_vtk_out, filteredTract);
        }
            
        disp(MSG_DEBUG, "Finished writing ordered input.");
    }

    //Write ordered ref
    if(ref_vtk != "" && ref_vtk_out != "") {
        disp(MSG_DEBUG, "Writing ordered reference.");
        TractogramReader reader(ref_vtk, true);
        NIBR::Tractogram filteredTract(ref_amount);
        for(size_t i = 0; i < refSortedIdx.size(); ++i){
            auto thisStreamline = reader.getStreamline(refSortedIdx[i]);
            filteredTract[i] = thisStreamline;
        }
        if(fieldsSuccesful) {
            writeTractogram(ref_vtk_out, filteredTract, fields);
        } else {
            writeTractogram(input_vtk_out, filteredTract);
        }
            
        disp(MSG_DEBUG, "Finished writing ordered reference.");
    }

}
  
  
void autoencoder_finder(CLI::App* app) 
{  
    app->description("Finds the streamlines given as input 1 in input 2");

    app->add_option("<ref_bin>",    inp_path1,           "Reference encoded streamlines. Should have fewer streamlines than the input.")
        ->required();

    app->add_option("<input_bin>",    inp_path2,           "The encoded tractogram where you want to find the streamlines of the reference.")
        ->required();
      
    app->add_option("<ref_amount>",    ref_amount,           "How many streamlines in reference")
        ->required();
    
    app->add_option("<input_amount>",    input_amount,           "How many streamlines in input")
        ->required();

    app->add_option("<input_filedim>",    filedim,           "How many values per streamline in the file")
        ->required();
    
    app->add_option("<input_findim>",    findim,           "How many values to read from the file per streamline")
        ->required();
    
    app->add_option("--output_file, -o", outputFname, "Output .bin filename for writing the mask.");

    app->add_option("--ref_vtk", ref_vtk, "Vtk file of the reference. Used for writing the matched streamlines in order. Needs --ref_vtk_out for the output file.");
    app->add_option("--ref_vtk_out", ref_vtk_out, "File to write the ordered streamlines to. Needs --ref_vtk.");

    app->add_option("--input_vtk", input_vtk, "Vtk file of the input. Used for writing the matched streamlines in order. Needs --input_vtk_out for the output file.");
    app->add_option("--input_vtk_out", input_vtk_out, "File to write the ordered streamlines to. Needs --input_vtk.");

    app->add_flag("--skipSort", skipSort, "Skip sorting the reference before applying the finder.");
    app->add_option("--addFields", addFields, "Add fields to output vtk files. Input the number of streamlines per field.");
    app->add_option("--iters", iters, "amount of icp iters");

    app->add_flag("--affine", affineBool, "If using full transform then use affine translation. Uses rigid transform by default.");


    app->callback(run_autoencoder_finder);
} 
