#include "engine.h"
#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <thread>
#include <algorithm>

PageRankEngine::PageRankEngine(const Config &config, uint32_t total_vertices, size_t block_size) :
    cfg(config), vertices(total_vertices), blk_size(block_size) {
    num_buckets = std::ceil(static_cast<double>(vertices) / blk_size);
}

static void process_single_bucket(int j, size_t block_size, uint32_t total_vertices, float base_rank,
                                  float damping_factor) {
    std::string bucket_path = "buckets/bucket_" + std::to_string(j) + ".bin";
    std::ifstream bucket_file(bucket_path, std::ios::binary);
    if (!bucket_file.is_open())
        return;

    std::vector<float> pr_next_block(block_size, base_rank);
    int current_src_block = -1;
    std::vector<float> cached_pr_current(block_size, 0.0f);
    std::vector<uint32_t> cached_degrees(block_size, 0);

    Edge e;
    while (bucket_file.read(reinterpret_cast<char *>(&e), sizeof(Edge))) {
        int src_block = e.src / block_size;
        if (src_block != current_src_block) {
            current_src_block = src_block;
            std::ifstream in_pr("data/pr_current_" + std::to_string(src_block) + ".bin", std::ios::binary);
            if (in_pr.is_open()) {
                in_pr.read(reinterpret_cast<char *>(cached_pr_current.data()), block_size * sizeof(float));
            }
            std::ifstream in_deg("data/degrees_" + std::to_string(src_block) + ".bin", std::ios::binary);
            if (in_deg.is_open()) {
                in_deg.read(reinterpret_cast<char *>(cached_degrees.data()), block_size * sizeof(uint32_t));
            }
        }
        uint32_t local_u = e.src % block_size;
        uint32_t local_v = e.dst % block_size;
        if (cached_degrees[local_u] > 0) {
            float contribution = cached_pr_current[local_u] / cached_degrees[local_u];
            pr_next_block[local_v] += damping_factor * contribution;
        }
    }
    bucket_file.close();

    std::ofstream out_pr("data/pr_next_" + std::to_string(j) + ".bin", std::ios::binary);
    out_pr.write(reinterpret_cast<const char *>(pr_next_block.data()), block_size * sizeof(float));
    out_pr.close();
}

void PageRankEngine::compute() {
    std::cout << "[Engine] Out-of-Core Pagerank computation started" << std::endl;

    float init_rank = 1.0f / vertices;
    for (int i = 0; i < num_buckets; ++i) {
        std::vector<float> init_buf(blk_size, init_rank);
        std::ofstream out("data/pr_current_" + std::to_string(i) + ".bin", std::ios::binary);
        out.write(reinterpret_cast<const char *>(init_buf.data()), blk_size * sizeof(float));
    }
    for (int iter = 0; iter < cfg.iterations; ++iter) {
        std::cout << "[Engine] Iteration " << iter + 1 << "/" << cfg.iterations << std::endl;
        printMemoryUsage();

        float base_rank = (1.0f - cfg.damping_factor) / vertices;
        std::vector<std::thread> threads;
        for (int j = 0; j < num_buckets; ++j) {
            threads.emplace_back(process_single_bucket, j, blk_size, vertices, base_rank, cfg.damping_factor);
            if (threads.size() >= cfg.threads || j == num_buckets - 1) {
                for (auto &t: threads)
                    t.join();
                threads.clear();
            }
        }
        for (int i = 0; i < num_buckets; ++i) {
            std::string old_p = "data/pr_current_" + std::to_string(i) + ".bin";
            std::string new_p = "data/pr_next_" + std::to_string(i) + ".bin";
            std::rename(new_p.c_str(), old_p.c_str());
        }
    }
    std::cout << "[Engine] Pagerank computation finished." << std::endl;
}
