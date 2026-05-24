#pragma once

#include "Types.hpp"
#include "ThreadSafeQueue.hpp"
#include <thread>
#include <atomic>
#include <vector>

class Dispatcher {
public:
    using Batch     = std::vector<SensorReading>;
    using InQueue   = ThreadSafeQueue<Batch>;
    using OutQueue  = ThreadSafeQueue<Batch>;

    Dispatcher(const SystemConfig& cfg,
               InQueue& in,
               std::vector<OutQueue*> outs);
    ~Dispatcher();

    void start();
    void stop();

    uint64_t dispatched() const noexcept { return dispatched_; }

private:
    void worker();

    const SystemConfig&    cfg_;
    InQueue&               in_;
    std::vector<OutQueue*> outs_;
    std::thread            thread_;
    std::atomic<bool>      running_{false};
    std::atomic<uint64_t>  dispatched_{0};
};
