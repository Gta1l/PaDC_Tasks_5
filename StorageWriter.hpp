#pragma once

#include "Types.hpp"
#include "ThreadSafeQueue.hpp"
#include <fstream>
#include <thread>
#include <atomic>


class StorageWriter {
public:
    using InQueue = ThreadSafeQueue<std::vector<AggregatedMetrics>>;

    StorageWriter(const SystemConfig& cfg, InQueue& in);
    ~StorageWriter();

    void start();
    void stop();

    uint64_t records_written() const noexcept { return records_written_; }

private:
    void worker();

    const SystemConfig& cfg_;
    InQueue&            in_;
    std::thread         thread_;
    std::atomic<bool>   running_{false};
    std::atomic<uint64_t> records_written_{0};
};
