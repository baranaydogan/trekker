#include "cmd.h"
#include "image/image_morphological.h"
#include "image/image_operators.h"

using namespace NIBR;

namespace CMDARGS_IMAGE_MATH {
    std::string inp_image;
    std::string out_image;

    std::vector<std::string> op;

    std::string dataType    = "";
    int  connectivity       = 6;
    bool ignoreZeros        = false;
    bool ignoreNans         = true;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_IMAGE_MATH;

static bool parseNumber(const std::string& text, double& val)
{
    try {
        std::size_t end = 0;
        val = std::stod(text,&end);
        if (end == text.size()) return true;
    } catch (const std::exception&) { }

    disp(MSG_ERROR,"%s is neither a number nor an existing image.", text.c_str());
    return false;
}

// Computes with the type T, and converts the values to the output type when the image is written
template <typename T>
static void compute(NIBR::DATATYPE type)
{

    const std::string name = op[0];

    NIBR::CONN3D conn = (connectivity == 6) ? NIBR::CONN6 : (connectivity == 18) ? NIBR::CONN18 : NIBR::CONN27;

    // Read the arguments of the operator. These are either one image or numbers.
    const bool hasImage = (op.size() == 2) && NIBR::existsFile(op[1]) && (name != "pow");
    double args[2] = {0,0};

    if (!hasImage) {
        for (std::size_t n = 1; n < op.size(); n++) if (!parseNumber(op[n],args[n-1])) return;
    }

    if ((op.size() == 3) && !(args[0] <= args[1])) {
        disp(MSG_ERROR,"Minimum value can't be larger than the maximum value.");
        return;
    }

    NIBR::Image<T> img(inp_image);
    if (!img.headerIsRead) return;

    if (((name == "dilate") || (name == "erode") || (name == "conn")) && (img.numel != img.voxCnt)) {
        disp(MSG_ERROR,"\"%s\" is only available for 3 dimensional images.", name.c_str());
        return;
    }

    if (!img.read()) return;

    if (hasImage) {

        NIBR::Image<T> arg(op[1]);

        if (!arg.headerIsRead) return;

        if (!imgCheckDimensionMatch(img,arg)) {
            disp(MSG_ERROR,"Images must have the same dimensions.");
            return;
        }

        if (!arg.read()) return;

        if      (name == "add")  imgAdd (img,arg);
        else if (name == "sub")  imgSub (img,arg);
        else if (name == "mult") imgMult(img,arg);
        else if (name == "div")  imgDiv (img,arg);

    }
    else if (name == "add")             imgAdd (img,args[0]);
    else if (name == "sub")             imgSub (img,args[0]);
    else if (name == "mult")            imgMult(img,args[0]);
    else if (name == "div")             imgDiv (img,args[0]);
    else if (name == "pow")             imgPow (img,args[0]);
    else if (name == "abs")             imgAbs (img);
    else if (name == "sqrt")            imgSqrt(img);
    else if (name == "dilate")          imgDilate(img,conn);
    else if (name == "erode")           imgErode (img,conn);
    else if (name == "thresh")          imgThresh(img,float(args[0]),float(args[1]));
    else if (name == "clamp")           imgClamp (img,float(args[0]),float(args[1]));
    else if (name == "rescaleToRange")  imgRescaleToRange(img,args[0],args[1],ignoreZeros);
    else if (name == "stats_min_max") {
        auto [minVal,maxVal] = imgMinMax(&img,ignoreZeros,ignoreNans);
        std::cout << std::setprecision(9) << minVal << std::endl << maxVal << std::endl;
        return;
    }
    else if (name == "conn") {
        auto components = imgConnectedComponents(img,conn);
        disp(MSG_INFO,"Found %d components.", int(std::get<1>(components).size()) - 1); // The first one is the background
        writeImageAs(std::get<0>(components),type,out_image);
        return;
    }
    else {
        NIBR::Image<T> out;
        if (name == "norm") imgNorm(out,img);
        else                imgNormalize(out,img);
        out.spaceUnit = img.spaceUnit;
        writeImageAs(out,type,out_image);
        return;
    }

    writeImageAs(img,type,out_image);

}

void run_image_math()
{

    parseCommon(numberOfThreads,verbose);

    // Operators and their number of arguments
    const std::map<std::string,std::size_t> operators = {
        {"add",1}, {"sub",1}, {"mult",1}, {"div",1}, {"pow",1},
        {"abs",0}, {"sqrt",0}, {"norm",0}, {"normalize",0}, {"dilate",0}, {"erode",0}, {"conn",0}, {"stats_min_max",0},
        {"thresh",2}, {"clamp",2}, {"rescaleToRange",2}
    };

    const std::string name = op[0];

    auto it = operators.find(name);

    if (it == operators.end()) {
        disp(MSG_ERROR,"Unknown operator: %s", name.c_str());
        return;
    }

    if (op.size() != it->second + 1) {
        disp(MSG_ERROR,"\"%s\" needs %d argument(s), but %d are given.", name.c_str(), int(it->second), int(op.size()) - 1);
        return;
    }

    if ((connectivity != 6) && (connectivity != 18) && (connectivity != 27)) {
        disp(MSG_ERROR,"Connectivity has to be either 6, 18 or 27.");
        return;
    }

    if (name != "stats_min_max") {
        if (out_image.empty()) {
            disp(MSG_ERROR,"Please use the --output option to specify the output image.");
            return;
        }
        // Inputs are completely read before the output is written. So, it is fine if they are the same.
        if (!ensureIMG(out_image)) return;
        if (!parseForceOutput(out_image,force)) return;
    }

    NIBR::Image<float> header;
    NIBR::DATATYPE     type;
    if (!readImageHeader(header,inp_image,type)) return;

    const NIBR::DATATYPE inpType = type;

    // Values of these are not integers
    if (((name == "sqrt") || (name == "norm") || (name == "normalize")) && isIntegerType(type)) type = FLOAT32_DT;
    if (name == "conn") type = INT32_DT;

    if (!parseImageType(dataType,type)) return;

    if (needsLongDouble(inpType) || needsLongDouble(type)) compute<long double>(type);
    else                                                   compute<double>(type);

}

void image_math(CLI::App* app)
{

    app->description("applies a mathematical operator on an image");

    setInfo(app,"Operators that work with an image or a number are: add, sub, mult, div. The images must have the same dimensions.\n\nOperators that work with a number are: pow.\n\nOperators that don't have any arguments are:\n  abs, sqrt\n  norm          : length of the vector in each voxel of a 4 dimensional image\n  normalize     : makes the length of the vector in each voxel 1\n  dilate, erode : morphological operators\n  conn          : labels the connected components\n  stats_min_max : displays the minimum and the maximum values. There is no output image.\n\nOperators that work with a minimum and a maximum value are:\n  thresh         : 1 for values that are within the range, 0 for others\n  clamp          : limits the values to the range\n  rescaleToRange : linearly scales the values to the range\n\nExample: trekker image math input.nii.gz thresh 0.2 1 -o output.nii.gz");

    app->add_option("<input_image>",         inp_image,          "Input image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<operator>",            op,                 "One of the following operators: add <val/img>, sub <val/img>, mult <val/img>, div <val/img>, pow <val>, abs, sqrt, norm, normalize, dilate, erode, conn, stats_min_max, thresh <min max>, clamp <min max>, rescaleToRange <min max>")
        ->required();

    app->add_option("--output, -o",          out_image,          "Output image (.nii, .nii.gz). Required for all operators except stats_min_max.");

    app->add_option("--dataType, -d",        dataType,           "Output datatype. Options are: UINT8, INT8, UINT16, INT16, UINT32, INT32, UINT64, INT64, FLOAT32, FLOAT64, FLOAT128. Default is INT32 for conn, and the datatype of the input for others. If the input has integers, then the default for sqrt, norm and normalize is FLOAT32. Values are rounded for integer types.");

    app->add_option("--connectivity, -c",    connectivity,       "Type of 3D connectivity for dilate, erode and conn. Options are: 6, 18, 27. Default=6");

    app->add_flag("--ignorezeros",           ignoreZeros,        "Ignores zeros for stats_min_max and rescaleToRange");

    app->add_flag("--ignorenans",            ignoreNans,         "Ignores nan values for stats_min_max. This is the default. Use --ignorenans=false to disable it.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_image_math);

}
