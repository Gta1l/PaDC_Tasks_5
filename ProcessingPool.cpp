#include "ProcessingPool.hpp"

#include <algorithm>
#include <numeric>
#include <execution>
#include <cmath>
#include <map>

ProcessingPool::ProcessingPool(const SystemConfig& cfg, InQueue& in, OutQueue& out)
    : cfg_(cfg), in_(in), out_(out) {}

ProcessingPool::~ProcessingPool() { stop(); }

void ProcessingPool::start() {
    running_ = true;
    for (uint32_t i = 0; i < cfg_.worker_threads; ++i)
        threads_.emplace_back(&ProcessingPool::worker, this);
}

void ProcessingPool::stop() {
    running_ = false;
    for (auto& th : threads_) if (th.joinable()) th.join();
    threads_.clear();
}


void ProcessingPool::worker() {
    while (running_) {
        auto opt_batch = in_.pop();
        if (!opt_batch) break;

        auto& batch = *opt_batch;


        std::sort(std::execution::par,
                  batch.begin(), batch.end(),
                  [](const SensorReading& a, const SensorReading& b) {
                      return a.sensor_id < b.sensor_id;
                  });


        std::map<SensorId, std::vector<SensorReading>> by_sensor;
        for (auto& r : batch)
            by_sensor[r.sensor_id].push_back(r);


        thread_local std::vector<AggregatedMetrics> local_results;
        local_results.clear();
        local_results.reserve(by_sensor.size());

        for (auto& [sid, readings] : by_sensor) {
            local_results.push_back(process_sensor_batch(sid, readings));
        }


        out_.push(local_results);
        ++processed_count_;
    }
}


AggregatedMetrics ProcessingPool::process_sensor_batch(
    SensorId id,
    std::vector<SensorReading>& readings) const
{
    const std::size_t n = readings.size();
    if (n == 0) return AggregatedMetrics{ .sensor_id = id };


    float sum_temp = std::transform_reduce(
        std::execution::par_unseq,
        readings.begin(), readings.end(),
        0.0f,
        std::plus<float>{},
        [](const SensorReading& r) { return r.temperature; }
    );
    float avg_temp = sum_temp / static_cast<float>(n);


    float total_curr = std::transform_reduce(
        std::execution::par_unseq,
        readings.begin(), readings.end(),
        0.0f,
        std::plus<float>{},
        [](const SensorReading& r) { return r.current; }
    );


    std::sort(std::execution::par,
              readings.begin(), readings.end(),
              [](const SensorReading& a, const SensorReading& b) {
                  return a.vibration > b.vibration; // по убыванию
              });
    float max_vibr = readings.front().vibration;


    uint32_t anomaly_cnt = static_cast<uint32_t>(
        std::count_if(std::execution::par,
                      readings.begin(), readings.end(),
                      [thr = cfg_.vibration_threshold](const SensorReading& r) {
                          return r.vibration > thr;
                      })
    );

    std::vector<float> pressure_scan(n);
    std::transform(std::execution::par_unseq,
                   readings.begin(), readings.end(),
                   pressure_scan.begin(),
                   [](const SensorReading& r) { return r.pressure; });

    std::inclusive_scan(std::execution::par,
                        pressure_scan.begin(),
                        pressure_scan.end(),
                        pressure_scan.begin());

    float pressure_prefix_last = pressure_scan.back();

    return AggregatedMetrics{
        .sensor_id            = id,
        .avg_temperature      = avg_temp,
        .max_vibration        = max_vibr,
        .total_current        = total_curr,
        .pressure_prefix_last = pressure_prefix_last,
        .anomaly_count        = anomaly_cnt,
        .sample_count         = n
    };
}
