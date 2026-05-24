#include "Dispatcher.hpp"

Dispatcher::Dispatcher(const SystemConfig& cfg,
                       InQueue& in,
                       std::vector<OutQueue*> outs)
    : cfg_(cfg), in_(in), outs_(std::move(outs)) {}

Dispatcher::~Dispatcher() { stop(); }

void Dispatcher::start() {
    running_ = true;
    thread_ = std::thread(&Dispatcher::worker, this);
}

void Dispatcher::stop() {
    running_ = false;
    if (thread_.joinable()) thread_.join();
}

void Dispatcher::worker() {
    std::size_t idx = 0;
    while (running_) {
        auto opt = in_.pop();
        if (!opt) break;

        OutQueue* target = outs_[idx % outs_.size()];
        idx++;

        target->push(std::move(*opt));
        ++dispatched_;
    }
}
