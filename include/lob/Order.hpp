#pragma once
#include <cstdint>
#include <type_traits>
#include <chrono>

namespace lob {

// Side small enum
enum class Side : uint8_t { Buy = 0, Sell = 1 };

// Compact, cache-conscious Order (POD-like)
struct alignas(32) Order {
    uint64_t id;        // unique order id
    int32_t  qty;       // original quantity
    int32_t  remain;    // remaining
    int64_t  price;     // price in integer ticks (avoid double)
    uint8_t  side;      // Side as uint8_t
    uint8_t  flags;     // bitflags for order type / liquidity
    uint16_t pad;       // padding to align
    uint64_t ts;        // timestamp nanos or monotonic
};

// ensure trivially copyable (cheap to move into ring buffer)
static_assert(std::is_trivially_copyable_v<Order>, "Order must be trivially copyable.");

} // namespace lob
/*Notes: 
using integer price ticks avoids FP, alignas(32) helps place orders on cache lines; 
small struct size and trivially copyable guarantees cheap copying through ring buffers (no pointers).
*/