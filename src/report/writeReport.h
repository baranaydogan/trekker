#pragma once

#include "conf/config.h"

// Writes the report of a tractogram (.html), and only its measurements if out_metrics is not empty (.json).
// details is the text written by the track command (.json), or a similar one.
bool writeReport(const std::string& tractogram, const std::string& out, const NIBR::TractogramReport::Options& options, const std::string& details, const std::string& out_metrics = "");

std::string quoteJson(const std::string& text);
