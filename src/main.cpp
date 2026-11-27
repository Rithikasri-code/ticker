#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <string>
#include <cstring>
#include <random>
#include "ticker/protocol/itch50.hpp"
#include "ticker/core/order_book.hpp"
#include "ticker/analytics/vpin.hpp"
#include "ticker/tui/book_visualizer.hpp"

using namespace ticker::protocol;
using namespace ticker::core;
using namespace ticker::analytics;
using namespace ticker::tui;

void print_usage() {
    std::cout << "\033[1;36m========================================================================\033[0m\n";
    std::cout << "\033[1;37m TICKER // HIGH-SPEED NASDAQ ITCH 5.0 MARKET DATA PARSER & RECONSTRUCTOR \033[0m\n";
    std::cout << "\033[1;36m========================================================================\033[0m\n";
    std::cout << "Usage:\n";
    std::cout << "  ticker generate <output_file> [count]    Generate synthetic ITCH 5.0 binary feed\n";
    std::cout << "  ticker parse <input_file>                Parse ITCH 5.0 feed & calculate throughput\n";
    std::cout << "  ticker book <input_file> <symbol>        Reconstruct order book & view live depth\n";
    std::cout << "  ticker bench [count]                     Run in-memory zero-copy parsing benchmark\n";
    std::cout << "  ticker --help                            Show this help menu\n\n";
}

void generate_sample_itch(const std::string& filename, size_t count) {
    std::cout << "Generating " << count << " synthetic ITCH 5.0 binary packets into " << filename << "...\n";
    std::ofstream out(filename, std::ios::binary);
    if (!out) {
        std::cerr << "Failed to open output file: " << filename << "\n";
        return;
    }

    std::mt19937_64 rng(1337);
    std::uniform_int_distribution<uint32_t> price_dist(1450000, 1550000); // $145.00 - $155.00
    std::uniform_int_distribution<uint32_t> shares_dist(10, 500);
    std::uniform_int_distribution<int> side_dist(0, 1);

    for (size_t i = 1; i <= count; ++i) {
        AddOrderMsg msg{};
        msg.msg_type = 'A';
        msg.stock_locate = 1;
        msg.tracking_num = 1;
        msg.order_reference_number = TICKER_BSWAP64(static_cast<uint64_t>(i));
        msg.buy_sell_indicator = side_dist(rng) ? 'B' : 'S';
        msg.shares = TICKER_BSWAP32(shares_dist(rng));
        std::memcpy(msg.stock, "AAPL    ", 8);
        msg.price = TICKER_BSWAP32(price_dist(rng));

        // 2-byte length header in big-endian
        uint16_t len = TICKER_BSWAP16(sizeof(AddOrderMsg));
        out.write(reinterpret_cast<const char*>(&len), 2);
        out.write(reinterpret_cast<const char*>(&msg), sizeof(AddOrderMsg));
    }

    out.close();
    std::cout << "Successfully generated " << count << " ITCH 5.0 packets (" 
              << (count * (sizeof(AddOrderMsg) + 2)) / (1024 * 1024) << " MB).\n";
}

void run_parse_file(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) {
        std::cerr << "Cannot open file: " << filename << "\n";
        return;
    }

    std::cout << "Parsing ITCH 5.0 binary stream: " << filename << "...\n";
    auto start = std::chrono::steady_clock::now();

    size_t total_packets = 0;
    size_t total_bytes = 0;
    uint64_t add_orders = 0;
    uint64_t executions = 0;
    uint64_t cancels = 0;

    std::vector<char> buffer(65536);
    while (in) {
        uint16_t msg_len_be = 0;
        if (!in.read(reinterpret_cast<char*>(&msg_len_be), 2)) break;
        uint16_t msg_len = TICKER_BSWAP16(msg_len_be);

        if (msg_len > buffer.size()) buffer.resize(msg_len);
        if (!in.read(buffer.data(), msg_len)) break;

        char msg_type = buffer[0];
        if (msg_type == 'A' || msg_type == 'F') add_orders++;
        else if (msg_type == 'E' || msg_type == 'C') executions++;
        else if (msg_type == 'X' || msg_type == 'D') cancels++;

        total_packets++;
        total_bytes += (msg_len + 2);
    }

    auto end = std::chrono::steady_clock::now();
    auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    double elapsed_s = static_cast<double>(elapsed_us) / 1'000'000.0;
    double throughput = static_cast<double>(total_packets) / elapsed_s;

    std::cout << "\n\033[1;32m=== Ingestion Benchmark Results ===\033[0m\n";
    std::cout << "Packets Parsed: " << total_packets << "\n";
    std::cout << "Total Bytes:    " << total_bytes << " bytes (" << (total_bytes / (1024 * 1024)) << " MB)\n";
    std::cout << "Add Orders:     " << add_orders << "\n";
    std::cout << "Executions:     " << executions << "\n";
    std::cout << "Cancels/Deletes:" << cancels << "\n";
    std::cout << "Elapsed Time:   " << elapsed_s << " seconds\n";
    std::cout << "Throughput:     " << static_cast<uint64_t>(throughput) << " packets/second\n";
    std::cout << "Data Bandwidth: " << (total_bytes / (1024.0 * 1024.0 * elapsed_s)) << " MB/sec\n";
}

void run_reconstruct_book(const std::string& filename, const std::string& target_symbol) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) {
        std::cerr << "Cannot open file: " << filename << "\n";
        return;
    }

    OrderBook book(target_symbol);
    VPINCalculator vpin(25000, 20);

    std::vector<char> buffer(1024);
    size_t processed = 0;

    while (in && processed < 200000) {
        uint16_t msg_len_be = 0;
        if (!in.read(reinterpret_cast<char*>(&msg_len_be), 2)) break;
        uint16_t msg_len = TICKER_BSWAP16(msg_len_be);

        if (!in.read(buffer.data(), msg_len)) break;

        char msg_type = buffer[0];
        if (msg_type == 'A') {
            const auto* msg = reinterpret_cast<const AddOrderMsg*>(buffer.data());
            std::string sym = trim_stock(msg->stock);
            if (sym == target_symbol) {
                uint64_t order_ref = TICKER_BSWAP64(msg->order_reference_number);
                Side side = (msg->buy_sell_indicator == 'B') ? Side::Buy : Side::Sell;
                uint32_t shares = TICKER_BSWAP32(msg->shares);
                uint32_t price = TICKER_BSWAP32(msg->price);
                uint64_t ts = read_u48_be(msg->timestamp);

                book.on_add_order(order_ref, side, shares, price, ts);
                vpin.on_trade(shares, side == Side::Buy);
            }
        }
        processed++;
    }

    BookVisualizer::render(book, &vpin, 8);
}

void run_in_memory_benchmark(size_t count) {
    std::cout << "Running In-Memory Zero-Copy ITCH 5.0 Decoder Benchmark (" << count << " packets)...\n";
    std::vector<uint8_t> raw_stream;
    raw_stream.reserve(count * (sizeof(AddOrderMsg) + 2));

    for (size_t i = 1; i <= count; ++i) {
        AddOrderMsg msg{};
        msg.msg_type = 'A';
        msg.stock_locate = 1;
        msg.tracking_num = 1;
        msg.order_reference_number = TICKER_BSWAP64(i);
        msg.buy_sell_indicator = (i % 2 == 0) ? 'B' : 'S';
        msg.shares = TICKER_BSWAP32(100 + (i % 200));
        std::memcpy(msg.stock, "NVDA    ", 8);
        msg.price = TICKER_BSWAP32(1250000 + (i % 100) * 100);

        uint16_t len = TICKER_BSWAP16(sizeof(AddOrderMsg));
        const uint8_t* len_bytes = reinterpret_cast<const uint8_t*>(&len);
        raw_stream.insert(raw_stream.end(), len_bytes, len_bytes + 2);

        const uint8_t* msg_bytes = reinterpret_cast<const uint8_t*>(&msg);
        raw_stream.insert(raw_stream.end(), msg_bytes, msg_bytes + sizeof(AddOrderMsg));
    }

    OrderBook book("NVDA");
    const uint8_t* ptr = raw_stream.data();
    const uint8_t* end = ptr + raw_stream.size();

    auto start = std::chrono::steady_clock::now();
    size_t decoded = 0;

    while (ptr + 2 < end) {
        uint16_t msg_len = read_u16_be(ptr);
        ptr += 2;
        if (ptr + msg_len > end) break;

        if (*ptr == 'A') {
            const auto* msg = reinterpret_cast<const AddOrderMsg*>(ptr);
            uint64_t ref = read_u64_be(&msg->order_reference_number);
            Side side = (msg->buy_sell_indicator == 'B') ? Side::Buy : Side::Sell;
            uint32_t shares = read_u32_be(&msg->shares);
            uint32_t price = read_u32_be(&msg->price);
            uint64_t ts = read_u48_be(msg->timestamp);

            book.on_add_order(ref, side, shares, price, ts);
            decoded++;
        }
        ptr += msg_len;
    }

    auto end_time = std::chrono::steady_clock::now();
    auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start).count();
    double elapsed_s = static_cast<double>(elapsed_us) / 1'000'000.0;
    double throughput = static_cast<double>(decoded) / elapsed_s;

    std::cout << "\n\033[1;32m=== Benchmark Execution Complete ===\033[0m\n";
    std::cout << "Decoded Packets: " << decoded << "\n";
    std::cout << "Elapsed Time:    " << elapsed_s << " seconds\n";
    std::cout << "Throughput:      " << static_cast<uint64_t>(throughput) << " msgs/sec\n";
    std::cout << "Latency (Mean):  " << (static_cast<double>(elapsed_us * 1000) / decoded) << " ns/msg\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 0;
    }

    std::string cmd = argv[1];
    if (cmd == "generate") {
        std::string filename = (argc >= 3) ? argv[2] : "market_data.itch";
        size_t count = (argc >= 4) ? std::stoull(argv[3]) : 100'000;
        generate_sample_itch(filename, count);
    } else if (cmd == "parse") {
        if (argc < 3) {
            std::cerr << "Error: missing input file path. Usage: ticker parse <input_file>\n";
            return 1;
        }
        run_parse_file(argv[2]);
    } else if (cmd == "book") {
        if (argc < 4) {
            std::cerr << "Error: missing arguments. Usage: ticker book <input_file> <symbol>\n";
            return 1;
        }
        run_reconstruct_book(argv[2], argv[3]);
    } else if (cmd == "bench") {
        size_t count = (argc >= 3) ? std::stoull(argv[2]) : 5'000'000;
        run_in_memory_benchmark(count);
    } else {
        print_usage();
    }

    return 0;
}
