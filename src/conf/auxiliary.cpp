#include "auxiliary.h"

using namespace NIBR;

// Function to center a string within a given width, filling with '=' characters
std::string center_text(std::string input, std::size_t width) {

    input = " " + input + " ";

    if (input.length() >= width) {
        return input;  // If the input string is longer than the width, return the input string as it is
    }


    std::size_t padding = width - input.length();
    std::size_t padding_left = padding / 2;
    std::size_t padding_right = padding - padding_left;

    std::string result = std::string(padding_left, '=') + input + std::string(padding_right, '=');
    return result;
}

// Wrap text for better displaying option descriptions
std::string wrap_text(const std::string &text, std::size_t subsequent_indent, std::size_t width) {
    std::istringstream words(text);
    std::ostringstream wrapped;
    std::string word;
    std::string line;

    while (words >> word) {
        if (line.length() + word.length() + 1 > width) {
            wrapped << line << "\n" << std::string(subsequent_indent, ' ');
            line.clear();
        } else if (!line.empty()) {
            line += " ";
        }
        line += word;
    }
    if (!line.empty()) {
        wrapped << line;
    }

    return wrapped.str();
}

bool ensureVTK(std::string fname)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "vtk")
        return true;

    disp(MSG_ERROR,"Unsupported file format: %s (only vtk is supported)", fname.c_str());
    return false;
}


bool ensureVTKorTRX(std::string fname)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "vtk" || ext == "trx")
        return true;

    disp(MSG_ERROR,"Unsupported file format: %s (only vtk/trx are supported)", fname.c_str());
    return false;
}

bool ensureNoTrk(std::string fname)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "trk") {
        disp(MSG_ERROR,"trk files are not supported", fname.c_str());
        return false;
    }    
    return true;
}

bool ensureSURF(std::string fname)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "vtk" || ext == "gii")
        return true;

    disp(MSG_ERROR,"Unsupported file format: %s (only vtk/gii are supported)", fname.c_str());
    return false;
}

bool ensureIMG(std::string fname)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "nii" || ext == "nii.gz")
        return true;

    disp(MSG_ERROR,"Unsupported file format: %s (only nii/nii.gz are supported)", fname.c_str());
    return false;
}

bool isImageFile(const std::string& fname)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    return (ext == "nii") || (ext == "nii.gz") || (ext == "mgh") || (ext == "mgz");
}

bool ensureIMGorMGH(std::string fname)
{
    if (isImageFile(fname))
        return true;

    disp(MSG_ERROR,"Unsupported file format: %s (only nii/nii.gz/mgh/mgz are supported)", fname.c_str());
    return false;
}

bool isSurfaceFile(const std::string& fname)
{
    const std::string ext = getFileExtension(fname);

    if ((ext == "gii") || (ext == "orig") || (ext == "pial") || (ext == "white") || (ext == "inflated") || (ext == "sphere") || (ext == "smoothwm"))
        return true;

    if (ext != "vtk")
        return false;

    // The file is only probed here, so errors are neither shown nor counted
    const std::size_t errorCount = NIBR::ERROR_COUNT();
    NIBR::disableTerminalOutput();

    bool isSurface = false;
    {
        NIBR::TractogramReader tractogram(fname, false, false);
        if (!tractogram.isReady() || (tractogram.numberOfStreamlines < 1)) {
            // Tractograms without streamlines don't have any vertices
            NIBR::Surface surf(fname);
            isSurface = (surf.nv > 0);
        }
    }

    NIBR::enableTerminalOutput();
    NIBR::ERROR_COUNT() = errorCount;

    return isSurface;
}

bool readSurface(NIBR::Surface& surf, const std::string& fname, bool readFields)
{
    if (!surf.readHeader(fname) || !surf.readMesh() || (surf.nv < 1) || (surf.nf < 1)) {
        disp(MSG_ERROR,"Can't read surface mesh: %s", fname.c_str());
        return false;
    }

    if (readFields && (surf.extension == "vtk") && !surf.readFields()) {
        disp(MSG_ERROR,"Can't read the fields of surface mesh: %s", fname.c_str());
        return false;
    }

    return true;
}

bool ensureAnnotMatchesSurface(const std::string& annot_fname, const NIBR::Surface& surf)
{
    // .annot files start with the number of vertices, which is a big-endian integer
    unsigned char b[4] = {0,0,0,0};
    std::ifstream annot(annot_fname, std::ios::binary);
    annot.read(reinterpret_cast<char*>(b), 4);

    const int64_t count = (int64_t(b[0]) << 24) | (int64_t(b[1]) << 16) | (int64_t(b[2]) << 8) | int64_t(b[3]);

    if (!annot || (count != surf.nv)) {
        disp(MSG_ERROR,"Number of vertices in %s (%d) does not match the surface mesh (%d)", annot_fname.c_str(), int(count), surf.nv);
        return false;
    }

    return true;
}

bool makeVertexMask(NIBR::Surface& surf, const std::string& mask_fname, const std::string& field_name, const std::function<bool(float)>& isSelected, NIBR::SurfaceField& mask)
{
    if (mask_fname.empty() == field_name.empty()) {
        disp(MSG_ERROR,"Please use either the --mask or the --field option.");
        return false;
    }

    NIBR::SurfaceField values;

    if (!mask_fname.empty()) {

        if (getFileExtension(mask_fname) == "annot") {
            if (!ensureAnnotMatchesSurface(mask_fname, surf)) return false;
            values = std::get<0>(NIBR::Surface::readFreesurferAnnot(mask_fname, ""));
        } else {
            if (std::filesystem::file_size(mask_fname) != (size_t(surf.nv) * sizeof(int))) {
                disp(MSG_ERROR,"Mask file must be a .annot file, or a binary file with one 32-bit integer for each of the %d vertices", surf.nv);
                return false;
            }
            values = surf.makeFieldFromFile(mask_fname, "mask", "VERTEX", "int", 1, "", false);
        }

    } else {

        if (surf.extension != "vtk") {
            disp(MSG_ERROR,"Fields can only be read from .vtk files");
            return false;
        }

        values = surf.readField(field_name);

        if ((values.idata == NULL) && (values.fdata == NULL)) {
            disp(MSG_ERROR,"Field \"%s\" was not found", field_name.c_str());
            return false;
        }

        if (values.dimension != 1) {
            disp(MSG_ERROR,"Only 1 dimensional fields are supported. Field \"%s\" has %d dimensions", field_name.c_str(), values.dimension);
            surf.clearField(values);
            return false;
        }

    }

    const int N = (values.owner == NIBR::FACE) ? surf.nf : surf.nv;

    std::vector<int> selected(N);
    for (int n = 0; n < N; n++) {
        selected[n] = isSelected((values.idata != NULL) ? float(values.idata[n][0]) : values.fdata[n][0]) ? 1 : 0;
    }

    if (values.owner == NIBR::FACE) {
        mask = surf.makeFaceField("mask", selected);
        surf.convert2VertField(mask);
    } else {
        mask = surf.makeVertField("mask", selected);
    }

    surf.clearField(values);

    return true;
}

bool readAbnormality(NIBR::Surface& surf, const std::string& fname, float faceArea)
{
    std::string ext = getFileExtension(fname);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext != "vtk" && ext != "gii" && ext != "nii" && ext != "nii.gz") {
        disp(MSG_ERROR,"Unsupported file format for abnormality: %s (only vtk/gii/nii/nii.gz are supported)", fname.c_str());
        return false;
    }

    if (ext == "vtk" || ext == "gii") {
        surf = NIBR::Surface(fname);
        if (!surf.readMesh()) {
            disp(MSG_ERROR,"Failed to load abnormality surface: %s", fname.c_str());
            return false;
        }
        disp(MSG_DETAIL,"Loaded abnormality surface: %s", fname.c_str());
        return true;
    }

    // Load image and convert to surface
    NIBR::Image<float> img(fname);

    if (!img.read()) {
        disp(MSG_ERROR,"Failed to load abnormality image: %s", fname.c_str());
        return false;
    }

    auto [isBinaryMask, bg, label] = isBinary(&img);

    if (isBinaryMask) {
        // Binary mask
        disp(MSG_DETAIL,"Abnormality image %s is detected as a binary mask.", fname.c_str());
        surf = label2surface(img,label,faceArea);
    } else {
        // Partial volume fraction image
        disp(MSG_DETAIL,"Abnormality image %s is detected as a partial volume fraction image.", fname.c_str());
        auto [minVal, maxVal] = imgMinMax(&img);
        if (minVal < 0.0f || maxVal > 1.0f) {
            disp(MSG_ERROR,"Abnormality image %s contains values outside the range [0, 1].", fname.c_str());
            return false;
        }
        if (!isosurface(&img,EPS6,&surf)) {
            disp(MSG_ERROR, "Failed to generate surface");
            return false;
        }

        if (surf.nv > 0) surf = surfSmooth(surf,2);
        if (faceArea != 0) {
            if (surf.nv > 0) surf.calcArea();
            if (surf.nv > 0) surf = surfRemesh(surf,surf.area/faceArea*0.5f,1,0);
        }
        if (surf.nv > 0) surf = surfMakeItSingleClosed(surf);
    }

    disp(MSG_DETAIL,"Converted abnormality image to surface: %s", fname.c_str());
    return true;
}
