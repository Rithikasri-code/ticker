#include <iostream>
#include <cassert>
#include "../include/ticker/protocol/itch50.hpp"
#include "../include/ticker/core/order_book.hpp"
#include "../include/ticker/analytics/vpin.hpp"

using namespace ticker::protocol;
using namespace ticker::core;
using namespace ticker::analytics;

void test_endian_helpers() {
    std::cout << "[Test] Endian decoding... ";
    uint8_t u16_raw[2] = {0x01, 0x02};
    assert(read_u16_be(u16_raw) == 0x0102);

    uint8_t u32_raw[4] = {0x00, 0x01, 0x00, 0x00};
    assert(read_u32_be(u32_raw) == 65536);

    uint8_t u48_raw[6] = {0x00, 0x00, 0x00, 0x01, 0x00, 0x00};
    assert(read_u48_be(u48_raw) == 65536);

    std::cout << "PASSED\n";
}

void test_order_book_reconstruction() {
    std::cout << "[Test] Order Book reconstruction & cancellation... ";
    OrderBook book("AAPL");

    // Add Buy $150.00, 100 shares
    book.on_add_order(101, Side::Buy, 100, 1500000, 1000);
    // Add Buy $150.50, 200 shares
    book.on_add_order(102, Side::Buy, 200, 1505000, 1010);
    // Add Sell $151.00, 300 shares
    book.on_add_order(103, Side::Sell, 300, 1510000, 1020);

    assert(book.best_bid() == 1505000);
    assert(book.best_ask() == 1510000);
    assert(book.spread() == 5000); // 50 cents
    assert(book.mid_price() == 150.75);

    // Partial Execution of Best Bid
    book.on_order_executed(102, 50);
    auto bids = book.get_top_bids(1);
    assert(bids[0].total_shares == 150);

    // Cancel remaining of 102
    book.on_order_cancel(102, 150);
    assert(book.best_bid() == 1500000); // Falls back to 101

    std::cout << "PASSED\n";
}

void test_vpin_calculation() {
    std::cout << "[Test] VPIN Order Flow Toxicity Calculation... ";
    VPINCalculator vpin(1000, 5);

    // Balanced flow
    vpin.on_trade(500, true);
    vpin.on_trade(500, false);
    double vpin_balanced = vpin.calculate_vpin();
    assert(vpin_balanced == 0.0);

    // Toxic one-sided buy flow
    vpin.on_trade(1000, true);
    double vpin_toxic = vpin.calculate_vpin();
    assert(vpin_toxic > 0.0);

    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== Ticker ITCH 5.0 Test Suite ===\n";
    test_endian_helpers();
    test_order_book_reconstruction();
    test_vpin_calculation();
    std::cout << "All Ticker tests passed successfully!\n";
    return 0;
}
