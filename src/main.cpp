#include "lob/OrderBook.hpp"
#include "lob/Order.hpp"
#include <iostream>

int main() {
    lob::OrderBook book;
    lob::Order o{};
    o.id = 1;
    o.price = 10000;
    o.qty = 100;
    o.remain = 100;
    o.side = static_cast<uint8_t>(lob::Side::Buy);

    std::vector<lob::Trade> trades;
    book.process_order(o, trades);
    std::cout << "Trades: " << trades.size() << "\n";
    return 0;
}
