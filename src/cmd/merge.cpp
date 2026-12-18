#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_MERGE {
    std::vector<std::string>  inp_fnames;
    std::vector<std::string>  exc_fnames;
    std::string   out_fname = "";
    bool glue               = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_MERGE;

// Files are in the same order as the inputs. Files that match the same wildcard are sorted.
std::vector<std::string> resolveInputPatterns(const std::vector<std::string>& patterns_or_files) {

    // Create list of files to include
    std::vector<std::string> resolvedFiles;

    for (const std::string& inp : patterns_or_files) {

        // Names of existing files are used as they are, since they can have characters with a special meaning in wildcards
        std::error_code ec;
        std::vector<std::string> tmp = std::filesystem::is_regular_file(inp,ec) ? std::vector<std::string>{inp} : getMatchingFiles(inp);
        std::sort(tmp.begin(), tmp.end());

        if (tmp.empty()) disp(MSG_WARN, "No files found for: %s", inp.c_str());

        for (const std::string& f : tmp) {

            const auto ext = getFileExtension(f);
            if ((ext != "trx") && (ext != "vtk") && (ext != "tck") && (ext != "trk") && !isSurfaceFile(f)) continue;

            // Same file can be given in different ways, e.g., a.vtk and ./a.vtk
            const std::string path = std::filesystem::absolute(f).lexically_normal().string();
            if (std::find(resolvedFiles.begin(), resolvedFiles.end(), path) == resolvedFiles.end()) resolvedFiles.push_back(path);
        }
    }

    // Confirm existance of files
    std::vector<int> indicesToRemove;

    for (std::size_t n = 0; n < resolvedFiles.size(); n++) {
        std::ifstream testFile(resolvedFiles[n]);
        if (!testFile) {
            disp(MSG_WARN, "File not found or not accessible: %s", resolvedFiles[n].c_str());
            indicesToRemove.push_back(n);
        }
        testFile.close();
    }

    NIBR::removeIdx(resolvedFiles,indicesToRemove);

    return resolvedFiles;

}

static void mergeSurfaces(const std::vector<std::string>& files)
{

    if (!ensureSURF(out_fname)) return;

    NIBR::Surface out;

    if (glue) {

        NIBR::Surface surf1, surf2;
        if (!readSurface(surf1,files[0])) return;
        if (!readSurface(surf2,files[1])) return;

        out = surfGlueBoundaries(surf1,surf2);

        if (out.nv < 1) {
            disp(MSG_ERROR,"Surface meshes can't be glued. Both of them must be open.");
            return;
        }

    } else {

        for (size_t i = 0; i < files.size(); ++i) {
            disp(MSG_INFO, "Processing input file (%zu/%zu): %s", i + 1, files.size(), files[i].c_str());
            NIBR::Surface surf;
            if (!readSurface(surf,files[i])) return;
            out = surfMerge(out,surf);
        }

    }

    if (out.write(out_fname)) disp(MSG_INFO, "Finished merging. Total vertices written: %d", out.nv);
}

void run_merge()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_fname,force)) return;

    // Exactly two surface meshes can be glued. Wildcards are not accepted, so that it is always clear which ones are used.
    if (glue) {
        bool hasWildcard = false;
        for (const auto& inp : inp_fnames) {
            std::error_code ec;
            if ((inp.find_first_of("*?") != std::string::npos) && !std::filesystem::is_regular_file(inp,ec)) hasWildcard = true;
        }
        if ((inp_fnames.size() != 2) || hasWildcard || !exc_fnames.empty()) {
            disp(MSG_ERROR,"The --glue option requires exactly two surface meshes, without wildcards or the --exclude option.");
            return;
        }
    }

    auto filesToInc = resolveInputPatterns(inp_fnames);
    auto filesToExc = resolveInputPatterns(exc_fnames);
    
    std::vector<int> indicesToExclude;
    for (std::size_t n = 0; n < filesToInc.size(); n++) {
        for (const auto& exc : filesToExc) {
            if (filesToInc[n] == exc) indicesToExclude.push_back(n);
        }
    }
    NIBR::removeIdx(filesToInc,indicesToExclude);

    if (filesToInc.empty()) {
        disp(MSG_ERROR, "No input files found after resolving patterns.");
        return;
    }

    // A wildcard can also match an output from a previous run
    if (!parseForceOutput(out_fname,force,filesToInc)) return;

    // Inputs must be either all tractograms or all surface meshes
    std::string aTractogram, aSurface;
    for (const auto& f : filesToInc) {
        (isSurfaceFile(f) ? aSurface : aTractogram) = f;
    }

    if (glue && ((filesToInc.size() != 2) || !aTractogram.empty())) {
        disp(MSG_ERROR,"The --glue option requires exactly two different surface meshes.");
        return;
    }

    if (!aTractogram.empty() && !aSurface.empty()) {
        disp(MSG_ERROR,"Tractograms and surface meshes can't be merged together. For example, %s is a surface mesh but %s is not. Use --exclude to leave out files that match a wildcard.", aSurface.c_str(), aTractogram.c_str());
        return;
    }

    if (!aSurface.empty()) {
        mergeSurfaces(filesToInc);
        return;
    }

    if (!ensureNoTrk(out_fname)) return;

    std::sort(filesToInc.begin(), filesToInc.end());

    disp(MSG_DEBUG, "Found %zu unique tractogram files to merge:", filesToInc.size());
    for (size_t i = 0; i < filesToInc.size(); ++i) {
        disp(MSG_DEBUG, "  Input %zu: %s", i + 1, filesToInc[i].c_str());
    }

    // Merge tractograms
    TractogramWriter writer(out_fname);
    if (!writer.isValid()) return;

    if (!writer.open()) {
        disp(MSG_FATAL, "Failed to open output file for writing: %s", out_fname.c_str());
        return;
    }

    disp(MSG_INFO, "Starting to merge %zu tractogram(s) into %s...", filesToInc.size(), out_fname.c_str());

    for (size_t i = 0; i < filesToInc.size(); ++i) {

        const std::string& current_inp_fname = filesToInc[i];

        disp(MSG_INFO, "Processing input file (%zu/%zu): %s", i + 1, filesToInc.size(), current_inp_fname.c_str());

        TractogramReader reader(current_inp_fname);
        if (!reader.isReady()) {
            disp(MSG_ERROR, "Failed to initialize reader for %s. Skipping this file.", current_inp_fname.c_str());
            writer.close();
            return;
        }

        if (reader.numberOfStreamlines == 0) {
            disp(MSG_WARN, "Input file %s contains 0 streamlines.", current_inp_fname.c_str());
            continue;
        }

        reader.reset();

        int  batch_size                 = 50000;
        int  streamlines_in_batch       = 0;
        long streamlines_from_this_file = 0;
        int  batch_count_this_file      = 0;

        while (true) {

            NIBR::StreamlineBatch batch = reader.getNextStreamlineBatch(batch_size);
            streamlines_in_batch  = batch.size();

            if (streamlines_in_batch == 0) break;

            if (!writer.writeBatch(std::move(batch))) {
                disp(MSG_ERROR, "Failed to write batch from %s to output. Aborting merge.", current_inp_fname.c_str());
                writer.close();
                return;
            }
            streamlines_from_this_file += streamlines_in_batch;
            batch_count_this_file++;
            if (batch_count_this_file % 50 == 0 && streamlines_from_this_file > 0) { // Progress for large files
                 disp(MSG_DEBUG, "  ... %ld streamlines merged from %s ...", streamlines_from_this_file, current_inp_fname.c_str());
            }
        }
        disp(MSG_DEBUG, "Finished processing %s. Added %ld streamlines to output.", current_inp_fname.c_str(), streamlines_from_this_file);
    }

    if (!writer.close()) {
        disp(MSG_FATAL, "Failed to finalize and close output tractogram: %s", out_fname.c_str());
    } else {
        disp(MSG_INFO, "Finished merging. Total streamlines written: %ld", writer.getFinalStreamlineCount());
    }

    return;

}


void merge(CLI::App* app)
{

    app->description("merges tractograms or surface meshes");

    app->add_option("<output>",              out_fname,          "Output tractogram (.trx, .vtk, .tck) or surface mesh (.vtk, .gii). It can't be one of the included files, also when it matches a wildcard. Use --exclude in that case.")
        ->required();

    app->add_option("--include,-i",          inp_fnames,         "List of files or wildcards to include in the output. They must be either all tractograms (.trx, .vtk, .tck, .trk) or all surface meshes (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm), e.g.1. inp1.vtk inp2.tck, e.g.2. inp*.vtk, e.g.3. inp1*.tck inp2*.vtk")
        ->required()
        ->delimiter(' ');
    
    app->add_option("--exclude,-e",          exc_fnames,         "List of files or wildcards to exclude. These files are excluded even if they match the input wildcards")
        ->delimiter(' ');

    app->add_flag("--glue,-g",               glue,               "Glues the boundaries of two open surface meshes. Requires exactly two surface meshes, without wildcards or the --exclude option.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Inputs can be tractograms or surface meshes, which are detected automatically. Only the meshes are merged for surfaces. Fields of the input surfaces are not written to the output.");

    app->callback(run_merge);
    
}

