#pragma once

#include <cstdint>
#include <chrono>
#include <string>
#include <vector>
#include <array>


using Clock     = std::chrono::steady_clock;
using TimePoint = Clock::time_point;


using SensorId = uint32_t;


struct SensorReading {
    SensorId  sensor_id;
    TimePoint timestamp;
    float     temperature;
    float     pressure;
    float     vibration;
    float     current;
};

struct AggregatedMetrics {
    SensorId sensor_id;
    float    avg_temperature;
    float    max_vibration;
    float    total_current;
    float    pressure_prefix_last;
    uint32_t anomaly_count;
    std::size_t sample_count;
};

struct SystemConfig {
    uint32_t    sensor_count      = 100; 
    uint32_t    worker_threads    = 8;
    uint32_t    batch_size        = 512;
    uint32_t    total_batches     = 200;
    float       vibration_threshold = 5.0f;
    std::string output_file       = "results.csv";
};
