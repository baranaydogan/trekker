#include "cmd.h"

void autoencoder_cmd(CLI::App* app)
{
    app->description("autoencoder commands");
    app->require_subcommand(1);

    autoencoder_encode(app->add_subcommand("encode", ""));
    autoencoder_decode(app->add_subcommand("decode", ""));
    autoencoder_findClusterCenters(app->add_subcommand("findClusterCenters", ""));
    autoencoder_modelTest(app->add_subcommand("modelTest", ""));
    autoencoder_matcher(app->add_subcommand("matcher", ""));
    autoencoder_matcherSelect(app->add_subcommand("matcherSelect", ""));
}
