#include "cmd.h"
#include <algorithm>
#include <stdio.h>
#include <fstream>
#include <iostream>

using namespace NIBR;

namespace CMDARGS_TRANSFORM {
    std::string inp_fname;
    std::string out_fname;
    std::string trans;

    bool invert             = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_TRANSFORM;

static float determinant(const float (&M)[4][4])
{
    return M[0][0]*(M[1][1]*M[2][2]-M[1][2]*M[2][1]) - M[0][1]*(M[1][0]*M[2][2]-M[1][2]*M[2][0]) + M[0][2]*(M[1][0]*M[2][1]-M[1][1]*M[2][0]);
}

static void transformSurface(float (&M)[4][4])
{

    NIBR::Surface surf;
    if (!readSurface(surf,inp_fname,true)) return;

    if (!surf.fields.empty() && (getFileExtension(out_fname) != "vtk")) {
        disp(MSG_WARN, "Fields of the surface mesh are not written to the output. Fields are only supported in .vtk files.");
    }

    float* rows[4] = {M[0],M[1],M[2],M[3]};
    surf.applyAffineTransform(rows);

    // Reflections turn the mesh inside out. This is corrected, so that the normals of the output point to the same side as the input.
    if (determinant(M) < 0) surf.flipNormalsOfFaces();

    if (surf.write(out_fname)) disp(MSG_INFO, "Surface mesh written to: %s", out_fname.c_str());
}

void run_transform()
{

    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_fname,force,{inp_fname, trans})) return;

    const bool isSurface = isSurfaceFile(inp_fname);
    if (isSurface ? !ensureSURF(out_fname) : !ensureNoTrk(out_fname)) return;

    std::ifstream file;
    file.open(trans.c_str());

    float M[4][4];
    for (int i=0; i<4; i++)
        for (int j=0; j<4; j++)
            M[i][j]=0;

    M[3][3] = 1;

    if (getFileExtension(trans)=="mat") {

        std::string values;
        getline(file,values);

        for (int i=0; i<3; i++)
            for (int j=0; j<4; j++)
                file >> M[i][j];

    } else if ((getFileExtension(trans)=="txt")) {

        std::string values;

        for (int i = 0; i < 3; i++) {
            std::getline(file,values);
            if (!values.empty()) {
                std::stringstream xyzt(values);
                xyzt >> M[i][0];
                xyzt >> M[i][1];
                xyzt >> M[i][2];
                xyzt >> M[i][3];
            }
        }

    }
    file.close();

    disp(MSG_DETAIL, "Read transform:");
    for (int i=0; i<4; i++) {
        disp(MSG_DETAIL, "[%.2f %.2f %.2f %.2f]", M[i][0],M[i][1],M[i][2],M[i][3]);
    }

    // This is also the case when the file can't be read, or its format is not supported
    if (!(std::fabs(determinant(M)) > 0)) {
        disp(MSG_ERROR, "Can't read a valid transform from: %s", trans.c_str());
        return;
    }

    if (invert) {
        float tmp[4][4];
        NIBR::inverseAffine(M,tmp);
        for (int i=0; i<4; i++)
            for (int j=0; j<4; j++)
                M[i][j] = tmp[i][j];

        disp(MSG_DETAIL, "Inverted transform:");
        for (int i=0; i<4; i++) {
            disp(MSG_DETAIL, "[%.2f %.2f %.2f %.2f]", M[i][0],M[i][1],M[i][2],M[i][3]);
        }
    }

    if (isSurface) {
        transformSurface(M);
        return;
    }

    NIBR::TractogramReader reader(inp_fname);
    if (!reader.isReady()) return;

    NIBR::TractogramWriter writer(out_fname);
    if (!writer.open()) {
        disp(MSG_FATAL, "Failed to open output file: %s", out_fname.c_str());
        return;
    }
    
    const size_t batch_size  = 50000;
    size_t       batch_count = 0;

    while (true) {

        NIBR::StreamlineBatch input_batch = reader.getNextStreamlineBatch(batch_size);

        if (input_batch.empty()) break;

        NIBR::MT::SET_DISP_RANGE(batch_count*batch_size,reader.numberOfStreamlines);

        NIBR::StreamlineBatch output_batch = NIBR::tractogramTransform(input_batch,M);

        if (!writer.writeBatch(std::move(output_batch))) {
            disp(MSG_ERROR, "Failed to write batch %d.", batch_count);
            break;
        }

        batch_count++;
        
    }

    if (!writer.close()) {
        disp(MSG_ERROR, "Failed to finalize and close output file.");
    } else {
        disp(MSG_INFO, "Processing finished successfully.");
    }    

    return;
}
  
  
void transform(CLI::App* app) 
{  

    app->description("transforms tractograms and surface meshes");

    app->add_option("<input>",                  inp_fname,          "Input tractogram (.trx, .vtk, .tck, .trk), or surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<transform>",              trans,              "4x4 transform matrix (.mat, .txt). (.mat is ANTs' format.)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output>",                 out_fname,          "Output tractogram (.trx, .vtk, .tck), or surface mesh (.vtk, .gii)")
        ->required();

    app->add_flag("--invert, -i",               invert,             "Apply inverse of the transform");

    app->add_option("--numberOfThreads, -n",    numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",            verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",                force,              "Force overwriting of existing file");

    setInfo(app, "The input can be a tractogram or a surface mesh, which is detected automatically. Fields of surface meshes are kept when both the input and the output are .vtk files. Values of the fields are not transformed.");

    app->callback(run_transform);
    
} 

