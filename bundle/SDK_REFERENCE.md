# GoDark C++ SDK Reference

This reference describes the API and workflow used by the market-maker-facing
distribution in this repository.

WebSocket is the primary trading API via `godark::GodarkClient` and exposes
the complete market-maker command surface. `godark::GodarkRestClient` also
supports encrypted place / modify / cancel, mass-quote, batch-cancel,
batch-modify, account snapshots, and public reads.

Sample programs place post-only `LIMIT` orders priced from a live mark (at least
500 away, size at most `0.001`, on the BTC tick from `/api/v1/instruments`, 0.5 on localnet). The SDK also accepts `MARKET`.

## Quick Start

```cpp
#include <godark/godark.hpp>

godark::ClientConfig config;
config.api_key_id = "gdk_...";
config.private_key = "-----BEGIN PRIVATE KEY-----\n...";  // PKCS#8 PEM, or a path to it
config.base_url   = "wss://api.godark-dex.com"; // optional override

godark::GodarkClient client(config);
client.connect(); // signed key-pair WebSocket login

// sell_px is at least 500 above a live mark, snapped up to the market tick.
const std::string sell_px = live_post_only_sell;
auto ack = client.place_order(
    "BTC-USDC-PERP", godark::Side::SELL, godark::OrderType::LIMIT,
    "0.001", sell_px, godark::TimeInForce::GTC,
    godark::PlaceOrderConfirmation::Book,
    godark::PlaceOrderOptions{.post_only = true});
std::this_thread::sleep_for(std::chrono::seconds(1));
client.cancel_order(ack.order_id, "BTC-USDC-PERP");
client.disconnect();
```

**Rule:** prices and sizes are decimal `std::string` only (e.g. `"0.001"`,
`"86705.5"`). There are no `double` / `float` / integer overloads on place,
modify, mass-quote, batch-modify, or TP-SL. Pass string literals (or env
strings) — do not format from floating point at the API boundary.

## Configuration

The MM examples expect:

- `GODARK_API_KEY_ID` (required)
- `GODARK_PRIVATE_KEY` (required) — Ed25519 PKCS#8 PEM, or a path to it.
  `GODARK_PRIVATE_KEY_PATH` also works. There is no passphrase or API secret.
- `GODARK_ACCOUNT` / `GDX_ACCOUNT` — Solana account pubkey. Required for REST. Local stack: `4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM`
  override for local fixtures; normal auth returns it automatically
- `GDX_HPKE_STATIC_PUBLIC_KEY` (required for encrypted WebSocket trading) — 64 hex chars; aliases `GDX_HPKE_STATIC_PUBKEY`, `GODARK_HPKE_STATIC_PUBLIC_KEY`
- `GODARK_EDGE_URL` (optional, defaults to `wss://api.godark-dex.com`)

Use `.env.example` as the template for your local `.env`.

### WebSocket transport defaults

| Field | Default | Meaning |
|-------|---------|---------|
| `heartbeat_interval_sec` | `30` | JSON ping interval |
| `stale_timeout_sec` | `120` | Absolute silence cap before disconnect |
| `missed_heartbeat_limit` | `2` | Consecutive missed heartbeat intervals before disconnect |
| `auto_reconnect` | `true` | Reconnect with backoff after unexpected disconnect |

`heartbeat_interval_sec` is not the disconnect budget. On stale disconnect the SDK reports a
non-fatal `ConnectionError` via `on_error` (message contains `stale heartbeat`), then
auto-reconnects unless you called `disconnect()`.

## GodarkClient API

**Header:** `<godark/client.hpp>` (also re-exported via `<godark/godark.hpp>`)

### Core lifecycle

| Method | Signature | Purpose |
|--------|-----------|---------|
| `connect` | `void connect()` | Authenticate and establish HPKE WebSocket session |
| `disconnect` | `void disconnect()` | Graceful disconnect |
| `logout` | `void logout()` | Logout and disconnect |
| `is_connected` | `bool is_connected() const` | Connection state |
| `account` | `std::optional<std::string> account() const` | Authenticated Solana account pubkey (base58) |

### Trading commands

| Method | Signature | Purpose |
|--------|-----------|---------|
| `place_order` | `OrderAck place_order(symbol, side, order_type, quantity: string, price?: string, tif?)` | Place encrypted order (decimal strings) |
| `cancel_order` | `OrderAck cancel_order(order_id, symbol)` | Cancel order |
| `modify_order` | `OrderAck modify_order(order_id, symbol, new_price?: string, new_quantity?: string, new_trigger_price?: string)` | Modify price, quantity, and/or stop trigger |
| `mass_quote` | `MassQuoteAck mass_quote(symbol, legs, post_only?)` | Bulk cancel-replace ladder (leg `price`/`quantity` are strings) |
| `batch_cancel` | `BatchCancelAck batch_cancel(symbol, order_ids)` | Cancel multiple resting orders |

### Streams

| Method | Signature | Purpose |
|--------|-----------|---------|
| `subscribe` | `void subscribe(channels)` | `orders`, `positions`, `volume`, `open_interest`, `funding_rate`. Unknown channel throws immediately. No trades or L2 on `/ws/v1`. |
| `unsubscribe` | `void unsubscribe(channels)` | Unsubscribe |
| `try_recv_order` | `std::optional<OrderUpdate> try_recv_order()` | Non-blocking pull from order queue |
| `try_recv_position` | `std::optional<PositionUpdate> try_recv_position()` | Non-blocking pull from position queue |

### Callbacks

```cpp
client.on_order_update    = [](const godark::OrderUpdate& u)     {};
client.on_position_update = [](const godark::PositionUpdate& u)  {};
client.on_reconnect       = []()                                 {};
client.on_error           = [](const godark::Error& e)           {};
```

The C++ SDK uses **single-slot callback fields** — assigning a new lambda
replaces the previous one. To fan out to multiple subscribers, route through
your own dispatcher.

In addition, the SDK surfaces every other push the sequencer can emit on the
trading WebSocket. Each one has a matching `on_*` callback **and** a
non-blocking `try_recv_*()` queue (return type `std::optional<T>`):

```cpp
client.on_positions_snapshot   = [](const godark::PositionsSnapshot& s)   {};
client.on_system_health        = [](const godark::SystemHealthUpdate& h)  {};
client.on_balance_update       = [](const godark::BalanceUpdate& b)       {};
client.on_margin_alert         = [](const godark::MarginAlert& a)         {};
client.on_funding_rate_update  = [](const godark::FundingRateUpdate& f)   {};
client.on_settlement_update    = [](const godark::SettlementUpdate& s)    {};
```

| Push                  | Field highlights                                                                                | Typical use                                          |
|-----------------------|-------------------------------------------------------------------------------------------------|------------------------------------------------------|
| `PositionsSnapshot`   | `rows[]` (`PositionRow{symbol_id, side, size, entry_price, mark_price, unrealized_pnl, ...}`), `source` (`Initial` / `Periodic` / `Event`) | Hydrate the open-positions table on connect; refresh every ~5s. |
| `SystemHealthUpdate`  | `total_nodes`, `ready`, `degraded`, `accepting_orders`                                          | Display node-cluster status; pause submissions if `accepting_orders == false`. |
| `BalanceUpdate`       | `shielded_balance_raw` (raw lamports-style integer)                                             | Refresh the wallet/equity widget after each fill or settlement. |
| `MarginAlert`         | `symbol_id`, `tier`, `margin_ratio_bps`, `liquidation_price_bps`, `recovered`                   | Show / clear the margin-tier banner per `(owner, symbol_id)`. |
| `FundingRateUpdate`   | `symbol_id`, `current_rate`, `predicted_rate`, `next_funding_time`                              | Update funding ticker / book metadata.               |
| `SettlementUpdate`    | `batch_id`, `status` (`Submitted` / `Confirmed` / `Failed`), `tx_signature`, `affected_user_uuids[]` | Reconcile settled batches, surface Solana tx links.  |
| `AccountSummaryUpdate` (`on_account_summary`) | `account`, `server_timestamp`, `as_of_tx`, `summary` (`AccountSummary`: `cash_balance`, `unrealized_pnl`, `equity`, `position_margin`, `order_margin`, `initial_margin`, `maintenance_margin`, `available`, `withdrawable`, `pending_withdrawals`, `realized_pnl`) | Account totals. An empty `summary` means unknown, not zero. Callback only; there is no `try_recv_*` queue. |

Each push has a single bounded queue (default 256). On overflow the oldest item
is dropped and an error is reported via `on_error`. Both the callback and the
matching `try_recv_*()` queue fire for the same item.

### Concurrency rule

Encrypted WebSocket order commands are multiplexed by correlation ID and may
be in flight concurrently. Cleartext transport commands such as subscribe,
authentication, and HPKE setup remain single-flight.

## Core Types

**Header:** `<godark/types.hpp>`

Command prices/sizes and wire decimals are **decimal strings only**
(e.g. `"67500.5"`). Public trading APIs take `std::string` /
`std::optional<std::string>` — never `double`/`float`.

### OrderAck

- `order_id` (`std::string`)
- `success` (`bool`)
- `sequence` (`std::string`)
- `error_code` (`std::optional<std::string>`)
- `error` (`std::optional<std::string>`)

### OrderUpdate

Includes order lifecycle fields such as:
`order_id`, `symbol_id`, `side`, `status`, `update_type`,
`price`, `quantity`, `filled_qty`, `remaining_qty`, `timestamp`,
`avg_fill_price`, `trading_fee`, `realized_pnl`.

`price` is the submitted limit price, an exact decimal string.
`avg_fill_price` is the execution VWAP, also an exact decimal string. It is
`std::optional<std::string>` and is `std::nullopt` when the sequencer omits
it (including before any fill). Leave it absent; do not substitute the
submitted limit on `price`.

`trading_fee` is `std::optional<std::string>` (`std::nullopt` when absent).
A positive value is a fee charged. A negative `trading_fee` is a maker rebate.

`realized_pnl` is `std::optional<std::string>` (`std::nullopt` when absent).

### PositionUpdate

Includes position lifecycle fields such as:
`account`, `symbol_id`, `side`, `update_type`,
`size`, `entry_price`, `fill_price`, `fill_qty`, `timestamp`.

## Enums

**Header:** `<godark/enums.hpp>`

- `Side`: `BUY`, `SELL`
- `OrderType`: `MARKET`, `LIMIT`, `PEG`, `STOP_MARKET`, `STOP_LIMIT`
- `TimeInForce`: `GTC`, `IOC`, `FOK`, `GTD`
- `OrderStatus`: `NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`, `REJECTED`
- `OrderUpdateType`: `OPEN`, `FILLED`, `PARTIALLY_FILLED`, `CANCELLED`, `REJECTED`, `MODIFIED`, `CANCEL_REJECTED`, `MODIFY_REJECTED`
- `PositionUpdateType`: `SNAPSHOT`, `OPEN`, `INCREASE`, `DECREASE`, `CLOSE`, `FUNDING_APPLIED`
- `CancelReason`: `USER_REQUESTED`, `IOC_REMAINDER`, `FOK_NOT_FILLED`, `EXPIRED`, `SYSTEM`

All enums provide string conversion helpers via `to_string(...)`.

Note: the SDK enum includes additional order types for compatibility, but this
Sample programs place post-only `LIMIT` orders only, priced from a live mark.

`PlaceOrderOptions` includes `peg_offset_bps`, `trigger_price`, `take_profit_price`, `stop_loss_price`, and `slippage_bps`. `slippage_bps` is only for `MARKET` and `STOP_MARKET`. `PEG` is not post-only. WebSocket place also accepts `aon`, `min_fill_size` (string), and `expiry_time`.

Key-pair WebSocket login signs `{timestamp}GET/ws/v1` with Ed25519 and sends `api_key`, timestamp, and signature. Protected REST signs each request the same way (`API-Key`, `API-Timestamp`, and `API-Signature`) and does not call `POST /api/v1/auth/token`. Set `GODARK_ACCOUNT`; the edge does not return an account (local stack `4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM`). A client-order id is sealed inside the encrypted place. The sequencer owns the live mapping. There is no `POST /orders/_register_coid`. If the place outcome is unknown, the SDK queries Get Order by that id. A found row (TRIGGERED included) is placed. A REJECTED row throws `OrderError` with its catalog name. Confirmed absence throws `OrderError` `ORDER_NOT_FOUND`, so a retry with the same id is safe. Anything else throws `UnknownOutcome`; do not retry blindly. REST HTTP 408, 500, 502, 503, and 504 count as unknown; other statuses throw `HttpError`. With no client id, an unknown outcome throws `UnknownOutcome`. Disconnect does not cancel resting orders. The client answers the edge `{"op":"ping","id":...}` with a matching pong, so an idle session stays open.

## Errors

**Header:** `<godark/errors.hpp>`

All SDK exceptions inherit from `godark::Error`:

- `AuthenticationError`
- `SessionError` — HPKE setup handshake or rekey failure
- `OrderError` — also carries `std::optional<std::string> error_code` with the
  symbolic reason (e.g. `"PRICE_DEVIATION_TOO_LARGE"`, `"MARGIN_INSUFFICIENT"`).
  See `quickstart.cpp` for the catch-and-print pattern.
- `ConnectionError`
- `EncryptionError`
- `TimeoutError`

## GodarkRestClient

**Header:** `<godark/rest_client.hpp>`

Do **not** send raw WebSocket `account.info` — the edge rejects it as an unknown op.

Use `GodarkRestClient::get_account()` for account margin / account info:

| Method | Path | `request_type` | Reply |
|---|---|---|---|
| `get_account()` | `POST /api/v1/account` | `get_account` | `AccountSummaryUpdate` (`account` identity + optional `summary`; empty means unknown) |

### Available methods

| Category | Methods |
|---|---|
| Lifecycle / identity | `connect`, `disconnect`, `is_session_established`, `account` (`token_scope` is always empty) |
| Individual orders | `place_order`, `modify_order`, `cancel_order`, `cancel_order_by_client_id` |
| Batches | `mass_quote`, `batch_cancel`, `batch_modify` |
| Order reads | `get_order`, `get_order_by_client_id`, `await_terminal_status` |
| Account state | `get_account`, `get_open_orders`, `get_positions`, `update_leverage`; current edge leverage reads are unsupported (`GET /api/v1/leverage` is 405) |
| Profile / balance | `get_me`, `get_balance`, `get_my_balance` (browser-session routes; API keys are refused on current edge) |
| Public market data | `get_funding_rates`, `get_open_interest`, `get_volume` |

REST exposes `mass_quote`, `batch_cancel`, and `batch_modify` as well as individual place / modify / cancel. Streaming updates stay on `GodarkClient`. REST place seals `client_order_id` inside the encrypted body.
See `examples/full_trader_rest.cpp` for encrypted individual REST trading.

## Example files in this distribution

| File | Purpose |
|------|---------|
| `examples/quickstart.cpp` | Minimal connect, place, cancel |
| `examples/full_trader_example.cpp` | Reference bot flow: callbacks, place / modify / cancel, mass-quote / batch-cancel, session summary |
| `examples/full_trader_rest.cpp` | REST auth, canonical account identity, snapshots, and individual place / modify / cancel |
| `examples/rest_client_example.cpp` | Read-only REST: positions, open orders, account collateral, and public funding / open interest / volume |

## CMake integration

```cmake
find_package(godark REQUIRED)

add_executable(my_bot my_bot.cpp)
target_compile_features(my_bot PRIVATE cxx_std_20)
target_link_libraries(my_bot PRIVATE godark::godark)
```
