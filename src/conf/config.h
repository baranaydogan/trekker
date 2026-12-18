#pragma once

#include "nibrary.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif

#include "CLI11.hpp"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

static std::string TREKKER_EXE_STRING = "Trekker-v" + std::to_string(TREKKER_VERSION_MAJOR) + "." + 
                                                      std::to_string(TREKKER_VERSION_MINOR) + "." + 
                                                      std::to_string(TREKKER_VERSION_PATCH);

void parseCommon(int& numberOfThreads, std::string verbose);

// Returns false if the output can't be written, i.e., it already exists and force is not used, or it is one of the input files.
// Input files should be given when they are still being read while the output is written. Otherwise both would be lost.
bool parseForceOutput(std::string out_fname, bool force, const std::vector<std::string>& inp_fnames = {});
void setInfo(CLI::App* app, const std::string& information);
void displayHelp(const std::string& text);

extern std::string TREKKER_CMD_LINE;