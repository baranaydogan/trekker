#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_SURFACE_CALCFIBERFLUX {
    std::string inp_surface;
    std::string inp_FOD;
    std::string field_name;
    float amount            = 0;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_SURFACE_CALCFIBERFLUX;

void run_surface_calcFiberFlux()
{

    parseCommon(numberOfThreads,verbose);
    if (!ensureVTK(inp_surface)) return;

    NIBR::Surface surf;
    if (!readSurface(surf,inp_surface,true)) return;

    const std::string name_1 = "face_" + field_name;
    const std::string name_2 = "vertex_" + field_name;

    for (const auto& field : surf.fields) {
        if (!force && ((field.name == name_1) || (field.name == name_2))) {
            disp(MSG_ERROR,"Field \"%s\" already exists in the surface mesh. Use --force or -f to overwrite it.", field.name.c_str());
            return;
        }
    }

    NIBR::FOD_Image img(inp_FOD);
    if (!img.read()) return;

    // Flux is computed on the inflated surface, but it is written on the input surface
    NIBR::Surface inflated = surfMoveVerticesAlongNormal(surf,amount);
    inflated.calcCentersOfFaces();
    inflated.calcNormalsOfFaces();
    inflated.calcAreasOfFaces();
    inflated.getNeighboringFaces();

    std::vector<float> flux_face(surf.nf,0.0f);
    std::vector<float> flux_vertex(surf.nv,0.0f);

    auto run_face = [&](const NIBR::MT::TASK& task)->void {

        float flux = 0;
        for (const auto& dir : HALFSPHEREVERT) {
            float v[3]              = {dir[0],dir[1],dir[2]};
            float fiberContribution = img.getFODamp(inflated.centersOfFaces[task.no],v)*HALFSPHEREVERTAREA/(2*M_PI);
            float crossSection      = dot(v,inflated.normalsOfFaces[task.no])*inflated.areasOfFaces[task.no];
            flux += std::fabs(fiberContribution*crossSection);
        }
        flux_face[task.no] = flux;

    };
    NIBR::MT::MTRUN(surf.nf, numberOfThreads, "Mapping values on faces", run_face);

    auto run_vertex = [&](const NIBR::MT::TASK& task)->void {

        const auto& faces = inflated.neighboringFaces[task.no];
        if (faces.empty()) return;

        for (int f : faces) flux_vertex[task.no] += flux_face[f];
        flux_vertex[task.no] /= float(faces.size());

    };
    NIBR::MT::MTRUN(surf.nv, numberOfThreads, "Mapping values on vertices", run_vertex);

    surf.deleteField(name_1);
    surf.deleteField(name_2);
    surf.fields.push_back(surf.makeFaceField(name_1,flux_face));
    surf.fields.push_back(surf.makeVertField(name_2,flux_vertex));
    surf.write(inp_surface);
}

void surface_calcFiberFlux(CLI::App* app)
{

    app->description("computes fiber flux through a surface mesh (.vtk only)");

    app->add_option("<input_surface>", inp_surface, "Input surface mesh (.vtk). The file is modified in place.")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<input_FOD>", inp_FOD, "Input FOD image (.nii, .nii.gz)")
        ->required()
        ->check(CLI::ExistingFile);

    app->add_option("<field_name>", field_name, "Name to use for the flux fields, which are written as face_<field_name> and vertex_<field_name>")
        ->required();

    app->add_option("--inflate",             amount,             "Computes the flux after moving the vertices in the direction of the surface normals by the given amount. The mesh itself is not modified. Default=0.");

    app->add_option("--numberOfThreads, -n", numberOfThreads,    "Number of threads.");
    app->add_option("--verbose, -v",         verbose,            "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,              "Force overwriting of existing fields");

    app->callback(run_surface_calcFiberFlux);

}
