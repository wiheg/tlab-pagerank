#ifndef TLAB_UTILS_H
#define TLAB_UTILS_H
#include <cstdint>
#include <string>
#include <iostream>
#include <fstream>
#include <unistd.h>

inline void printMemoryUsage() {
    std::ifstream status_file("/proc/self/status");
    std::string line;
    while (std::getline(status_file, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            std::cout << "[RAM] Потребление RAM (VmRSS): " << line << std::endl;
            break;
        }
    }
}

struct Edge {
    uint32_t src;
    uint32_t dst;
};

struct Config {
    std::string edges_path;
    size_t max_ram_mb;
    size_t threads;
    int iterations;
    float damping_factor;
};

#endif //TLAB_UTILS_H
