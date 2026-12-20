#include "imageTypes.h"

using namespace NIBR;

bool readImageHeader(NIBR::Image<float>& img, const std::string& fname, NIBR::DATATYPE& type)
{
    img.setFilePath(fname);

    if (!img.readHeader()) {
        disp(MSG_ERROR,"Can't read image: %s", fname.c_str());
        return false;
    }

    const bool isScaled = (img.dataScaler != 0) && ((img.dataScaler != 1) || (img.dataOffset != 0));

    type = (isScaled && isIntegerType(img.inputDataType)) ? FLOAT32_DT : img.inputDataType;

    return true;
}

bool parseImageType(const std::string& name, NIBR::DATATYPE& type)
{
    if (name.empty()) return true;

    const std::vector<std::pair<std::string,NIBR::DATATYPE>> types = {
        {"UINT8",   UINT8_DT},   {"INT8",    INT8_DT},    {"UINT16",   UINT16_DT},
        {"INT16",   INT16_DT},   {"UINT32",  UINT32_DT},  {"INT32",    INT32_DT},
        {"UINT64",  UINT64_DT},  {"INT64",   INT64_DT},   {"FLOAT32",  FLOAT32_DT},
        {"FLOAT64", FLOAT64_DT}, {"FLOAT128",FLOAT128_DT}
    };

    for (const auto& t : types) {
        if (t.first == name) {
            type = t.second;
            return true;
        }
    }

    disp(MSG_ERROR,"Unknown datatype: %s. Options are: UINT8, INT8, UINT16, INT16, UINT32, INT32, UINT64, INT64, FLOAT32, FLOAT64, FLOAT128.", name.c_str());
    return false;
}

bool readDirections(const std::string& fname, std::vector<NIBR::Point3D>& dirs)
{
    auto [success,triplets] = readTripletsFromTextFile(fname);
    if (!success) return false;

    for (auto& dir : triplets) {
        const float length = norm(dir);
        if (!(length > 0)) {
            disp(MSG_ERROR,"There is a direction without any length in %s", fname.c_str());
            return false;
        }
        for (auto& d : dir) d /= length;
    }

    if (triplets.empty()) {
        disp(MSG_ERROR,"There are no directions in %s", fname.c_str());
        return false;
    }

    dirs = triplets;
    return true;
}
