#pragma once

#include "config.h"

using namespace NIBR;

// // Forward declare StreamlineAutoencoderDefinition
// struct StreamlineAutoencoderDefinition {
//     std::string  moduleFile; // Path to the torch script module
//     ModelType    aeType;     // Model type
//     int          inpDim;     // Input dimension
//     int          latDim;     // Latent dimension
//     int          finDim;     // FINSR dimension
//     torch::Dtype dType;      // Data type
//     double       distScaler; // Scaling factor to match real-space distance (this value can be obtained with the modelTest command)
// };

inline Eigen::MatrixXf vectorToEigenMatrix(const std::vector<std::vector<float>> &vec) {
    size_t rows = vec.size();
    size_t cols = vec[0].size();
    Eigen::MatrixXf mat(rows, cols);
    for (size_t i = 0; i < rows; ++i) {
        for (size_t j = 0; j < cols; ++j) {
            mat(i, j) = vec[i][j];
        }
    }
    return mat;
}

inline Eigen::MatrixXf load_bin(const std::string& path, int rows, int realSize, int cols){

    if (realSize > cols)
        throw std::invalid_argument("finDim cannot be larger than fileDim");

    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Failed to open " + path);

    

    std::vector<float> full_buffer(rows * cols);
    file.read(reinterpret_cast<char*>(full_buffer.data()),
            rows * cols * sizeof(float));

    std::vector<float> sliced_buffer;
    sliced_buffer.reserve((rows * realSize));
    for(int i = 0; i < rows * cols; i += cols) {
        for (int j = 0; j < realSize; ++j)
            sliced_buffer.push_back(full_buffer[i + j]);
    }

    Eigen::MatrixXf mat(rows, realSize);
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < realSize; ++c)
            mat(r, c) = sliced_buffer[r * realSize + c];

    return mat;
}

inline std::vector<std::vector<float>> load_bin_vec(const std::string& path, int rows, int realSize, int cols){

    if (realSize > cols)
        throw std::invalid_argument("realSize cannot be larger than cols");

    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Failed to open " + path);

    std::vector<float> full_buffer(rows * cols);

    file.read(
        reinterpret_cast<char*>(full_buffer.data()),
        static_cast<std::streamsize>(rows * cols * sizeof(float))
    );

    if (!file && !file.eof())
        throw std::runtime_error("Failed while reading " + path);

    std::vector<std::vector<float>> result(
        rows,
        std::vector<float>(realSize)
    );

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < realSize; ++c) {
            result[r][c] = full_buffer[r * cols + c];
        }
    }

    return result;
}

inline std::vector<std::vector<float>> load_bin_vec_negate(const std::string& path, int rows, int realSize, int cols){

    if (realSize > cols)
        throw std::invalid_argument("realSize cannot be larger than cols");

    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Failed to open " + path);

    std::vector<float> full_buffer(rows * cols);

    file.read(
        reinterpret_cast<char*>(full_buffer.data()),
        static_cast<std::streamsize>(rows * cols * sizeof(float))
    );

    if (!file && !file.eof())
        throw std::runtime_error("Failed while reading " + path);

    std::vector<std::vector<float>> result(
        rows,
        std::vector<float>(cols)
    );

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if(c < realSize)
                result[r][c] = full_buffer[r * cols + c];
            else
                result[r][c] = -full_buffer[r * cols + c];
        }
    }

    return result;
}

inline void writeMatrixXfToDisk(const std::string &fname, const Eigen::MatrixXf &matrix) {
    std::ofstream out(fname, std::ios::binary);

    if (!out) {
        disp(MSG_ERROR, "Failed to open output file for writing the transformation matrix.");
        return;
    }

    int rows = matrix.rows();
    int cols = matrix.cols();
    out.write(reinterpret_cast<char*>(&rows), sizeof(int));
    out.write(reinterpret_cast<char*>(&cols), sizeof(int));

    for (int i = 0; i < rows; ++i) {
        out.write(reinterpret_cast<const char*>(matrix.data()),
              rows * cols * sizeof(float));
    }

    out.close();
}

template <typename T>
void writeVectorToTxt(const std::string &fname, std::vector<T> &vector) {
    std::ofstream out(fname);
    if (!out) {
        disp(MSG_ERROR, "Error opening text file for writing");
        return;
    }
    for (int v : vector) {
        out << v << '\n';
    }

    out.close();
}

inline Eigen::MatrixXf loadMatrixXfFromDisk(const std::string& fname) {
    std::ifstream in(fname, std::ios::binary);

    if (!in) {
        disp(MSG_ERROR, "Failed to open matrix file for reading.");
        return Eigen::MatrixXf::Zero(1,1);
    }

    int rows, cols;
    in.read(reinterpret_cast<char*>(&rows), sizeof(int));
    in.read(reinterpret_cast<char*>(&cols), sizeof(int));

    Eigen::MatrixXf mat(rows, cols);

    for (int i = 0; i < rows; ++i) {
        in.read(reinterpret_cast<char*>(mat.data()),
            rows * cols * sizeof(float));
    }

    in.close();
    return mat;
}
