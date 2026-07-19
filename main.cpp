#include <iostream>
#include <vector>
#include <fstream>
#include <iomanip>
#include <cstring>
#include <cmath>
#include <thread>
#include "utils.h"
#include "preprocessor.h"
#include "engine.h"


void print_usage(const char *program_name) {
    std::cout << "\nUsage: " << program_name << " [options]\n"
            << "Options:\n"
            << "  --edges <path>        Path to edges CSV file (default: edges.csv)\n"
            << "  --ram <mb>            Max RAM in MB (default: 128)\n"
            << "  --threads             Number of threads (default: max available)\n"
            << "  --iterations <n>      Number of Pagerank iterations (default: 20)\n"
            << "  --damping <factor>    Damping factor (default: 0.85)\n"
            << "  --output <path>       Output file (default: leader_rank.csv)\n"
            << "  --help                Show this message\n\n";
}


int main(int argc, char *argv[]) {
    printMemoryUsage();
    Config cfg;
    cfg.edges_path = "edges.csv";
    cfg.max_ram_mb = 110;
    cfg.threads = std::thread::hardware_concurrency();
    cfg.iterations = 20;
    cfg.damping_factor = 0.85f;
    std::string output_path = "leader_rank.csv";

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (std::strcmp(argv[i], "--edges") == 0 && i + 1 < argc) {
            cfg.edges_path = argv[++i];
        } else if (std::strcmp(argv[i], "--ram") == 0 && i + 1 < argc) {
            cfg.max_ram_mb = std::stol(argv[++i]);
        } else if (std::strcmp(argv[i], "--threads") == 0 && i + 1 < argc) {
            cfg.threads = std::stol(argv[++i]);
        } else if (std::strcmp(argv[i], "--iterations") == 0 && i + 1 < argc) {
            cfg.iterations = std::stoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--damping") == 0 && i + 1 < argc) {
            cfg.damping_factor = std::stof(argv[++i]);
        } else if (std::strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_path = argv[++i];
        }
    }

    std::cout << "Input graph:      " << cfg.edges_path << std::endl;
    std::cout << "Max RAM:          " << cfg.max_ram_mb << " MB" << std::endl;
    std::cout << "Threads:          " << cfg.threads << std::endl;
    std::cout << "Iterations:       " << cfg.iterations << std::endl;
    std::cout << "Damping factor:   " << cfg.damping_factor << std::endl;

    unsigned int num_threads = std::thread::hardware_concurrency();
    size_t usable_ram_bytes = cfg.max_ram_mb * 1024 * 1024;

    size_t block_size = (usable_ram_bytes / 24) / num_threads;

    std::cout << "Memory budget:    " << usable_ram_bytes << " bytes" << std::endl;
    std::cout << "Block size:       " << block_size << " vertices per block" << std::endl << std::endl;

    std::cout << "[Step 1] Preprocessing graph..." << std::endl;
    Preprocessor prep(cfg);
    uint32_t total_vertices = prep.run(block_size);

    std::cout << "\n[Step 2] Computing PageRank (out-of-core)..." << std::endl;
    PageRankEngine engine(cfg, total_vertices, block_size);
    engine.compute();

    std::cout << "\n[Step 3] Saving results..." << std::endl;

    std::ofstream out(output_path);
    out << "vertex,rank\n";
    out << std::fixed << std::setprecision(6);

    int num_blocks = std::ceil(static_cast<double>(total_vertices) / block_size);
    std::vector<float> export_buf(block_size);

    for (int i = 0; i < num_blocks; ++i) {
        std::ifstream in("data/pr_current_" + std::to_string(i) + ".bin", std::ios::binary);
        if (!in.is_open())
            continue;

        in.read(reinterpret_cast<char *>(export_buf.data()), block_size * sizeof(float));
        size_t read_bytes = in.gcount();
        size_t elements = read_bytes / sizeof(float);

        for (size_t j = 0; j < elements; ++j) {
            uint32_t vertex_id = i * block_size + j;
            if (vertex_id < total_vertices) {
                out << vertex_id << "," << export_buf[j] << "\n";
            }
        }
    }
    out.close();

    system("rm -rf data buckets");
    printMemoryUsage();
    std::cout << "[Main] Successfully exported to " << output_path << std::endl;

    return 0;
}
