#include <benchmark/benchmark.h>
#include "lob/OrderBook.hpp"
#include "lob/Order.hpp"
#include <vector>

using namespace lob;

static void BM_order_matching(benchmark::State& state) {
    OrderBook ob(4096, 1<<20);
    // prepare a book with depth (prepopulate)
    // ... prefill asks/bids using preallocated APIs (omitted for brevity)

    Order o{};
    o.id = 1;
    o.price = 10000;
    o.qty = 100;
    o.remain = 100;
    o.side = static_cast<uint8_t>(Side::Buy);
    std::vector<Trade> trades;

    for (auto _ : state) {
        trades.clear();
        ob.process_order(o, trades);
        benchmark::DoNotOptimize(trades);
    }
}
BENCHMARK(BM_order_matching)
    ->Iterations(100000)
    ->Unit(benchmark::nanoseconds);

BENCHMARK_MAIN();
