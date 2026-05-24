#pragma once

#include "Types.hpp"
#include "ThreadSafeQueue.hpp"
#include <vector>
#include <thread>
#include <functional>
#include <atomic>


class SensorGenerator {
public:
    using Batch = std::vector<SensorReading>;
    using Queue = ThreadSafeQueue<Batch>;

    SensorGenerator(const SystemConfig& cfg, Queue& output_queue);
    ~SensorGenerator();

    void start();
    void stop();

private:
    void worker(SensorId id_begin, SensorId id_end, uint32_t batches_per_sensor);

    const SystemConfig& cfg_;
    Queue&              out_;
    std::vector<std::thread> threads_;
    std::atomic<bool>   running_{false};
};
