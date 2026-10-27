#pragma once

#include <godark/client.hpp>
#include <godark/enums.hpp>
#include <godark/errors.hpp>
#include <godark/types.hpp>
#include <godark/visibility.hpp>

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include <nlohmann/json.hpp>

namespace godark {

class RestTransport;

/// Infer [`Environment`] from a REST base URL host (for HPKE pin baking).
/// localhost/127.0.0.1 → Localnet; "devnet" → Devnet;
/// godark-dex.com (and unknown hosts) → Testnet.
[[nodiscard]] GODARK_API Environment infer_environment_from_rest_url(std::string_view rest_base);

/// REST-only trading client (AES-GCM encrypted orders via `/api/v1/*`).
/// Mirrors the Phase-B Python/Rust/JS SDKs: encrypt/decrypt locally; edge forwards ciphertext only.
class GODARK_API GodarkRestClient {
public:
    struct Config {
        /// Either `legacy_api_key` (opaque WebSocket-style token; cannot sign REST)
        /// OR (`api_key_id` + `private_key`). Protected REST requires the key
        /// pair. Each request is Ed25519-signed; there is no access token.
        std::optional<std::string> legacy_api_key;
        std::optional<std::string> api_key_id;
        /// PKCS#8 PEM Ed25519 private key, or a path to that PEM.
        std::optional<std::string> private_key;
        std::optional<std::string> rest_base_url;
        /// Solana account pubkey (base58). The edge binds the API key to an
        /// account and does not return one. Required for `connect()`. Local
        /// stack account: `4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM`.
        std::optional<std::string> account;
        /// Deprecated UUID-era alias, used only when `account` is unset.
        std::optional<std::string> user_uuid;
        /// Pinned sequencer HPKE public key (hex). Resolves as: this field >
        /// `GDX_HPKE_STATIC_PUBLIC_KEY` (and aliases) > baked pin inferred from
        /// [`rest_base_url`] (Testnet/Devnet); Localnet has no baked pin.
        std::optional<std::string> hpke_static_public_key_hex;
        /// Overrides applied after edge fetch (or sole map when [`explicit_symbol_map`]).
        std::unordered_map<std::string, uint64_t> symbol_overrides;
        /// When true, use [`symbol_overrides`] only and skip edge instruments fetch.
        bool explicit_symbol_map = false;
        /// Deadline for a normal REST call, in seconds. `0` uses 60.
        int request_timeout_sec = 60;
        /// Deadline for the one recovery Get Order, in seconds. `0` uses
        /// [`request_timeout_sec`].
        int place_recovery_timeout_sec = 60;
    };

    explicit GodarkRestClient(Config cfg);
    ~GodarkRestClient();

    GodarkRestClient(const GodarkRestClient&) = delete;
    GodarkRestClient& operator=(const GodarkRestClient&) = delete;
    GodarkRestClient(GodarkRestClient&&) noexcept;
    GodarkRestClient& operator=(GodarkRestClient&&) noexcept;

    [[nodiscard]] bool is_session_established() const;
    [[nodiscard]] std::optional<std::string> account() const;
    /// Deprecated compatibility alias for [`account()`].
    [[nodiscard]] std::optional<std::string> user_uuid() const;
    /// Always empty. The edge does not issue a REST access token or scope.
    [[nodiscard]] std::optional<std::string> token_scope() const;

    void connect();
    void disconnect();

    /// Prices and sizes are decimal strings (e.g. `"0.01"`, `"68000.5"`).
    OrderAck place_order(const std::string& symbol, Side side, OrderType order_type,
        const std::string& quantity, std::optional<std::string> price, TimeInForce time_in_force,
        bool aon, std::optional<std::string> min_fill_size, std::optional<uint64_t> expiry_time,
        std::optional<std::string> client_order_id);

    /// Full place-order overload with the same options as WebSocket Place.
    /// Pass `std::nullopt` for quantity and set `options.quote_notional` for a
    /// quote-sized order. Exactly one must be set.
    /// `client_order_id` travels inside the encrypted place body (same id rule
    /// as WebSocket). HTTP 408/500/502/503/504, a timeout, or a network failure
    /// after the write starts queries Get Order by that id exactly once, or
    /// throws `UnknownOutcome` when there is no id. Confirmed absence throws
    /// `PlaceAbsent`. HTTP 429, 501, and 505 throw `HttpError` and do not query.
    /// A 429 carries `retry_after_ms` when the edge sends `Retry-After`.
    /// Disconnect does not cancel resting orders.
    OrderAck place_order(const std::string& symbol, Side side, OrderType order_type,
        std::optional<std::string> quantity, std::optional<std::string> price,
        TimeInForce time_in_force, bool aon, std::optional<std::string> min_fill_size,
        std::optional<uint64_t> expiry_time, std::optional<std::string> client_order_id,
        const PlaceOrderOptions& options);

    OrderAck cancel_order(const std::string& order_id, const std::string& symbol);

    /// Get Order by client id, then cancel on the row's symbol (`symbol` is the
    /// fallback). A terminal row throws `OrderError` and sends no cancel.
    OrderAck cancel_order_by_client_id(const std::string& client_order_id, const std::string& symbol);

    OrderAck modify_order(const std::string& order_id, const std::string& symbol,
        std::optional<std::string> new_price, std::optional<std::string> new_quantity,
        std::optional<std::string> new_trigger_price = std::nullopt);

    LeverageSettings get_leverage();

    OrderAck update_leverage(const std::string& symbol, uint32_t leverage);

    /// Live open orders via encrypted `POST /api/v1/openOrders`.
    OpenOrdersSnapshot get_open_orders();

    /// Live positions via encrypted `POST /api/v1/positions`.
    PositionsSnapshot get_positions();

    /// Live account margin via encrypted `POST /api/v1/account`.
    AccountSummaryUpdate get_account();

    /// Encrypted Get Order by venue id. Unknown ids and other accounts are both
    /// `OrderError` `ORDER_NOT_FOUND`.
    PrivateOrder get_order(const std::string& order_id);

    /// Encrypted Get Order with `client_order_id` set and venue `order_id` zero.
    PrivateOrder get_order_by_client_id(const std::string& client_order_id);

    /// Poll `get_order` until status is terminal (`is_terminal`).
    PrivateOrder await_terminal_status(const std::string& order_id, std::chrono::milliseconds timeout);

    /// `GET /api/v1/auth/me`. Current gdx-core accepts a browser session cookie
    /// on this route and refuses API-key signatures. Prefer [`account()`] and
    /// [`get_account()`].
    MeProfile get_me();

    /// Fetch on-chain balance snapshot for `owner` (Solana base58 wallet pubkey).
    Balance get_balance(const std::string& owner);

    /// Convenience: resolves wallet_address via `get_me()` (cached), then calls `get_balance`.
    Balance get_my_balance();

    /// Public `GET /api/v1/market-data/funding-rates` (no connect required).
    nlohmann::json get_funding_rates();

    /// Public `GET /api/v1/market-data/open-interest` (no connect required).
    nlohmann::json get_open_interest();

    /// Public `GET /api/v1/market-data/volume` (no connect required).
    nlohmann::json get_volume();

    /// Bulk cancel-replace via encrypted `POST /api/v1/orders/massQuote`.
    MassQuoteAck mass_quote(const std::string& symbol, const std::vector<MassQuoteLegInput>& legs,
        std::optional<bool> post_only = std::nullopt);

    /// Cancel up to 20 resting orders via encrypted `POST /api/v1/orders`.
    BatchCancelAck batch_cancel(const std::string& symbol, const std::vector<uint64_t>& order_ids);

    /// Post-only amend of price and/or quantity via encrypted `POST /api/v1/orders`.
    BatchModifyAck batch_modify(const std::string& symbol, const std::vector<BatchModifyLegInput>& legs);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace godark
