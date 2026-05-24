#include "ResultAggregator.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <execution>

ResultAggregator::ResultAggregator(const SystemConfig& cfg, InQueue& in)
    : cfg_(cfg), in_(in)
{

    stats_pool_.reserve(cfg_.sensor_count);
    for (uint32_t i = 0; i < cfg_.sensor_count; ++i) {
        auto ptr = std::make_unique<GlobalSensorStats>();
        stats_map_[i] = ptr.get();
        stats_pool_.push_back(std::move(ptr));
    }
}

ResultAggregator::~ResultAggregator() { stop(); }

void ResultAggregator::start() {
    running_ = true;
    thread_ = std::thread(&ResultAggregator::worker, this);
}

void ResultAggregator::stop() {
    running_ = false;
    if (thread_.joinable()) thread_.join();
}


void ResultAggregator::worker() {
    while (running_) {
        auto opt = in_.pop();
        if (!opt) break;

        for (const auto& m : *opt) {
            GlobalSensorStats* s = nullptr;
            {

                std::shared_lock lock(stats_mutex_);
                auto it = stats_map_.find(m.sensor_id);
                if (it != stats_map_.end()) s = it->second;
            }
            if (!s) continue;


            s->sample_count  += m.sample_count;
            s->anomaly_count += m.anomaly_count;
            global_anomalies_ += m.anomaly_count;


            {
                std::unique_lock lock(stats_mutex_);
                s->sum_avg_temp  += m.avg_temperature;
                s->max_vibration  = std::max(s->max_vibration, m.max_vibration);
                s->total_current += m.total_current;
            }
        }
    }
}


void ResultAggregator::print_summary() const {
    std::shared_lock lock(stats_mutex_);


    std::cout <<   "FINAL TELEMETRY STATISTICS\n";



    std::vector<SensorId> ids;
    ids.reserve(stats_map_.size());
    for (auto& [id, _] : stats_map_) ids.push_back(id);

    uint64_t total_samples = std::transform_reduce(
        std::execution::par,
        ids.begin(), ids.end(),
        uint64_t{0},
        std::plus<uint64_t>{},
        [this](SensorId id) -> uint64_t {
            auto it = stats_map_.find(id);
            return (it != stats_map_.end()) ? it->second->sample_count.load() : 0;
        }
    );

    float global_max_vibr = std::transform_reduce(
        std::execution::par,
        ids.begin(), ids.end(),
        0.0f,
        [](float a, float b) { return std::max(a, b); },
        [this](SensorId id) -> float {
            auto it = stats_map_.find(id);
            return (it != stats_map_.end()) ? it->second->max_vibration : 0.0f;
        }
    );

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Sensors: " << cfg_.sensor_count       << "\n";
    std::cout << "Total measurements: " << total_samples            << "\n";
    std::cout << "Global anomalies: " << global_anomalies_.load() << "\n";
    std::cout << "Max. vibration speed: " << global_max_vibr << " mm/sec\n";

    std::cout << "\n  TOP 5 sensors by number of anomalies:\n";
    std::cout << "  " << std::string(50, '-') << "\n";


    std::vector<std::pair<SensorId, uint64_t>> sensor_anomalies;
    sensor_anomalies.reserve(ids.size());
    for (auto id : ids) {
        auto it = stats_map_.find(id);
        if (it != stats_map_.end())
            sensor_anomalies.emplace_back(id, it->second->anomaly_count.load());
    }

    std::sort(std::execution::par,
              sensor_anomalies.begin(), sensor_anomalies.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    int top = std::min<int>(5, static_cast<int>(sensor_anomalies.size()));
    for (int i = 0; i < top; ++i) {
        auto [sid, cnt] = sensor_anomalies[i];
        std::cout << "  Sensor " << std::setw(4) << sid
                  << "  anomaliees: " << cnt << "\n";
    }
    std::cout << "\n";
}
