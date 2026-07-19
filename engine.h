#ifndef TLAB_ENGINE_H
#define TLAB_ENGINE_H
#include "utils.h"
#include <cstdint>


class PageRankEngine {
public:
    PageRankEngine(const Config &config, uint32_t total_vertices, size_t block_size);

    void compute();

private:
    Config cfg;
    uint32_t vertices;
    size_t blk_size;
    int num_buckets;
};
#endif //TLAB_ENGINE_H
