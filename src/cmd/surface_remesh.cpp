#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_REMESH {
    std::string inp_surface;
    std::string out_surface;
    std::string inp_template = "";

    int vertexCount         = 0;
    float factor            = 0;
    float faceArea          = 0;
    int smooth              = 1;
    float anisotropy        = 0;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_REMESH;

void run_surface_remesh()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureSURF(out_surface)) return;
    if (!parseForceOutput(out_surface,force)) return;

    if ((int(vertexCount!=0) + int(factor!=0) + int(faceArea!=0) + int(!inp_template.empty())) > 1) {
        disp(MSG_ERROR,"Please use only one of the --vertexCount, --faceArea, -x and --template options.");
        return;
    }

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface)) return;

    surf.calcArea();
    disp(MSG_DETAIL,"Input mesh     aveFaceArea/vertexCount/faceCount/totArea: %.4f / %d / %d / %.4f", surf.area/float(surf.nf),surf.nv,surf.nf,surf.area);

    if (!inp_template.empty()) {
        NIBR::Surface temp;
        if (!readSurface(temp,inp_template)) return;
        temp.calcArea();
        disp(MSG_DETAIL,"Template mesh  aveFaceArea/vertexCount/faceCount/totArea: %.4f / %d / %d / %.4f", temp.area/float(temp.nf),temp.nv,temp.nf,temp.area);
        faceArea = temp.area/float(temp.nf);
    }

    int newVertexCount = surf.nv;
    if (vertexCount != 0) newVertexCount = vertexCount;
    if (factor      != 0) newVertexCount = surf.nv*factor;
    if (faceArea    != 0) newVertexCount = surf.area/faceArea*0.5f; // This is an approximation

    if (newVertexCount < 3) {
        disp(MSG_ERROR,"Improper remeshing parameters (number of output vertices can't be smaller than 3).");
        return;
    }

    auto out = surfRemesh(surf,newVertexCount,smooth,anisotropy);
    out.calcArea();
    disp(MSG_DETAIL,"Remeshed mesh  aveFaceArea/vertexCount/faceCount/totArea: %.4f / %d / %d / %.4f", out.area/float(out.nf),out.nv,out.nf,out.area);

    out.write(out_surface);
}

void surface_remesh(CLI::App* app)
{

    app->description("remeshes a surface mesh");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<output_surface>", out_surface, "Output surface mesh (.vtk, .gii)")
        ->required();

    app->add_option("--vertexCount",         vertexCount,        "Vertex count in the remeshed surface");
    app->add_option("--faceArea",            faceArea,           "Average face area of the remeshed surface");
    app->add_option("-x",                    factor,             "Vertex count in the remeshed surface will be x times the vertex count in the input mesh");
    app->add_option("--template,-t",         inp_template,       "Template surface to approximately match the average area of a face")
        ->check(CLI::ExistingFile);
    app->add_option("--smooth,-s",           smooth,             "Number of Laplacian smoothing iterations for face normals. This does not smooth the mesh itself, but it is needed particularly for anisotropic remeshing. Default=1.");
    app->add_option("--anisotropy,-a",       anisotropy,         "Anisotropy factor. Default=0.");

    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing file");

    setInfo(app, "Only one of the --vertexCount, --faceArea, -x and --template options can be used. If none of them are used, then the vertex count of the input mesh is used.");

    app->callback(run_surface_remesh);

}
