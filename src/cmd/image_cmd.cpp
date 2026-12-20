#include "cmd.h"

void image_cmd(CLI::App* app)
{
    app->description("image commands");
    app->require_subcommand(1);

    image_crop(app->add_subcommand("crop", ""));
    image_isosurface(app->add_subcommand("isosurface", ""));
    image_map2surf(app->add_subcommand("map2surf", ""));
    image_map2track(app->add_subcommand("map2track", ""));
    image_math(app->add_subcommand("math", ""));
    image_pad(app->add_subcommand("pad", ""));
    image_resample(app->add_subcommand("resample", ""));
    image_sf2sh(app->add_subcommand("sf2sh", ""));
    image_sh2sf(app->add_subcommand("sh2sf", ""));
}
