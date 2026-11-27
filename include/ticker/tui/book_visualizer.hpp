#pragma once

#include "../core/order_book.hpp"
#include "../analytics/vpin.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>

namespace ticker::tui {

class BookVisualizer {
public:
    static void render(const core::OrderBook& book, const analytics::VPINCalculator* vpin = nullptr, size_t depth = 6) {
        auto bids = book.get_top_bids(depth);
        auto asks = book.get_top_asks(depth);

        std::cout << "\033[1;36m┌────────────────────────────────────────────────────────────────────────┐\033[0m\n";
        std::cout << "\033[1;36m│\033[0m \033[1;37mNASDAQ TOTALVIEW-ITCH 5.0 LIVE DEPTH // " 
                  << std::left << std::setw(8) << book.symbol() 
                  << "\033[0m \033[1;32mMID: $" << std::fixed << std::setprecision(2) << book.mid_price() 
                  << "\033[0m  \033[1;33mSPREAD: " << (book.spread() / 100.0) << "¢\033[0m"
                  << std::string(16, ' ') << "\033[1;36m│\033[0m\n";
        std::cout << "\033[1;36m├────────────────────────────────────┬───────────────────────────────────┤\033[0m\n";
        std::cout << "\033[1;32m│ BIDS (AGGREGATED BUY QUEUE)        \033[0m\033[1;36m│\033[0m\033[1;31m ASKS (AGGREGATED SELL QUEUE)       \033[0m\033[1;36m│\033[0m\n";
        std::cout << "\033[1;36m├──────────────────┬─────────────────┼─────────────────┬─────────────────┤\033[0m\n";
        std::cout << "│      SHARES      │      PRICE      │      PRICE      │      SHARES     │\n";
        std::cout << "\033[1;36m├──────────────────┼─────────────────┼─────────────────┼─────────────────┤\033[0m\n";

        size_t max_rows = std::max(bids.size(), asks.size());
        for (size_t i = 0; i < max_rows; ++i) {
            // Bid side
            if (i < bids.size()) {
                std::cout << "│ \033[1;32m" << std::right << std::setw(16) << bids[i].total_shares << "\033[0m │ "
                          << "\033[1;32m$" << std::fixed << std::setprecision(2) << std::setw(14) << (bids[i].price / 10000.0) << "\033[0m ";
            } else {
                std::cout << "│                  │                 ";
            }

            std::cout << "\033[1;36m│\033[0m ";

            // Ask side
            if (i < asks.size()) {
                std::cout << "\033[1;31m$" << std::fixed << std::setprecision(2) << std::setw(14) << (asks[i].price / 10000.0) << "\033[0m │ "
                          << "\033[1;31m" << std::left << std::setw(15) << asks[i].total_shares << "\033[0m │\n";
            } else {
                std::cout << "                │                 │\n";
            }
        }

        std::cout << "\033[1;36m├────────────────────────────────────┴───────────────────────────────────┤\033[0m\n";
        std::cout << "│ Active Orders: " << std::left << std::setw(10) << book.active_orders_count()
                  << " Total Volume: " << std::setw(12) << book.total_volume()
                  << " Trades: " << std::setw(10) << book.trades_count() << "   │\n";

        if (vpin) {
            double v = vpin->calculate_vpin();
            std::string toxicity_bar = "[";
            int bars = static_cast<int>(v * 20);
            for (int b = 0; b < 20; ++b) {
                if (b < bars) toxicity_bar += "█";
                else toxicity_bar += " ";
            }
            toxicity_bar += "]";

            std::cout << "│ Order Flow Toxicity (VPIN): " 
                      << "\033[1;35m" << std::fixed << std::setprecision(4) << v << " " << toxicity_bar << "\033[0m"
                      << " (Buckets: " << vpin->completed_buckets() << ")     │\n";
        }

        std::cout << "\033[1;36m└────────────────────────────────────────────────────────────────────────┘\033[0m\n";
    }
};

} // namespace ticker::tui
