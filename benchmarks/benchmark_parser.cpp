#include <iostream>
#include <chrono>
#include <vector>
#include "../include/ticker/protocol/itch50.hpp"
#include "../include/ticker/core/order_book.hpp"

using namespace ticker::protocol;
using namespace ticker::core;

int main() {
    std::cout << "=========================================================\n";
    std::cout << " Ticker ITCH 5.0 High-Throughput Decoder Benchmark       \n";
    std::cout << "=========================================================\n";

    constexpr size_t NUM_PACKETS = 5'000'000;
    std::cout << "Pre-allocating " << NUM_PACKETS << " packed binary ITCH 5.0 messages...\n";

    std::vector<AddOrderMsg> stream(NUM_PACKETS);
    for (size_t i = 0; i < NUM_PACKETS; ++i) {
        stream[i].msg_type = 'A';
        stream[i].stock_locate = 1;
        stream[i].tracking_num = 1;
        stream[i].order_reference_number = TICKER_BSWAP64(i + 1);
        stream[i].buy_sell_indicator = (i % 2 == 0) ? 'B' : 'S';
        stream[i].shares = TICKER_BSWAP32(100);
        std::memcpy(stream[i].stock, "AAPL    ", 8);
        stream[i].price = TICKER_BSWAP32(1500000 + (i % 50) * 100);
    }

    OrderBook book("AAPL");
    std::cout << "Decoding binary stream and rebuilding order book...\n";

    auto start = std::chrono::steady_clock::now();

    for (const auto& msg : stream) {
        uint64_t ref = TICKER_BSWAP64(msg.order_reference_number);
        Side side = (msg.buy_sell_indicator == 'B') ? Side::Buy : Side::Sell;
        uint32_t shares = TICKER_BSWAP32(msg.shares);
        uint32_t price = TICKER_BSWAP32(msg.price);
        uint64_t ts = read_u48_be(msg.timestamp);

        book.on_add_order(ref, side, shares, price, ts);
    }

    auto end = std::chrono::steady_clock::now();
    auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    double elapsed_s = static_cast<double>(elapsed_us) / 1'000'000.0;
    double throughput = static_cast<double>(NUM_PACKETS) / elapsed_s;

    std::cout << "Processed:   " << NUM_PACKETS << " ITCH 5.0 binary messages\n";
    std::cout << "Elapsed:     " << elapsed_s << " seconds\n";
    std::cout << "Throughput:  " << static_cast<uint64_t>(throughput) << " msg/sec\n";
    std::cout << "Latency:     " << (static_cast<double>(elapsed_us * 1000) / NUM_PACKETS) << " ns/msg\n";
    std::cout << "=========================================================\n";
    return 0;
}
