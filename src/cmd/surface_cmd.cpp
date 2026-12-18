#include "cmd.h"

void surface_cmd(CLI::App* app)
{
    app->description("surface commands");
    app->require_subcommand(1);

    surface_convert(app->add_subcommand("convert", ""));
    surface_splitConnectedComponents(app->add_subcommand("splitConnectedComponents", ""));
    surface_fieldRemove(app->add_subcommand("fieldRemove", ""));
    surface_fieldExport(app->add_subcommand("fieldExport", ""));
    surface_fieldImport(app->add_subcommand("fieldImport", ""));
    surface_extractFSannotTable(app->add_subcommand("extractFSannotTable", ""));
    surface_shiftVerticesBetweenSurfaces(app->add_subcommand("shiftVerticesBetweenSurfaces", ""));
    surface_removeVertices(app->add_subcommand("removeVertices", ""));
    surface_selectVertices(app->add_subcommand("selectVertices", ""));
    surface_replaceVertices(app->add_subcommand("replaceVertices", ""));
    surface_remesh(app->add_subcommand("remesh", ""));
    surface_repair(app->add_subcommand("repair", ""));
    surface_smooth(app->add_subcommand("smooth", ""));
    surface_merge(app->add_subcommand("merge", ""));
    surface_diff(app->add_subcommand("diff", ""));
    surface_flipNorm(app->add_subcommand("flipNorm", ""));
    surface_inflate(app->add_subcommand("inflate", ""));
    surface_splitWithPlane(app->add_subcommand("splitWithPlane", ""));
    surface_map2image(app->add_subcommand("map2image", ""));
    surface_calcFiberFlux(app->add_subcommand("calcFiberFlux", ""));
    surface_curvature(app->add_subcommand("curvature", ""));
}
