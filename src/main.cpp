#include "conf/config.h"
#include "cmd/cmd.h"

using namespace NIBR;

std::string TREKKER_CMD_LINE;

int main(int argc, char *argv[]) {

    NIBR::INITIALIZE();

    for(int i=0; i<argc; i++) {
        TREKKER_CMD_LINE += std::string(argv[i]) + " ";
    }

    // Parse input
    CLI::App app(TREKKER_EXE_STRING);
    
    argv = app.ensure_utf8(argv);

    std::vector<std::string> args = joinTrackValues(std::vector<std::string>(argv, argv+argc));
    std::vector<char*>       argPtrs;
    for (auto& arg : args) argPtrs.push_back(&arg[0]);
    argPtrs.push_back(NULL);
    argc = int(args.size());
    argv = argPtrs.data();

    app.footer("----------" + TREKKER_EXE_STRING + "---------\n© Copyright 2026, Dogu Baran Aydogan, baran.aydogan@uef.fi\n");
    // app.failure_message(CLI::FailureMessage::help);

    app.require_subcommand(1);
    
    addColor(app.add_subcommand("addColor", ""));
#ifdef ENABLE_AUTOENCODER
    autoencoder_cmd(app.add_subcommand("autoencoder", ""));
#endif
    convert(app.add_subcommand("convert", ""));
    derivative_cmd(app.add_subcommand("derivative", ""));
    diff(app.add_subcommand("diff", ""));
    dMRI_cmd(app.add_subcommand("dMRI", ""));
    fieldExport(app.add_subcommand("fieldExport", ""));
    fieldImport(app.add_subcommand("fieldImport", ""));
    fieldRemove(app.add_subcommand("fieldRemove", ""));
    filter(app.add_subcommand("filter", ""));
    harp(app.add_subcommand("harp", ""));
    image_cmd(app.add_subcommand("image", ""));
    info(app.add_subcommand("info", ""));
    merge(app.add_subcommand("merge", ""));
    prepHarp(app.add_subcommand("prepHarp", ""));
    prepSuperpeaks(app.add_subcommand("prepSuperpeaks", ""));
    purifibre(app.add_subcommand("purifibre", ""));
    report(app.add_subcommand("report", ""));
    resample(app.add_subcommand("resample", ""));
    select(app.add_subcommand("select", ""));
    surface_cmd(app.add_subcommand("surface", ""));
    track(app.add_subcommand("track", ""));
    track2img(app.add_subcommand("track2img", ""));
    track2surf(app.add_subcommand("track2surf", ""));  
    transform(app.add_subcommand("transform", ""));

    std::vector<std::string> subcommands = {
        "addColor",
#ifdef ENABLE_AUTOENCODER
        "autoencoder",
#endif
        "convert",
        "derivative",
        "diff",
        "dMRI",
        "fieldExport",
        "fieldImport",
        "fieldRemove",
        "filter",
        "harp",
        "image",
        "info", 
        "merge",
        "prepHarp",
        "prepSuperpeaks",
        "purifibre",
        "report",
        "resample",
        "select",
        "surface",
        "track",
        "track2img",
        "track2surf",
        "transform",
    };

    // dMRI and subcommands
    const std::string dMRI_name                 = "dMRI";
    const std::string recon_name                = "recon";
    const std::string tran_shi_2015_name        = "tran_shi_2015";

    // Trekker is called alone. Display help and terminate.
    if (argc == 1) {
        displayHelp(app.help());
        NIBR::TERMINATE();
        return EXIT_SUCCESS;
    }

    // If trekker is called with a single subcommand, display help and terminate.
    if (argc == 2) {
        for (int i = 1; i < argc; ++i) {
            for (const std::string& name : subcommands) {
                if ((argv[i] == name) && (i == (argc-1))) {
                    displayHelp(app.get_subcommand(name)->help());
                    NIBR::TERMINATE();
                    return EXIT_SUCCESS;
                }
            }
        }
    }

    // Handle dMRI recon
    if (argc == 3) {
        if ((argv[1] == dMRI_name ) && (argv[2] == recon_name)) {
            displayHelp(app.get_subcommand(dMRI_name)->get_subcommand(recon_name)->help());
            NIBR::TERMINATE();
            return EXIT_SUCCESS;
        }
    }

    // Handle dMRI recon tran_shi_2015
    if (argc == 4) {
        if ((argv[1] == dMRI_name) && (argv[2] == recon_name) && (argv[3] == tran_shi_2015_name)) {
            displayHelp(app.get_subcommand(dMRI_name)->get_subcommand(recon_name)->get_subcommand(tran_shi_2015_name)->help());
            NIBR::TERMINATE();
            return EXIT_SUCCESS;
        }
    }

    // Handle derivative, image and surface subcommands
    for (const std::string group : {"derivative", "image", "surface"}) {
        if ((argc == 3) && (argv[1] == group)) {
            for (const CLI::App* sub : app.get_subcommand(group)->get_subcommands([](const CLI::App*){return true;})) {
                if (argv[2] == sub->get_name()) {
                    displayHelp(sub->help());
                    NIBR::TERMINATE();
                    return EXIT_SUCCESS;
                }
            }
        }
    }

#ifdef ENABLE_AUTOENCODER
    // autoencoder and subcommands
    const std::string autoencoder_name          = "autoencoder";
    const std::string decode_name               = "decode";
    const std::string encode_name               = "encode";
    const std::string findClusterCenters_name   = "findClusterCenters";
    const std::string modelTest_name            = "modelTest";

    // Handle autoencoder encode
    if (argc == 3) {
        if ((argv[1] == autoencoder_name) && (argv[2] == encode_name)) {
            displayHelp(app.get_subcommand(autoencoder_name)->get_subcommand(encode_name)->help());
            NIBR::TERMINATE();
            return EXIT_SUCCESS;
        }
    }

    // Handle autoencoder decode
    if (argc == 3) {
        if ((argv[1] == autoencoder_name) && (argv[2] == decode_name)) {
            displayHelp(app.get_subcommand(autoencoder_name)->get_subcommand(decode_name)->help());
            NIBR::TERMINATE();
            return EXIT_SUCCESS;
        }
    }

    // Handle autoencoder findClusterCenters
    if (argc == 3) {
        if ((argv[1] == autoencoder_name) && (argv[2] == findClusterCenters_name)) {
            displayHelp(app.get_subcommand(autoencoder_name)->get_subcommand(findClusterCenters_name)->help());
            NIBR::TERMINATE();
            return EXIT_SUCCESS;
        }
    }

    // Handle autoencoder modelTest
    if (argc == 3) {
        if ((argv[1] == autoencoder_name) && (argv[2] == modelTest_name)) {
            displayHelp(app.get_subcommand(autoencoder_name)->get_subcommand(modelTest_name)->help());
            NIBR::TERMINATE();
            return EXIT_SUCCESS;
        }
    }
#endif

    // Execute program
    try {
        CLI11_PARSE(app,argc,argv);
    } catch (const CLI::ParseError &e) {
        NIBR::TERMINATE();
        return EXIT_SUCCESS;
    }

    NIBR::TERMINATE();
    return (NIBR::ERROR_COUNT() > 0) ? EXIT_FAILURE : EXIT_SUCCESS;

}

