#pragma once
#include "Order.hpp"
#include <vector>
#include <cstdint>

namespace lob {

struct Trade {
    uint64_t maker_order_id;
    uint64_t taker_order_id;
    int32_t qty;
    int64_t price;
    uint64_t ts;
};

// Highly-simplified data-oriented price-level representation
struct PriceLevel {
    int64_t price;
    int32_t total_qty;
    // index into an array of resting orders (circular buffer) - preallocated
    size_t head; // index of first order
    size_t tail; // index after last order
};

class OrderBook {
public:
    OrderBook(size_t max_levels = 4096, size_t max_orders = 1<<20);

    // Hot path: process an incoming order (taker/market or limit)
    // This function is performance critical; it must avoid allocations and locks.
    void process_order(const Order& incoming, std::vector<Trade>& trades_out) noexcept;

private:
    // Data-oriented containers
    // price ladder arrays (preallocated, contiguous)
    std::vector<PriceLevel> bids_;
    std::vector<PriceLevel> asks_;
    // contiguous arrays for resting orders (SoA idea: separate arrays for ids, qtys)
    std::vector<uint64_t> order_ids_;
    std::vector<int32_t>  order_qty_;
    std::vector<int64_t>  order_price_;
    std::vector<uint8_t>  order_side_;
    // index free list for resting orders (preallocated)
    // ... additional members omitted for brevity
};

} // namespace lob
