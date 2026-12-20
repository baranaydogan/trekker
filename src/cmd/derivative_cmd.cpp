#include "cmd.h"

void derivative_cmd(CLI::App* app)
{
    app->description("directional derivatives of structural connectivity");
    app->require_subcommand(1);

    derivative_index2surface(app->add_subcommand("index2surface", ""));
    derivative_recon(app->add_subcommand("recon", ""));
    derivative_proc(app->add_subcommand("proc", ""));
}
