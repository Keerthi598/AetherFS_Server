#pragma once
#include "DiscWriteHandler.hpp"
#include <chrono>
#include <vector>
#include <cstdint>


class MetricsCollection {
public:
    static MetricsCollection& getInstance() {
        static MetricsCollection instance;
        return instance;
    }

    MetricsCollection(const MetricsCollection&) = delete;
    MetricsCollection& operator=(const MetricsCollection&) = delete;
    MetricsCollection(MetricsCollection&&) = delete;
    MetricsCollection& operator=(MetricsCollection&&) = delete;

    void addMetrics(std::vector<WriteJob> *completed_jobs, uint32_t number_of_jobs);
    void printMetrics();

private:
    MetricsCollection() { chunk_times_.reserve(10000); }
    ~MetricsCollection() = default;

    std::vector<std::chrono::microseconds> chunk_times_;
    uint64_t partial_writes_{};
};
