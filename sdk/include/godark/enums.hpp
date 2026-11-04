#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace godark {

// ----- Side -----

enum class Side : int {
    BUY  = 1,
    SELL = 2,
};

inline std::string to_string(Side v) {
    switch (v) {
        case Side::BUY:  return "BUY";
        case Side::SELL: return "SELL";
    }
    throw std::invalid_argument("Unknown Side value");
}

inline Side side_from_string(std::string_view s) {
    if (s == "BUY")  return Side::BUY;
    if (s == "SELL") return Side::SELL;
    throw std::invalid_argument("Unknown Side string: " + std::string(s));
}

inline Side side_from_proto(int v) {
    switch (v) {
        case static_cast<int>(Side::BUY): return Side::BUY;
        case static_cast<int>(Side::SELL): return Side::SELL;
        default: throw std::invalid_argument("Unknown Side proto value: " + std::to_string(v));
    }
}

inline int to_proto(Side v) { return static_cast<int>(v); }

// ----- OrderType -----

enum class OrderType : int {
    MARKET      = 1,
    LIMIT       = 2,
    PEG         = 3,
};

inline std::string to_string(OrderType v) {
    switch (v) {
        case OrderType::MARKET:      return "MARKET";
        case OrderType::LIMIT:       return "LIMIT";
        case OrderType::PEG:         return "PEG";
    }
    throw std::invalid_argument("Unknown OrderType value");
}

inline OrderType order_type_from_string(std::string_view s) {
    if (s == "MARKET")      return OrderType::MARKET;
    if (s == "LIMIT")       return OrderType::LIMIT;
    if (s == "PEG")         return OrderType::PEG;
    throw std::invalid_argument("Unknown OrderType string: " + std::string(s));
}

inline OrderType order_type_from_proto(int v) {
    switch (v) {
        case static_cast<int>(OrderType::MARKET): return OrderType::MARKET;
        case static_cast<int>(OrderType::LIMIT): return OrderType::LIMIT;
        case static_cast<int>(OrderType::PEG): return OrderType::PEG;
        default: throw std::invalid_argument("Unknown OrderType proto value: " + std::to_string(v));
    }
}

inline int to_proto(OrderType v) { return static_cast<int>(v); }

// ----- TimeInForce -----

enum class TimeInForce : int {
    GTC = 1,
    IOC = 2,
    FOK = 3,
    GTD = 4,
};

inline std::string to_string(TimeInForce v) {
    switch (v) {
        case TimeInForce::GTC: return "GTC";
        case TimeInForce::IOC: return "IOC";
        case TimeInForce::FOK: return "FOK";
        case TimeInForce::GTD: return "GTD";
    }
    throw std::invalid_argument("Unknown TimeInForce value");
}

inline TimeInForce time_in_force_from_string(std::string_view s) {
    if (s == "GTC") return TimeInForce::GTC;
    if (s == "IOC") return TimeInForce::IOC;
    if (s == "FOK") return TimeInForce::FOK;
    if (s == "GTD") return TimeInForce::GTD;
    throw std::invalid_argument("Unknown TimeInForce string: " + std::string(s));
}

inline TimeInForce time_in_force_from_proto(int v) {
    switch (v) {
        case static_cast<int>(TimeInForce::GTC): return TimeInForce::GTC;
        case static_cast<int>(TimeInForce::IOC): return TimeInForce::IOC;
        case static_cast<int>(TimeInForce::FOK): return TimeInForce::FOK;
        case static_cast<int>(TimeInForce::GTD): return TimeInForce::GTD;
        default: throw std::invalid_argument("Unknown TimeInForce proto value: " + std::to_string(v));
    }
}

inline int to_proto(TimeInForce v) { return static_cast<int>(v); }

// ----- StpMode -----

enum class StpMode : int {
    Unspecified     = 0,
    CancelResting   = 1,
    CancelAggressor = 2,
    CancelBoth      = 3,
};

inline int to_proto(StpMode v) { return static_cast<int>(v); }

inline StpMode stp_mode_from_proto(int v) {
    switch (v) {
        case static_cast<int>(StpMode::Unspecified): return StpMode::Unspecified;
        case static_cast<int>(StpMode::CancelResting): return StpMode::CancelResting;
        case static_cast<int>(StpMode::CancelAggressor): return StpMode::CancelAggressor;
        case static_cast<int>(StpMode::CancelBoth): return StpMode::CancelBoth;
        default: throw std::invalid_argument("Unknown StpMode proto value: " + std::to_string(v));
    }
}

/// Controls when a WebSocket place_order call returns.
enum class PlaceOrderConfirmation {
    /// Return as soon as the sequencer acknowledges the command.
    Ack,
    /// Wait for the first book outcome update (safe default).
    Book,
};

// ----- OrderStatus -----

enum class OrderStatus : int {
    NEW              = 1,
    PARTIALLY_FILLED = 2,
    FILLED           = 3,
    CANCELLED        = 4,
    REJECTED         = 5,
};

inline std::string to_string(OrderStatus v) {
    switch (v) {
        case OrderStatus::NEW:              return "NEW";
        case OrderStatus::PARTIALLY_FILLED: return "PARTIALLY_FILLED";
        case OrderStatus::FILLED:           return "FILLED";
        case OrderStatus::CANCELLED:        return "CANCELLED";
        case OrderStatus::REJECTED:         return "REJECTED";
    }
    throw std::invalid_argument("Unknown OrderStatus value");
}

inline OrderStatus order_status_from_string(std::string_view s) {
    if (s == "NEW")              return OrderStatus::NEW;
    if (s == "PARTIALLY_FILLED") return OrderStatus::PARTIALLY_FILLED;
    if (s == "FILLED")           return OrderStatus::FILLED;
    if (s == "CANCELLED")        return OrderStatus::CANCELLED;
    if (s == "REJECTED")         return OrderStatus::REJECTED;
    throw std::invalid_argument("Unknown OrderStatus string: " + std::string(s));
}

inline OrderStatus order_status_from_proto(int v) {
    switch (v) {
        case static_cast<int>(OrderStatus::NEW): return OrderStatus::NEW;
        case static_cast<int>(OrderStatus::PARTIALLY_FILLED): return OrderStatus::PARTIALLY_FILLED;
        case static_cast<int>(OrderStatus::FILLED): return OrderStatus::FILLED;
        case static_cast<int>(OrderStatus::CANCELLED): return OrderStatus::CANCELLED;
        case static_cast<int>(OrderStatus::REJECTED): return OrderStatus::REJECTED;
        default: throw std::invalid_argument("Unknown OrderStatus proto value: " + std::to_string(v));
    }
}

inline int to_proto(OrderStatus v) { return static_cast<int>(v); }

/// FILLED, CANCELLED, and REJECTED are terminal.
inline bool is_terminal(OrderStatus v) noexcept {
    return v == OrderStatus::FILLED || v == OrderStatus::CANCELLED
        || v == OrderStatus::REJECTED;
}

// ----- OrderUpdateType -----

enum class OrderUpdateType : int {
    OPEN             = 1,
    FILLED           = 2,
    PARTIALLY_FILLED = 3,
    CANCELLED        = 4,
    REJECTED         = 5,
    MODIFIED         = 6,
    CANCEL_REJECTED  = 7,
    MODIFY_REJECTED  = 8,
    /// Received and recorded by the sequencer; validation pending, not on the book.
    ACK              = 9,
};

inline std::string to_string(OrderUpdateType v) {
    switch (v) {
        case OrderUpdateType::OPEN:             return "OPEN";
        case OrderUpdateType::FILLED:           return "FILLED";
        case OrderUpdateType::PARTIALLY_FILLED: return "PARTIALLY_FILLED";
        case OrderUpdateType::CANCELLED:        return "CANCELLED";
        case OrderUpdateType::REJECTED:         return "REJECTED";
        case OrderUpdateType::MODIFIED:         return "MODIFIED";
        case OrderUpdateType::CANCEL_REJECTED:  return "CANCEL_REJECTED";
        case OrderUpdateType::MODIFY_REJECTED:  return "MODIFY_REJECTED";
        case OrderUpdateType::ACK:              return "ACK";
    }
    throw std::invalid_argument("Unknown OrderUpdateType value");
}

inline OrderUpdateType order_update_type_from_string(std::string_view s) {
    if (s == "OPEN")             return OrderUpdateType::OPEN;
    if (s == "FILLED")           return OrderUpdateType::FILLED;
    if (s == "PARTIALLY_FILLED") return OrderUpdateType::PARTIALLY_FILLED;
    if (s == "CANCELLED")        return OrderUpdateType::CANCELLED;
    if (s == "REJECTED")         return OrderUpdateType::REJECTED;
    if (s == "MODIFIED")         return OrderUpdateType::MODIFIED;
    if (s == "CANCEL_REJECTED")  return OrderUpdateType::CANCEL_REJECTED;
    if (s == "MODIFY_REJECTED")  return OrderUpdateType::MODIFY_REJECTED;
    if (s == "ACK")              return OrderUpdateType::ACK;
    throw std::invalid_argument("Unknown OrderUpdateType string: " + std::string(s));
}

inline OrderUpdateType order_update_type_from_proto(int v) {
    switch (v) {
        case static_cast<int>(OrderUpdateType::OPEN): return OrderUpdateType::OPEN;
        case static_cast<int>(OrderUpdateType::FILLED): return OrderUpdateType::FILLED;
        case static_cast<int>(OrderUpdateType::PARTIALLY_FILLED): return OrderUpdateType::PARTIALLY_FILLED;
        case static_cast<int>(OrderUpdateType::CANCELLED): return OrderUpdateType::CANCELLED;
        case static_cast<int>(OrderUpdateType::REJECTED): return OrderUpdateType::REJECTED;
        case static_cast<int>(OrderUpdateType::MODIFIED): return OrderUpdateType::MODIFIED;
        case static_cast<int>(OrderUpdateType::CANCEL_REJECTED): return OrderUpdateType::CANCEL_REJECTED;
        case static_cast<int>(OrderUpdateType::MODIFY_REJECTED): return OrderUpdateType::MODIFY_REJECTED;
        case static_cast<int>(OrderUpdateType::ACK): return OrderUpdateType::ACK;
        default: throw std::invalid_argument("Unknown OrderUpdateType proto value: " + std::to_string(v));
    }
}

inline int to_proto(OrderUpdateType v) { return static_cast<int>(v); }

// ----- CancelReason -----

enum class CancelReason : int {
    USER_REQUESTED = 1,
    IOC_REMAINDER  = 2,
    FOK_NOT_FILLED = 3,
    EXPIRED        = 4,
    SYSTEM         = 5,
    ADL            = 6,
    LIQUIDATED_CANCELED = 7,
    MARGIN_CANCELED = 8,
    REDUCE_ONLY    = 9,
    STP_EXPIRE_TAKER = 10,
    STP_CANCEL_RESTING = 11,
    /// The taker's minimum fill size could not be met by the rest of the book.
    MIN_FILL_REMAINDER = 12,
};

inline std::string to_string(CancelReason v) {
    switch (v) {
        case CancelReason::USER_REQUESTED: return "USER_REQUESTED";
        case CancelReason::IOC_REMAINDER:  return "IOC_REMAINDER";
        case CancelReason::FOK_NOT_FILLED: return "FOK_NOT_FILLED";
        case CancelReason::EXPIRED:        return "EXPIRED";
        case CancelReason::SYSTEM:         return "SYSTEM";
        case CancelReason::ADL:            return "ADL";
        case CancelReason::LIQUIDATED_CANCELED: return "LIQUIDATED_CANCELED";
        case CancelReason::MARGIN_CANCELED: return "MARGIN_CANCELED";
        case CancelReason::REDUCE_ONLY:    return "REDUCE_ONLY";
        case CancelReason::STP_EXPIRE_TAKER: return "STP_EXPIRE_TAKER";
        case CancelReason::STP_CANCEL_RESTING: return "STP_CANCEL_RESTING";
        case CancelReason::MIN_FILL_REMAINDER: return "MIN_FILL_REMAINDER";
    }
    throw std::invalid_argument("Unknown CancelReason value");
}

inline CancelReason cancel_reason_from_string(std::string_view s) {
    if (s == "USER_REQUESTED") return CancelReason::USER_REQUESTED;
    if (s == "IOC_REMAINDER")  return CancelReason::IOC_REMAINDER;
    if (s == "FOK_NOT_FILLED") return CancelReason::FOK_NOT_FILLED;
    if (s == "EXPIRED")        return CancelReason::EXPIRED;
    if (s == "SYSTEM")         return CancelReason::SYSTEM;
    if (s == "ADL")            return CancelReason::ADL;
    if (s == "LIQUIDATED_CANCELED") return CancelReason::LIQUIDATED_CANCELED;
    if (s == "MARGIN_CANCELED") return CancelReason::MARGIN_CANCELED;
    if (s == "REDUCE_ONLY")    return CancelReason::REDUCE_ONLY;
    if (s == "STP_EXPIRE_TAKER") return CancelReason::STP_EXPIRE_TAKER;
    if (s == "STP_CANCEL_RESTING") return CancelReason::STP_CANCEL_RESTING;
    if (s == "MIN_FILL_REMAINDER") return CancelReason::MIN_FILL_REMAINDER;
    throw std::invalid_argument("Unknown CancelReason string: " + std::string(s));
}

inline CancelReason cancel_reason_from_proto(int v) {
    switch (v) {
        case static_cast<int>(CancelReason::USER_REQUESTED): return CancelReason::USER_REQUESTED;
        case static_cast<int>(CancelReason::IOC_REMAINDER): return CancelReason::IOC_REMAINDER;
        case static_cast<int>(CancelReason::FOK_NOT_FILLED): return CancelReason::FOK_NOT_FILLED;
        case static_cast<int>(CancelReason::EXPIRED): return CancelReason::EXPIRED;
        case static_cast<int>(CancelReason::SYSTEM): return CancelReason::SYSTEM;
        case static_cast<int>(CancelReason::ADL): return CancelReason::ADL;
        case static_cast<int>(CancelReason::LIQUIDATED_CANCELED): return CancelReason::LIQUIDATED_CANCELED;
        case static_cast<int>(CancelReason::MARGIN_CANCELED): return CancelReason::MARGIN_CANCELED;
        case static_cast<int>(CancelReason::REDUCE_ONLY): return CancelReason::REDUCE_ONLY;
        case static_cast<int>(CancelReason::STP_EXPIRE_TAKER): return CancelReason::STP_EXPIRE_TAKER;
        case static_cast<int>(CancelReason::STP_CANCEL_RESTING): return CancelReason::STP_CANCEL_RESTING;
        case static_cast<int>(CancelReason::MIN_FILL_REMAINDER): return CancelReason::MIN_FILL_REMAINDER;
        default: throw std::invalid_argument("Unknown CancelReason proto value: " + std::to_string(v));
    }
}

/// Unknown optional proto values stay unset. They do not fail the row.
inline std::optional<CancelReason> known_cancel_reason(int v) {
    switch (v) {
        case static_cast<int>(CancelReason::USER_REQUESTED): return CancelReason::USER_REQUESTED;
        case static_cast<int>(CancelReason::IOC_REMAINDER): return CancelReason::IOC_REMAINDER;
        case static_cast<int>(CancelReason::FOK_NOT_FILLED): return CancelReason::FOK_NOT_FILLED;
        case static_cast<int>(CancelReason::EXPIRED): return CancelReason::EXPIRED;
        case static_cast<int>(CancelReason::SYSTEM): return CancelReason::SYSTEM;
        case static_cast<int>(CancelReason::ADL): return CancelReason::ADL;
        case static_cast<int>(CancelReason::LIQUIDATED_CANCELED): return CancelReason::LIQUIDATED_CANCELED;
        case static_cast<int>(CancelReason::MARGIN_CANCELED): return CancelReason::MARGIN_CANCELED;
        case static_cast<int>(CancelReason::REDUCE_ONLY): return CancelReason::REDUCE_ONLY;
        case static_cast<int>(CancelReason::STP_EXPIRE_TAKER): return CancelReason::STP_EXPIRE_TAKER;
        case static_cast<int>(CancelReason::STP_CANCEL_RESTING): return CancelReason::STP_CANCEL_RESTING;
        case static_cast<int>(CancelReason::MIN_FILL_REMAINDER): return CancelReason::MIN_FILL_REMAINDER;
        default: return std::nullopt;
    }
}

inline int to_proto(CancelReason v) { return static_cast<int>(v); }

// ----- TpslStatus -----

enum class TpslStatus : int {
    PENDING = 1,
    ACTIVE = 2,
    TRIGGERED = 3,
    CANCELLED = 4,
};

inline TpslStatus tpsl_status_from_proto(int v) {
    switch (v) {
        case static_cast<int>(TpslStatus::PENDING): return TpslStatus::PENDING;
        case static_cast<int>(TpslStatus::ACTIVE): return TpslStatus::ACTIVE;
        case static_cast<int>(TpslStatus::TRIGGERED): return TpslStatus::TRIGGERED;
        case static_cast<int>(TpslStatus::CANCELLED): return TpslStatus::CANCELLED;
        default: throw std::invalid_argument("Unknown TpslStatus proto value: " + std::to_string(v));
    }
}

inline std::optional<TpslStatus> known_tpsl_status(int v) {
    switch (v) {
        case static_cast<int>(TpslStatus::PENDING): return TpslStatus::PENDING;
        case static_cast<int>(TpslStatus::ACTIVE): return TpslStatus::ACTIVE;
        case static_cast<int>(TpslStatus::TRIGGERED): return TpslStatus::TRIGGERED;
        case static_cast<int>(TpslStatus::CANCELLED): return TpslStatus::CANCELLED;
        default: return std::nullopt;
    }
}

// ----- CloseReason -----

enum class CloseReason : int {
    MANUAL = 1,
    TAKE_PROFIT = 2,
    STOP_LOSS = 3,
    ADL = 4,
    LIQUIDATION = 5,
    WIND_DOWN = 6,
};

inline CloseReason close_reason_from_proto(int v) {
    switch (v) {
        case static_cast<int>(CloseReason::MANUAL): return CloseReason::MANUAL;
        case static_cast<int>(CloseReason::TAKE_PROFIT): return CloseReason::TAKE_PROFIT;
        case static_cast<int>(CloseReason::STOP_LOSS): return CloseReason::STOP_LOSS;
        case static_cast<int>(CloseReason::ADL): return CloseReason::ADL;
        case static_cast<int>(CloseReason::LIQUIDATION): return CloseReason::LIQUIDATION;
        case static_cast<int>(CloseReason::WIND_DOWN): return CloseReason::WIND_DOWN;
        default: throw std::invalid_argument("Unknown CloseReason proto value: " + std::to_string(v));
    }
}

inline std::optional<CloseReason> known_close_reason(int v) {
    switch (v) {
        case static_cast<int>(CloseReason::MANUAL): return CloseReason::MANUAL;
        case static_cast<int>(CloseReason::TAKE_PROFIT): return CloseReason::TAKE_PROFIT;
        case static_cast<int>(CloseReason::STOP_LOSS): return CloseReason::STOP_LOSS;
        case static_cast<int>(CloseReason::ADL): return CloseReason::ADL;
        case static_cast<int>(CloseReason::LIQUIDATION): return CloseReason::LIQUIDATION;
        case static_cast<int>(CloseReason::WIND_DOWN): return CloseReason::WIND_DOWN;
        default: return std::nullopt;
    }
}

} // namespace godark
