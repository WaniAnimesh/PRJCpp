#include "lob/OrderBook.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>

using namespace lob;

OrderBook::OrderBook(size_t max_levels, size_t max_orders) {
    bids_.reserve(max_levels);
    asks_.reserve(max_levels);
    order_ids_.resize(max_orders);
    order_qty_.resize(max_orders);
    order_price_.resize(max_orders);
    order_side_.resize(max_orders);
    // initialize free list indices etc...
}

// helper: find best price level for opposite side (simple linear scan over small vector)
static inline PriceLevel* best_level(std::vector<PriceLevel>& levels) noexcept {
    if (levels.empty()) return nullptr;
    return &levels.back(); // we maintain best at back for O(1) access (maintain sorted insert elsewhere)
}

void OrderBook::process_order(const Order& incoming, std::vector<Trade>& trades_out) noexcept {
    // Very hot path — avoid branches where possible and do simple integer ops
    int32_t remaining = incoming.remain;
    const bool is_buy = (incoming.side == static_cast<uint8_t>(Side::Buy));
    auto& opp_levels = is_buy ? asks_ : bids_;

    // While there is quantity and there is an opposing best price that satisfies matching rules:
    while (remaining > 0) {
        PriceLevel* lvl = best_level(opp_levels);
        if (!lvl) break; // no liquidity

        // price crossing check: if limit and doesn't cross, stop
        if (incoming.price != 0 /*price=0 as market*/ && 
            ((is_buy && incoming.price < lvl->price) || (!is_buy && incoming.price > lvl->price))) {
            break;
        }

        // match against resting orders at this level. We use contiguous arrays for order data
        // For brevity, we imagine an inner ring buffer of resting order indexes for the level,
        // but the key point is we update primitive arrays, not doing pointer-chasing in std::list.
        size_t link_head = lvl->head;
        if (link_head == lvl->tail) {
            // empty price level—shouldn't happen. Remove level.
            opp_levels.pop_back();
            continue;
        }

        // fetch resting order index (this is index-based; very cache-friendly)
        size_t resting_index = link_head; // (in your real impl this would be an index stored in a per-level circular buffer)
        int32_t maker_remain = order_qty_[resting_index];
        int32_t trade_qty = (remaining <= maker_remain) ? remaining : maker_remain;

        // record trade
        Trade t;
        t.maker_order_id = order_ids_[resting_index];
        t.taker_order_id = incoming.id;
        t.qty = trade_qty;
        t.price = lvl->price;
        t.ts = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        trades_out.push_back(t);

        // update quantities
        remaining -= trade_qty;
        maker_remain -= trade_qty;
        order_qty_[resting_index] = maker_remain;

        // if maker fully filled, advance head (remove resting order)
        if (maker_remain == 0) {
            lvl->head = (lvl->head + 1); // advance; wrap handling expected in real ring
            // optionally push index back into free list for reuse (O(1))
        } else {
            // partial fill; writer already updated array cell in-place
        }

        // if price level emptied (head==tail), remove price level (pop_back)
        if (lvl->head == lvl->tail) {
            opp_levels.pop_back();
        }

        // micro-optimization: compiler will keep loop tight; no locks or allocations here.
    }

    // If there is remaining qty and incoming is limit, add resting order to book (also preallocated structures)
    if (remaining > 0 && incoming.price != 0) {
        // create resting order in preallocated arrays:
        // allocate index from free-list, write order_ids_[idx]=incoming.id; order_qty_[idx]=remaining; order_price_[idx]=incoming.price; push index into level's circular buffer
    }
}

/*
The match loop works on contiguous arrays (order_qty_, order_ids_) — no std::list, no pointer chasing.

Price levels are stored in vectors where best price is at the end, enabling O(1) access to best level and O(log N) or O(N) insertion policy outside the hot loop (you can maintain a small binary-search/flat_map for insert).

No std::mutex inside the match loop. The function expects to be called by the matching thread only.
*/

/*Why not std::map? std::map is a pointer-chasing binary tree: each access follows heap pointers across different cache lines, causing high latency and poor cache locality. For LOBs we prefer contiguous containers (flat maps, sorted vectors, or custom price ladders) so accesses touch contiguous memory and CPU prefetching helps.*/
