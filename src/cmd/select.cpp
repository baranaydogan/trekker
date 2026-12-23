#include "cmd.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>

using namespace NIBR;

namespace CMDARGS_SELECT {
    std::string inp_fname;
    std::string out_fname;

    CLI::Option* selectOpt  = NULL;
    CLI::Option* labelOpt   = NULL;
    CLI::Option* randomOpt  = NULL;
    CLI::Option* orderedOpt = NULL;

    std::string select_fname             = "";
    std::vector<std::string> label_list  = std::vector<std::string>();
    int select_random                    = 0;
    std::vector<int> select_ordered      = {0,0};

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SELECT;

void run_select()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_fname,force,{inp_fname, select_fname, label_list.empty() ? std::string() : label_list[0]})) return;
    if (!ensureNoTrk(out_fname)) return;

    int optCounter = 0;
    if (*selectOpt)  optCounter++;
    if (*labelOpt)   optCounter++;
    if (*randomOpt)  optCounter++;
    if (*orderedOpt) optCounter++;

    if ( (optCounter==0) || (optCounter>1) ) {
        NIBR::disp(MSG_ERROR, "Need exactly one selection option. Use either \"random\", \"ordered\", \"selection\" or \"label\".");
        return;
    }

    bool trxToTrx = (getFileExtension(inp_fname) == "trx" && getFileExtension(out_fname) == "trx");
    NIBR::TractogramReader tractogram(inp_fname, trxToTrx /*preload*/, trxToTrx /*loadTrxFields*/);
    if (!tractogram.isReady()) return;

    int N = tractogram.numberOfStreamlines;

    std::vector<size_t> select;

    if(*selectOpt){

        FILE *selectFile;
        selectFile = fopen(select_fname.c_str(), "rb");

        if (selectFile == NULL) {
            NIBR::disp(MSG_ERROR, "Can't read \"selection\" file: %s.", select_fname.c_str());
            return;
        }

        uint8_t tmp;
        for (int n = 0; n < N; n++) {
            std::fread(&tmp, sizeof(uint8_t), 1, selectFile);
            if (tmp > 0)
                select.push_back(n);
        }
        fclose(selectFile);

        writeTractogram(out_fname, &tractogram, select);

    } else if (*labelOpt) {

        if (label_list.size() < 2) {
            NIBR::disp(MSG_ERROR, "Need at least two inputs for \"label\" option. Use --label <file>,<label1>,<label2>,...");
            return;
        }

        std::string label_fname = label_list[0];
        std::vector<int64_t> labels;
        for (size_t i=1; i<label_list.size(); i++) {
            try {
                std::size_t length = 0;
                labels.push_back(std::stoll(label_list[i], &length));
                if (length != label_list[i].size()) throw std::invalid_argument(label_list[i]);
            } catch (const std::exception& e) {
                NIBR::disp(MSG_ERROR, "Invalid label value: %s. Must be an integer.", label_list[i].c_str());
                return;
            }
        }

        // Read the binary label file. The data type is found using the file size.
        FILE *labelFile = fopen(label_fname.c_str(), "rb");
        if (labelFile == NULL) {
            NIBR::disp(MSG_ERROR, "Can't read \"labels\" file: %s.", label_fname.c_str());
            return;
        }

        std::vector<char> buffer(2*std::size_t(N)*sizeof(int64_t) + 1); // One more byte, to find out if the file is larger
        const std::size_t fileSize = fread(buffer.data(), 1, buffer.size(), labelFile);
        fclose(labelFile);

        const bool isPair = (N > 0) && (fileSize == 2*std::size_t(N)*sizeof(int64_t));   // Output of the harp command
        if (isPair && (labels.size() % 2 != 0)) {
            NIBR::disp(MSG_ERROR, "Each label in this file has two numbers. Use --label <file>,<label1 number1>,<label1 number2>,... e.g. %s,4,201", label_fname.c_str());
            return;
        }

        std::vector<int64_t> streamline_labels(isPair ? 2*std::size_t(N) : std::size_t(N));

        if (fileSize == std::size_t(N)*sizeof(uint16_t)) {
            for (int n = 0; n < N; n++) { uint16_t v; std::memcpy(&v, &buffer[n*sizeof(v)], sizeof(v)); streamline_labels[n] = v; }
            for (int64_t label : labels) {
                if (label < 0 || label > 65535) {
                    NIBR::disp(MSG_ERROR, "Label value out of range (0-65535): %s.", std::to_string(label).c_str());
                    return;
                }
            }
        } else if (fileSize == std::size_t(N)*sizeof(int32_t)) {
            for (int n = 0; n < N; n++) { int32_t  v; std::memcpy(&v, &buffer[n*sizeof(v)], sizeof(v)); streamline_labels[n] = v; }
        } else if (isPair || (fileSize == std::size_t(N)*sizeof(int64_t))) {
            std::memcpy(streamline_labels.data(), buffer.data(), fileSize);
        } else {
            NIBR::disp(MSG_ERROR, "Label file size does not match number of streamlines. The file must have %d labels, with uint16, int32 or int64 data type. Labels can also have two int64 numbers.", N);
            return;
        }

        // Select streamlines with matching labels
        for (std::size_t n = 0; n < std::size_t(N); n++) {
            if (isPair) {
                const int64_t a = streamline_labels[2*n], b = streamline_labels[2*n+1];
                for (std::size_t i = 0; i < labels.size(); i += 2) {
                    if (((labels[i] == a) && (labels[i+1] == b)) || ((labels[i] == b) && (labels[i+1] == a))) {
                        select.push_back(n);
                        break;
                    }
                }
            } else if (std::find(labels.begin(), labels.end(), streamline_labels[n]) != labels.end()) {
                select.push_back(n);
            }
        }

        writeTractogram(out_fname, &tractogram, select);

    } else if(*randomOpt){

        if (select_random<0) select_random = 0;
        if (select_random>N) select_random = N;

        RandomDoer r;

        std::vector<size_t> allInd;
        allInd.resize(N);
        for (auto i=0; i<N; i++)
            allInd[i] = i;

        std::shuffle(std::begin(allInd), std::end(allInd), r.getGen());
        select.insert(select.begin(),allInd.begin(),allInd.begin()+select_random);
        std::sort(select.begin(), select.end()); // match sorted order of writeTractogram

        NIBR::writeTractogram(out_fname, &tractogram, select);

    } else {

        if (select_ordered[0] <= 0) {
            NIBR::disp(MSG_WARN, "Index can't be 0 or smaller. We will use 1 instead.");
            select_ordered[0] = 1;
        }

        if (select_ordered[1] <= 0) {
            NIBR::disp(MSG_WARN, "Index can't be 0 or smaller. We will use 1 instead.");
            select_ordered[1] = 1;
        }

        if (select_ordered[0]  > N) {
            NIBR::disp(MSG_WARN, "Index can't be larger than %d. We will use %d instead.", N, N);
            select_ordered[0] = N;
        }

        if (select_ordered[1]  > N) {
            NIBR::disp(MSG_WARN, "Index can't be larger than %d. We will use %d instead.", N, N);
            select_ordered[1] = N;
        }

        for (int i = select_ordered[0]; i < (select_ordered[1]+1); i++)
            select.push_back(i-1);

        NIBR::writeTractogram(out_fname, &tractogram, select);

    }

    if (select.size() == 0)
        disp(MSG_INFO,"Output is empty.");
    else if (select.size() == 1)
        disp(MSG_INFO,"1 streamline is written.");
    else
        disp(MSG_INFO,"%d streamlines are written.", select.size());

    return;
}
  
  
void select(CLI::App* app) 
{  

    app->description("selects streamlines from a tractogram");

    app->add_option("<input_tractogram>",           inp_fname,          "Input tractogram (.trx, .vtk, .tck, .trk)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_tractogram>",          out_fname,          "Output tractogram (.trx, .vtk, .tck)")
        ->required();    
    
    selectOpt = app->add_option("--selection, -s",  select_fname,       "File with binary values that mark selected streamlines with 1 and others with 0");    
    labelOpt  = app->add_option("--label, -l",      label_list,         "Select streamlines given a binary (uint16, int32 or int64) file and a list of labels, e.g. labels.bin,10,223,3232. The file has one label for each streamline. Labels from the harp command have two numbers in any order, e.g. labels.bin,4,201,-4,0 selects the streamlines with the labels 4,201 and -4,0.")->delimiter(',');
    randomOpt = app->add_option("--random, -r",     select_random,      "Random tractogram file creating. One input required, total count for random lines")->expected(1);
    orderedOpt= app->add_option("--ordered, -o",    select_ordered,     "Ordered tractogram file creating. Two inputs required, begin and end index")->expected(2)->delimiter(' ');

    app->add_option("--numberOfThreads, -n",        numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",                verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",                    force,              "Force overwriting of existing file");

    app->callback(run_select);
    
} 

