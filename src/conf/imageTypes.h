#pragma once

#include "config.h"
#include <limits>
#include <type_traits>

// Calls f with a value of the C++ type that matches the given datatype, e.g., withImageType(FLOAT32_DT,f) calls f(float()).
template <typename F>
bool withImageType(NIBR::DATATYPE type, F f)
{
    switch (type) {
        case NIBR::UINT8_DT:    return f(uint8_t());
        case NIBR::INT8_DT:     return f(int8_t());
        case NIBR::UINT16_DT:   return f(uint16_t());
        case NIBR::INT16_DT:    return f(int16_t());
        case NIBR::UINT32_DT:   return f(uint32_t());
        case NIBR::INT32_DT:    return f(int32_t());
        case NIBR::UINT64_DT:   return f(uint64_t());
        case NIBR::INT64_DT:    return f(int64_t());
        case NIBR::FLOAT32_DT:  return f(float());
        case NIBR::FLOAT64_DT:  return f(double());
        case NIBR::FLOAT128_DT: return f((long double)(0));
        default: NIBR::disp(MSG_ERROR,"Unsupported image datatype"); return false;
    }
}

// Datatypes that can't be represented with double precision
inline bool needsLongDouble(NIBR::DATATYPE type) { return (type == NIBR::UINT64_DT) || (type == NIBR::INT64_DT) || (type == NIBR::FLOAT128_DT); }

inline bool isIntegerType(NIBR::DATATYPE type) { return (type != NIBR::FLOAT32_DT) && (type != NIBR::FLOAT64_DT) && (type != NIBR::FLOAT128_DT); }

// Reads the header of an image, and returns the datatype of its values. Integer images with a scaling factor have FLOAT32 values.
bool readImageHeader(NIBR::Image<float>& img, const std::string& fname, NIBR::DATATYPE& type);

// Options are UINT8, INT8, UINT16, INT16, UINT32, INT32, UINT64, INT64, FLOAT32, FLOAT64, FLOAT128. The type does not change if the name is empty.
bool parseImageType(const std::string& name, NIBR::DATATYPE& type);

// Reads a text file with one direction on each line. Directions are normalized.
bool readDirections(const std::string& fname, std::vector<NIBR::Point3D>& dirs);

// For integer types, the value is rounded to the closest integer, and limited to the range of the type. NAN becomes 0.
template <typename OUT_T, typename INP_T>
OUT_T convertImageValue(INP_T val)
{
    if constexpr (std::is_integral_v<OUT_T> && !std::is_integral_v<INP_T>) {
        if (std::isnan(val)) return 0;
        val = std::round(val);
        if (val <= INP_T(std::numeric_limits<OUT_T>::lowest())) return std::numeric_limits<OUT_T>::lowest();
        if (val >= INP_T(std::numeric_limits<OUT_T>::max()))    return std::numeric_limits<OUT_T>::max();
    }
    return static_cast<OUT_T>(val);
}

// Writes an image with the given datatype
template <typename T>
bool writeImageAs(NIBR::Image<T>& img, NIBR::DATATYPE type, const std::string& fname)
{
    return withImageType(type, [&](auto val)->bool {

        using OUT_T = decltype(val);

        bool success;

        if constexpr (std::is_same_v<OUT_T,T>) {
            success = img.write(fname);
        } else {
            NIBR::Image<OUT_T> out;
            out.createFromTemplate(img,true);
            out.spaceUnit = img.spaceUnit;
            for (int64_t n = 0; n < img.numel; n++) out.data[n] = convertImageValue<OUT_T>(img.data[n]);
            success = out.write(fname);
        }

        if (!success || !NIBR::existsFile(fname)) {
            NIBR::disp(MSG_ERROR,"Can't write image: %s", fname.c_str());
            return false;
        }

        return true;

    });
}
