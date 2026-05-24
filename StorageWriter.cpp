#include "StorageWriter.hpp"
#include <iostream>
#include <iomanip>

StorageWriter::StorageWriter(const SystemConfig& cfg, InQueue& in)
    : cfg_(cfg), in_(in) {}

StorageWriter::~StorageWriter() { stop(); }

void StorageWriter::start() {
    running_ = true;
    thread_ = std::thread(&StorageWriter::worker, this);
}

void StorageWriter::stop() {
    running_ = false;
    if (thread_.joinable()) thread_.join();
}

void StorageWriter::worker() {
    std::ofstream file(cfg_.output_file);
    if (!file.is_open()) {
        std::cerr << "[StorageWriter] Failed to open file: " << cfg_.output_file << "\n";
        return;
    }


    file << "sensor_id,avg_temperature,max_vibration,"
         << "total_current,pressure_prefix_last,anomaly_count,sample_count\n";
    file << std::fixed << std::setprecision(4);

    while (running_) {
        auto opt = in_.pop();
        if (!opt) break;

        for (const auto& m : *opt) {
            file << m.sensor_id          << ','
                 << m.avg_temperature    << ','
                 << m.max_vibration      << ','
                 << m.total_current      << ','
                 << m.pressure_prefix_last << ','
                 << m.anomaly_count      << ','
                 << m.sample_count       << '\n';
            ++records_written_;
        }

        if (records_written_ % 10000 == 0) file.flush();
    }
    file.flush();
}
