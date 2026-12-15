#pragma once

// Live-mark helpers for the trading samples.
// An explicit live-price override is authoritative for isolated local E2E.

#include "dotenv.hpp"

#include <godark/godark.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace godark_examples {

inline constexpr const char* kSymbol = "BTC-USDC-PERP";
inline constexpr const char* kQty = "0.001";
/// Local gdx-core dev account. The edge resolves it from the API key and does not return it.
inline constexpr const char* kLocalAccount = "4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM";

struct SafeQuotes {
    std::string sell;
    std::string buy;
    std::string buy_modify;
    std::string ladder[3];
};

inline std::string rest_base_from_edge(std::string edge) {
    const auto query = edge.find('?');
    if (query != std::string::npos) edge.resize(query);
    while (!edge.empty() && (edge.back() == '/' || edge.back() == ' ')) edge.pop_back();
    for (const char* suffix : {"/ws/v1", "/ws"}) {
        const std::string suf(suffix);
        if (edge.size() >= suf.size() && edge.compare(edge.size() - suf.size(), suf.size(), suf) == 0) {
            edge.resize(edge.size() - suf.size());
        }
    }
    if (edge.rfind("wss://", 0) == 0) return "https://" + edge.substr(6);
    if (edge.rfind("ws://", 0) == 0) return "http://" + edge.substr(5);
    return edge;
}

inline std::string websocket_edge_url(std::string edge) {
    if (edge.rfind("https://", 0) == 0) return "wss://" + edge.substr(8);
    if (edge.rfind("http://", 0) == 0) return "ws://" + edge.substr(7);
    return edge;
}

/// GODARK_REST_URL / GDX_REST_URL, otherwise the HTTP origin of the edge URL, else Devnet.
inline std::string resolve_rest_base() {
    if (std::string rest = env_first({"GODARK_REST_URL", "GDX_REST_URL"}); !rest.empty()) {
        return rest;
    }
    if (std::string edge = env_first({"GODARK_EDGE_URL", "GDX_EDGE_URL"}); !edge.empty()) {
        return rest_base_from_edge(std::move(edge));
    }
    return "https://api.devnet.godark-dex.com";
}

inline std::string resolve_edge_url() {
    std::string edge = env_first({"GODARK_EDGE_URL", "GDX_EDGE_URL"});
    if (edge.empty()) return "wss://api.devnet.godark-dex.com";
    return websocket_edge_url(std::move(edge));
}

/// Ed25519 PKCS#8 PEM, or a path to it.
inline std::string private_key_env() {
    return env_first({"GODARK_PRIVATE_KEY", "GDX_PRIVATE_KEY", "GODARK_PRIVATE_KEY_PATH",
                      "GDX_PRIVATE_KEY_PATH"});
}

inline bool live_creds_present() {
    return !env_first({"GODARK_API_KEY_ID", "GDX_API_KEY_ID"}).empty()
        && !private_key_env().empty();
}

inline void apply_keypair(godark::GodarkRestClient::Config& cfg) {
    cfg.api_key_id = env_first({"GODARK_API_KEY_ID", "GDX_API_KEY_ID"});
    cfg.private_key = private_key_env();
    if (std::string account = env_first({"GODARK_ACCOUNT", "GDX_ACCOUNT"}); !account.empty()) {
        cfg.account = std::move(account);
    }
    if (std::string pin = env_first({"GODARK_HPKE_STATIC_PUBLIC_KEY", "GDX_HPKE_STATIC_PUBLIC_KEY",
                                     "GDX_HPKE_STATIC_PUBKEY"});
        !pin.empty()) {
        cfg.hpke_static_public_key_hex = std::move(pin);
    }
    if (std::string rest = resolve_rest_base(); !rest.empty()) {
        cfg.rest_base_url = std::move(rest);
    }
    if (!cfg.account || cfg.account->empty()) {
        const std::string rest = cfg.rest_base_url.value_or("");
        if (rest.find("127.0.0.1") != std::string::npos || rest.find("localhost") != std::string::npos) {
            cfg.account = kLocalAccount;
        } else if (cfg.api_key_id && !cfg.api_key_id->empty()
                   && cfg.private_key && !cfg.private_key->empty()) {
            godark::ClientConfig ws_cfg;
            ws_cfg.environment = godark::Environment::Devnet;
            ws_cfg.api_key_id = *cfg.api_key_id;
            ws_cfg.private_key = *cfg.private_key;
            ws_cfg.base_url = websocket_edge_url(rest.empty() ? resolve_rest_base() : rest);
            if (cfg.hpke_static_public_key_hex && !cfg.hpke_static_public_key_hex->empty()) {
                ws_cfg.hpke_static_public_key_hex = *cfg.hpke_static_public_key_hex;
            }
            godark::GodarkClient ws{ws_cfg};
            ws.connect();
            if (auto acct = ws.account()) {
                cfg.account = *acct;
            }
            ws.disconnect();
        }
    }
}

inline bool parse_positive_decimal(std::string_view in, __int128& mant, int& scale) {
    while (!in.empty() && std::isspace(static_cast<unsigned char>(in.front()))) in.remove_prefix(1);
    while (!in.empty() && std::isspace(static_cast<unsigned char>(in.back()))) in.remove_suffix(1);
    if (in.empty() || in.front() == '-' || in.front() == '+') return false;
    std::string digits;
    int frac = -1;
    for (char c : in) {
        if (c == '.') {
            if (frac >= 0) return false;
            frac = 0;
            continue;
        }
        if (c < '0' || c > '9') return false;
        digits.push_back(c);
        if (frac >= 0) ++frac;
    }
    if (digits.empty() || frac > 18) return false;
    std::size_t start = 0;
    while (start + 1 < digits.size() && digits[start] == '0') ++start;
    mant = 0;
    for (std::size_t i = start; i < digits.size(); ++i) {
        mant = mant * 10 + (digits[i] - '0');
    }
    scale = frac < 0 ? 0 : frac;
    return mant > 0;
}

inline bool pow10_i128(int n, __int128& out) {
    if (n < 0 || n > 30) return false;
    out = 1;
    for (int i = 0; i < n; ++i) out *= 10;
    return true;
}

/// `n` ticks of `tick_units / 10^tick_scale` as a decimal string.
inline std::string format_ticks(__int128 n, __int128 tick_units, int tick_scale) {
    __int128 pow = 0;
    if (n <= 0 || !pow10_i128(tick_scale, pow)) return {};
    const __int128 value = n * tick_units;
    std::string out = std::to_string(static_cast<unsigned long long>(value / pow));
    std::string frac = std::to_string(static_cast<unsigned long long>(value % pow));
    if (tick_scale == 0) return out;
    frac.insert(0, static_cast<std::size_t>(tick_scale) - frac.size(), '0');
    while (!frac.empty() && frac.back() == '0') frac.pop_back();
    return frac.empty() ? out : out + "." + frac;
}

/// Mark is `numer/denom`. Sell rounds up to the tick at or above mark+500.
/// Buy rounds down to the tick at or below mark-500. Modify and ladder steps
/// are 1.0 in price, rounded up to whole ticks.
inline std::optional<SafeQuotes> quotes_from_mark(__int128 numer, __int128 denom,
                                                  std::string_view tick) {
    __int128 tick_units = 0;
    int tick_scale = 0;
    __int128 pow = 0;
    if (denom <= 0 || numer <= 0) return std::nullopt;
    if (!parse_positive_decimal(tick, tick_units, tick_scale) || !pow10_i128(tick_scale, pow)) {
        return std::nullopt;
    }
    // price / tick = price * 10^scale / tick_units
    const __int128 per_tick = denom * tick_units;
    const __int128 sell_num = (numer + 500 * denom) * pow;
    const __int128 sell_n = (sell_num + per_tick - 1) / per_tick;
    const __int128 buy_num = numer - 500 * denom;
    if (buy_num <= 0) return std::nullopt;
    const __int128 buy_n = buy_num * pow / per_tick;
    const __int128 step = (pow + tick_units - 1) / tick_units;
    if (buy_n - 2 * step <= 0 || sell_n <= 0) return std::nullopt;

    SafeQuotes q;
    q.sell = format_ticks(sell_n, tick_units, tick_scale);
    q.buy = format_ticks(buy_n, tick_units, tick_scale);
    q.buy_modify = format_ticks(buy_n - step, tick_units, tick_scale);
    q.ladder[0] = q.buy;
    q.ladder[1] = q.buy_modify;
    q.ladder[2] = format_ticks(buy_n - 2 * step, tick_units, tick_scale);
    if (q.sell.empty() || q.buy.empty() || q.buy_modify.empty() || q.ladder[2].empty()) {
        return std::nullopt;
    }
    return q;
}

inline std::optional<SafeQuotes> quotes_from_mark_string(std::string_view mark,
                                                         std::string_view tick) {
    __int128 mant = 0;
    int scale = 0;
    if (!parse_positive_decimal(mark, mant, scale)) return std::nullopt;
    __int128 denom = 0;
    if (!pow10_i128(scale, denom)) return std::nullopt;
    return quotes_from_mark(mant, denom, tick);
}

inline std::optional<SafeQuotes> quotes_from_explicit_override(std::string_view tick) {
    const std::string mark =
        env_first({"GODARK_LIVE_PRICE", "GDX_LIVE_PRICE", "GODARK_E2E_PRICE", "GDX_E2E_PRICE"});
    if (mark.empty()) return std::nullopt;
    return quotes_from_mark_string(mark, tick);
}

inline std::optional<SafeQuotes> quotes_from_notional_over_size(std::string_view notional,
                                                                std::string_view size,
                                                                std::string_view tick) {
    __int128 n_mant = 0;
    __int128 s_mant = 0;
    int n_scale = 0;
    int s_scale = 0;
    if (!parse_positive_decimal(notional, n_mant, n_scale)) return std::nullopt;
    if (!parse_positive_decimal(size, s_mant, s_scale)) return std::nullopt;
    __int128 n_pow = 0;
    __int128 s_pow = 0;
    if (!pow10_i128(n_scale, n_pow) || !pow10_i128(s_scale, s_pow)) return std::nullopt;
    // notional/size = n_mant * 10^s_scale / (s_mant * 10^n_scale)
    return quotes_from_mark(n_mant * s_pow, s_mant * n_pow, tick);
}

inline std::uint64_t json_u64(const nlohmann::json& row, const char* key) {
    const auto it = row.find(key);
    if (it == row.end() || it->is_null()) return 0;
    if (it->is_number_unsigned()) return it->get<std::uint64_t>();
    if (it->is_number_integer()) {
        const auto v = it->get<std::int64_t>();
        return v < 0 ? 0 : static_cast<std::uint64_t>(v);
    }
    if (it->is_string()) {
        try {
            return static_cast<std::uint64_t>(std::stoull(it->get<std::string>()));
        } catch (...) {
            return 0;
        }
    }
    return 0;
}

inline std::optional<std::string> json_decimal(const nlohmann::json& row, const char* key) {
    const auto it = row.find(key);
    if (it == row.end() || it->is_null()) return std::nullopt;
    if (it->is_string()) {
        if (it->get<std::string>().empty()) return std::nullopt;
        return it->get<std::string>();
    }
    if (it->is_number()) return it->dump();
    return std::nullopt;
}

struct Instrument {
    std::uint64_t symbol_id = 0;
    /// Price tick from the edge. Localnet BTC is 0.5 when the edge omits it.
    std::string tick = "0.5";
};

inline Instrument btc_instrument(const std::string& rest_base) {
    Instrument out;
    if (rest_base.empty()) return out;
    const auto instruments = godark::load_instruments_from_edge(rest_base);
    const auto it = instruments.find(kSymbol);
    if (it == instruments.end()) return out;
    out.symbol_id = it->second.symbol_id;
    if (!it->second.tick_size.empty()) out.tick = it->second.tick_size;
    return out;
}

inline std::optional<SafeQuotes> quotes_from_open_interest(const nlohmann::json& oi,
                                                           const Instrument& btc) {
    if (!oi.is_array() || btc.symbol_id == 0) return std::nullopt;
    for (const auto& row : oi) {
        if (!row.is_object() || json_u64(row, "symbol_id") != btc.symbol_id) continue;
        const auto notional = json_decimal(row, "oi_ccy");
        const auto size = json_decimal(row, "open_interest");
        if (!notional || !size) continue;
        if (auto q = quotes_from_notional_over_size(*notional, *size, btc.tick)) return q;
    }
    return std::nullopt;
}

inline std::optional<SafeQuotes> quotes_from_positions(const godark::PositionsSnapshot& snap,
                                                       const Instrument& btc) {
    for (const auto& row : snap.rows) {
        if (row.symbol_id != btc.symbol_id || !row.mark_price || row.mark_price->empty()) continue;
        if (auto q = quotes_from_mark_string(*row.mark_price, btc.tick)) return q;
    }
    return std::nullopt;
}

inline bool ack_ok(const godark::OrderAck& ack) {
    return ack.success && !ack.order_id.empty();
}

inline bool decimal_is_zero(std::string_view raw) {
    bool saw_digit = false;
    for (char c : raw) {
        if (c == '.' || c == '+' || std::isspace(static_cast<unsigned char>(c))) continue;
        if (c < '0' || c > '9') return false;
        saw_digit = true;
        if (c != '0') return false;
    }
    return saw_digit;
}

/// Truncate toward zero to at most 4 decimal places. Empty when the result is zero.
inline std::optional<std::string> truncate_qty_4(std::string_view raw) {
    std::string s(raw);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    if (!s.empty() && s.front() == '+') s.erase(s.begin());
    if (s.empty() || s.front() == '-') return std::nullopt;
    const auto dot = s.find('.');
    std::string whole = dot == std::string::npos ? s : s.substr(0, dot);
    std::string frac = dot == std::string::npos ? std::string{} : s.substr(dot + 1);
    if (whole.empty()) whole = "0";
    if (!std::all_of(whole.begin(), whole.end(), ::isdigit)) return std::nullopt;
    if (!std::all_of(frac.begin(), frac.end(), ::isdigit)) return std::nullopt;
    if (frac.size() > 4) frac.resize(4);
    while (!frac.empty() && frac.back() == '0') frac.pop_back();
    const bool nonzero = whole.find_first_not_of('0') != std::string::npos
        || frac.find_first_not_of('0') != std::string::npos;
    if (!nonzero) return std::nullopt;
    if (frac.empty()) return whole;
    return whole + "." + frac;
}

inline void print_quotes(const SafeQuotes& q, const char* source) {
    std::cout << "live mark source=" << source
              << " post-only SELL @" << q.sell
              << " post-only BUY @" << q.buy
              << " qty=" << kQty << "\n";
}

}  // namespace godark_examples
