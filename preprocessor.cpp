#include "preprocessor.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <algorithm>

Preprocessor::Preprocessor(const Config &config) :
    cfg(config) {
}

uint32_t Preprocessor::run(size_t block_size) {
    uint32_t total_vertices = 0;
    std::ifstream file(cfg.edges_path);
    if (!file.is_open()) {
        std::cerr << "[Preprocessor] ERROR: Failed to open " << cfg.edges_path << std::endl;
        return 0;
    }

    std::string line;
    std::getline(file, line);
    while (std::getline(file, line)) {
        size_t comma_pos = line.find(',');
        if (comma_pos == std::string::npos)
            continue;
        uint32_t u = std::stoul(line.substr(0, comma_pos));
        uint32_t v = std::stoul(line.substr(comma_pos + 1));
        if (u >= total_vertices)
            total_vertices = u + 1;
        if (v >= total_vertices)
            total_vertices = v + 1;
    }
    file.close();

    std::cout << "[Preprocessor] Total vertices found: " << total_vertices << std::endl;
    bucketize_edges(total_vertices, block_size);
    return total_vertices;
}

void Preprocessor::bucketize_edges(uint32_t total_vertices, size_t block_size) {
    int num_blocks = std::ceil(static_cast<double>(total_vertices) / block_size);
    system("mkdir -p buckets data temp_src");
    std::vector<std::ofstream> dst_buckets(num_blocks);
    std::vector<std::ofstream> src_temp_buckets(num_blocks);
    for (int i = 0; i < num_blocks; ++i) {
        dst_buckets[i].open("buckets/bucket_" + std::to_string(i) + ".bin", std::ios::binary);
        src_temp_buckets[i].open("temp_src/src_" + std::to_string(i) + ".bin", std::ios::binary);
    }

    std::ifstream file(cfg.edges_path);
    std::string line;
    std::getline(file, line);
    while (std::getline(file, line)) {
        size_t comma_pos = line.find(',');
        if (comma_pos == std::string::npos)
            continue;
        uint32_t u = std::stoul(line.substr(0, comma_pos));
        uint32_t v = std::stoul(line.substr(comma_pos + 1));
        if (u >= total_vertices || v >= total_vertices)
            continue;

        int dst_bucket_idx = v / block_size;
        Edge e = {u, v};
        dst_buckets[dst_bucket_idx].write(reinterpret_cast<const char *>(&e), sizeof(Edge));
        int src_bucket_idx = u / block_size;
        src_temp_buckets[src_bucket_idx].write(reinterpret_cast<const char *>(&u), sizeof(uint32_t));
    }
    printMemoryUsage();
    file.close();

    for (int i = 0; i < num_blocks; ++i) {
        dst_buckets[i].close();
        src_temp_buckets[i].close();
    }

    std::cout << "[Preprocessor] Sorting edges inside buckets..." << std::endl;
    for (int j = 0; j < num_blocks; ++j) {
        std::string b_path = "buckets/bucket_" + std::to_string(j) + ".bin";
        std::ifstream in_b(b_path, std::ios::binary);
        std::vector<Edge> edges_buf;
        Edge e;
        while (in_b.read(reinterpret_cast<char *>(&e), sizeof(Edge))) {
            edges_buf.push_back(e);
        }
        in_b.close();

        std::sort(edges_buf.begin(), edges_buf.end(), [](const Edge &a, const Edge &b) {
            return a.src < b.src;
        });

        std::ofstream out_b(b_path, std::ios::binary);
        out_b.write(reinterpret_cast<const char *>(edges_buf.data()), edges_buf.size() * sizeof(Edge));
        out_b.close();
    }

    std::cout << "[Preprocessor] Generating block-wise degree files..." << std::endl;
    for (int i = 0; i < num_blocks; ++i) {
        std::ifstream in_src("temp_src/src_" + std::to_string(i) + ".bin", std::ios::binary);
        std::vector<uint32_t> deg_buf(block_size, 0);
        uint32_t u;
        while (in_src.read(reinterpret_cast<char *>(&u), sizeof(uint32_t))) {
            deg_buf[u % block_size]++;
        }
        in_src.close();

        std::ofstream out_deg("data/degrees_" + std::to_string(i) + ".bin", std::ios::binary);
        out_deg.write(reinterpret_cast<const char *>(deg_buf.data()), block_size * sizeof(uint32_t));
        out_deg.close();
    }

    system("rm -rf temp_src");
    std::cout << "[Preprocessor] Successfully preprocessed graph into " << num_blocks << " blocks" << std::endl;
}
