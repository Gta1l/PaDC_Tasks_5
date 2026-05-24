#include "SensorGenerator.hpp"
#include <random>
#include <cmath>

SensorGenerator::SensorGenerator(const SystemConfig& cfg, Queue& output_queue)
    : cfg_(cfg), out_(output_queue) {}

SensorGenerator::~SensorGenerator() { stop(); }

void SensorGenerator::start() {
    running_ = true;


    const uint32_t thread_count  = std::max(1u, cfg_.sensor_count / 10);
    const uint32_t sensors_per_t = cfg_.sensor_count / thread_count;
    const uint32_t batches_each  = cfg_.total_batches;

    for (uint32_t t = 0; t < thread_count; ++t) {
        SensorId begin = t * sensors_per_t;
        SensorId end   = (t == thread_count - 1) ? cfg_.sensor_count : begin + sensors_per_t;
        threads_.emplace_back(&SensorGenerator::worker, this, begin, end, batches_each);
    }
}

void SensorGenerator::stop() {
    running_ = false;
    for (auto& th : threads_) if (th.joinable()) th.join();
    threads_.clear();
}


void SensorGenerator::worker(SensorId id_begin, SensorId id_end, uint32_t batches_per_sensor) {
    // Каждый поток имеет свой ГПСЧ (thread-local избегает блокировок)
    thread_local std::mt19937 rng(std::random_device{}());

    std::normal_distribution<float> temp_dist (75.0f, 10.0f);   // °C
    std::normal_distribution<float> pres_dist (101.3f, 2.0f);   // кПа
    std::normal_distribution<float> vibr_dist (3.0f, 2.0f);     // мм/с
    std::normal_distribution<float> curr_dist (15.0f, 3.0f);    // А

    for (uint32_t b = 0; b < batches_per_sensor && running_; ++b) {
        Batch batch;
        batch.reserve((id_end - id_begin) * cfg_.batch_size);

        for (SensorId sid = id_begin; sid < id_end; ++sid) {
            for (uint32_t i = 0; i < cfg_.batch_size; ++i) {
                batch.push_back(SensorReading{
                    .sensor_id   = sid,
                    .timestamp   = Clock::now(),
                    .temperature = temp_dist(rng),
                    .pressure    = pres_dist(rng),
                    .vibration   = std::abs(vibr_dist(rng)),
                    .current     = std::abs(curr_dist(rng))
                });
            }
        }

        out_.push(std::move(batch));
    }
}
