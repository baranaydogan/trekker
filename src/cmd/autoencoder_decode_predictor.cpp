#include "cmd.h"
#include "autoencoder_helper.h"
#include "dMRI/tractography/autoencoder/predictor.h"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/io/tractogramWriter.h"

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

namespace CMDARGS_AUTOENCODER_DECODE_PREDICTOR {

    std::string  inp_path;
    std::string  out_path;

    std::tuple<std::string, int, int, int, std::string> model_spec("", 0, 0, 0, ""); // moduleFile, inpDim, latDim, finDim, dType

    int   batchSize         = 512;
    bool  useCPU            = false;
    bool  skip              = false;
    bool  tck               = false;
    float resampleStepSize  = 0.0;
    
    int   numberOfThreads   =  0;
    std::string verbose     = "info";
    bool  force             = false;
    size_t amount = 0;
    std::string predictor_model = "";
    bool check_acc              = true;

}

using namespace CMDARGS_AUTOENCODER_DECODE_PREDICTOR; 
 
void run_autoencoder_decode_predictor()
{ 

    StreamlineAutoencoderDefinition modelDef;
    modelDef.moduleFile = std::get<0>(model_spec);
    modelDef.inpDim     = std::get<1>(model_spec);
    modelDef.latDim     = std::get<2>(model_spec);
    modelDef.finDim     = std::get<3>(model_spec);
    modelDef.dType      = to_dType(std::get<4>(model_spec));
    modelDef.aeType     = (modelDef.finDim == 0) ? ModelType::SAE_1D : ModelType::SAE_FINSR;
    modelDef.distScaler = 1.0;

    std::cout << "opening tract" << std::endl;
    TractogramReader reader(inp_path, false);

    std::cout << "getting obj" << std::endl;
    auto tract = reader.getTractogram();

    std::cout << "copying obj" << std::endl;
    auto reversed = tract;

    std::cout << "reversing obj" << std::endl;
    for (auto& line : reversed) {
        std::reverse(line.begin(), line.end());
    }

    StreamlineAutoencoder model = StreamlineAutoencoder(modelDef, useCPU);

    auto latent = model.encode<float>(tract);

    std::vector<std::vector<float>> actualSumProd(latent.size());

    std::cout << "starting sum prod" << std::endl;

    for(size_t i = 0; i < latent.size(); ++i) {
        float sum = latent[i][std::get<3>(model_spec)] + latent[i][std::get<3>(model_spec) + 1];
        float prod = latent[i][std::get<3>(model_spec)] * latent[i][std::get<3>(model_spec) + 1];
        actualSumProd[i].push_back(sum);
        actualSumProd[i].push_back(prod);
    }

    std::vector<std::vector<float>> latentNoLast2;
    latentNoLast2.reserve(latent.size());

    for (const auto& row : latent) {
        latentNoLast2.emplace_back(row.begin(), row.end() - 2);
    }

    std::cout << "starting predict sum prod" << std::endl;

    auto predictedSumProd = predict_sum_and_product(predictor_model, latentNoLast2, modelDef.latDim-modelDef.finDim);


    double sumsum = 0.0;
    double prodsum = 0.0;
    size_t count = 0;

    for (size_t i = 0; i < actualSumProd.size(); ++i) {
        double sumdiff = static_cast<double>(actualSumProd[i][0]) - predictedSumProd[i][0];
        double proddiff = static_cast<double>(actualSumProd[i][1]) - predictedSumProd[i][1];
        sumsum += sumdiff * sumdiff;
        prodsum += proddiff * proddiff;
        ++count;
    }

    std::cout << "sum sum: " << sumsum << " | sum sum avg: " << sumsum / count << std::endl;
    std::cout << "prod sum: " << prodsum << " | prod sum avg: " << prodsum / count << std::endl;
    

    float mean_sum = 0.0f;
    float mean_prod = 0.0f;

    for (size_t i = 0; i < actualSumProd.size(); ++i) {
        mean_sum += actualSumProd[i][0];
        mean_prod += actualSumProd[i][1];
    }
        

    mean_sum /= static_cast<float>(actualSumProd.size());
    mean_prod /= static_cast<float>(actualSumProd.size());

    float ss_res_sum = 0.0f;
    float ss_tot_sum = 0.0f;
    float ss_res_prod = 0.0f;
    float ss_tot_prod = 0.0f;

    for (size_t i = 0; i < actualSumProd.size(); ++i)
    {
        float error_sum = actualSumProd[i][0] - predictedSumProd[i][0];
        float deviation_sum = actualSumProd[i][0] - mean_sum;

        ss_res_sum += error_sum * error_sum;
        ss_tot_sum += deviation_sum * deviation_sum;

        float error_prod = actualSumProd[i][1] - predictedSumProd[i][1];
        float deviation_prod = actualSumProd[i][1] - mean_prod;

        ss_res_prod += error_prod * error_prod;
        ss_tot_prod += deviation_prod * deviation_prod;
    }

    std::cout << "ss_res_sum: " << ss_res_sum << std::endl;
    std::cout << "ss_tot_sum: " << ss_tot_sum << std::endl;
    std::cout << "ss_res_prod: " << ss_res_prod << std::endl;
    std::cout << "ss_tot_prod: " << ss_tot_prod << std::endl;

    std::cout << "R^2 sum: " << 1.0f - ss_res_sum / ss_tot_sum << std::endl;
    std::cout << "R^2 prod: " << 1.0f - ss_res_prod / ss_tot_prod << std::endl;



    /*
    std::cout << "encoding normal" << std::endl;
    auto latent = model.encode<float>(tract);
    std::cout << "encoding fliiped" << std::endl;
    auto latent_flipped = model.encode<float>(reversed);

    std::cout << "printing obj" << std::endl;
    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        for(size_t j = 0; j < latent[i].size(); ++j){
            std::cout << latent[i][j] << "\t\t";
        }
        std::cout << std::endl;
        for(size_t j = 0; j < latent_flipped[i].size(); ++j){
            std::cout << latent_flipped[i][j] << "\t\t";
        }
        std::cout << std::endl;
        std::cout << "-------------------------------" << std::endl;

    }

    const size_t N = std::min(latent.size(), latent_flipped.size());

    float geometry_sum = 0.0f;
    float direction_sum = 0.0f;

    float geometry_max = 0.0f;
    float direction_max = 0.0f;

    float norm_sum = 0.0f;
    float norm_max_error = 0.0f;

    for (size_t i = 0; i < N; ++i)
    {
        if (latent[i].size() != 18 || latent_flipped[i].size() != 18)
            continue;

        // First 16 dimensions should be identical
        float geometry_error = 0.0f;

        for (int j = 0; j < 16; ++j)
        {
            float diff = latent[i][j] - latent_flipped[i][j];
            geometry_error += diff * diff;
        }

        geometry_error = std::sqrt(geometry_error);

        // Last 2 dimensions should be negatives
        float d0 = latent[i][16] + latent_flipped[i][16];
        float d1 = latent[i][17] + latent_flipped[i][17];

        float direction_error =
            std::sqrt(d0 * d0 + d1 * d1);

        // Check unit-circle constraint
        float x = latent[i][16];
        float y = latent[i][17];

        float norm = std::sqrt(x * x + y * y);
        float norm_error = std::abs(norm - 1.0f);

        geometry_sum += geometry_error;
        direction_sum += direction_error;

        geometry_max = std::max(geometry_max, geometry_error);
        direction_max = std::max(direction_max, direction_error);

        norm_sum += norm;
        norm_max_error = std::max(norm_max_error, norm_error);
    }

    if (N == 0)
        return;

    std::cout << "Geometry error:"
              << " mean=" << geometry_sum / N
              << " max=" << geometry_max
              << "\n";

    std::cout << "Direction error:"
              << " mean=" << direction_sum / N
              << " max=" << direction_max
              << "\n";

    std::cout << "Direction norm:"
              << " mean=" << norm_sum / N
              << " max error=" << norm_max_error
              << "\n";

    return;


    



    */
    /*

    std::vector<std::vector<float>> input_orig = load_bin_vec(inp_path, amount, modelDef.finDim+2, (modelDef.finDim+2));

    std::vector<std::vector<float>> input_negate = load_bin_vec_negate(inp_path, amount, modelDef.finDim, (modelDef.finDim+2));


    

    auto nakki_orig = model.decode(input_orig);
    auto nakki_negate = model.decode(input_negate);


    writeTractogram(out_path+"_orig.vtk", nakki_orig);
    writeTractogram(out_path+"_negate.vtk", nakki_negate);

    return;
    */

    /*
    std::vector<std::vector<float>> input = load_bin_vec(inp_path, amount, modelDef.finDim, (modelDef.finDim+2));

    std::vector<std::vector<float>> input_full = load_bin_vec(inp_path, amount, modelDef.finDim+2, (modelDef.finDim+2));

    predict_missing_latents(predictor_model, input, modelDef.latDim-modelDef.finDim);

    if(check_acc) {
        double total_acc = 0.0;
        for(size_t i = 0; i < input.size(); ++i)
        {
            std::vector<float> this_pred = input[i];
            std::vector<float> this_real = input_full[i];
            float pred_sq = this_pred[16] * this_pred[16] + this_pred[17] * this_pred[17];
            float real_sq = this_real[16] * this_real[16] + this_real[17] * this_real[17];

            float diff_sq = (real_sq - pred_sq) * (real_sq - pred_sq);
            total_acc += diff_sq;

            if(this_real[16] > this_real[17]) {
                if(this_pred[16] < this_pred[17]) {
                    float this_pred_temp = this_pred[16];
                    input[i][16] = this_pred[17];
                    input[i][17] = this_pred_temp;
                }
            } else {
                if(this_pred[16] > this_pred[17]) {
                    float this_pred_temp = this_pred[16];
                    input[i][16] = this_pred[17];
                    input[i][17] = this_pred_temp;
                }
            }

        }
        std::cout << "total_acc = " << sqrt(total_acc/input.size()) << std::endl;
    }

    */

    //StreamlineAutoencoder model = StreamlineAutoencoder(modelDef, useCPU);

    //auto nakki = model.decode(input);

    //writeTractogram(out_path, nakki);


       
}          
    
     
void autoencoder_decode_predictor(CLI::App* app)   
{ 

    app->formatter(std::make_shared<CustomHelpFormatter>());

    app->description("decodes latent space representations and output a tractogram");

    app->add_option("<input>",               inp_path,           "Input path. Either latent space representations of streamlines (.bin) or a folder containing laten representations.")
        ->required();
     
    app->add_option("<output>",              out_path,           "Output path. Either a tractogram file (.vtk,.tck) or a folder.")
        ->required();

    app->add_option("--pred", predictor_model, "Path to predictor model .pt file.");
    app->add_option("--amount", amount, "amount of streamlines");

    app->add_option("--resampleStepSize,-r", resampleStepSize,   "Resample step size. If no value is provided, no resampling is done, and the output streamlines will have the number of points determined by the model.");

    app->add_option("--model,-m",            model_spec,         "Input model, specified with the path to the Torch script file, followed by the input dimensions, latent space dimensions, FINSR dimensions and data type (float or double). E.g. /model/test_model.pt 256 64 0 float");
    
    app->add_flag("--skip, -s",              skip,               "Skip if the output exists.");
    app->add_flag("--tck, -t",               tck,                "Write .tck files instead of the default .vtk");

    app->add_option("--batchSize, -b",       batchSize,          "Batch size. Default: 512.");
    app->add_flag("--useCPU, -c",            useCPU,             "Use only CPU without checking any available GPUs.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quite\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_autoencoder_decode_predictor);  
     
}

                       