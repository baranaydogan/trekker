#include "cmd.h"

#include <algorithm>
#include <atomic>
#include <map>

using namespace NIBR;

namespace CMDARGS_HARP {
    std::string  inp_fname;
    std::string  seg_fname;
    std::string  out_labels         = "";
    std::string  out_coarse_labels  = "";
    std::string  out_counts         = "";

    bool useFastInsideTest  = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;

    template<typename T>
    bool writeLabels(const std::string& filename, const std::vector<T>& labels) {
        std::ofstream outFile(filename, std::ios::binary);
        outFile.write(reinterpret_cast<const char*>(labels.data()), labels.size() * sizeof(T));
        outFile.close();
        if (!outFile) disp(MSG_ERROR, "Failed to write the output labels to %s.", filename.c_str());
        return bool(outFile);
    }
}

using namespace CMDARGS_HARP;

void run_harp()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_labels,force,{inp_fname, seg_fname})) return;
    if ((out_coarse_labels != "") && !parseForceOutput(out_coarse_labels,force,{inp_fname, seg_fname})) return;
    if ((out_counts        != "") && !parseForceOutput(out_counts,       force,{inp_fname, seg_fname})) return;

    // Initialize tractogram
    NIBR::TractogramReader tractogram(inp_fname);
    if (!tractogram.isReady()) {
        disp(MSG_ERROR,"Can't read %s.", inp_fname.c_str());
        return;
    }

    // Initialize HARP
    disp(MSG_INFO,"Preparing the segmentation");
    NIBR::Harp harp;
    if (!harp.init(seg_fname, useFastInsideTest)) return;
    disp(MSG_INFO,"Done");

    // Check the streamlines
    const HarpDictionary& dictionary = getHarpDictionary();

    std::vector<HarpLabel> labels;
    std::vector<int32_t>   coarseLabels;
    labels.reserve(tractogram.numberOfStreamlines);
    coarseLabels.reserve(tractogram.numberOfStreamlines);

    std::vector<std::atomic<std::size_t>> brokenRuleCount(HARP_RULE_LIMIT);      // Using the rule numbers

    const std::size_t batchSize = 50000;

    while (true) {

        const NIBR::StreamlineBatch batch = tractogram.getNextStreamlineBatch(batchSize);
        if (batch.empty()) break;

        const std::size_t offset = labels.size();
        labels.resize      (offset + batch.size());
        coarseLabels.resize(offset + batch.size());

        MT::MTRUN(batch.size(), [&](const MT::TASK& task) {
            const HarpResult result        = harp.evaluate(batch[task.no]);
            labels      [offset + task.no] = result.getLabel();
            coarseLabels[offset + task.no] = result.getCoarseLabel();
            for (int no : result.brokenRules) brokenRuleCount[no]++;
        });

        // Show the progress on the same line
        if ((offset > 0) && (NIBR::VERBOSE() == VERBOSE_INFO)) std::cout << "\033[1A\033[2K";
        disp(MSG_INFO,"Analyzed streamlines: %zu / %zu", labels.size(), tractogram.numberOfStreamlines);
    }

    // Prepare the counts. Rows without a label are for summaries.
    struct Count {std::string label; std::string name; std::size_t count;};
    auto toString = [](const HarpLabel& label) {return std::to_string(label[0]) + "," + std::to_string(label[1]);};
    std::vector<Count> counts;

    counts.push_back({",", "Total number of analyzed streamlines", labels.size()});
    counts.push_back({",", "Total number of streamlines",          tractogram.numberOfStreamlines});

    for (int level = 1; level <= harp.getLevel(); level++) {
        std::size_t implausible = 0, plausible = 0;
        for (int coarse : coarseLabels) {
            if      (coarse == -level)                    implausible++;
            else if ((coarse >= level) || (coarse < -level)) plausible++;     // Streamlines that are implausible at a level are plausible at the previous levels
        }
        counts.push_back({",", "L" + std::to_string(level) + " implausible", implausible});
        counts.push_back({",", "L" + std::to_string(level) + " plausible",   plausible});
    }

    for (const auto& rule : harp.getUsedRules())
        counts.push_back({",", "Breaks rule " + std::to_string(rule.no) + " (" + rule.name + ")", brokenRuleCount[rule.no]});

    // Labels that are always listed are followed by the others, e.g. those for several rules
    std::map<HarpLabel, std::size_t> labelCount;
    for (auto label : labels) labelCount[label]++;

    for (auto label : harp.getPossibleLabels()) {
        counts.push_back({toString(label), dictionary.getLabelName(label), labelCount[label]});
        labelCount.erase(label);
    }
    for (const auto& l : labelCount) counts.push_back({toString(l.first), dictionary.getLabelName(l.first), l.second});

    for (const auto& c : counts) disp(MSG_INFO, "%s%s: %zu", (c.label == ",") ? "" : (c.label + " - ").c_str(), c.name.c_str(), c.count);

    // Write outputs
    if (!writeLabels(out_labels, labels)) return;
    if ((out_coarse_labels != "") && !writeLabels(out_coarse_labels, coarseLabels)) return;

    if (out_counts != "") {
        std::ofstream outFile(out_counts);
        outFile << "label1,label2,name,count\n";
        for (const auto& c : counts) outFile << c.label << "," << c.name << "," << c.count << "\n";
        outFile.close();
        if (!outFile) {
            disp(MSG_ERROR, "Failed to write the output counts to %s.", out_counts.c_str());
            return;
        }
    }

    disp(MSG_INFO, "Done.");

    return;

}


void harp(CLI::App* app)
{

    app->formatter(std::make_shared<CustomHelpFormatter>());
 
    // The regions and rules are listed using the dictionary, so there is nothing to change here when there are new ones
    const HarpDictionary& dictionary = getHarpDictionary();

    auto bold = [](const std::string& text, int width) {return "\n  \033[1m" + std::string(std::max(0, width - int(text.size())), ' ') + text + "\033[0m: ";};

    std::string regionList, ruleList;
    for (const auto& r : dictionary.regions)
        if (r.canEnd) regionList += bold(std::to_string(int64_t(r.region)), 5) + r.name + ", " + r.description + " (level " + std::to_string(getHarpLevel(r.region)) + ")";
    for (const auto& r : dictionary.rules)
        ruleList += bold(std::to_string(-r.no), 4) + r.name + ", " + r.description + " (level " + std::to_string(r.level) + ")";

    const std::string info = "HARP (Hierarchical Anatomical Refinement of Pathways) finds implausible streamlines based on their end points and trajectories. The other streamlines are labelled based on the regions that they connect."
        "\n\nStreamlines are checked one level at a time, where each level uses finer regions."
        "\n\nThe anatomical segmentation must be created with the \033[1mprepHarp\033[0m command, and it must be in the same space as the tractogram. It can be a surface or an image, at any level. Surfaces are more accurate. With images, the ends of streamlines are often in the voxels of a neighboring region, e.g. in white matter instead of gray matter, which makes them implausible."
        "\n\nThe output is a binary file (int64) that has one label for each streamline. Each label has two numbers:\n"
        "\n\033[1mPlausible streamlines\033[0m have the numbers of the regions at the two ends, where the smaller number is first. 99999 is used if an end is not in any of the regions, e.g. because a region is missing in the segmentation. For example, 201,202 is LN_GM___RN_GM, 4,201 is LN_GM___BS and 201,99999 is LN_GM___UNKNOWN. The numbers of regions have two digits for each level, e.g. 201 and 202 are the parts of 2.\n"
        + regionList +
        "\n\n\033[1mImplausible streamlines\033[0m have negative numbers: minus the numbers of the broken rules. The second number is 0 if there is only one, e.g. -4,0 is for rule 4, and -4,-8 is for rules 4 and 8. If there are more than two, the ones with the smallest numbers are used.\n"
        + ruleList +
        "\n\nThe label is 0,0 if the streamline was not checked, i.e. if it does not have any points."
        "\n\n\033[1mCoarse labels\033[0m, which can be written with \'--out_coarse_labels\', only have the last level that was checked. It is negative if the streamline is implausible, i.e. 2 is plausible, -1 is implausible at level 1, and -2 is implausible at level 2."
        "\n\nThe number of streamlines for each label can be written to a CSV file using the \'--out_counts\' option. It has the columns label1, label2, name and count. Rows without a label are for the totals of levels and rules."

        "\n\n\033[1mNOTE 1\033[0m: The binary files containing the labels can be used with the \033[1mselect\033[0m command. For example, to select only the plausible streamlines, you can use the command: \n"

        "\n\033[1mtrekker select input_tractogram.trx output_plausible.trx -l coarse_labels_obtained_with_HARP.bin,2 \033[0m"

        "\n\nand to select the streamlines that connect LN_GM and BS: \n"

        "\n\033[1mtrekker select input_tractogram.trx output_LN_GM_BS.trx -l labels_obtained_with_HARP.bin,4,201 \033[0m"

        "\n\n\033[1mNOTE 2\033[0m: If you intend to use HARP on whole-brain tractograms obtained with other tools, e.g. MRtrix ACT tractograms, please first use the \033[1mfilter\033[0m command with the \'--harp\' option. This crops the ends of the streamlines to ensure that the end points are correctly classified by HARP. With \'--harp_keep all\', implausible streamlines are also kept, so that they can be labelled, e.g: \n"

        "\n\033[1mtrekker filter input_tractogram_obtained_with_MRtrix_ACT.tck -o cropped_tractogram.trx --harp surface_created_with_prepHarp.vtk --harp_keep all \033[0m"
        "\n\033[1mtrekker harp cropped_tractogram.trx surface_created_with_prepHarp.vtk harp_labels.bin \033[0m"

        "\n\n\033[1mREFERENCES\033[0m:"
        "\n\n[Leserri2026] Leserri S, Rockland K.S., Aydogan D.B., “HARP: Hierarchical anatomical refinement of pathways for whole-brain tractography” (under review) 2026 "
        "\n\n[Leserri2024] Leserri S, Aydogan D.B., “HARP: Hierarchical anatomical refinement of pathways in tractography”, Proceedings of the 32nd Annual Meeting of the International Society of Magnetic Resonance in Medicine (ISMRM) 2024, doi: 10.58530/2024/2160.";

    setInfo(app,info);

    app->description("labels streamlines based on their end points and trajectories");

    app->add_option("<input_tractogram>",    inp_fname,          "Input tractogram (.trx, .vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option ("<segmentation>",       seg_fname,          "Anatomical segmentation created with prepHarp (.vtk, .nii, .nii.gz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option ("<out_labels>",         out_labels,         "Output int64 type binary file that contains the label of each streamline. Labels have two numbers.")
        ->required();

    app->add_option ("--out_coarse_labels",  out_coarse_labels,  "Output int32 type binary file that contains the coarse label of each streamline.");
    app->add_option ("--out_counts",         out_counts,         "Output CSV file with the number of streamlines for each label, level and rule.");
    app->add_flag   ("--useFastInsideTest",  useFastInsideTest,  "If used, a faster test finds whether points are inside the closed surfaces of the segmentation. By default, the winding number is computed for each point near the surface. Default: off.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_harp);
    
}
