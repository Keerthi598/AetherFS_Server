#include "MetricsCollection.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

void MetricsCollection::addMetrics(std::vector<WriteJob> *completed_jobs, uint32_t number_of_jobs) {
    for (uint32_t i{}; i < number_of_jobs; ++i) {
        chunk_times_.push_back(
            std::chrono::duration_cast<std::chrono::microseconds>(
                completed_jobs->at(i).end_time - 
                completed_jobs->at(i).start_time
            )
        );
    }
}

void MetricsCollection::printMetrics() {
    std::sort(chunk_times_.begin(), chunk_times_.end());
    auto min_lat = chunk_times_[0];
    auto max_lat = chunk_times_.back();
    std::chrono::microseconds mean_lat{0};

    for (auto curr_time : chunk_times_)
        mean_lat += curr_time;
    mean_lat /= chunk_times_.size();

    auto get_percentile = [&](double percentile) {
        size_t idx = static_cast<size_t>(std::ceil((percentile / 100.0) * chunk_times_.size())) - 1;
        idx = std::min(idx, chunk_times_.size() - 1);
        return chunk_times_[idx];
    };

    std::cout << "\n=======================================\n";
    std::cout << "  METRICS \n";
    std::cout << "=======================================\n";
    std::cout << "Min Latency   :   " << min_lat << " \n";
    std::cout << "Average       :   " << mean_lat << " \n";

    std::cout << "P90           :   " << get_percentile(90.0) << " \n";
    std::cout << "P99           :   " << get_percentile(99.0) << " \n";
    std::cout << "P99.9         :   " << get_percentile(99.9) << " \n";
    std::cout << "P99.99        :   " << get_percentile(99.99) << " \n";
    std::cout << "Max Latency   :   " << max_lat << " \n";
    std:: cout << "Total Data   :   " << chunk_times_.size() * 4 << "MiB\n";
    std::cout << "=======================================\n";
}
