#include "base/fileOperations.h"
#include "base/verbose.h"
#include "cmd.h"
#include "conf/CLI11.hpp"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/tractogram.h"
#include "dMRI/tractography/utility/streamline_operators.h"
#include "math/pointCloud.h"
#include "math/pointCloud_transformations.h"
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

namespace CMDARGS_AUTOENCODER_MATCHER {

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
    std::string matrix_type = "rigid";

    bool shuffle_l2         = false;
    int stopIterStreak      = std::numeric_limits<int>::max();
    int iterAmount          = 500;
    int sampleSize          = 30;
    float distanceThreshold = 0.01;
    int knnk                = 10;
    int icpIters            = 1;
    std::string outputFname = "";

    std::string vtk1        = "";
    std::string vtk2        = "";

    size_t refStreamlineId  = 42;
    std::string outputTransform = "";

    std::string matrixBinary = "";
    bool skipWorseICP = false;

    std::string outputColoredFilename = "";
    bool guessInitialTranslation = false;

    size_t stopAtInliers = std::numeric_limits<size_t>::max();

    bool useExactThresh = false;

    std::string matchingType = "distance";

    std::vector<size_t> eigenValuesToUse;

}

using namespace CMDARGS_AUTOENCODER_MATCHER;


Eigen::MatrixXf vectorToEigenMatrix(const std::vector<std::vector<float>> &vec) {
    size_t rows = vec.size();
    size_t cols = vec[0].size();
    Eigen::MatrixXf mat(rows, cols);
    for (size_t i = 0; i < rows; ++i) {
        for (size_t j = 0; j < cols; ++j) {
            mat(i, j) = vec[i][j];
        }
    }
    return mat;
}

Eigen::MatrixXf load_bin(const std::string& path, int rows, int realSize, int cols){

    if (realSize > cols)
        throw std::invalid_argument("finDim cannot be larger than fileDim");

    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Failed to open " + path);

    

    std::vector<float> full_buffer(rows * cols);
    file.read(reinterpret_cast<char*>(full_buffer.data()),
            rows * cols * sizeof(float));

    std::vector<float> sliced_buffer;
    sliced_buffer.reserve((rows * realSize));
    for(int i = 0; i < rows * cols; i += cols) {
        for (int j = 0; j < realSize; ++j)
            sliced_buffer.push_back(full_buffer[i + j]);
    }

    Eigen::MatrixXf mat(rows, realSize);
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < realSize; ++c)
            mat(r, c) = sliced_buffer[r * realSize + c];

    return mat;
}

void writeMatrixXfToDisk(const std::string &fname, Eigen::MatrixXf &matrix) {
    std::ofstream out(fname, std::ios::binary);

    if (!out) {
        disp(MSG_ERROR, "Failed to open output file for writing the transformation matrix.");
        return;
    }

    int rows = matrix.rows();
    int cols = matrix.cols();
    out.write(reinterpret_cast<char*>(&rows), sizeof(int));
    out.write(reinterpret_cast<char*>(&cols), sizeof(int));

    for (int i = 0; i < rows; ++i) {
        out.write(reinterpret_cast<const char*>(matrix.row(i).data()),
                  cols * sizeof(float));
    }

    out.close();
}

template <typename T>
void writeVectorToTxt(const std::string &fname, std::vector<T> &vector) {
    std::ofstream out(fname);
    if (!out) {
        disp(MSG_ERROR, "Error opening text file for writing");
        return;
    }
    for (int v : vector) {
        out << v << '\n';
    }

    out.close();
}

Eigen::MatrixXf loadMatrixXfFromDisk(const std::string& fname) {
    std::ifstream in(fname, std::ios::binary);

    if (!in) {
        disp(MSG_ERROR, "Failed to open matrix file for reading.");
        return Eigen::MatrixXf::Zero(1,1);
    }

    int rows, cols;
    in.read(reinterpret_cast<char*>(&rows), sizeof(int));
    in.read(reinterpret_cast<char*>(&cols), sizeof(int));

    Eigen::MatrixXf mat(rows, cols);

    for (int i = 0; i < rows; ++i) {
        in.read(reinterpret_cast<char*>(mat.row(i).data()),
                cols * sizeof(float));
    }

    in.close();
    return mat;
}

void run_autoencoder_matcher()
{

    parseCommon(numberOfThreads,verbose);

    
    

    std::vector<int> pointcloudMatchesIdx;
    std::vector<float> pointCloudMatchesDist;
    Eigen::MatrixXf pointCloudTotalTransformation;

    if(matrixBinary != "") {
        auto transformationMatrix = loadMatrixXfFromDisk(matrixBinary);
        Eigen::MatrixXf input = load_bin(inp_path1, amount, findim, filedim);
        Eigen::MatrixXf reference = load_bin(inp_path2, amount, findim, filedim);
        PointCloudMatcher matcher(input, reference);

        NIBR::ND_Transformation transform;
        transform = transform.fromHomogeneous(transformationMatrix);
        Eigen::MatrixXf transformedInput = transform.apply(input);

        pointcloudMatchesIdx.resize(input.rows());
        pointCloudMatchesDist.resize(input.rows());

        matcher.getBestIndicesMatchingReference(transformedInput, pointcloudMatchesIdx, pointCloudMatchesDist);
    } else {

        Eigen::MatrixXf input = load_bin(inp_path1, amount, findim, filedim);
        Eigen::MatrixXf reference = load_bin(inp_path2, amount, findim, filedim);
        
        PointCloudMatcher::MatchStreamlineOpts theseOpts;
        theseOpts.maxIters = iterAmount;
        theseOpts.thresh = distanceThreshold;
        theseOpts.icpIters = icpIters;
        theseOpts.skipWorseICP = skipWorseICP;
        theseOpts.knnk = knnk;
        theseOpts.stopAtInliers = std::min(amount, stopAtInliers);
        theseOpts.useExactThresh = useExactThresh;
        theseOpts.matchingType = matchingType;
        theseOpts.guessInitialTranslation = guessInitialTranslation;
        theseOpts.eigenValuesToUse = eigenValuesToUse;
        theseOpts.matrixType = matrix_type;

        PointCloudMatcher matcher(input, reference, theseOpts);
        auto streamlines_matches_tuple = matcher.runMatcher();

        bool foundTransform = std::get<0>(streamlines_matches_tuple);
        if(!foundTransform)
            return;

        
        pointcloudMatchesIdx = std::get<1>(streamlines_matches_tuple);
        pointCloudMatchesDist = std::get<2>(streamlines_matches_tuple);
        pointCloudTotalTransformation = std::get<3>(streamlines_matches_tuple);


        std::ofstream out_idx(outputFname);
        if (!out_idx) {
            disp(MSG_ERROR, "Error opening idx file for writing");
            return;
        }
        for (int v : pointcloudMatchesIdx) {
            out_idx << v << '\n';
        }
        out_idx.close();
    }

    if(outputTransform != "") {
        writeMatrixXfToDisk(outputTransform, pointCloudTotalTransformation);
    }


    // Coloring
    if(vtk1 != "" && vtk2 != "") {

        NIBR::TractogramReader trac1(vtk1, false); //input
        NIBR::TractogramReader trac2(vtk2, false); //ref

        size_t slineamount_ref = trac2.getNumberOfStreamlines();
        size_t slineamount_inp = trac1.getNumberOfStreamlines();

        size_t slineamount = std::min(slineamount_inp, slineamount_ref);
        
        if(slineamount_inp != slineamount_ref)
            NIBR::disp(MSG_WARN, "Tractograms do not have the same amount of streamlines.");


        NIBR::Tractogram outputTrac1 = trac1.getTractogram();
        NIBR::Tractogram outputTrac2 = trac2.getTractogram();


        NIBR::Streamline refStreamline = outputTrac2[refStreamlineId];
        std::vector<float> distances;
        distances.push_back(0.0f);

        for(size_t i = 1; i < slineamount; ++i) {
            auto thisStreamline = outputTrac2[i];
            auto thisDist = NIBR::getHausdorffDistance(refStreamline, thisStreamline);
            distances.push_back(thisDist);
        }

        float** colors_f_1 = new float*[slineamount];
        float** colors_f_2 = new float*[slineamount];
        std::vector<Point3D> colors;
        std::vector<Point3D> colors_match;

        for(size_t i = 0; i < slineamount; ++i) {
            colors.push_back({30.0f*distances[i], 0.0f, 0.0f});
            colors_match.push_back({0.0f, 0.0f, 0.0f});
        }

        for(size_t i = 0; i < slineamount; ++i) {
            colors_match[i] = {30.0f*distances[pointcloudMatchesIdx[i]], 0.0f, 0.0f};
        }

        for (std::size_t l = 0; l < colors.size(); l++) {
            colors_f_1[l]    = new float[3];
            colors_f_1[l][0] = colors[l][0];
            colors_f_1[l][1] = colors[l][1];
            colors_f_1[l][2] = colors[l][2];
        }

        for (std::size_t l = 0; l < colors_match.size(); l++) {
            colors_f_2[l]    = new float[3];
            colors_f_2[l][0] = colors_match[l][0];
            colors_f_2[l][1] = colors_match[l][1];
            colors_f_2[l][2] = colors_match[l][2];
        }

        TractogramField streamlineColors1;
        streamlineColors1.owner      = STREAMLINE_OWNER;
        streamlineColors1.name       = "MATCH";
        streamlineColors1.datatype   = FLOAT32_DT;
        streamlineColors1.dimension  = 3;
        streamlineColors1.data       = reinterpret_cast<void*>(colors_f_1);

        TractogramField streamlineColors2;
        streamlineColors2.owner      = STREAMLINE_OWNER;
        streamlineColors2.name       = "MATCH";
        streamlineColors2.datatype   = FLOAT32_DT;
        streamlineColors2.dimension  = 3;
        streamlineColors2.data       = reinterpret_cast<void*>(colors_f_2);

        std::vector<NIBR::TractogramField> ref_fields;
        ref_fields.push_back(streamlineColors1);

        std::vector<NIBR::TractogramField> inp_fields;
        inp_fields.push_back(streamlineColors2);

        std::string outputFileName = "";

        if(matrixBinary == "" && outputColoredFilename == "") {
            outputFileName = "colored_" + std::to_string(icpIters) + "_" + std::to_string(iterAmount) + "_" + std::to_string(knnk) + "_" + std::to_string(distanceThreshold);
        } else if(outputColoredFilename != "") {
            outputFileName = removeFileExtension(outputColoredFilename);
        } else if(matrixBinary != "" && outputColoredFilename == "") {
            std::filesystem::path p(matrixBinary);
            outputFileName = "transformed_by_" + p.stem().string();
        }

        

        disp(MSG_INFO, "Writing colored output tractograms.");
        writeTractogram(outputFileName+"_reference.vtk", outputTrac2, ref_fields);
        writeTractogram(outputFileName+"_input.vtk", outputTrac1, inp_fields);

    }

    return;
}
  
  
void autoencoder_matcher(CLI::App* app) 
{  
    app->description("Finds a transformation matrix to transfrom the input encoded tractogram to the reference tractogram.");

    app->add_option("<input_bin1>",    inp_path1,           "Input latent tractogram.")
        ->required();

    app->add_option("<input_bin2>",    inp_path2,           "Reference latent tractogram.")
        ->required();

    app->add_option("<input_amount>",    amount,           "Amount of streamlines")
        ->required();

    app->add_option("<input_filedim>",    filedim,           "How many values per streamline in the file")
        ->required();
    
    app->add_option("<input_findim>",    findim,           "How many values to read from the file per streamline")
        ->required();
    
    app->add_option("<output_file>", outputFname, "Output txt filename.")
        ->required();

    
    app->add_flag("--guessInitialTranslation", guessInitialTranslation, "Guess the initial translation before trying to compute the full transformation.");
    app->add_option("--type", matrix_type, "Either rigid or affine. Default rigid.");
    app->add_option("--stopIter", stopIterStreak, "Stops iterating if results haven't improved after this many iterations. Default max int.");
    app->add_option("--iter", iterAmount, "Amount of iteration loops to do. Default 500.");
    app->add_option("--sampleAmount", sampleSize, "Amount of samples used per iteration. Default 30.");
    app->add_option("--distanceThreshold", distanceThreshold, "Threshold to consider lines as being the same. Default 0.01.");
    app->add_option("--knnk", knnk, "How many neighbors are used for the distance spectra. Default 10.");
    app->add_option("--icp", icpIters, "How many icp iterations. Default 1.");
    app->add_flag("--skipWorseICP", skipWorseICP, "Only apply ICP transforms if the amount of inliers is better. Default false.");
    app->add_option("--stopAtInliers", stopAtInliers, "Stops the ICP loop after finding this many inliers. Default streamline amount.");
    app->add_flag("--useExactThresh", useExactThresh, "Don't normalize the threshhold value use it as it is provided. Default false.");
    app->add_option("--matchingType", matchingType, "Either distance or eigen. Default distance");
    app->add_option("--eigenValues", eigenValuesToUse, "Which eigen values to use for the spectrum. Comma separated list of positive integers eg. 1,3,5,7. Max value is the same as knnk.")
        ->delimiter(',')
        ->check(CLI::PositiveNumber);

    app->add_option("--outputTransform", outputTransform, "Write a binary file of the final transform to disk.");
    app->add_option("--vtk1", vtk1, "Vtk file of the input tractogram. Used for coloring.");
    app->add_option("--vtk2", vtk2, "Vtk file of the reference tractogram. Used for coloring.");
    app->add_option("--refStreamline", refStreamlineId, "Streamline id which is used as the reference in coloring. Default 42.");
    app->add_option("--outputColoredFilename", outputColoredFilename, "Custom output name to the colored output tractograms. If not provided name will be generated from other variables.");
    
    app->add_option("--matrix_binary", matrixBinary, "Use a transform from a binary file instead of computing it.");
    
    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");
    app->callback(run_autoencoder_matcher);
} 
