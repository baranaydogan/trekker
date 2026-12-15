#include "base/multithreader.h"
#include "cmd.h"
#include "dMRI/tractography/io/tractogramReader.h"
#include "dMRI/tractography/io/tractogramWriter.h"
#include "dMRI/tractography/tractogram.h"
#include "dMRI/tractography/utility/streamline_operators.h"
#include "math/randomThings.h"
#include <algorithm>
#include <limits>

using namespace NIBR;

namespace CMDARGS_FUN_STREAMLINE_FILTER {
    std::string inp_fname;
    std::string out_fname;

    int amount                  = 0;
    std::string funModeString   = "";

    int numberOfThreads         =  0;
    std::string verbose         = "info";
    bool force                  = false;
    std::string chosenDirInp    = "";
    int centroidRandomPercentage = 0;
    
}

using namespace CMDARGS_FUN_STREAMLINE_FILTER;

enum funModes { leftMost, longest };

void leftMostStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract) {
    auto tract = reader.getTractogram();

    std::vector<size_t> idx(amount, 0);
    std::vector<float> xCoord(amount, std::numeric_limits<float>::max());

    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        auto thisStreamline = tract[i];
        auto first = thisStreamline[0];
        auto last = thisStreamline[thisStreamline.size() - 1];
        auto smaller = first[0] < last[0] ? first[0] : last[0];
        auto biggestIndex = std::distance(xCoord.begin(), std::max_element(xCoord.begin(), xCoord.end()));
        if (smaller < xCoord[biggestIndex]) { 
            xCoord[biggestIndex] = smaller;
            idx[biggestIndex] = i;
        }
    }

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[idx[i]]);
    }

    return;
}

void longestStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract) {
    auto tract = reader.getTractogram();

    std::vector<size_t> idx(amount, 0);
    std::vector<float> lengths(amount, std::numeric_limits<float>::min());

    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        auto thisStreamline = tract[i];
        auto thisLength = getStreamlineLength(thisStreamline);
        auto smallestIndex = std::distance(lengths.begin(), std::min_element(lengths.begin(), lengths.end()));
        if (thisLength > lengths[smallestIndex]) { 
            lengths[smallestIndex] = thisLength;
            idx[smallestIndex] = i;
        }
    }

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[idx[i]]);
    }

    return;
}

void shortestStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract) {
    auto tract = reader.getTractogram();

    std::vector<size_t> idx(amount, 0);
    std::vector<float> lengths(amount, std::numeric_limits<float>::max());

    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        auto thisStreamline = tract[i];
        auto thisLength = getStreamlineLength(thisStreamline);
        auto largestIndex = std::distance(lengths.begin(), std::max_element(lengths.begin(), lengths.end()));
        if (thisLength < lengths[largestIndex]) { 
            lengths[largestIndex] = thisLength;
            idx[largestIndex] = i;
        }
    }

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[idx[i]]);
    }

    return;
}



// same as longest at the moment
void edgeStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract) {
    auto tract = reader.getTractogram();

    std::vector<size_t> idx(amount, 0);
    std::vector<float> lengths(amount, std::numeric_limits<float>::min());

    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        auto thisStreamline = tract[i];
        auto thisLength = getStreamlineLength(thisStreamline);
        auto smallestIndex = std::distance(lengths.begin(), std::min_element(lengths.begin(), lengths.end()));
        if (thisLength > lengths[smallestIndex]) { 
            lengths[smallestIndex] = thisLength;
            idx[smallestIndex] = i;
        }
    }

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[idx[i]]);
    }

    return;
}

void centroidStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract, int randomAmount) {

    size_t streamlineAmount = reader.getNumberOfStreamlines();
    std::vector<std::array<float,3>> midpoints(streamlineAmount);

    auto tract = reader.getTractogram();

    for (size_t i = 0; i < streamlineAmount; ++i)
    {
        const auto& sl = tract[i];

        float sx = 0.0f;
        float sy = 0.0f;
        float sz = 0.0f;

        for (const auto& p : sl)
        {
            sx += p[0];
            sy += p[1];
            sz += p[2];
        }

        float invN = 1.0f / static_cast<float>(sl.size());

        midpoints[i] = { sx * invN,
                        sy * invN,
                        sz * invN };
    }

    std::array<float,3> centroid = {0.0f, 0.0f, 0.0f};
    for (const auto& m : midpoints)
    {
        centroid[0] += m[0];
        centroid[1] += m[1];
        centroid[2] += m[2];
    }

    float invM = 1.0f / static_cast<float>(midpoints.size());

    centroid[0] *= invM;
    centroid[1] *= invM;
    centroid[2] *= invM;

    std::vector<float> dist2(midpoints.size());

    for (size_t i = 0; i < midpoints.size(); ++i)
    {
        float dx = midpoints[i][0] - centroid[0];
        float dy = midpoints[i][1] - centroid[1];
        float dz = midpoints[i][2] - centroid[2];

        dist2[i] = dx*dx + dy*dy + dz*dz;
    }

    std::vector<size_t> indices(dist2.size());
    std::iota(indices.begin(), indices.end(), 0);

    size_t randomCount = static_cast<size_t>((static_cast<double>(randomAmount) / 100.0) * amount);

    size_t farthestCount = amount - randomCount;

    std::nth_element(
        indices.begin(),
        indices.begin() + farthestCount,
        indices.end(),
        [&](size_t a, size_t b)
        {
            return dist2[a] > dist2[b];
        });

    std::vector<size_t> selected;
    selected.reserve(amount);

    for (size_t i = 0; i < farthestCount; ++i)
        selected.push_back(indices[i]);

    randomAmount = std::clamp(randomAmount, 0, 100);

    RandomDoer rng;

    std::shuffle(
        indices.begin() + farthestCount,
        indices.end(),
        rng.getGen());

    for (size_t i = 0; i < randomCount; ++i)
        selected.push_back(indices[farthestCount + i]);

    

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[selected[i]]);
    }

}

void mostXStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract, std::string chosenDir) {
    
    if(chosenDir == "" || chosenDir.size() > 2) {
        disp(MSG_ERROR, "Invalid chosen direction.");
        return;
    }
    bool isPos = true;
    char axisChar;
    int axisNum = -1;
    if (chosenDir.size() == 1) {
        axisChar = chosenDir[0];
    } else {
        if (chosenDir[0] != '-' && chosenDir[0] != '+'){
            disp(MSG_ERROR, "Invalid chosen direction.");
        }
        if (chosenDir[0] == '-')
            isPos = false;
        axisChar = chosenDir[1];
    }

    if(axisChar == 'x')
        axisNum = 0;
    else if(axisChar == 'y')
        axisNum = 1;
    else if(axisChar == 'z')
        axisNum = 2;

    if(axisNum == -1) {
        disp(MSG_ERROR, "Invalid chosen direction.");
        return;
    }

    
    auto tract = reader.getTractogram();

    std::vector<size_t> idx(amount, 0);
    std::vector<float> xCoord;
    if(!isPos)
        xCoord.resize(amount, std::numeric_limits<float>::max());
    else
        xCoord.resize(amount, std::numeric_limits<float>::min());

    for(size_t i = 0; i < reader.getNumberOfStreamlines(); ++i) {
        auto thisStreamline = tract[i];
        auto first = thisStreamline[0];
        auto last = thisStreamline[thisStreamline.size() - 1];
        float extreme;
        if(!isPos){
            extreme = first[axisNum] < last[axisNum] ? first[axisNum] : last[axisNum];
            auto biggestIndex = std::distance(xCoord.begin(), std::max_element(xCoord.begin(), xCoord.end()));
            if (extreme < xCoord[biggestIndex]) { 
                xCoord[biggestIndex] = extreme;
                idx[biggestIndex] = i;
            }
        } else {
            extreme = first[axisNum] > last[axisNum] ? first[axisNum] : last[axisNum];
            auto biggestIndex = std::distance(xCoord.begin(), std::min_element(xCoord.begin(), xCoord.end()));
            if (extreme > xCoord[biggestIndex]) { 
                xCoord[biggestIndex] = extreme;
                idx[biggestIndex] = i;
            }
        }
        
        
    }

    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[idx[i]]);
    }

    return;
}

void farthestStreamlines(NIBR::TractogramReader &reader, const int amount, NIBR::Tractogram &outputTract) {
    NIBR::RandomDoer rng;
    size_t streamlineAmount = reader.getNumberOfStreamlines();
    rng.init_uniform_int(streamlineAmount-1);
    auto tract = reader.getTractogram();

    std::vector<int> selected;
    selected.reserve(amount);
    selected.push_back(rng.uniform_int());

    std::vector<float> minDist(streamlineAmount, std::numeric_limits<float>::max());


    for(int k = 1; k < amount; ++k) {
        std::cout << "starting loop " << k << std::endl;
        int lastSelected = selected.back();

        auto minDistLoop = [&](const NIBR::MT::TASK& task)->void{ 
            float d = getHausdorffDistance(tract[lastSelected], tract[task.no]);
            if (d < minDist[task.no])
                minDist[task.no] = d;
        };

        NIBR::MT::MTRUN(streamlineAmount, minDistLoop);

        float maxDist = -1.0f;
        int farthestIdx = -1;

        for (size_t i = 0; i < streamlineAmount; ++i)
        {
            if (minDist[i] > maxDist)
            {
                maxDist = minDist[i];
                farthestIdx = i;
            }
        }

        selected.push_back(farthestIdx);
    }

    std::cout << "Selected size: " << selected.size() << std::endl;
    std::unordered_set<int> seen;
    std::unordered_set<int> duplicates;
    for (int val : selected) {
        if (seen.find(val) != seen.end()) {
            duplicates.insert(val);
        } else {
            seen.insert(val);
        }
    }
    std::vector<int> dupesVec(duplicates.begin(), duplicates.end());
    std::cout << "Dupes vec size: " << dupesVec.size() << std::endl;


    for(size_t i = 0; i < static_cast<size_t>(amount); ++i) {
        outputTract.push_back(tract[selected[i]]);
    }

    return;

}

void run_funStreamlineFilter()
{

    parseCommon(numberOfThreads, verbose);
    if (!parseForceOutput(out_fname, force)) return;
    if (!ensureVTKorTCK(out_fname)) return;


    NIBR::TractogramReader reader(inp_fname);
    if (!reader.isReady()) return;
    NIBR::Tractogram outputTract;

    if(funModeString == "leftMost")
        leftMostStreamlines(reader, amount, outputTract);
    else if (funModeString == "longest")
        longestStreamlines(reader, amount, outputTract);
    else if (funModeString == "shortest")
        shortestStreamlines(reader, amount, outputTract);
    else if (funModeString == "edges")
        edgeStreamlines(reader, amount, outputTract);
    else if (funModeString == "farthest")
        farthestStreamlines(reader, amount, outputTract);
    else if (funModeString == "mostx")
        mostXStreamlines(reader, amount,outputTract,chosenDirInp);
    else if (funModeString == "centroid")
        centroidStreamlines(reader, amount, outputTract, centroidRandomPercentage);


    

    

    
    if(outputTract.size() == 0){
        disp(MSG_ERROR, "Output tractogram has a size of 0");
        return;
    }

    writeTractogram(out_fname, outputTract);

    return;
}
  
  
void funStreamlineFilter(CLI::App* app) 
{  

    app->description("resamples streamlines in a tractogram");

    app->add_option("<input_tractogram>",            inp_fname,          "Input tractogram (.vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_tractogram>",           out_fname,          "Output tractogram (.vtk, .tck)")
        ->required();  
    
    app->add_option("<mode>", funModeString, "Which mode to use for filtering.")
        ->required();
        
    app->add_option("-a, --amount", amount, "how many streamlines you want to select");

    app->add_option("--dir", chosenDirInp, "Required when using mostx function. Valid options: x, -x, y, -y, z, -z.");
    app->add_option("--centroidRandom", centroidRandomPercentage, "Add a percentage of random streamlines to the centroid output. Default 0. Accepts [0 - 100]");

    
    
    app->add_option("--numberOfThreads, -n",        numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",                verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",                    force,              "Force overwriting of existing file");

    app->callback(run_funStreamlineFilter);
    
} 

