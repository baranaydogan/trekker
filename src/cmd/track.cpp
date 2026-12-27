#include "cmd.h"
#include "report/writeReport.h"
#include <functional>
#include <fstream>
#include <sstream>

using namespace NIBR;

namespace CMDARGS_TRACK
{
    // Tracking options. Those with the std::string type can be a number, an image, both, i.e. "number,image", or a list of two or three numbers
    std::string              alg                     = "";
    std::vector<std::string> fod;
    std::string              orderOfDirections       = "XYZ";
    bool                     dontDiscretizeFod       = false;
    std::string              stepSize                = "0";
    std::string              minRadiusOfCurvature    = "0";
    std::string              minDataSupport          = "-1";
    std::string              dataSupportExponent     = "1";
    int                      runTimeLimit            = 0;
    int                      idleTimeLimit           = 0;

    // Sampling options
    std::string maxEstInterval          = "0";
    std::string initMaxEstTrials        = "0";
    std::string propMaxEstTrials        = "0";
    std::string maxSamplingPerStep      = "0";
    bool        useBestAtInit           = false;
    bool        useLegacySampling       = false;
    int         samplingQuality         = 0;

    // Probe options
    std::string probeLength             = "0";
    std::string probeRadius             = "0";
    std::string probeCount              = "0";
    std::string probeQuality            = "0";
    float       ignoreWeakLinks         = 0;

    // Pathway options
    std::vector<std::string> pathway; 
    float       minlength               = 0;
    float       maxlength               = FLT_MAX;
    bool        oneSided                = false;
    bool        stopAtMax               = false;
    bool        inOrder                 = false;
    bool        skipSeed                = false;
    bool        useFastInsideTest       = false;
    // bool        allowEdgeSeeds          = false;

    // HARP options
    std::string harp_fname               = "";
    std::string harp_keep                = "plausible";

    // Tracking options (available when HARP segmentation is used)
    bool intracortical                   = false;
    bool cranial                         = false;
    bool subcortical_deadend             = false;
    bool abnormality_deadend             = false;

    // Seeding options
    std::vector<std::string> seedInp;
    std::vector<std::vector<std::string>> discardSeedInp; // One region, with its options, for each use of --discard_seed
    CLI::Option* seedTrials_option;
    int          seedTrials             = 1;
    CLI::Option* seedCount_option;
    int          seedCount              = 0;
    CLI::Option* seedDensity_option;
    float        seedDensity            = 0;

    std::vector<std::string> seed_surf_faceDensity;
    std::vector<std::string> seed_surf_vertDensity;
    std::string              seed_surf_fieldDensity = "";

    CLI::Option* seed_surf_useSurfNorm_option;
    bool         seed_surf_useSurfNorm      = false;
    CLI::Option* seed_surf_dontSeedInside_option;

    // Superpeaks options
    std::string superpeaks_fname         = "";
    std::string superbias_fname          = "";

    // Output options
    std::string out_fname;
    std::string writeStepSize       = "0";
    bool        ascii               = false;
    bool        saveSeedIndexField  = false;

    // General options
    int numberOfThreads     =  0;
    bool useCuda            = false;
    bool writeHtml          = false;
    std::string verbose     = "info";
    bool force              = false;
    
}

using namespace CMDARGS_TRACK;

// Parameters that can change in space
struct SpatialParam {
    std::string                      name;
    std::string&                     value;
    std::string                      defaultValue;
    float                            minVal;
    bool                             zeroIsValid;
    std::function<void(NIBR::Trekker&, const std::string&)> set;
};

static const std::vector<SpatialParam> spatialParams = {
    {"stepSize",             stepSize,             stepSize,             0, false, [](NIBR::Trekker& t, const std::string& v){t.stepSize(v);}},
    {"writeStepSize",        writeStepSize,        writeStepSize,        0, false, [](NIBR::Trekker& t, const std::string& v){t.writeStepSize(v);}},
    {"minRadiusOfCurvature", minRadiusOfCurvature, minRadiusOfCurvature, 0, false, [](NIBR::Trekker& t, const std::string& v){t.minRadiusOfCurvature(v);}},
    {"minDataSupport",       minDataSupport,       minDataSupport,       0, true,  [](NIBR::Trekker& t, const std::string& v){t.minDataSupport(v);}},
    {"dataSupportExponent",  dataSupportExponent,  dataSupportExponent,  0, true,  [](NIBR::Trekker& t, const std::string& v){t.dataSupportExponent(v);}},
    {"maxEstInterval",       maxEstInterval,       maxEstInterval,       1, false, [](NIBR::Trekker& t, const std::string& v){t.maxEstInterval(v);}},
    {"initMaxEstTrials",     initMaxEstTrials,     initMaxEstTrials,     1, false, [](NIBR::Trekker& t, const std::string& v){t.initMaxEstTrials(v);}},
    {"propMaxEstTrials",     propMaxEstTrials,     propMaxEstTrials,     1, false, [](NIBR::Trekker& t, const std::string& v){t.propMaxEstTrials(v);}},
    {"maxSamplingPerStep",   maxSamplingPerStep,   maxSamplingPerStep,   1, false, [](NIBR::Trekker& t, const std::string& v){t.maxSamplingPerStep(v);}},
    {"probeLength",          probeLength,          probeLength,          0, false, [](NIBR::Trekker& t, const std::string& v){t.probeLength(v);}},
    {"probeRadius",          probeRadius,          probeRadius,          0, true,  [](NIBR::Trekker& t, const std::string& v){t.probeRadius(v);}},
    {"probeCount",           probeCount,           probeCount,           1, false, [](NIBR::Trekker& t, const std::string& v){t.probeCount(v);}},
    {"probeQuality",         probeQuality,         probeQuality,         2, false, [](NIBR::Trekker& t, const std::string& v){t.probeQuality(v);}}
};

// Returns the numbers if the parameter is a list of two or three numbers. Otherwise, returns an empty list.
static std::vector<double> getSuperValues(const std::string& param)
{
    std::vector<double> out;
    for (const auto& val : CLI::detail::split(param,',')) {
        double d;
        if (!CLI::detail::lexical_cast(val,d) || !std::isfinite(d)) return {};
        out.push_back(d);
    }
    return (out.size() > 1) ? out : std::vector<double>();
}

// Parameters can have several numbers, e.g. --minDataSupport 0.001 0.01. These are joined with commas before the command line is parsed.
// Otherwise, file names that come after a parameter, e.g. --stepSize 0.1 FOD.nii.gz, would also be used as its values.
std::vector<std::string> joinTrackValues(const std::vector<std::string>& args)
{
    if ((args.size() < 2) || (args[1] != "track")) return args;

    auto isNum = [](const std::string& val)->bool {
        double d;
        return CLI::detail::lexical_cast(val,d);
    };

    std::vector<std::string> out;

    for (size_t n = 0; n < args.size(); n++) {

        out.push_back(args[n]);

        std::string first;
        for (const auto& param : spatialParams) {
            const std::string option = "--" + param.name;
            if ( (args[n] == option) || ((args[n] == "-w") && (param.name == "writeStepSize")) ) {
                if (n+1 < args.size()) {
                    first = args[++n];
                    out.push_back(first);
                }
                break;
            }
            if (args[n].rfind(option + "=",0) == 0) {
                first = args[n].substr(option.size()+1);
                break;
            }
        }

        if (!first.empty() && isNum(first)) {
            while ((n+1 < args.size()) && isNum(args[n+1])) out.back() += "," + args[++n];
        }

    }

    return out;
}

// Returns the image part of a parameter that can be a number, an image, or "number,image"
static std::string getParamImg(const std::string& param)
{
    if (!getSuperValues(param).empty()) return "";
    auto comma = param.find(',');
    if (comma != std::string::npos) return param.substr(comma+1);
    return std::isnan(NIBR::isNumber(param)) ? param : "";
}

// Checks a parameter that can be a number, an image, "number,image", or a list of two or three numbers. Numbers are rewritten without an exponent, e.g. 1e-3 becomes 0.001, as expected by nibrary.
static std::string checkImgParam(std::string& param, bool isInt)
{
    auto toNumber = [&](std::string& val)->bool {
        double d;
        int    i;
        if (isInt) {
            if (!CLI::detail::lexical_cast(val,i)) return false;
            val = std::to_string(i);
        } else {
            if (!CLI::detail::lexical_cast(val,d) || !std::isfinite(d)) return false;
            val = to_string_with_precision(d,12);
        }
        return true;
    };

    auto        comma = param.find(',');
    std::string first = param.substr(0,comma);

    if ((comma == std::string::npos) && toNumber(first)) {
        param = first;
        return "";
    }

    if (!getSuperValues(param).empty()) {
        std::string joined;
        auto vals = CLI::detail::split(param,',');
        if (vals.size() > 3) return "At most three numbers can be used: " + param;
        for (auto& val : vals) {
            if (!toNumber(val)) return "Values must be integers: " + param;
            joined += (joined.empty() ? "" : ",") + val;
        }
        param = joined;
        return "";
    }

    std::string img = (comma == std::string::npos) ? param : param.substr(comma+1);

    if ((comma != std::string::npos) && !toNumber(first)) return "The value before the comma is not " + std::string(isInt ? "an integer: " : "a number: ") + param;
    if (img.find(',') != std::string::npos)               return "Only a single image can be used, and its name can't include a comma: " + param;
    if (!existsFile(img))                                 return "Value is neither " + std::string(isInt ? "an integer" : "a number") + " nor an existing image: " + img;

    if (comma != std::string::npos) param = first + "," + img;

    return "";
}

void run_track()
{

    parseCommon(numberOfThreads,verbose);

    std::vector<std::string> inp_files = {harp_fname, seed_surf_fieldDensity, superpeaks_fname, superbias_fname};
    for (const auto& list : {fod, pathway, seedInp, seed_surf_faceDensity, seed_surf_vertDensity}) inp_files.insert(inp_files.end(), list.begin(), list.end());
    for (const auto& list : discardSeedInp) inp_files.insert(inp_files.end(), list.begin(), list.end());

    for (const auto& param : spatialParams) {
        std::string img = getParamImg(param.value);
        if (img != "") inp_files.push_back(img);
    }

    // Parameters with two or three values. The last two are at the cortex and next to deep white matter.
    for (const auto& param : spatialParams) {
        const auto vals = getSuperValues(param.value);
        if (vals.empty()) continue;

        if (superbias_fname == "") {
            disp(MSG_ERROR, "Several values for --%s require --superpeaks and --superbias", param.name.c_str());
            return;
        }

        for (size_t n = vals.size()-2; n < vals.size(); n++) {
            if ((vals[n] < param.minVal) || ((vals[n] == 0) && !param.zeroIsValid)) {
                disp(MSG_ERROR, "Value of --%s is too small: %g", param.name.c_str(), vals[n]);
                return;
            }
        }
    }

    const bool useHarp = (harp_fname != "");

    if (useHarp && !NIBR::Harp().setClassesToKeep(harp_keep)) return; // Checked here to give the error before the long preparations

    if (!parseForceOutput(out_fname,force,inp_files)) return;

    const std::string report_fname = replaceFileExtension(out_fname, ".html");
    if (writeHtml && !parseForceOutput(report_fname,force,inp_files)) return;

    if(!ensureNoTrk(out_fname)) return;
    std::string out_ext = getFileExtension(out_fname);

    if (saveSeedIndexField) {
        if (ascii)                  {disp(MSG_ERROR, "saveSeedIndexField is available only for binary vtk output"); return;}
        if (!ensureVTK(out_fname))  {disp(MSG_ERROR, "saveSeedIndexField is available only for binary vtk output"); return;}
    }

    // =======================
    // TREKKER
    std::unique_ptr<NIBR::Trekker> trekker;
    // =======================

    // =======================
    // ALGORITHM
    if ((alg == "") || (alg == "ptt")) {
        trekker = std::make_unique<NIBR::Trekker>(alg);
        trekker->numberOfThreads(numberOfThreads);
        if (!trekker->useCuda(useCuda)) return;
        trekker->runTimeLimit(runTimeLimit*60);
        trekker->idleTimeLimit(idleTimeLimit*60);
    } else {
        disp(MSG_ERROR, "Unknown algoritm");
        return;
    }

    if (fod.size()==1) {
        trekker->fod(fod[0]);
    } else if (fod.size()==3) {
        trekker->fod(fod[0]);
        trekker->fodSphere(fod[1]);
        if (fod[2]=="sym")        trekker->fodIsSym(true);
        else if (fod[2]=="asym")  trekker->fodIsSym(false);
        else {
            disp(MSG_ERROR, "Unknown option %s", fod[2].c_str());
            return;
        }
    } else {
        disp(MSG_ERROR, "FOD definition is incorrect");
        return;
    }

    NIBR::convertOrderOfDirections(orderOfDirections);
    trekker->orderOfDirections(orderOfDirections);
    trekker->fodDiscretization(!dontDiscretizeFod);

    for (const auto& param : spatialParams) {
        const auto vals = getSuperValues(param.value);
        if (vals.empty()) {
            param.set(*trekker, param.value);
        } else {
            param.set(*trekker, (vals.size() == 3) ? param.value.substr(0,param.value.find(',')) : param.defaultValue);
            if (!trekker->superParam(param.name, vals[vals.size()-2], vals[vals.size()-1])) return;
        }
    }

    trekker->useBestAtInit(useBestAtInit);
    trekker->useLegacySampling(useLegacySampling);
    trekker->samplingQuality(samplingQuality);

    trekker->ignoreWeakLinks(ignoreWeakLinks);

    trekker->superpeaks(superpeaks_fname);
    trekker->superbias(superbias_fname);
    // =======================

    // Must be set before the surfaces are prepared
    if (!trekker->pathway_fastInsideTest(useFastInsideTest)) return;

    // =======================
    // HARP
    if (useHarp) {
        disp(MSG_INFO, "Preparing HARP");

        int options = 0;
        if (intracortical)       options |= TRACK_INTRACORTICAL;
        if (cranial)             options |= TRACK_CRANIAL;
        if (subcortical_deadend) options |= TRACK_SUBCORTICAL_DEADEND;
        if (abnormality_deadend) options |= TRACK_ABNORMALITY_DEADEND;

        if (!trekker->pathway_harp(harp_fname, options)) return;    // Seeds, and where streamlines stop
        if (!trekker->harp(harp_fname, harp_keep))       return;    // Discards the implausible streamlines

        if (!seed_surf_faceDensity.empty())   disp(MSG_WARN,"--seed_surf_faceDensity is ignored when --harp is used.");
        if (!seed_surf_vertDensity.empty())   disp(MSG_WARN,"--seed_surf_vertDensity is ignored when --harp is used.");
        if (!seed_surf_fieldDensity.empty())  disp(MSG_WARN,"--seed_surf_fieldDensity is ignored when --harp is used.");
        if (*seed_surf_useSurfNorm_option)    disp(MSG_WARN,"--seed_surf_useSurfNorm is ignored when --harp is used.");
        if (!seedInp.empty())                 disp(MSG_WARN,"--seed is ignored when --harp is used.");
    }
    // =======================


    // =======================
    // SEED
    if (!seed_surf_faceDensity.empty()) {

        if ((seed_surf_faceDensity.size()!=2)){
            disp(MSG_ERROR,"seed_surf_faceDensity expects 2 arguments: file name and data type. Acceptable types are \"int\", \"float\" or \"ascii\". E.g. \"--seed_surf_faceDensity density int\"");
            return;
        }
        trekker->seed_surface_faceDensity(seed_surf_faceDensity[0]);
        trekker->seed_surface_density_fileDataType(seed_surf_faceDensity[1]);
    }

    if (!seed_surf_vertDensity.empty()) {
        if ((seed_surf_vertDensity.size()!=2)){
            disp(MSG_ERROR,"seed_surf_vertDensity expects 2 arguments: file name and data type. Acceptable types are \"int\", \"float\" or \"ascii\". E.g. \"--seed_surf_vertDensity density int\"");
            return;
        }
        trekker->seed_surface_vertDensity(seed_surf_vertDensity[0]);
        trekker->seed_surface_density_fileDataType(seed_surf_vertDensity[1]);
    }

    if (!useHarp) trekker->seed_surface_fieldDensity(seed_surf_fieldDensity);
    if (!useHarp && (*seed_surf_useSurfNorm_option))    trekker->seed_surface_useNormForDir(seed_surf_useSurfNorm);

    if (*seedCount_option)   trekker->seed_count  (seedCount  );
    if (*seedDensity_option) trekker->seed_density(seedDensity);
    if (*seedTrials_option)  trekker->seed_trials (seedTrials );

    if (!useHarp && !trekker->pathway_addSeed(seedInp)) {
        disp(MSG_ERROR, seedInp.empty() ? "Missing seed." : "Can't set the seed.");
        return;
    }
    
    std::vector<std::string> tmp;
    for (const auto& region : discardSeedInp) {
        tmp.push_back("discard_seed");
        tmp.insert(tmp.end(), region.begin(), region.end());
    }
    if (!trekker->pathway_addRule(tmp))  return;
    // =======================

    // =======================
    // PATHWAY
    if (!trekker->pathway_minLength(minlength))         return;
    if (!trekker->pathway_maxLength(maxlength))         return;
    if (!trekker->pathway_stopAtMax(stopAtMax))         return;
    if (!trekker->pathway_oneSided(oneSided))           return;
    if (!trekker->pathway_skipSeed(skipSeed))           return;
    // if (!trekker->pathway_noEdgeSeed(!allowEdgeSeeds))  return;
    if (!trekker->pathway_inOrder(inOrder))             return;
    if (!trekker->pathway_addRule(pathway))             return;
    // =======================

    // =======================
    // OTHER
    trekker->saveSeedIndex(saveSeedIndexField);
    // =======================

    // =======================
    // PREPARE TRACTOGRAM WRITER
    NIBR::TractogramWriter writer(out_fname);
    if (ascii) writer.setVTKIsAscii(true);
    // Add reference image for trx output
    if (out_ext == "trx" && !fod.empty()) {
        NIBR::Image<bool> fodRef;
        fodRef.setFilePath(fod[0]);
        fodRef.readHeader();
        writer.setTRXReference(fodRef);
    }
    if (!writer.open()) {
        disp(MSG_FATAL, "Failed to open output file: %s", out_fname.c_str());
        return;
    }
    // =======================



    // =======================
    // RUN TREKKER
    if (writeHtml) std::remove(report_fname.c_str());   // It is written again only if there are streamlines
    if (!trekker->run(&writer)) {
        disp(MSG_ERROR,"Tracking could not be started. No output is written.");
        writer.close();
        std::remove(out_fname.c_str());     // This was created above and it has no streamlines
        return;
    }
    disp(MSG_DEBUG,"Tracking finished");

    // =======================

    // =======================
    // FINALIZE OUTPUT
    disp(MSG_DEBUG,"Writing output");

    if (saveSeedIndexField) {
        std::vector<TractogramField> seedIdx;
        seedIdx.push_back(TRACKER::getSeedIndexField());
        writer.setVTKFields(seedIdx);
    }

    const bool isWritten = writer.close();
    if (!isWritten) {
        disp(MSG_ERROR, "Failed to finalize and close output file.");
    } else {
        disp(MSG_DEBUG, "Processing finished successfully.");
    }

    // =======================
    // Write the log file

    TRACKER::Logger& logger = TRACKER::getLogger();

    size_t success = logger.log_success_REACHED_MAXLENGTH_LIMIT +
                     logger.log_success_REACHED_MINDATASUPPORT_LIMIT +
                     logger.log_success_SATISFIED_PATHWAY_RULES;

    size_t discard = logger.log_discard_TOO_SHORT +
                     logger.log_discard_TOO_LONG +
                     logger.log_discard_DISCARD_ROI_REACHED +
                     logger.log_discard_REQUIRED_ROI_NOT_MET +
                     logger.log_discard_REQUIRED_ROI_ORDER_NOT_MET +
                     logger.log_discard_CANT_MEET_STOP_CONDITION +
                     logger.log_discard_ENDED_INSIDE_DISCARD_ROI +
                     logger.log_discard_REACHED_TIME_LIMIT +
                     logger.log_discard_HARP_L1 +
                     logger.log_discard_HARP_L2 +
                     logger.log_discard_HARP_L3 +
                     logger.log_discard_HARP_L4 +
                     logger.log_discard_HARP_L5 +
                     logger.log_discard_HARP_L6 +
                     logger.log_discard_HARP_L7 +
                     logger.log_discard_HARP_L8 +
                     logger.log_discard_HARP_UNKEEP;

    size_t fail = logger.log_failed_UNKNOWN_REASON +
                  logger.log_failed_BY_THE_ALGORITHM_AT_INITIALIZATION +
                  logger.log_failed_BY_THE_ALGORITHM;
    
    size_t total = success + discard + fail;

    
    std::string json_fname = replaceFileExtension(out_fname, ".json");

    disp(MSG_INFO, "Output path: %s", out_fname.c_str());
    disp(MSG_INFO, "Output log: %s",  json_fname.c_str());



    std::ofstream json_file(json_fname);
    if (json_file.is_open()) {
        json_file << "{\n";
        json_file << "  \"Trekker version\": \"" << TREKKER_EXE_STRING << "\",\n";
        json_file << "  \"Command\": \"" << TREKKER_CMD_LINE << "\",\n";

        json_file << "  \"GENERAL OPTIONS\": {\n";
        json_file << "    \"numberOfThreads\": " << numberOfThreads << ",\n";
        if (runTimeLimit == 0)
            json_file << "    \"runTimeLimit\": \"infinite\",\n";
        else
            json_file << "    \"runTimeLimit\": \"" << runTimeLimit << " min\",\n";
        
        if (idleTimeLimit == 0)
            json_file << "    \"idleTimeLimit\": \"" << DEFAULT_IDLETIMELIMIT/60 << " min\"\n"; // nibrary uses this default when the limit is not set
        else
            json_file << "    \"idleTimeLimit\": \"" << idleTimeLimit << " min\"\n";
        json_file << "  },\n";

        json_file << "  \"SEEDING OPTIONS\": {\n";
        json_file << "    \"seed_count\": "     << TRACKER::getSeed().sCount << ",\n";
        json_file << "    \"seed_density\": "   << TRACKER::getSeed().sDensity << ",\n";
        json_file << "    \"seed_trials\": "    << TRACKER::getSeed().trials << "\n";
        json_file << "  },\n";

        json_file << "  \"PTT OPTIONS\": {\n";
        json_file << "    \"algorithm\": \""            << ((alg == "" || alg == "ptt") ? "parallel transport tracker (ptt)" : alg) << "\",\n";
        json_file << "    \"fod\": \""                  << (fod.empty() ? "" : fod[0]) << "\",\n";
        json_file << "    \"fodDiscretization\": \""    << (TRACKER::getParamsPTT().fodDiscretization ? "ON" : "OFF") << "\",\n";

        // Parameters with two or three values are written as "ordinary value,value at the cortex,value next to deep white matter"
        auto getSuperText = [&](const std::string& pstr)->std::string {
            for (const auto& param : spatialParams) {
                const auto vals = getSuperValues(param.value);
                if (!vals.empty() && (pstr.find("\"" + param.name + "\"") != std::string::npos)) {
                    std::ostringstream text;
                    text << "," << vals[vals.size()-2] << "," << vals[vals.size()-1];
                    return text.str();
                }
            }
            return "";
        };

        auto writeParamF = [&](std::string pstr, Image<float>* img, float pval, int precision) {
            const std::string super = getSuperText(pstr);
            if (super != "")
                json_file << pstr << "\"" << to_string_with_precision(pval,precision) << super << "\"";
            else if (img != NULL)
                json_file << pstr << "\"" << to_string_with_precision(pval,precision) << "," << img->filePath << "\"";
            else
                json_file << pstr << to_string_with_precision(pval,precision);
        };

        auto writeParamI = [&](std::string pstr, Image<int>* img, float pval) {
            const std::string super = getSuperText(pstr);
            if (super != "")
                json_file << pstr << "\"" << pval << super << "\"";
            else if (img != NULL)
                json_file << pstr << "\"" << pval << "," << img->filePath << "\"";
            else
                json_file << pstr << pval;
        };

        auto writeOnOff = [&](std::string pstr, bool pval) {
            json_file << pstr << "\"" << (pval ? "ON" : "OFF") << "\"";
        };

        writeParamF("    \"stepSize\": ",                TRACKER::getParamsPTT().stepSize_img,                      TRACKER::getParamsPTT().stepSize_global,                4); json_file << ",\n";
        writeParamF("    \"writeStepSize\": ",           TRACKER::getParamsPTT().outputStep_img,                    TRACKER::getParamsPTT().outputStep_global,              4); json_file << ",\n";
        
        writeParamF("    \"minRadiusOfCurvature\": ",    TRACKER::getParamsPTT().minRadiusOfCurvature_img,          TRACKER::getParamsPTT().minRadiusOfCurvature_global,    4); json_file << ",\n";
        writeParamF("    \"minDataSupport\": ",          TRACKER::getParamsPTT().minDataSupport_img,                TRACKER::getParamsPTT().minDataSupport_global,          4); json_file << ",\n";
        writeParamF("    \"dataSupportExponent\": ",     TRACKER::getParamsPTT().dataSupportExponent_img,           TRACKER::getParamsPTT().dataSupportExponent_global,     4); json_file << ",\n";

        writeParamF("    \"ignoreWeakLinks\": ",         NULL,                                                      TRACKER::getParamsPTT().weakLinkThresh,                 4); json_file << ",\n";

        writeParamI("    \"maxEstInterval\": ",          TRACKER::getParamsPTT().maxEstInterval_img,                TRACKER::getParamsPTT().maxEstInterval_global); json_file << ",\n";
        writeParamI("    \"maxSamplingPerStep\": ",      TRACKER::getParamsPTT().triesPerRejectionSampling_img,     TRACKER::getParamsPTT().triesPerRejectionSampling_global); json_file << ",\n";
        writeParamI("    \"initMaxEstTrials\": ",        TRACKER::getParamsPTT().initMaxEstTrials_img,              TRACKER::getParamsPTT().initMaxEstTrials_global); json_file << ",\n";
        writeParamI("    \"propMaxEstTrials\": ",        TRACKER::getParamsPTT().propMaxEstTrials_img,              TRACKER::getParamsPTT().propMaxEstTrials_global); json_file << ",\n";

        writeOnOff ("    \"useBestAtInit\": ",           TRACKER::getParamsPTT().useBestAtInit); json_file << ",\n";
        writeOnOff ("    \"useLegacySampling\": ",       TRACKER::getParamsPTT().useLegacySampling); json_file << ",\n";
        writeParamI("    \"samplingQuality\": ",         NULL,                                                      TRACKER::getParamsPTT().samplingQuality); json_file << ",\n";


        writeParamF("    \"probeLength\": ",            TRACKER::getParamsPTT().probeLength_img,                    TRACKER::getParamsPTT().probeLength_global,               4); json_file << ",\n";
        writeParamF("    \"probeRadius\": ",            TRACKER::getParamsPTT().probeRadius_img,                    TRACKER::getParamsPTT().probeRadius_global,               4); json_file << ",\n";
        writeParamF("    \"probeCount\": ",             TRACKER::getParamsPTT().probeCount_img,                     TRACKER::getParamsPTT().probeCount_global,                0); json_file << ",\n";
        writeParamF("    \"probeQuality\": ",           TRACKER::getParamsPTT().probeQuality_img,                   TRACKER::getParamsPTT().probeQuality_global,              0); json_file << "\n";
        json_file << "  },\n";

        json_file << "  \"PATHWAY OPTIONS\": {\n";
        json_file << "    \"minlength\": "      << TRACKER::getPathway().minLength << ",\n";
        if (TRACKER::getPathway().maxLength == FLT_MAX)
             json_file << "    \"maxlength\": \"infinite\",\n";
        else
             json_file << "    \"maxlength\": " << TRACKER::getPathway().maxLength << ",\n";
        
        writeOnOff ("    \"stopAtMax\": ",    TRACKER::getPathway().atMaxLength == ATMAXLENGTH_STOP); json_file << ",\n";
        writeOnOff ("    \"oneSided\": ",     TRACKER::getPathway().directionality == NIBR::Directionality::ONE_SIDED); json_file << ",\n";
        writeOnOff ("    \"skipSeed\": ",     TRACKER::getPathway().skipSeedROI); json_file << ",\n";
        writeOnOff ("    \"inOrder\": ",      TRACKER::getPathway().satisfy_requirements_in_order == NIBR::RequirementOrder::IN_ORDER); json_file << ",\n";

        if (useHarp) {
            json_file << "    \"harp\": \"" << harp_fname << "\",\n";
            json_file << "    \"harp_keep\": \"" << TRACKER::getHarp().getClassesToKeep() << "\",\n";
            writeOnOff ("    \"intracortical\": ",       intracortical);       json_file << ",\n";
            writeOnOff ("    \"cranial\": ",             cranial);             json_file << ",\n";
            writeOnOff ("    \"subcortical_deadend\": ", subcortical_deadend); json_file << ",\n";
            writeOnOff ("    \"abnormality_deadend\": ", abnormality_deadend); json_file << ",\n";
        } else {
            json_file << "    \"harp\": \"OFF\",\n";
        }

        json_file << "    \"Rules\": [\n";
        
        auto getRuleString = [&](const PathwayRule& r) -> std::string {
            std::stringstream ss;
            
            switch (r.type) {
                case NIBR::seed:                   ss << "seed"; break;
                case NIBR::discard_seed:           ss << "discard_seed"; break;
                case NIBR::req_entry:              ss << "require_entry"; break;
                case NIBR::req_exit:               ss << "require_exit"; break;
                case NIBR::req_end_inside:         ss << "require_end_inside"; break;
                case NIBR::discard_if_enters:      ss << "discard_if_enters"; break;
                case NIBR::discard_if_exits:       ss << "discard_if_exits"; break;
                case NIBR::discard_if_ends_inside: ss << "discard_if_ends_inside"; break;
                case NIBR::stop_at_entry:          ss << "stop_at_entry"; break;
                case NIBR::stop_at_exit:           ss << "stop_at_exit"; break;
                case NIBR::stop_after_entry:       ss << "stop_after_entry"; break;
                case NIBR::stop_after_exit:        ss << "stop_after_exit"; break;
                case NIBR::stop_before_entry:      ss << "stop_before_entry"; break;
                case NIBR::stop_before_exit:       ss << "stop_before_exit"; break;
                default: break;
            }

            if (r.side == NIBR::side_A) ss << "_A";
            if (r.side == NIBR::side_B) ss << "_B";

            ss << " ";

            if (r.src == NIBR::img_mask_src) {
                ss << r.imageMaskSource;
            } else if (r.src == NIBR::img_label_src) {
                ss << r.imageLabelSource;
                if (r.useLabel) ss << "," << r.label;
            } else if (r.src == NIBR::img_pvf_src) {
                ss << r.imagePvfSource;
                if (r.useLabel) ss << "," << r.label;
            } else if (r.src == NIBR::surf_src) {
                ss << r.surfaceSource;
                if (r.useLabel) ss << "," << r.label;
            } else if (r.src == NIBR::sph_src) {
                ss << r.center[0] << "," << r.center[1] << "," << r.center[2] << "," << r.radius;
            }

            return ss.str();
        };

        bool first_rule = true;
        for (const auto& rule : TRACKER::getPathway().prules) {
            if (!first_rule) json_file << ",\n";
            json_file << "      \"" << getRuleString(rule) << "\"";
            first_rule = false;
        }
        
        json_file << "\n    ]\n";
        json_file << "  },\n";
        
        json_file << "  \"Success report\": {\n";
        json_file << "    \"Reached max length\": "                 << logger.log_success_REACHED_MAXLENGTH_LIMIT << ",\n";
        json_file << "    \"Reached min data support\": "           << logger.log_success_REACHED_MINDATASUPPORT_LIMIT << ",\n";
        json_file << "    \"Satisfied pathway rules\": "            << logger.log_success_SATISFIED_PATHWAY_RULES << "\n";
        json_file << "  },\n";

        json_file << "  \"Discard report\": {\n";
        json_file << "    \"Too short\": "                          << logger.log_discard_TOO_SHORT << ",\n";
        json_file << "    \"Too long\": "                           << logger.log_discard_TOO_LONG << ",\n";
        json_file << "    \"Reached discard region\": "             << logger.log_discard_DISCARD_ROI_REACHED << ",\n";
        json_file << "    \"Required region not found\": "          << logger.log_discard_REQUIRED_ROI_NOT_MET << ",\n";
        json_file << "    \"Required order not satisfied\": "       << logger.log_discard_REQUIRED_ROI_ORDER_NOT_MET << ",\n";
        json_file << "    \"Can't meet stop condition\": "          << logger.log_discard_CANT_MEET_STOP_CONDITION << ",\n";
        json_file << "    \"Ended inside discard region\": "        << logger.log_discard_ENDED_INSIDE_DISCARD_ROI << ",\n";
        if (useHarp) {
            json_file << "    \"Discarded by HARP L1\": "           << logger.log_discard_HARP_L1 << ",\n";
            json_file << "    \"Discarded by HARP L2\": "           << logger.log_discard_HARP_L2 << ",\n";
            json_file << "    \"Discarded by HARP L3\": "           << logger.log_discard_HARP_L3 << ",\n";
            json_file << "    \"Discarded by HARP L4\": "           << logger.log_discard_HARP_L4 << ",\n";
            json_file << "    \"Discarded by HARP L5\": "           << logger.log_discard_HARP_L5 << ",\n";
            json_file << "    \"Discarded by HARP L6\": "           << logger.log_discard_HARP_L6 << ",\n";
            json_file << "    \"Discarded by HARP L7\": "           << logger.log_discard_HARP_L7 << ",\n";
            json_file << "    \"Discarded by HARP L8\": "           << logger.log_discard_HARP_L8 << ",\n";
            json_file << "    \"Discarded by HARP unkeep\": "       << logger.log_discard_HARP_UNKEEP << ",\n";
        }
        json_file << "    \"Reached time limit\": "                 << logger.log_discard_REACHED_TIME_LIMIT << "\n";
        json_file << "  },\n";

        if (useHarp) {
            json_file << "  \"HARP discard report\": {";
            std::string separator = "\n";
            for (const auto& rule : TRACKER::getHarp().getUsedRules()) {
                json_file << separator << "    \"Rule " << rule.no << " (" << rule.name << ")\": " << logger.log_discard_HARP_RULE[rule.no];
                separator = ",\n";
            }
            json_file << "\n  },\n";
        }

        json_file << "  \"Fail report\": {\n";
        json_file << "    \"Initialization at the seed failed\": "  << logger.log_failed_BY_THE_ALGORITHM_AT_INITIALIZATION << ",\n";
        json_file << "    \"Algorithm failed to propagate\": "      << logger.log_failed_BY_THE_ALGORITHM << ",\n";
        json_file << "    \"Unknown reason\": "                     << logger.log_failed_UNKNOWN_REASON << "\n";
        json_file << "  },\n";

        json_file << "  \"Summary\": {\n";
        json_file << "    \"Success\": "    << success << ",\n";
        json_file << "    \"Discard\": "    << discard << ",\n";
        json_file << "    \"Fail\": "       << fail << ",\n";
        json_file << "    \"Total\": "      << total << ",\n";
        json_file << "    \"Duration\": \"" << TRACKER::runTime() << " sec\"\n";
        json_file << "  }\n";

        json_file << "}\n";
        json_file.close();
    } else {
        disp(MSG_ERROR, "Failed to open json output file: %s", json_fname.c_str());
    }
    // ======================

    trekker.reset();

    if (writeHtml && (success == 0)) {
        disp(MSG_WARN, "There are no streamlines, so no report is written.");
    } else if (writeHtml && isWritten) {
        std::ifstream in(json_fname, std::ios::binary);
        const std::string details{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        NIBR::TractogramReport::Options options;
        options.harp           = harp_fname;
        options.fastInsideTest = useFastInsideTest;
        writeReport(out_fname, report_fname, options, details);
    }

    disp(MSG_INFO,"Done.");
    return;
} 

void track(CLI::App *app) 
{

    app->formatter(std::make_shared<CustomHelpFormatter>());
 
    const std::string info = "Pathway rules"
        "\n\nTrekker supports 12 different pathway rules for filtering streamlines, which can be defined using the \033[1m--pathway\033[0m or \033[1m-p\033[0m options:"
        "\n  \033[1m \u2022 require_entry:\033[0m tracks are required to enter this region"
        "\n  \033[1m \u2022 require_exit:\033[0m tracks are required to exit this region"
        "\n  \033[1m \u2022 require_end_inside:\033[0m tracks are required to end inside this region. Without an \'_A\' or \'_B\' extension, both ends must be inside."
        "\n  \033[1m \u2022 discard_if_enters:\033[0m tracks are not allowed to enter this region"
        "\n  \033[1m \u2022 discard_if_exits:\033[0m tracks are not allowed to exit this region"
        "\n  \033[1m \u2022 discard_if_ends_inside:\033[0m tracks are not allowed to end inside this region"
        "\n  \033[1m \u2022 stop_at_entry:\033[0m tracks will stop at the point where they enter the region. The end point is at the interface. (requires \033[1mseed\033[0m to be defined)"
        "\n  \033[1m \u2022 stop_after_entry:\033[0m tracks will stop immediately after they enter the region. The end point is inside the region. (requires \033[1mseed\033[0m to be defined)"
        "\n  \033[1m \u2022 stop_before_entry:\033[0m tracks will stop just before they enter the region. The end point is outside the region. (requires \033[1mseed\033[0m to be defined)"
        "\n  \033[1m \u2022 stop_at_exit:\033[0m tracks will stop at the point where they exit the region. The end point is at the interface. (requires \033[1mseed\033[0m to be defined)"
        "\n  \033[1m \u2022 stop_after_exit:\033[0m tracks will stop immediately after they exit the region. The end point is outside the region. (requires \033[1mseed\033[0m to be defined)"
        "\n  \033[1m \u2022 stop_before_exit:\033[0m tracks will stop just before they exit the region. The end point is inside the region. (requires \033[1mseed\033[0m to be defined)"
        "\n\nWhen --inOrder option is used, \'require_entry\' and \'require_exit\' rules are adhered in the order that they are specified."
        "\n\nIn addition to the above pathway rules, Trekker supports the definition of seed region both for tracking and filtering, using the \033[1m--seed\033[0m or \033[1m-s\033[0m options. When a seed is defined for filtering, all the streamlines are treated as if they were computed using that region as seed, i.e., if only seed is provided without any other filtering option, the result is almost the same as the case where only \'require_entry\' rule is defined."
        "\n\nFollowing filtering features can \033[1monly\033[0m be used only when a seed is defined:"
        "\n  \033[1m \u2022 Side specific filtering:\033[0m the above pathway rules can be defined separately for each side of the track, using \'_A\' and  \'_B\' extensions, e.g., \'require_entry_A\' or \'discard_if_ends_inside_B\'. Here, seed is considered to be somewhere between the end points A and B. If one of the pathway rules is defined using the \'_A\' or \'_B\' extensions, then all the other rules must also have an \'_A\' or \'_B\' extension. The exception is \'require_end_inside\', which needs a side when there is no seed."
        "\n  \033[1m \u2022 One-sided filtering:\033[0m the --oneSided option can only be used when pathway rules are not side specific. When --oneSided is used, starting from the seed, only one side of the track is taken into account, the other side is ignored and it will not appear in the output."
        "\n  \033[1m \u2022 Skipping seed:\033[0m the --skipSeed option can only used together with --oneSided. When --skipSeed is enabled, the output tracks only have one point that falls within the seed, and that point is one of the end points of the tracks."
        "\n  \033[1m \u2022 Using stop rules:\033[0m the \'stop_at_entry\', \'stop_at_exit\' etc. rules can only be used when a seed is defined. They need an \'_A\' or \'_B\' extension, unless --oneSided is used."
        "\n\nTrekker supports the following input options to define the seed and pathway rules:"
        "\n  \033[1m \u2022 Sphere:\033[0m e.g. \'-p require_entry 1.2,2.4,33.2,4\' defines a sphere using x,y,z,r notation."
        "\n  \033[1m \u2022 Image files (.nii, .nii.gz):\033[0m The use of images are interpreted in six different ways:"
        "\n       \033[1m 1.\033[0m If only an integer type image is provided, as in \'-s img.nii\', then it is considered as a mask that is created by thresholding values above zero. And during filtering, nearest neighbor interpolation is used."
        "\n       \033[1m 2.\033[0m If only a floating type image is provided, as in \'-s img.nii\', then it is considered to provide partial volume fraction. A value above zero is considered inside, and during filtering, linear interpolation is used."
        "\n       \033[1m 3.\033[0m If an image is provided followed by \'label\', as in \'-s img.nii label\', then it is considered as a mask that is created by thresholding values above zero. And during filtering, nearest neighbor interpolation is used."
        "\n       \033[1m 4.\033[0m If an image is provided followed by \'pvf\', as in \'-s img.nii pvf\', then it is considered to provide partial volume fraction. A value above zero is considered inside, and during filtering, linear interpolation is used."
        "\n       \033[1m 5.\033[0m If an image is provided followed by \'label\' and an integer, as in \'-s img.nii label 1023\', then the provided integer value is considered as a label and a label image is created only using that value. And during filtering, nearest neighbor interpolation is used."
        "\n       \033[1m 6.\033[0m If an image is provided followed by \'pvf\' and an integer, as in \'-s img.nii pvf 0\', then it is considered that the input image is 4 dimensional, where the 4th dimension contains partial volume fractions, and the provided integer indicates the volume to use for filtering. A value above zero is considered inside, and during filtering, linear interpolation is used."
        "\n  \033[1m \u2022 Surface files (.vtk, .gii): \033[0m "
        "\n       \033[1m 1.\033[0m Surfaces can be provided only as they are, as in \'-s surf.vtk\'."
        "\n       \033[1m 2.\033[0m If the surface is followed by x,y,z,r notation, as in \'-s surf.vtk 1.2,2.4,33.2,4\', then a disc centered at x,y,z with radius r is extracted and used for the rule."
        "\n       \033[1m 3.\033[0m If the surface is followed by a string and an integer, as in \'-s surf.vtk label,3\', then the surface is considered to contain a field with the provided string. The integer is used as a label, which is used for filtering, e.g., a surface containing labels for different parts of the brain can be used for filtering."
        "\n       \033[1m 4.\033[0m If the surface is defined as in \'-s surf.vtk fileName,VERT,int,3\', then the fileName is considered to contain labels for each VERTices, the file contains \'int\' (integer) data type, and the filtering should only consider VERTices with label 3."
        "\n       \033[1m Note 1:\033[0m Inside/outside of a surface is determined by the direction of the normal vectors. It is considered that normals point towards the outside of surface meshes. This convention can be changed by using ``-s surf.vtk flipNormals``, which will internally flip the direction of the surface normals when tracking/filtering."
        "\n       \033[1m Note 2:\033[0m For fast filtering, Trekker first discretizes the surface meshes onto images. The default discretization resolution is 1, which can be changed by proving a scalar number after the surface file is defined, as in \'-s surf.vtk 0.4 label,3\', where 0.4 will be used to discretize the surface."
        "\n       \033[1m Note 3:\033[0m If the surface is closed, it is possible exclude the interior region, and only apply the rules based on the surface mesh (boundary). This can be done by adding \'2D\' after the file name, as in \'-s surf.vtk 2D label,3\'. These surfaces, and the open ones, are considered to be 2 micrometers thick, on the inner side of the mesh."
        "\n       \033[1m Note 4:\033[0m It is possible change the place of the surface options, e.g. \'-s surf.vtk label,3 0.5 2D\' is same as \'-s surf.vtk 0.5 label,3 2D\'"
        "\n\n\033[1mPARAMETER IMAGES\033[0m:"
        "\n\nParameters that show FILE as an option can also be images (.nii, .nii.gz), which allows their values to change in space. If both a number and an image are given, e.g. \"--minDataSupport 0.05,support.nii.gz\", the number is used where the image is NaN, and outside of the image. If only an image is given, the default value is used there. Image values that do not work for tracking, e.g. a step size of 0, are replaced in the same way."
        "\n\n\033[1mREFERENCES\033[0m:"
        "\n\n[Aydogan2021] Aydogan D.B., Shi Y., “Parallel transport tractography”, in IEEE Transactions on Medical Imaging, vol. 40, no. 2, pp. 635-647, Feb. 2021, doi: 10.1109/TMI.2020.3034038."
        "\n\n[Aydogan2019] Aydogan D.B., Shi Y., “A novel fiber tracking algorithm using parallel transport frames”, Proceedings of the 27th Annual Meeting of the International Society of Magnetic Resonance in Medicine (ISMRM) 2019.";


    setInfo(app,info);

    app->description("fiber tracker");

    // Parameters that can also be images
    const CLI::Validator imgParam   ([](std::string& param){return checkImgParam(param,false);},"");
    const CLI::Validator imgParamInt([](std::string& param){return checkImgParam(param,true); },"");

    // General options
    auto general = app->add_option_group(center_text("GENERAL OPTIONS",45));
    
    general->add_option ("<FOD>",                     fod,                   "Input FOD image (.nii, .nii.gz). Trekker supports both symmetric and asymmetric FODs, i.e. spherical harmonics with both even and odd orders.")->required();
    general->add_option ("--output,-o",               out_fname,             "Output tractogram (.trx, .vtk, .tck)")->required()->type_name("FILE");
    general->add_flag   ("--saveSeedIndexField",      saveSeedIndexField,    "Save seed indices as tractogram field. Available only for binary vtk output.");
    general->add_flag   ("--ascii,-a",                ascii,                 "Write ASCII output (.vtk only)");
    general->add_option ("--writeStepSize,-w",        writeStepSize,         "Because stepSize might be very small, it might not be desirable to save each step of propagation in the output. writeStepSize enables skipping of a number of steps before saving them. This parameter does not change the propagation algorithm, internally Trekker always walks with the specified --stepSize. Default: the distance between the output tracks is 0.5 x the smallest of the FOD voxel dimensions.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    general->add_flag  ("--report",                   writeHtml,             "Also writes a report for quality control (.html), next to the output with the same name. This is the same report that the report command writes. With a --harp surface, it also shows the cortex and subcortex.");
    general->add_option("--numberOfThreads, -n",      numberOfThreads,       "Number of threads.");
    general->add_flag  ("--useCuda",                  useCuda,               "If used, tracking is done on an NVIDIA GPU, which is much faster when there are many streamlines. Pathway rules are still checked on the CPU. Available only if Trekker was built with CUDA. Default: off.");
    general->add_option("--verbose, -v",              verbose,               "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    general->add_flag("--force, -f",                  force,                 "Force overwriting of existing file");


    // Fiber tracking options
    auto tracking  = app->add_option_group(center_text("FIBER TRACKING OPTIONS",45));

    // Algorithm options
    auto algorithm = tracking->add_option_group("ALGORITHM PARAMETERS");
    // algorithm->add_option ("--algorithm",              alg,                    "Fiber tracking algorithm. Default=ptt");
    algorithm->add_option ("--stepSize",               stepSize,               "Step size. Default=1/40 x the smallest of the FOD voxel dimensions.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    algorithm->add_option ("--minRadiusOfCurvature",   minRadiusOfCurvature,   "Minimum radius of curvature. Default=1/2 x the smallest of the FOD voxel dimensions.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    algorithm->add_option ("--minDataSupport",         minDataSupport,         "Threshold for minimum data support. For PTT algorithm this is minimum FOD threshold. Default=0.05.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    algorithm->add_option ("--dataSupportExponent",    dataSupportExponent,    "Data support to the power dataSupportExponent is used for rejection sampling. Default=1.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    algorithm->add_option ("--orderOfDirections",      orderOfDirections,      "Switches direction of FOD. By default XYZ is assumed (no change). A lower case can be used to switch the direction, e.g., xYZ switches the sign of the first component. The order of components can be changed as well, e.g., yXz switches the sign of the second component while replacing it with the first, at the same time the sign of the last component is also changed.");
    algorithm->add_flag   ("--dontDiscretizeFod",      dontDiscretizeFod,      "Turns off FOD discretization. For faster tracking, Trekker by default will discretize the FOD on a sphere (using 2076 points for symmetric functions and 1004 points for asymmetric functions).");
    algorithm->add_option ("--runTimeLimit",           runTimeLimit,           "Sets the maximum allowed duration in minutes for Trekker to continue tracking. Tracking stops when time limit is reached. When tracking stops due to time limit, all the streamlines that are computed so far are written to the disk.");
    algorithm->add_option ("--idleTimeLimit",          idleTimeLimit,          "Sets the maximum allowed duration in minutes from the computation of the last successful streamline, i.e., if no new streamlines were computed within this time, Trekker stops. Default=2.");
    
    
    
    // Sampling options
    auto sampling = tracking->add_option_group("SAMPLING PARAMETERS");
    sampling->add_option ("--maxEstInterval",         maxEstInterval,         "For random sampling, an estimate for the maximum posterior probability is needed. If set to n, this estimate is computed at every n^th step. Default=1.")->transform(imgParamInt)->type_name("INT|FILE|INT,FILE");
    sampling->add_option ("--initMaxEstTrials",       initMaxEstTrials,       "Number of trials done for the estimation of maximum posterior probability during initialization. Default: 100.")->transform(imgParamInt)->type_name("INT|FILE|INT,FILE");
    sampling->add_option ("--propMaxEstTrials",       propMaxEstTrials,       "Number of trials done for the estimation of maximum posterior probability during propagation. Default: 20.")->transform(imgParamInt)->type_name("INT|FILE|INT,FILE");
    sampling->add_option ("--maxSamplingPerStep",     maxSamplingPerStep,     "Maximum number of random sampling to select an acceptable candidate for propagation. Tracking stops if a suitable candidate cannot be found after this many attempts. Default: 1000.")->transform(imgParamInt)->type_name("INT|FILE|INT,FILE");
    sampling->add_flag   ("--useBestAtInit",          useBestAtInit,          "If used, during initialization, random sampling is skipped and the candidate that has the largest data support is used for propagation. Default: off.");
    sampling->add_flag   ("--useLegacySampling",      useLegacySampling,      "If used, during propagation, random sampling will be done using rejection sampling. Default: off.");
    sampling->add_option ("--samplingQuality",        samplingQuality,        "Integer value between 1 and 7 that controls the quality of sampling. Default=2.");

    // Probe options
    auto probe = tracking->add_option_group("PTT PROBE PARAMETERS");
    probe->add_option ("--probeLength",            probeLength,            "Length of the probe. Default=1/4 x the smallest of the FOD voxel dimensions.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    probe->add_option ("--probeRadius",            probeRadius,            "Radius of the probe. Default=0.")->transform(imgParam)->type_name("FLOAT|FILE|FLOAT,FILE");
    probe->add_option ("--probeCount",             probeCount,             "probeCount determines the number of parallel lines used to model the cylinder. Default: 1 if probeRadius=0, 4 if probeRadius≠0.")->transform(imgParamInt)->type_name("INT|FILE|INT,FILE");
    probe->add_option ("--probeQuality",           probeQuality,           "This parameter sets the number of segments to split the cylinder along the length of the probe. Default=4.")->transform(imgParamInt)->type_name("INT|FILE|INT,FILE");
    probe->add_option ("--ignoreWeakLinks",        ignoreWeakLinks,        "If the individual data support (FOD amplitude along the direction of the segment) for any of the points in the probe is lower than what is specified with this parameter, this candidate probe is ignored. Default: 0.");

    // Seeding options
    auto seeding = tracking->add_option_group("SEEDING PARAMETERS");
    seeding->add_option ("--seed, -s",                              seedInp,         "Seed definition")->multi_option_policy(CLI::MultiOptionPolicy::Throw);
    seeding->add_option ("--discard_seed",                          discardSeedInp,  "If a seed point falls into this region, it will be discarded. The region can be followed by its options, e.g. \"surf.vtk 0.5 2D\". Repeat --discard_seed to use several regions.")->multi_option_policy(CLI::MultiOptionPolicy::TakeAll);
    seeding->add_flag   ("--skipSeed",                              skipSeed,        "Does not output the points that are within seed region");
    // seeding->add_flag   ("--allowEdgeSeeds",                        allowEdgeSeeds,  "Allows seeding at the edges of pathway rules. Default: false");
    seedTrials_option  = seeding->add_option ("--seed_trials",      seedTrials,      "Sets the maximum number of attempts to generate streamline from the seed point. Default=1.");
    seedCount_option   = seeding->add_option ("--seed_count",          seedCount,       "Number of streamlines to compute. Seeds are random points in the seed region. Streamlines that are discarded or fail are not counted, so tracking continues until there are enough streamlines, or a time limit is reached.");
    seedDensity_option = seeding->add_option ("--seed_density",        seedDensity,     "Density of seeds. If seed is an image, density is the number of seeds per mm^3. For closed surfaces too, density is the number of seeds per mm^3. For open surfaces, and surfaces that are used with 2D, it is the number of seeds per mm^2.");
    seeding->add_option("--seed_surf_faceDensity",      seed_surf_faceDensity,          "Seed density for each face of the input seed surface. Needs a file name and its data type, which can be int or float for binary files, or ascii for text files, e.g. density.txt ascii. Used only for open surfaces, and surfaces that are used with 2D.");
    seeding->add_option("--seed_surf_vertDensity",      seed_surf_vertDensity,          "Seed density for each vertex of the input seed surface. Needs a file name and its data type, which can be int or float for binary files, or ascii for text files, e.g. density.txt ascii. Used only for open surfaces, and surfaces that are used with 2D.");
    seeding->add_option("--seed_surf_fieldDensity",     seed_surf_fieldDensity,         "The given field in the input seed surface will be used to set seed density. Used only for open surfaces, and surfaces that are used with 2D.");
    seed_surf_useSurfNorm_option    = seeding->add_flag("--seed_surf_useSurfNorm",      seed_surf_useSurfNorm,          "Surface normals will be used as the initial direction. Used only for open surfaces, and surfaces that are used with 2D.");  

    // Pathway options
    auto pathwayOpt = app->add_option_group(center_text("PATHWAY OPTIONS",45));    
    pathwayOpt->add_option ("--pathway, -p",                    pathway,                        "Pathway rules. (See below for details.)")->multi_option_policy(CLI::MultiOptionPolicy::TakeAll);
    pathwayOpt->add_option ("--minlength",                      minlength,                      "Minimum length of output streamlines. Default=0");
    pathwayOpt->add_option ("--maxlength",                      maxlength,                      "Maximum length of output streamlines. Default=infinite");
    pathwayOpt->add_flag   ("--oneSided",                       oneSided,                       "If enabled tracking is done only towards one direction. Default=OFF");
    pathwayOpt->add_flag   ("--stopAtMax",                      stopAtMax,                      "If used, propagation stops when maxlength is reached, and the streamline is written in the output. By default, streamlines that reach maxlength are discarded.");
    pathwayOpt->add_flag   ("--inOrder",                        inOrder,                        "If enabled all pathway requirements are going to be satisfied in the order that they are input to Trekker. If the rules have no side (_A or _B), all of them are used on the same side of the seed");
    pathwayOpt->add_flag   ("--useFastInsideTest",              useFastInsideTest,              "If used, a faster test finds whether points are inside the closed surfaces of the pathway rules, the seed and --harp. By default, the winding number is computed for each point near the surface. Default: off.");

    // HARP options
    auto harpOpt = pathwayOpt->add_option("--harp",             harp_fname,                     "Whole-brain tractography using the anatomical segmentation created with prepHarp (.vtk, .nii, .nii.gz). It is used for seeding, for stopping the streamlines, and for discarding the implausible ones using HARP. Seeding options are ignored.")->check(CLI::ExistingFile);
    pathwayOpt->add_option ("--harp_keep",                      harp_keep,                      "Selects which streamlines to keep. This is a comma separated list of connections and rules, e.g. LN_GM-RN_GM,trj1. Connections include the parts of the regions, e.g. GM-BS includes LN_GM-BS, and ANY or UNKNOWN can also be used as a region. Other options are plausible, implausible and all. See the harp command for the names. Default=plausible")->needs(harpOpt)->type_name("CLASSES");
    
    // Trackway options which are used to define the behavior of streamlines when they enter certain regions. These options require the use of HARP.
    pathwayOpt->add_flag   ("--intracortical",                  intracortical,                  "Performs tractography also within gray matter (GM). Streamlines do not stop when they enter it, but before they exit it. Seeds can also be in this region. Requires --harp.")->needs(harpOpt);
    pathwayOpt->add_flag   ("--cranial",                        cranial,                        "Performs tractography also outside of the brain (BG), e.g. for cranial nerves. Streamlines do not stop when they enter it, but before they exit it. Seeds can also be in this region. Requires --harp.")->needs(harpOpt);
    pathwayOpt->add_flag   ("--subcortical_deadend",            subcortical_deadend,            "Streamlines stop before they exit subcortical gray matter (SUB). By default, they can pass through it. Requires --harp.")->needs(harpOpt);
    pathwayOpt->add_flag   ("--abnormality_deadend",            abnormality_deadend,            "Streamlines stop before they exit abnormality (ABN). By default, they can pass through it. Requires --harp.")->needs(harpOpt);

    // Superpeaks options
    auto super = app->add_option_group(center_text("SUPERFICIAL FIBER TRACKING OPTIONS",45));
    auto superpeaks_option   = super->add_option ("--superpeaks",         superpeaks_fname,   "Superpeaks image for superficial fiber tracking, e.g., created with prepSuperpeaks (.nii, .nii.gz). Only the directions of the peaks are used, not their lengths. Requires --superbias.")->check(CLI::ExistingFile)->type_name("FILE");
    auto superbias_option    = super->add_option ("--superbias",          superbias_fname,    "Superbias image with values between 0 and 1 (.nii, .nii.gz). It sets how much the superpeaks are used at each voxel. 0: only the FOD is used, 1: only the superpeaks are used. Superpeaks are not used where it is NaN. Parameters that can be images can also have two values, which are used where superbias is 1 (at the cortex) and 0 (next to deep white matter), and change linearly between them, e.g., --minDataSupport 0.001 0.01. If there are three values, the first one is used where superbias is NaN.")->check(CLI::ExistingFile)->type_name("FILE");
    superpeaks_option->needs(superbias_option);
    superbias_option->needs(superpeaks_option);

    app->callback(run_track);
    
}
