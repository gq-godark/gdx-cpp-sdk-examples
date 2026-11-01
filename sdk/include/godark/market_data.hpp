#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>

#include <nlohmann/json_fwd.hpp>

#include <godark/client.hpp>
#include <godark/visibility.hpp>

namespace godark {

/// Public channels served on `/ws/v1`: `volume`, `open_interest`, `funding_rate`.
GODARK_API const std::set<std::string>& public_market_data_channels();

/// The `/ws/v1` URL for `base_url`.
GODARK_API std::string market_data_ws_url(const std::string& base_url);

/// The public channel a market-data frame belongs to, or nullopt for control frames.
GODARK_API std::optional<std::string> subscription_callback_key(const nlohmann::json& msg);

/// Public market-data client for the edge `/ws/v1` channels (no auth). GoDark is
/// a darkpool: there is no public order book or trade tape.
class GODARK_API MarketDataClient {
public:
    /// Construct with a base URL; the client connects to its `/ws/v1`.
    explicit MarketDataClient(const std::string& base_url);
    /// Construct with a transport configuration. `transport.tls_skip_verify=true`
    /// disables peer-certificate verification for the `wss://` handshake (dev /
    /// testnet only -- never enable against production).
    MarketDataClient(const std::string& base_url, TransportConfig transport);
    ~MarketDataClient();

    // Non-copyable and non-movable. The PIMPL owns a live WebSocket
    // transport and a running heartbeat thread; the thread's worker
    // captures pointers into `Impl`, so moving `Impl` while the thread is
    // alive would dangle those captures. Aligned with `GodarkClient` for
    // a single ownership story across the public SDK surface.
    MarketDataClient(const MarketDataClient&) = delete;
    MarketDataClient& operator=(const MarketDataClient&) = delete;
    MarketDataClient(MarketDataClient&&) = delete;
    MarketDataClient& operator=(MarketDataClient&&) = delete;

    void connect();
    void disconnect();

    bool is_connected() const;

    /// Subscribe to `volume`, `open_interest` or `funding_rate`.
    void subscribe_public_channel(
        const std::string& channel,
        std::function<void(const nlohmann::json&)> callback);
    void unsubscribe_public_channel(const std::string& channel);

private:
#if defined(GODARK_ENABLE_TEST_PEER)
    friend class MarketDataClientTestPeer;
#endif
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace godark
