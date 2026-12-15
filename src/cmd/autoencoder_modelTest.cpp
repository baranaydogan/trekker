#include "cmd.h"
#include "dMRI/tractography/autoencoder/predictor.h"
#include "dMRI/tractography/io/tractogramWriter.h"
#include <algorithm>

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

namespace CMDARGS_AUTOENCODER_MODELTEST {

    std::string  inp_path;
    
    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    int  batchSize          = 512;
    bool useCPU             = false;
    
    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
    bool showGraphs         = false;
    bool noDecode           = false;
    std::string predictor   = "";
}

using namespace CMDARGS_AUTOENCODER_MODELTEST;

Eigen::VectorXd vectorToEigen(const std::vector<double>& v) {
    return Eigen::VectorXd::Map(v.data(), v.size());
}

// Function to calculate the Pearson correlation coefficient
double correlation_coefficient(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() != y.size() || x.empty()) {
        throw std::invalid_argument("Vectors must be of same size and non-empty");
    }

    Eigen::VectorXd X = vectorToEigen(x);
    Eigen::VectorXd Y = vectorToEigen(y);

    double mean_X = X.mean();
    double mean_Y = Y.mean();

    Eigen::VectorXd X_centered = X.array() - mean_X;
    Eigen::VectorXd Y_centered = Y.array() - mean_Y;

    double covariance = (X_centered.dot(Y_centered)) / (X.size() - 1);  // Using (N-1) for sample covariance
    double stddev_X = std::sqrt(X_centered.squaredNorm() / (X.size() - 1));
    double stddev_Y = std::sqrt(Y_centered.squaredNorm() / (Y.size() - 1));

    if (stddev_X == 0 || stddev_Y == 0) return 0; // Avoid division by zero
    
    return covariance / (stddev_X * stddev_Y);
}

template <typename T>
std::vector<double> flattenAndRemoveNAN(const std::vector<std::vector<T>>& matrix) {
    std::vector<double> out;
    for (const auto& row : matrix) {
        for (const auto& val : row) {
            if (!std::isnan(static_cast<double>(val))) {
                out.push_back(static_cast<double>(val));
            }
        }
    }
    return out;
}

template <typename T>
std::vector<std::vector<double>> to_double_vector(const std::vector<std::vector<T>>& v) {
    std::vector<std::vector<double>> result;
    result.reserve(v.size());
    for (const auto& row : v) {
        std::vector<double> new_row;
        new_row.reserve(row.size());
        for (const T& val : row) {
            new_row.push_back(static_cast<double>(val));
        }
        result.push_back(std::move(new_row));
    }
    return result;
}

#ifdef _HAS_MATPLOTLIB_

#include <Python.h>

std::string vectorToPythonList(const std::vector<double>& v) {
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < v.size(); ++i) {
        oss << v[i];
        if (i + 1 < v.size()) oss << ",";
    }
    oss << "]";
    return oss.str();
}

void plotScatter(const std::vector<double>& x,
                 const std::vector<double>& y,
                 const std::string& xlabel,
                 const std::string& ylabel,
                 const std::string& title)
{
    // Initialize Python if not already done
    if (!Py_IsInitialized())
        Py_Initialize();

    // Build Python code that creates a figure and draws it WITHOUT blocking
    std::ostringstream code;
    code << "import matplotlib.pyplot as plt\n"
         << "import numpy as np\n"
         << "plt.ion()\n"  // interactive mode on
         << "x = np.array(" << vectorToPythonList(x) << ")\n"
         << "y = np.array(" << vectorToPythonList(y) << ")\n"
         << "fig = plt.figure(figsize=(12, 8))\n"
         << "ax = fig.add_subplot(1,1,1)\n"
         << "ax.scatter(x, y, s=20)\n"
         << "ax.set_xlabel('" << xlabel << "')\n"
         << "ax.set_ylabel('" << ylabel << "')\n"
         << "ax.set_title('" << title << "')\n"
         << "ax.grid(True)\n"
         << "fig.canvas.draw()\n"
         << "plt.pause(0.001)\n"; // allow GUI event loop to process and show the figure

    PyRun_SimpleString(code.str().c_str());
}

void plotDistancesSideBySide(const std::vector<double>& hau,
                             const std::vector<double>& mdf,
                             const std::vector<double>& enc1,
                             const std::vector<double>& enc2,
                             const std::vector<double>& edh,
                             const std::vector<double>& edm)
{
    // create all figures non-blocking
    plotScatter(hau, enc1, "Hausdorff distance", "1-sided Euc. dist in latent space",
        "Hausdorff vs. 1-sided Euc. in Latent, r=" + to_string_with_precision(correlation_coefficient(hau, enc1), 6));

    plotScatter(mdf, enc1, "MDF distance", "1-sided Euc. dist in latent space",
        "MDF vs. 1-sided Euc. in Latent, r=" + to_string_with_precision(correlation_coefficient(mdf, enc1), 6));

    plotScatter(hau, mdf, "Hausdorff distance", "MDF distance",
        "Hausdorff vs. MDF, r=" + to_string_with_precision(correlation_coefficient(hau, mdf), 6));

    plotScatter(enc1, enc2, "1-sided Euc. dist in latent space", "2-sided Euc. dist in latent space",
        "1-sided vs. 2-sided Euc. in Latent, r=" + to_string_with_precision(correlation_coefficient(enc1, enc2), 6));

    //std::cout << edh << std::endl;
    //std::cout << "--------" << std::endl;
    //std::cout << edm << std::endl;

    //std::cout << *std::max_element(edh.begin(), edh.end()) << std::endl;
    //std::cout << *std::max_element(edm.begin(), edm.end()) << std::endl;
    
    plotScatter(edh, edm, "Hausdorff distance between input and reconstructed", "MDF distance between input and reconstructed",
        "Auto-encoder error, hau=" + to_string_with_precision(vectorToEigen(edh).mean(), 4) + " mm, mdf=" + to_string_with_precision(vectorToEigen(edm).mean(), 4) + " mm");

    // Now call blocking show() once so all figures are visible simultaneously.
    // This call blocks until all matplotlib windows are closed by the user.
    if (!Py_IsInitialized())
        Py_Initialize();

    const char* show_code =
        "import matplotlib.pyplot as plt\n"
        "plt.ioff()\n"   // optional: turn interactive mode off before blocking show
        "plt.show()\n";

    PyRun_SimpleString(show_code);
}

#endif

void run_autoencoder_modelTest()
{

    parseCommon(numberOfThreads,verbose);

    bool isValid = ensureVTKorTCK(inp_path);

    if (!isValid) {
        disp(MSG_ERROR,"Unknown tractogram type");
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

    // Prepare tractogram
    NIBR::TractogramReader tractogram(inp_path, false);

    if(!tractogram.isReady()){
        disp(MSG_ERROR, "Failed opening tractogram.");
        return;
    }

    NIBR::Tractogram tracObj = tractogram.getTractogram();
    
    // Original input streamline
    NIBR::StreamlineBatch  streamlines = resampleTractogram_withStepCount(tracObj, modelDef.inpDim);

    disp(MSG_DETAIL,"Resampled streamlines for %d points.", modelDef.inpDim);

    // Latent space representations
    std::vector<std::vector<double>> enc_streamlines;

    // Decoded streamlines from the latent space representations
    NIBR::StreamlineBatch  dec_streamlines;

    

    auto run_test_with_type = [&](auto type_placeholder) {
        using T = decltype(type_placeholder);
        std::vector<std::vector<T>> latentNoLast2;
        auto lat_streamlines = model.encode<T>(streamlines,batchSize);      // Encode streamlines in latent space
        if(!noDecode){
            if(predictor == "")
                dec_streamlines      = model.decode<T>(lat_streamlines, batchSize); // Decode the encoded streamlines
            else{
                
                latentNoLast2.reserve(tractogram.getNumberOfStreamlines());
                for (const auto& row : lat_streamlines) {
                    latentNoLast2.emplace_back(row.begin(), row.end() - 2);
                }
                NIBR::predict_missing_latents(predictor, latentNoLast2, 2);
                dec_streamlines      = model.decode<T>(latentNoLast2, batchSize);
            }
        }
            
        else
            dec_streamlines      = streamlines;
        if(predictor == "")
            enc_streamlines      = to_double_vector<T>(lat_streamlines);        // Convert latent space representation to double type for analysis
        else
            enc_streamlines      = to_double_vector<T>(latentNoLast2);;
            // disp(MSG_INFO,"Encoding completed.");
    };
     
    // Dispatch to the generic lambda with the correct type
    if (model.getDType() == torch::kFloat)       { run_test_with_type(float{});   } 
    else if (model.getDType() == torch::kDouble) { run_test_with_type(double{});  } 
    else if (model.getDType() == torch::kHalf)   { run_test_with_type(at::Half{});} 
    else { disp(MSG_ERROR, "Unsupported data type for modelTest: %s", c10::toString(model.getDType())); }

    int real_lat_dim = model.getFinDim() > 0 ? model.getFinDim() : model.getLatDim();

    writeTractogram("modelTest_dec.vtk", dec_streamlines);

    // Define one-sided and two-sided distance functions in the latent space
    auto getOneSidedEncodedDistance = [&](size_t idx1, size_t idx2) -> double {
        double sum1 = 0;
        double sum2 = 0;
        for (int i = 0; i < model.getLatDim(); i++) {
            double d1 = (enc_streamlines[idx1][i] - enc_streamlines[idx2][i]);
            double d2 = (enc_streamlines[idx1][i] - enc_streamlines[idx2][i+model.getLatDim()]);
            sum1   += d1 * d1;
            sum2   += d2 * d2;
        }

        return std::min(std::sqrt(sum2), std::sqrt(sum1));
    };

    auto getOneSidedEncodedDistance_newgen = [&](size_t idx1, size_t idx2) -> double {
        double sum1 = 0;
        double sum2 = 0;
        for (int i = 0; i < real_lat_dim; i++) {
            double d1 = (enc_streamlines[idx1][i] - enc_streamlines[idx2][i]);
            double d2 = (enc_streamlines[idx1][i] - enc_streamlines[idx2][real_lat_dim-i-1]);
            sum1   += d1 * d1;
            sum2   += d2 * d2;
        }

        return std::min(std::sqrt(sum2), std::sqrt(sum1));
    };

    auto getTwoSidedEncodedDistance = [&](size_t idx1, size_t idx2) -> double {
        double sum1 = 0;
        double sum2 = 0;
        double sum3 = 0;
        double sum4 = 0;
        for (int i = 0; i < model.getLatDim(); i++) {
            double d1 = (enc_streamlines[idx1][i]                   - enc_streamlines[idx2][i]);
            double d2 = (enc_streamlines[idx1][i]                   - enc_streamlines[idx2][i+model.getLatDim()]);
            double d3 = (enc_streamlines[idx1][i+model.getLatDim()] - enc_streamlines[idx2][i]);
            double d4 = (enc_streamlines[idx1][i+model.getLatDim()] - enc_streamlines[idx2][i+model.getLatDim()]);
            sum1     += d1 * d1;
            sum2     += d2 * d2;
            sum3     += d3 * d3;
            sum4     += d4 * d4;
        }

        return std::min(std::sqrt(sum4), std::min(std::sqrt(sum3), std::min(std::sqrt(sum2), std::sqrt(sum1))));
    };

    // Compute pair-wise distances
    std::vector<std::vector<double>> enc_dist1        (streamlines.size(), std::vector<double>(streamlines.size(),NAN));
    std::vector<std::vector<double>> enc_dist2        (streamlines.size(), std::vector<double>(streamlines.size(),NAN));
    std::vector<std::vector<double>> hau_dist         (streamlines.size(), std::vector<double>(streamlines.size(),NAN));
    std::vector<std::vector<double>> mdf_dist         (streamlines.size(), std::vector<double>(streamlines.size(),NAN));

    std::vector<double> enc_dec_hau_dist (streamlines.size());
    std::vector<double> enc_dec_mdf_dist (streamlines.size());


    auto getDistances = [&](NIBR::MT::TASK task) -> void {
        for (size_t i = 0; i < task.no; i++) {
            enc_dist1[task.no][i]           = model.getFinDim() > 0 ? getOneSidedEncodedDistance_newgen(task.no, i) : getOneSidedEncodedDistance(task.no, i);
            enc_dist2[task.no][i]           = model.getFinDim() > 0 ? -1 : getTwoSidedEncodedDistance(task.no, i);
            hau_dist[task.no][i]            = getHausdorffDistance(streamlines[task.no], streamlines[i]);
            mdf_dist[task.no][i]            = getMDFDistance(streamlines[task.no], streamlines[i]);
        }
        enc_dec_hau_dist[task.no] = getHausdorffDistance(streamlines[task.no], dec_streamlines[task.no]);
        enc_dec_mdf_dist[task.no] = getMDFDistance(streamlines[task.no], dec_streamlines[task.no]);
    };
    NIBR::MT::MTRUN(streamlines.size(), "Computing pair-wise distances", getDistances);

    auto enc1 = flattenAndRemoveNAN(enc_dist1);
    auto enc2 = flattenAndRemoveNAN(enc_dist2);
    auto hau  = flattenAndRemoveNAN(hau_dist );
    auto mdf  = flattenAndRemoveNAN(mdf_dist );

    auto edh  = enc_dec_hau_dist;
    auto edm  = enc_dec_mdf_dist;  

    std::ofstream enc1_file(std::to_string(modelDef.latDim) + "_enc1.txt");
    std::ofstream mdf_file(std::to_string(modelDef.latDim) + "_mdf.txt");
    std::ofstream edh_file(std::to_string(modelDef.latDim) + "_edh.txt");
    std::ofstream edm_file(std::to_string(modelDef.latDim) + "_edm.txt");

    for (double x : enc1) {
        enc1_file << x << '\n';
    }
    enc1_file.close();

    for (double x : mdf) {
        mdf_file << x << '\n';
    }
    mdf_file.close();

    for (double x : edh) {
        edh_file << x << '\n';
    }
    edh_file.close();

    for (double x : edm) {
        edm_file << x << '\n';
    }
    edm_file.close();

    //edh.push_back(20.25);
    //edm.push_back(8.82);
    
    
    disp(MSG_INFO,"");
    disp(MSG_INFO,"Pearson correlation coefficients:");
    disp(MSG_INFO,"Hausdorff and (one-sided) Euc. distance in latent space: %.6f", correlation_coefficient(hau,enc1 ));
    disp(MSG_INFO,"MDF and (one-sided) Euc. distance in latent space:       %.6f", correlation_coefficient(mdf,enc1 ));
    disp(MSG_INFO,"Hausdorff and MDF:                                       %.6f", correlation_coefficient(hau,mdf  ));
    
    if(model.getFinDim()==0)
        disp(MSG_INFO,"One-sided and two-sided Euc. distance in latent space:   %.6f", correlation_coefficient(enc1,enc2));
    else
        disp(MSG_INFO,"One-sided and two-sided Euc. distance in latent space:   Not used with new gen models");

    disp(MSG_INFO,"");
    disp(MSG_INFO,"Auto-encoder error");
    disp(MSG_INFO,"Mean Hausdorff distance between input and reconstructed: %.6f mm", vectorToEigen(edh).mean());
    disp(MSG_INFO,"Mean MDF distance between input and reconstructed:       %.6f mm", vectorToEigen(edm).mean());


    Eigen::VectorXd eigen_enc1 = vectorToEigen(enc1);
    Eigen::VectorXd eigen_hau  = vectorToEigen(hau);
    Eigen::VectorXd eigen_mdf  = vectorToEigen(mdf);

    double scale_hau = (eigen_enc1.array() * eigen_hau.array()).sum() / eigen_enc1.squaredNorm();
    double scale_mdf = (eigen_enc1.array() * eigen_mdf.array()).sum() / eigen_enc1.squaredNorm();

    disp(MSG_INFO,"");
    disp(MSG_INFO,"Distance scaling factor to match Hausdorff distance:     %.6f", scale_hau);
    disp(MSG_INFO,"Distance scaling factor to match MDF distance:           %.6f", scale_mdf);

    disp(MSG_INFO,"");

    #ifdef _HAS_MATPLOTLIB_
    if(showGraphs)
        plotDistancesSideBySide(hau, mdf, enc1, enc2, edh, edm);
    #endif

    return;

}
  
  
void autoencoder_modelTest(CLI::App* app) 
{  
    app->description("tests how well a model encodes a tractogram");

    app->add_option("<input_tractogram>",    inp_path,           "Input tractogram (.vtk, .tck)")
        ->required();

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float")
        ->required();

    app->add_flag("--showGraphs, -g", showGraphs, "Enable matplotlib graphs. Requires python matplotlib.");

    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->add_flag("--noDecode", noDecode, "Don't decode.");

    app->add_option("--predictor", predictor, "predictor model");

    app->callback(run_autoencoder_modelTest);
} 
