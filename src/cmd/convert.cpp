#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_CONVERT {
    std::string  inp_fname;
    std::string  out_fname;
    std::string  reference = "";
    std::string  trx_dtype = "float32";
    std::string  mode      = "format";

    CLI::Option* dtype_option = NULL;

    bool ascii              = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_CONVERT; 

static void convertImage()
{

    if (!ensureIMGorMGH(out_fname)) return;
    if (!parseForceOutput(out_fname,force,{inp_fname})) return;

    if (ascii || (*dtype_option) || (mode!="format") || !reference.empty()) {
        disp(MSG_ERROR,"The --ascii, --dtype, --mode and --reference options are not available for images.");
        return;
    }

    NIBR::Image<float> header;
    NIBR::DATATYPE     type;
    if (!readImageHeader(header,inp_fname,type)) return;

    const bool success = withImageType(type, [&](auto val)->bool {
        NIBR::Image<decltype(val)> img(inp_fname);
        return img.read() && writeImageAs(img,type,out_fname);
    });

    if (success) disp(MSG_INFO,"Image written to: %s", out_fname.c_str());
}

static void convertSurface()
{

    if (!ensureSURF(out_fname)) return;
    if (!parseForceOutput(out_fname,force,{reference})) return;

    if (ascii || (*dtype_option)) {
        disp(MSG_ERROR,"The --ascii and --dtype options are only available for tractograms.");
        return;
    }

    if ((mode!="format") && (mode!="FSLtoRASmm") && (mode!="Freesurfer2RASmm")) {
        disp(MSG_ERROR,"Unknown conversion mode: %s. Mode can be \"FSLtoRASmm\", \"Freesurfer2RASmm\" or \"format\".", mode.c_str());
        return;
    }

    if ((mode!="format") && reference.empty()) {
        disp(MSG_ERROR,"Conversion to RASmm requires a reference image. Please use the --reference option to specify one.");
        return;
    }

    // The transform from Freesurfer's surface coordinates is only available in .mgz and .mgh images
    const std::string ref_ext = getFileExtension(reference);
    if ((mode=="Freesurfer2RASmm") && (ref_ext != "mgz") && (ref_ext != "mgh")) {
        disp(MSG_ERROR,"The \"Freesurfer2RASmm\" mode requires a .mgz or .mgh reference image, such as orig.mgz under the Freesurfer /mri directory.");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_fname)) return;

    if (mode == "FSLtoRASmm")       surf.convertFSLsurface2RASmm(reference);
    if (mode == "Freesurfer2RASmm") surf.convertFreesurferSurface2RASmm(reference);

    if (surf.write(out_fname)) disp(MSG_INFO, "Surface mesh written to: %s", out_fname.c_str());
}

void run_convert()
{ 

    parseCommon(numberOfThreads,verbose);

    if (isImageFile(inp_fname)) {
        convertImage();
        return;
    }

    if (isSurfaceFile(inp_fname)) {
        convertSurface();
        return;
    }

    if (mode != "format") {
        disp(MSG_ERROR,"The --mode option is only available for surface meshes.");
        return;
    }

    if (!parseForceOutput(out_fname,force,{inp_fname, reference})) return;

    std::string inp_ext = getFileExtension(inp_fname);
    std::string out_ext = getFileExtension(out_fname);

    if ( (out_ext == "trk") && ( (inp_ext == "tck") || (inp_ext == "vtk") ) && (reference == "") ) {
        disp(MSG_ERROR,"Conversion from .vtk/.tck to .trk requires a reference image to be specified using the --reference option.");
        return;
    }
    
    if ( (inp_ext == "trk") && ( (out_ext == "tck") || (out_ext == "vtk") ) && (reference == "") ) {
        disp(MSG_ERROR,"Conversion from .trk to .vtk/.tck requires a reference image to be specified using the --reference option.");
        return;
    }

    // Trk to trk conversion is ambigous if the user gives a reference image. For now let's not allow this. 
    // One can always first convert to vtk/tck and then to trk.
    if ( (inp_ext == "trk") && (out_ext == "trk") ) {
        disp(MSG_ERROR,"Nothing done. (.trk -> .trk conversion not supported.)");
        return;
    }


    // === Initialize TractogramReader ===
    NIBR::TractogramReader reader(inp_fname);
    if (!reader.isReady()) {
        disp(MSG_FATAL, "Failed to initialize TractogramReader for input file: %s", inp_fname.c_str());
        return;
    }
    disp(MSG_DEBUG, "Successfully initialized reader for %s. Streamlines found: %lu", inp_fname.c_str(), reader.numberOfStreamlines);

    // === Validate TRX dtype option ===
    if (out_ext == "trx") {
        if (trx_dtype != "float16" && trx_dtype != "float32") {
            disp(MSG_ERROR,"Invalid --dtype value: \"%s\". Must be float16 or float32.", trx_dtype.c_str());
            return;
        }
    }

    // === Create and Configure TractogramWriter ===
    NIBR::TractogramWriter writer(out_fname);
    if (ascii) writer.setVTKIsAscii(true);
    if (out_ext == "trx") writer.setTRXDtype(trx_dtype);
    if (!writer.isValid()) return;

    // === Handle reference image ===
    if (out_ext == "trk") {
        if (!reference.empty()) {
            NIBR::Image<bool> refImgForTrkHeader(reference);
            writer.setTRKReference(refImgForTrkHeader);
        } else {
            disp(MSG_FATAL, "trk output requires a reference image when input is not .trk, but reference is empty.");
            return;
        }
    }
    if (out_ext == "trx" && !reference.empty()) {
        NIBR::Image<bool> refImg(reference);
        writer.setTRXReference(refImg);
    }

    // === Perform Conversion ===
    disp(MSG_DEBUG, "Starting tractogram conversion from .%s to .%s...", inp_ext.c_str(), out_ext.c_str());
    
    if (!writer.open()) {
        disp(MSG_FATAL, "Failed to open output file for writing: %s", out_fname.c_str());
        return;
    }

    long totalStreamlinesProcessed  = 0;
    int  batch_size                 = 50000;
    int  batch_count                = 0;
    int  streamlines_in_batch       = 0;

    reader.reset();

    while (true) {

        NIBR::StreamlineBatch batch = reader.getNextStreamlineBatch(batch_size);

        streamlines_in_batch  = batch.size();

        if (streamlines_in_batch == 0) break;

        if (!writer.writeBatch(std::move(batch))) {
            disp(MSG_ERROR, "Failed to write batch %d to %s.", batch_count, out_fname.c_str());
            writer.close(); // Attempt to close to salvage what's written
            return; 
        }
        totalStreamlinesProcessed += streamlines_in_batch;
        batch_count++;
        if (batch_count > 0 && batch_count % 20 == 0) { // Progress update every 20 batches
            disp(MSG_DEBUG, "Processed %d batches, %ld streamlines written...", batch_count, totalStreamlinesProcessed);
        }
    }
    disp(MSG_DEBUG, "Finished reading input. Total batches processed: %d.", batch_count);

    if (!writer.close()) {
        disp(MSG_ERROR, "Failed to finalize and close output tractogram: %s", out_fname.c_str());
    } else {
        disp(MSG_INFO, "Tractogram conversion successful!");
        disp(MSG_INFO, "Output written to: %s", out_fname.c_str());
        disp(MSG_INFO, "Total streamlines written: %ld", writer.getFinalStreamlineCount());
        disp(MSG_INFO, "Total points written: %ld", writer.getFinalPointCount());
    }
       
}          
    
     
void convert(CLI::App* app)   
{ 


    app->formatter(std::make_shared<CustomHelpFormatter>());

    const std::string info = "The input can be a tractogram, a surface mesh or an image, which is detected automatically. Only the mesh is converted for surfaces. Fields of the input surface are not written to the output. Images keep their datatype if the output format supports it.\n\n\033[1mWARNING\033[0m: The .trk format has ambiguous definitions, leading to different interpretations by various software tools. For example, DSI Studio and TrackVis interpret this format differently. We follow the nibabel convention. Please ensure that conversions involving the .trk format are done accurately and are compatible with the software you have previously used.";

    setInfo(app,info);

    app->description("converts tractogram, surface mesh and image file formats");

    app->add_option("<input>",               inp_fname,          "Input tractogram (.trx, .vtk, .tck, .trk), surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm), or image (.nii, .nii.gz, .mgh, .mgz)")
        ->required()
        ->check(CLI::ExistingFile);
     
    app->add_option("<output>",              out_fname,          "Output tractogram (.trx, .vtk, .tck, .trk), surface mesh (.vtk, .gii), or image (.nii, .nii.gz, .mgh, .mgz)")
        ->required( );

    app->add_option("--reference,-r",        reference,          "Reference image. Required for .vtk/.tck → .trk. Optional for .trx output (sets VOXEL_TO_RASMM and DIMENSIONS). For surface meshes, it is required for the \"FSLtoRASmm\" and \"Freesurfer2RASmm\" modes. For \"Freesurfer2RASmm\", use the orig.mgz image under the Freesurfer /mri directory.")
        ->check(CLI::ExistingFile);

    app->add_option("--mode,-m",             mode,               "Conversion mode for surface meshes. Can be \"FSLtoRASmm\", \"Freesurfer2RASmm\" or \"format\". Default is \"format\", which only converts the file format.");
    
    app->add_flag("--ascii,-a",              ascii,              "Write ASCII output. Only available for tractograms, when the output is .vtk.");

    dtype_option = app->add_option("--dtype,-d",            trx_dtype,          "Coordinate dtype for .trx output (float16, float32). Default=float32. Files are smaller with float16, but points can move by more than 0.05 mm, which can change the regions where streamlines end.")
        ->default_val("float32");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    app->callback(run_convert);  
     
}

                       