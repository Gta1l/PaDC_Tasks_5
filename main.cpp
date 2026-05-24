#include <iostream>
#include <chrono>
#include <thread>
#include <barrier>
#include <atomic>
#include <clocale>
#include "Types.hpp"
#include "ThreadSafeQueue.hpp"
#include "SensorGenerator.hpp"
#include "Dispatcher.hpp"
#include "ProcessingPool.hpp"
#include "ResultAggregator.hpp"
#include "StorageWriter.hpp"

int main() {


    SystemConfig cfg;
    cfg.sensor_count       = 100;
    cfg.worker_threads     = static_cast<uint32_t>(
                                std::thread::hardware_concurrency());
    cfg.batch_size         = 512;
    cfg.total_batches      = 50;
    cfg.vibration_threshold = 5.0f;
    cfg.output_file        = "results.csv";


    std::cout << "INDUSTRIAL EQUIPMENT TELEMETRY ANALYSIS SYSTEM\n";

    std::cout << "  Sensors: " << cfg.sensor_count      << "\n";
    std::cout << "  Working threads: " << cfg.worker_threads    << "\n";
    std::cout << "  Batch size: " << cfg.batch_size        << "\n";
    std::cout << "  Batchs: " << cfg.total_batches     << "\n";
    std::cout << "  Output file: " << cfg.output_file       << "\n\n";

    using RawQueue   = ThreadSafeQueue<std::vector<SensorReading>>;
    using MetrQueue  = ThreadSafeQueue<std::vector<AggregatedMetrics>>;

    RawQueue  raw_queue (2048);
    RawQueue  proc_queue(2048);
    MetrQueue agg_queue (2048);
    MetrQueue store_queue(2048);



    SensorGenerator generator(cfg, raw_queue);


    std::vector<RawQueue*> dispatch_outs = { &proc_queue };
    Dispatcher dispatcher(cfg, raw_queue, dispatch_outs);

    ProcessingPool::OutQueue result_queue(4096);
    ProcessingPool pool(cfg, proc_queue, result_queue);


    std::atomic<bool> fanout_running{true};
    std::thread fanout_thread([&] {
        while (fanout_running) {
            auto opt = result_queue.pop();
            if (!opt) break;
            agg_queue.push(*opt);
            store_queue.push(std::move(*opt));
        }
    });


    ResultAggregator aggregator(cfg, agg_queue);

    StorageWriter writer(cfg, store_queue);

    auto t_start = Clock::now();

    std::cout << "Launching components...\n";
    writer.start();
    aggregator.start();
    pool.start();
    dispatcher.start();
    generator.start();


    generator.stop();
    std::cout << "Generation complete. Waiting for processing...\n";

    while (!raw_queue.empty() || !proc_queue.empty()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));


    raw_queue.shutdown();
    dispatcher.stop();

    proc_queue.shutdown();
    pool.stop();

    result_queue.shutdown();
    fanout_running = false;
    if (fanout_thread.joinable()) fanout_thread.join();

    agg_queue.shutdown();
    store_queue.shutdown();
    aggregator.stop();
    writer.stop();

    auto t_end  = Clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                       t_end - t_start).count();


    aggregator.print_summary();

    std::cout << "  Processed bathes: " << pool.processed_batches()  << "\n";
    std::cout << "  Records to CSV: " << writer.records_written()  << "\n";
    std::cout << "  Dispatched: " << dispatcher.dispatched()   << "\n";
    std::cout << "  lead time: " << elapsed << " ms\n\n";
    std::cout << "  Results:" << cfg.output_file << "\n\n";

    return 0;
}
