#pragma once

#include "../protocol/itch50.hpp"
#include <map>
#include <unordered_map>
#include <string>
#include <vector>
#include <cstdint>
#include <iostream>
#include <iomanip>

namespace ticker::core {

enum class Side {
    Buy,
    Sell
};

struct OrderInfo {
    uint64_t order_ref;
    Side side;
    uint32_t shares;
    uint32_t price; // Fixed-point 4 decimals
    uint64_t timestamp_ns;
};

struct PriceLevel {
    uint32_t price;
    uint64_t total_shares;
    uint32_t order_count;
};

class OrderBook {
public:
    explicit OrderBook(std::string symbol) : symbol_(std::move(symbol)) {}

    void on_add_order(uint64_t order_ref, Side side, uint32_t shares, uint32_t price, uint64_t ts) {
        orders_[order_ref] = OrderInfo{
            .order_ref = order_ref,
            .side = side,
            .shares = shares,
            .price = price,
            .timestamp_ns = ts
        };

        if (side == Side::Buy) {
            bids_[price] += shares;
        } else {
            asks_[price] += shares;
        }
        total_volume_ += shares;
    }

    void on_order_executed(uint64_t order_ref, uint32_t executed_shares) {
        auto it = orders_.find(order_ref);
        if (it == orders_.end()) return;

        uint32_t price = it->second.price;
        Side side = it->second.side;

        if (side == Side::Buy) {
            auto b_it = bids_.find(price);
            if (b_it != bids_.end()) {
                if (b_it->second <= executed_shares) {
                    bids_.erase(b_it);
                } else {
                    b_it->second -= executed_shares;
                }
            }
        } else {
            auto a_it = asks_.find(price);
            if (a_it != asks_.end()) {
                if (a_it->second <= executed_shares) {
                    asks_.erase(a_it);
                } else {
                    a_it->second -= executed_shares;
                }
            }
        }

        if (it->second.shares <= executed_shares) {
            orders_.erase(it);
        } else {
            it->second.shares -= executed_shares;
        }
        trades_count_++;
    }

    void on_order_cancel(uint64_t order_ref, uint32_t canceled_shares) {
        auto it = orders_.find(order_ref);
        if (it == orders_.end()) return;

        uint32_t price = it->second.price;
        Side side = it->second.side;

        if (side == Side::Buy) {
            auto b_it = bids_.find(price);
            if (b_it != bids_.end()) {
                if (b_it->second <= canceled_shares) {
                    bids_.erase(b_it);
                } else {
                    b_it->second -= canceled_shares;
                }
            }
        } else {
            auto a_it = asks_.find(price);
            if (a_it != asks_.end()) {
                if (a_it->second <= canceled_shares) {
                    asks_.erase(a_it);
                } else {
                    a_it->second -= canceled_shares;
                }
            }
        }

        if (it->second.shares <= canceled_shares) {
            orders_.erase(it);
        } else {
            it->second.shares -= canceled_shares;
        }
    }

    void on_order_delete(uint64_t order_ref) {
        auto it = orders_.find(order_ref);
        if (it == orders_.end()) return;
        on_order_cancel(order_ref, it->second.shares);
    }

    void on_order_replace(uint64_t orig_ref, uint64_t new_ref, uint32_t new_shares, uint32_t new_price, uint64_t ts) {
        auto it = orders_.find(orig_ref);
        if (it == orders_.end()) return;
        Side side = it->second.side;
        on_order_delete(orig_ref);
        on_add_order(new_ref, side, new_shares, new_price, ts);
    }

    [[nodiscard]] uint32_t best_bid() const noexcept {
        return bids_.empty() ? 0 : bids_.begin()->first;
    }

    [[nodiscard]] uint32_t best_ask() const noexcept {
        return asks_.empty() ? 0 : asks_.begin()->first;
    }

    [[nodiscard]] uint32_t spread() const noexcept {
        uint32_t bb = best_bid();
        uint32_t ba = best_ask();
        if (bb > 0 && ba > 0 && ba >= bb) {
            return ba - bb;
        }
        return 0;
    }

    [[nodiscard]] double mid_price() const noexcept {
        uint32_t bb = best_bid();
        uint32_t ba = best_ask();
        if (bb > 0 && ba > 0) {
            return (static_cast<double>(bb + ba) / 2.0) / 10000.0;
        }
        return 0.0;
    }

    [[nodiscard]] const std::string& symbol() const noexcept { return symbol_; }
    [[nodiscard]] size_t active_orders_count() const noexcept { return orders_.size(); }
    [[nodiscard]] uint64_t total_volume() const noexcept { return total_volume_; }
    [[nodiscard]] uint64_t trades_count() const noexcept { return trades_count_; }

    [[nodiscard]] std::vector<PriceLevel> get_top_bids(size_t depth = 5) const {
        std::vector<PriceLevel> res;
        res.reserve(depth);
        size_t count = 0;
        for (const auto& [price, shares] : bids_) {
            if (count++ >= depth) break;
            res.push_back(PriceLevel{price, shares, 0});
        }
        return res;
    }

    [[nodiscard]] std::vector<PriceLevel> get_top_asks(size_t depth = 5) const {
        std::vector<PriceLevel> res;
        res.reserve(depth);
        size_t count = 0;
        for (const auto& [price, shares] : asks_) {
            if (count++ >= depth) break;
            res.push_back(PriceLevel{price, shares, 0});
        }
        return res;
    }

private:
    std::string symbol_;
    std::unordered_map<uint64_t, OrderInfo> orders_;
    std::map<uint32_t, uint64_t, std::greater<uint32_t>> bids_; // Descending
    std::map<uint32_t, uint64_t, std::less<uint32_t>> asks_;    // Ascending
    uint64_t total_volume_{0};
    uint64_t trades_count_{0};
};

} // namespace ticker::core
