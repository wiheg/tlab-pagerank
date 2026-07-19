#ifndef TLAB_PREPROCESSOR_H
#define TLAB_PREPROCESSOR_H
#include "utils.h"
#include <cstdint>

class Preprocessor {
public:
    Preprocessor(const Config &config);

    uint32_t run(size_t block_size);

private:
    Config cfg;

    void bucketize_edges(uint32_t total_vertices, size_t block_size);
};

#endif //TLAB_PREPROCESSOR_H
