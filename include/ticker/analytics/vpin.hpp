#pragma once

#include <vector>
#include <deque>
#include <cmath>
#include <cstdint>

namespace ticker::analytics {

// Volume-Synchronized Probability of Toxicity (VPIN) Calculator
class VPINCalculator {
public:
    explicit VPINCalculator(uint64_t bucket_size = 50'000, size_t window_size = 50)
        : bucket_size_(bucket_size), window_size_(window_size) {}

    void on_trade(uint64_t shares, bool is_buyer_initiated) {
        if (is_buyer_initiated) {
            current_buy_volume_ += shares;
        } else {
            current_sell_volume_ += shares;
        }
        current_bucket_volume_ += shares;

        while (current_bucket_volume_ >= bucket_size_) {
            // Compute imbalance in current bucket
            int64_t diff = std::abs(static_cast<int64_t>(current_buy_volume_) - static_cast<int64_t>(current_sell_volume_));
            bucket_imbalances_.push_back(static_cast<uint64_t>(diff));

            if (bucket_imbalances_.size() > window_size_) {
                bucket_imbalances_.pop_front();
            }

            current_bucket_volume_ -= bucket_size_;
            current_buy_volume_ = 0;
            current_sell_volume_ = 0;
        }
    }

    [[nodiscard]] double calculate_vpin() const noexcept {
        if (bucket_imbalances_.empty()) return 0.0;

        uint64_t total_imbalance = 0;
        for (uint64_t imb : bucket_imbalances_) {
            total_imbalance += imb;
        }

        double denominator = static_cast<double>(bucket_imbalances_.size() * bucket_size_);
        if (denominator <= 0.0) return 0.0;

        return static_cast<double>(total_imbalance) / denominator;
    }

    [[nodiscard]] size_t completed_buckets() const noexcept {
        return bucket_imbalances_.size();
    }

private:
    uint64_t bucket_size_;
    size_t window_size_;
    uint64_t current_bucket_volume_{0};
    uint64_t current_buy_volume_{0};
    uint64_t current_sell_volume_{0};
    std::deque<uint64_t> bucket_imbalances_;
};

} // namespace ticker::analytics
