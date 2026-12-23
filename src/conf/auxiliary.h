#pragma once

#include "config.h"

bool ensureVTK(std::string fname);
bool ensureVTKorTRX(std::string fname);
bool ensureNoTrk(std::string fname);
bool ensureSURF(std::string fname);
bool ensureIMG(std::string fname);
bool ensureIMGorMGH(std::string fname);

// Returns true if the file has an image extension (.nii, .nii.gz, .mgh, .mgz)
bool isImageFile(const std::string& fname);

// Returns true for surface meshes, and false for all other files. Both tractograms and surface meshes can be .vtk files, so the content of .vtk files is checked.
bool isSurfaceFile(const std::string& fname);

// Reads a surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm). Fields are only read from .vtk files.
bool readSurface(NIBR::Surface& surf, const std::string& fname, bool readFields = false);

// Reads an abnormality for prepHarp, either from a surface mesh (.vtk, .gii) or from an image (.nii, .nii.gz). Images are converted to a surface.
bool readAbnormality(NIBR::Surface& surf, const std::string& fname, float faceArea);

// Checks if a Freesurfer .annot file has one value for each vertex of the surface
bool ensureAnnotMatchesSurface(const std::string& annot_fname, const NIBR::Surface& surf);

// Makes a vertex field that is 1 where isSelected is true, and 0 elsewhere. Values are read either from a mask file or from a field of the surface.
bool makeVertexMask(NIBR::Surface& surf, const std::string& mask_fname, const std::string& field_name, const std::function<bool(float)>& isSelected, NIBR::SurfaceField& mask);

std::string center_text(std::string input, std::size_t width);
std::string wrap_text(const std::string &text, std::size_t subsequent_indent, std::size_t width);

// Custom help formatter for CLI11 to improve the display of options and groups
class CustomHelpFormatter : public CLI::Formatter {
public:
    CustomHelpFormatter() : CLI::Formatter() {
        size_t optionWidth = 50;
        column_width(optionWidth);
    }

    std::string make_option(const CLI::Option *opt, bool is_positional) const override {

        size_t descriptionWidth = 50;

        std::ostringstream out;
        // Get the description and the default formatted option
        std::string description = opt->get_description();
        std::string formatted_option = CLI::Formatter::make_option(opt, is_positional);

        // Calculate the position where the description starts
        size_t description_start = formatted_option.find(description);
        size_t subsequent_indent = description_start;

        // Adjust the description to wrap text and align properly
        std::string wrapped_description = wrap_text(description, subsequent_indent+2, descriptionWidth);

        // Replace the original description with the wrapped description
        formatted_option.replace(description_start, description.length(), wrapped_description);

        out << "  " << formatted_option;
        return out.str();
    }

};