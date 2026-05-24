#pragma once

#include "Types.hpp"
#include "ThreadSafeQueue.hpp"
#include <unordered_map>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <thread>
#include <vector>



struct GlobalSensorStats {
    std::atomic<uint64_t> sample_count{0};
    std::atomic<uint64_t> anomaly_count{0};

    float sum_avg_temp    = 0.0f;
    float max_vibration   = 0.0f;
    float total_current   = 0.0f;
};

class ResultAggregator {
public:
    using InQueue = ThreadSafeQueue<std::vector<AggregatedMetrics>>;

    explicit ResultAggregator(const SystemConfig& cfg, InQueue& in);
    ~ResultAggregator();

    void start();
    void stop();


    void print_summary() const;

    uint64_t total_anomalies() const noexcept { return global_anomalies_; }

private:
    void worker();

    const SystemConfig& cfg_;
    InQueue&            in_;
    std::thread         thread_;
    std::atomic<bool>   running_{false};
    std::atomic<uint64_t> global_anomalies_{0};


    mutable std::shared_mutex stats_mutex_;
    std::unordered_map<SensorId, GlobalSensorStats*> stats_map_;

    std::vector<std::unique_ptr<GlobalSensorStats>> stats_pool_;
};
