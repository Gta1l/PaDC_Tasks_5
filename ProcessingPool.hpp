#pragma once

#include "Types.hpp"
#include "ThreadSafeQueue.hpp"
#include <vector>
#include <thread>
#include <functional>
#include <atomic>
#include <map>
#include <mutex>

class ProcessingPool {
public:
    using InBatch  = std::vector<SensorReading>;
    using OutBatch = std::vector<AggregatedMetrics>;
    using InQueue  = ThreadSafeQueue<InBatch>;
    using OutQueue = ThreadSafeQueue<OutBatch>;

    ProcessingPool(const SystemConfig& cfg, InQueue& in, OutQueue& out);
    ~ProcessingPool();

    void start();
    void stop();

    uint64_t processed_batches() const noexcept { return processed_count_; }

private:
    void worker();

    AggregatedMetrics process_sensor_batch(
        SensorId id,
        std::vector<SensorReading>& readings) const;

    const SystemConfig& cfg_;
    InQueue&            in_;
    OutQueue&           out_;
    std::vector<std::thread> threads_;
    std::atomic<bool>   running_{false};
    std::atomic<uint64_t> processed_count_{0};
};
