#pragma once

#include <cstdint>
#include <string_view>
#include <string>
#include <cstring>

#if defined(_MSC_VER)
#include <stdlib.h>
#define TICKER_BSWAP16(x) _byteswap_ushort(x)
#define TICKER_BSWAP32(x) _byteswap_ulong(x)
#define TICKER_BSWAP64(x) _byteswap_uint64(x)
#else
#define TICKER_BSWAP16(x) __builtin_bswap16(x)
#define TICKER_BSWAP32(x) __builtin_bswap32(x)
#define TICKER_BSWAP64(x) __builtin_bswap64(x)
#endif

namespace ticker::protocol {

inline uint16_t read_u16_be(const void* ptr) {
    uint16_t v;
    std::memcpy(&v, ptr, 2);
    return TICKER_BSWAP16(v);
}

inline uint32_t read_u32_be(const void* ptr) {
    uint32_t v;
    std::memcpy(&v, ptr, 4);
    return TICKER_BSWAP32(v);
}

inline uint64_t read_u64_be(const void* ptr) {
    uint64_t v;
    std::memcpy(&v, ptr, 8);
    return TICKER_BSWAP64(v);
}

inline uint64_t read_u48_be(const void* ptr) {
    const uint8_t* p = static_cast<const uint8_t*>(ptr);
    return (static_cast<uint64_t>(p[0]) << 40) |
           (static_cast<uint64_t>(p[1]) << 32) |
           (static_cast<uint64_t>(p[2]) << 24) |
           (static_cast<uint64_t>(p[3]) << 16) |
           (static_cast<uint64_t>(p[4]) << 8)  |
           (static_cast<uint64_t>(p[5]));
}

inline std::string trim_stock(const char* stock_ptr, size_t len = 8) {
    size_t end = len;
    while (end > 0 && (stock_ptr[end - 1] == ' ' || stock_ptr[end - 1] == '\0')) {
        end--;
    }
    return std::string(stock_ptr, end);
}

#pragma pack(push, 1)

enum class MessageType : char {
    SystemEvent         = 'S',
    StockDirectory      = 'R',
    StockTradingAction  = 'H',
    AddOrder            = 'A',
    AddOrderMPID        = 'F',
    OrderExecuted       = 'E',
    OrderExecutedPrice  = 'C',
    OrderCancel         = 'X',
    OrderDelete         = 'D',
    OrderReplace        = 'U',
    TradeCross          = 'Q',
    BrokenTrade         = 'B',
    NOII                = 'I'
};

struct SystemEventMsg {
    char msg_type;          // 'S'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    char event_code;        // 'O', 'S', 'Q', 'M', 'E', 'C'
};

struct StockDirectoryMsg {
    char msg_type;          // 'R'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    char stock[8];
    char market_category;
    char financial_status_indicator;
    uint32_t round_lot_size;
    char round_lots_only;
    char issue_classification;
    char issue_subtype[2];
    char authenticity;
    char short_sale_threshold_indicator;
    char ipo_flag;
    char luld_ref_price_tier;
    char etp_flag;
    uint32_t etp_leverage_factor;
    char inverse_indicator;
};

struct AddOrderMsg {
    char msg_type;          // 'A'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t order_reference_number;
    char buy_sell_indicator; // 'B' = Buy, 'S' = Sell
    uint32_t shares;
    char stock[8];
    uint32_t price;          // Fixed-point 4 decimals (e.g. 1500000 = $150.0000)
};

struct AddOrderMPIDMsg {
    char msg_type;          // 'F'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t order_reference_number;
    char buy_sell_indicator;
    uint32_t shares;
    char stock[8];
    uint32_t price;
    char attribution[4];
};

struct OrderExecutedMsg {
    char msg_type;          // 'E'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t order_reference_number;
    uint32_t executed_shares;
    uint64_t match_number;
};

struct OrderExecutedPriceMsg {
    char msg_type;          // 'C'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t order_reference_number;
    uint32_t executed_shares;
    uint64_t match_number;
    char printable;
    uint32_t execution_price;
};

struct OrderCancelMsg {
    char msg_type;          // 'X'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t order_reference_number;
    uint32_t canceled_shares;
};

struct OrderDeleteMsg {
    char msg_type;          // 'D'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t order_reference_number;
};

struct OrderReplaceMsg {
    char msg_type;          // 'U'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t original_order_reference;
    uint64_t new_order_reference;
    uint32_t shares;
    uint32_t price;
};

struct TradeCrossMsg {
    char msg_type;          // 'Q'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t shares;
    char stock[8];
    uint32_t cross_price;
    uint64_t match_number;
    char cross_type;
};

struct NOIIMsg {
    char msg_type;          // 'I'
    uint16_t stock_locate;
    uint16_t tracking_num;
    uint8_t timestamp[6];
    uint64_t paired_shares;
    uint64_t imbalance_shares;
    char imbalance_direction;
    char stock[8];
    uint32_t far_price;
    uint32_t near_price;
    uint32_t current_reference_price;
    char cross_type;
    char price_variation_indicator;
};

#pragma pack(pop)

} // namespace ticker::protocol
