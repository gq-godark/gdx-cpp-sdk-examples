# GoDark C++ Examples (Darkpool MM distribution)

This repository is a market-maker-facing distribution for GoDark's C++ SDK.
It includes:

- a vendored **prebuilt static library** (`sdk/lib/libgodark.a`) plus public headers and CMake package config under `sdk/include/godark/` and `sdk/lib/cmake/godark/` — **no private package registry required**; the bundle ships everything a consumer needs to `find_package(godark)` and link
- minimal darkpool trading examples (post-only **limit** orders priced from a live mark)
- a simple **`.env`** workflow (no shell `export` required)

The vendored `sdk/` is rebuilt and parity-checked against upstream
[`gq-godark/gdx-cpp-sdk`](https://gitlab.prod-env.goquant.io/godark/gdx-cpp-sdk) on every CI
run; the exact upstream commit is recorded in `sdk/UPSTREAM_REF`. System deps
(`boost`, `openssl`, `protobuf`, `nlohmann-json`) install from apt or vcpkg as
usual — only the `godark` SDK itself comes entirely from this repo.

## Prerequisites

| Item | Requirement |
|------|-------------|
| OS | Linux x86_64 (matches published ZIPs; macOS / Windows untested) |
| Compiler | C++20 toolchain, **GCC ≥ 13** recommended |
| Build tools | **CMake ≥ 3.25**, Ninja (or another CMake generator) |
| System libs | Boost (Beast / Asio / System), OpenSSL **3.2+ with `openssl/hpke.h`** (`OSSL_HPKE_*`), Protobuf, nlohmann-json |

Install dependencies on Debian / Ubuntu:

```bash
sudo apt-get update
sudo apt-get install -y \
    cmake ninja-build \
    libboost-dev libboost-system-dev libssl-dev \
    libprotobuf-dev protobuf-compiler nlohmann-json3-dev
```

Prefer [vcpkg](https://vcpkg.io/)? The bundled `vcpkg.json` already lists the
required ports (`boost-system`, `boost-beast`, `boost-asio`, `boost-url`,
`openssl`, `protobuf`, `nlohmann-json`); set `CMAKE_TOOLCHAIN_FILE` to your
vcpkg toolchain and CMake will pick them up.

## Testnet onboarding

Before running the examples, complete this setup flow:

1. Open the testnet frontend: `https://app.godark-dex.com`
2. Create an account using email sign-up.
3. Fund your testnet account using the faucet: `https://faucet.godark-dex.com`
4. In the frontend, go to **Settings → API Key Management** and click **Create API Key**.
5. Use the generated key ID and Ed25519 private key (PKCS#8 PEM) for your local `.env`.

Encrypted trading links `libgodark.a` against **OpenSSL 3.2+** that ships
`openssl/hpke.h`. Ubuntu’s default `libssl-dev` often does not. Point CMake at
a build that does, for example
`cmake -B build -DOPENSSL_ROOT_DIR=$HOME/.local/openssl-3.3`. If link fails on
undefined `OSSL_HPKE_*`, install that OpenSSL before refreshing `sdk/`.

## Configure credentials

Copy `.env.example` to `.env` and fill in your API credentials:

```bash
cp .env.example .env
```

Required keys:

- `GODARK_API_KEY_ID`
- `GODARK_PRIVATE_KEY` — the PKCS#8 PEM, or a path to it. `GODARK_PRIVATE_KEY_PATH`
  also works. There is no passphrase or API secret.

Optional:

- `GODARK_EDGE_URL` — override the edge URL (default: public testnet `wss://api.godark-dex.com` via the SDK Testnet environment preset). The SDK derives the REST host from this same URL.
- `GODARK_ACCOUNT` — Solana account pubkey. Required for REST: the edge
  resolves the account from the API key and does not return it. WebSocket
  login may still return `account` on the auth ack. Local stack account:
  `4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM`.
- `GDX_HPKE_STATIC_PUBLIC_KEY` — sequencer HPKE static public key (64 hex). Required for **localnet/devnet** encrypted trading Aliases: `GDX_HPKE_STATIC_PUBKEY`, `GODARK_HPKE_STATIC_PUBLIC_KEY`, `VITE_GDX_HPKE_STATIC_PUBKEY`.
- `GODARK_LIVE_PRICE` / `GDX_LIVE_PRICE` — explicit mark override for an
  isolated live run. When set, trading samples use it before open-interest or
  position-derived marks; use a current venue mark because oracle guards still
  apply.
- `GODARK_TLS_SKIP_VERIFY` — set to `1` / `true` for dev TLS on `wss://`.

Legacy `GDX_*` names are accepted when the matching `GODARK_*` key is unset.

## Localnet (`gdx up`)

```bash
GODARK_EDGE_URL=ws://127.0.0.1:13300
GODARK_API_KEY_ID=gdk_...
GODARK_PRIVATE_KEY_PATH=/path/to/key.pem
GODARK_ACCOUNT=4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM
GDX_HPKE_STATIC_PUBLIC_KEY=...
```

On the local stack, create the user with `POST /internal/dev/users` (the
`dynamic_user_id` must start with `scale-key-`), then issue a key with
`POST /internal/dev/api-keys`. Use the returned `key_id` and `private_key`.
Localnet ticks are BTC 0.5, ETH 0.05, and SOL 0.01; the samples read the tick
from `/api/v1/instruments`.

WebSocket login signs `GET /ws/v1`. Protected REST signs each request
(`API-Key`, `API-Timestamp`, and `API-Signature`). There is no
`POST /api/v1/auth/token`. Copy the HPKE pin from the local sequencer if it
differs.

## Install

### From a released ZIP (recommended for MMs)

Download the latest `gdx-cpp-sdk-vX.Y.Z-build.N.zip` from the
[Releases tab](https://gitlab.prod-env.goquant.io/godark/gdx-cpp-sdk-examples/-/releases) and
unzip it. The archive already contains a prebuilt `sdk/lib/libgodark.a`, vendored
headers, the CMake package config, the examples, and `README.md` +
`SDK_REFERENCE.md` at the archive root.

```bash
unzip gdx-cpp-sdk-vX.Y.Z-build.N.zip
cd gdx-cpp-sdk-vX.Y.Z-build.N
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/examples/quickstart
```

The top-level `CMakeLists.txt` prepends `sdk/` to `CMAKE_PREFIX_PATH` and runs
`find_package(godark REQUIRED)` so no separate SDK install step is needed.

### From a git clone (development)

```bash
git clone https://gitlab.prod-env.goquant.io/godark/gdx-cpp-sdk-examples.git
cd gdx-cpp-sdk-examples
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/examples/quickstart
```

A preset is also available:

```bash
cmake --preset release
cmake --build build -j
```

### In your own project (Conan)

The SDK is also on the GoDark Conan remote. No token is necessary. The package
contains the public headers, `libgodark.a`, and the CMake package config (no SDK `.cpp` sources or `gdx-proto/`).

Requires **Conan >= 2.28** (`pip install "conan>=2.28"`). Prebuilt binaries target Linux `x86_64` (`gcc 13`, `libstdc++11`, `Release`, `gnu17`/`17+`) with pinned dependencies (`boost/1.88.0`, `openssl/4.0.3`, `protobuf/7.35.0`, `nlohmann_json/3.12.0`, `zlib/1.3.2`).

```bash
conan remote add godark https://gitlab.prod-env.goquant.io/api/v4/projects/10/packages/conan
conan list "godark/*" -r godark
```

`conanfile.txt`:

```ini
[requires]
godark/0.2.0@gq/stable

[generators]
CMakeDeps
CMakeToolchain
```

`CMakeLists.txt`: `find_package(godark REQUIRED)` and
`target_link_libraries(your_app PRIVATE godark::godark)`.

Pass `--build=missing --build="!godark/*"` so Conan never attempts to build `godark` from source:

```bash
conan install . --output-folder=build --build=missing --build="!godark/*" -s build_type=Release
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The registry version can be older than the SDK in `sdk/`. The examples in this
repository build against `sdk/`. Pin a version that `conan list` shows.

## Participant walkthrough

Environment **names** (values stay in `.env`, never in source):

- `GODARK_API_KEY_ID`, `GODARK_PRIVATE_KEY` (PEM or path) or `GODARK_PRIVATE_KEY_PATH`
- optional `GODARK_EDGE_URL`, `GODARK_REST_URL`, `GODARK_ACCOUNT`, `GDX_HPKE_STATIC_PUBLIC_KEY`, `GODARK_TLS_SKIP_VERIFY`

**REST auth.** `GodarkRestClient::connect()` does not mint a token. Each protected request sends `API-Key`, `API-Timestamp` (Unix milliseconds), and `API-Signature` (base64 Ed25519). The signed message is `timestamp + METHOD + full path including query + raw body`. Public `GET /api/v1/time`, `/instruments`, and `/rate-limits` stay unsigned. Set `GODARK_ACCOUNT`; the edge does not return one. Local stack: `4uQeVj5tqViQh7yWWGStvkEG1Zmhx6uasJtWCJziofM`.

Key-pair WebSocket login signs `{timestamp}GET/ws/v1` with the same Ed25519 key and sends `api_key`, timestamp, and signature. It does not mint a REST access token.

**Subscribe.** Trading `subscribe` / `unsubscribe` accept `orders`, `positions`, `volume`, `open_interest`, and `funding_rate`. An unknown channel throws immediately (`ConnectionError`) instead of waiting out the command timeout. `/ws/v1` does not serve trades or L2; order book and trades need the gomarket socket (`GODARK_MARKET_DATA_USE_GOMARKET=1` or `GODARK_MARKET_DATA_WS_URL`).

**Place.** Prices and sizes are `std::string` only (`"0.001"`, `"86705.5"`). There are no `double` overloads. The samples send a post-only limit at least 500 away from a live mark, size at most `0.001`, on the BTC tick from `/api/v1/instruments` (0.5 on localnet). `slippage_bps` applies only to `MARKET` and `STOP_MARKET`. `PEG` is not post-only. The full WebSocket place also takes `aon`, `min_fill_size` (decimal string), and `expiry_time`.

**Client-order id.** A bot-generated id is sealed inside the encrypted place. The sequencer owns the live mapping. There is no `POST /orders/_register_coid`. If the place outcome is unknown, query Get Order by that client id before retrying, then cancel the returned venue order id. Disconnect does not cancel resting orders.

**Account.** `GodarkRestClient::get_account()` returns `AccountSummaryUpdate`. Its `summary` holds `AccountSummary` (`cash_balance`, `equity`, `available`, `withdrawable`, and the margin totals), or is empty when the sequencer has not sent totals yet. Empty means unknown, not zero.

**Read positions.** After `subscribe({"positions"})`, use `on_positions_snapshot` / `try_recv_positions_snapshot()`, or `GodarkRestClient::get_positions()`.

**Cancel.** `cancel_order(order_id, symbol)` on either client, or `cancel_all_orders` on the WebSocket client.

## Examples

| Target | Source | Purpose |
|--------|--------|---------|
| `quickstart` | `examples/quickstart.cpp` | Minimal connect → `subscribe({"orders"})` → post-only LIMIT sell at least 500 above the live mark → cancel that order |
| `full_trader_example` | `examples/full_trader_example.cpp` | Primary WebSocket reference bot with callbacks, post-only place / modify / cancel, mass-quote / batch-cancel of its own orders, session summary |
| `full_trader_rest` | `examples/full_trader_rest.cpp` | REST auth, snapshots, and one post-only place / modify / cancel priced from the live mark |
| `rest_client_example` | `examples/rest_client_example.cpp` | Read-only REST: positions, open orders, account summary, and public funding / open interest / volume |

Samples place **post-only `LIMIT`** orders only. They read a live mark (open-interest
notional/size, or a position snapshot that actually carries a mark) and exit
non-zero without placing if that mark is missing. The SDK also accepts `MARKET`.
See `bundle/SDK_REFERENCE.md` (shipped at the archive root as `SDK_REFERENCE.md`)
for the full API.

## Packaging for market makers

Create a clean distributable archive locally:

```bash
bash scripts/package.sh                        # gdx-cpp-sdk-examples.zip
bash scripts/package.sh my-release-name        # custom archive name stem
```

The script builds `libgodark.a` from `gq-godark/gdx-cpp-sdk` at exactly the SHA
recorded in `sdk/UPSTREAM_REF`, parity-checks it byte-for-byte against the
vendored `sdk/lib/libgodark.a` (and `diff -r` against the vendored headers /
CMake config), then stages the bundle and produces a `.zip`. A local edit to
`sdk/` **cannot** reach the released artifact — the artifact is built from the
pinned upstream tree.

CI runs the same script on every push to `main` and publishes a tagged GitHub
Release with the zip attached.

## Layout

| Path | Purpose |
|------|---------|
| `sdk/` | Vendored prebuilt SDK: `lib/libgodark.a` + `include/godark/*.hpp` + `lib/cmake/godark/*.cmake` |
| `sdk/UPSTREAM_REF` | Exact upstream git SHA used to produce `sdk/lib/libgodark.a` |
| `sdk/lib/libgodark.a.sha256` | SHA-256 of the vendored archive, written by `refresh_sdk.sh` |
| `bundle/` | MM-facing docs (`README.md`, `SDK_REFERENCE.md`) shipped at the archive root |
| `examples/` | Example sources (`quickstart.cpp`, `full_trader_example.cpp`) + local `dotenv.hpp` helper |
| `.env.example` | Credential template copied to `.env` |
| `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json` | Build glue |
| `scripts/package.sh` | Maintainer / CI script: build from pin → parity check → zip |
| `scripts/refresh_sdk.sh` | Maintainer-only: rebuild `sdk/` from a sibling `gdx-cpp-sdk` checkout (never shipped) |
| `.github/workflows/release.yml` | CI/release pipeline (parity + smoke + tagged GitHub Release) |
| `CPP_AUTOMATION_PLAN.md` | Internal design doc for the multi-PR automation rollout |

## Refreshing `sdk/` (internal)

From a sibling development checkout of the upstream SDK:

```bash
git -C /path/to/gdx-cpp-sdk checkout <ref>
GDX_PROTO_ROOT=/path/to/gdx-proto \
  bash scripts/refresh_sdk.sh /path/to/gdx-cpp-sdk
git diff --stat -- sdk/
git add sdk/ && git commit -m "chore(sdk): bump pin to $(cut -c1-7 sdk/UPSTREAM_REF)"
```

The refresh script refuses to run against a dirty upstream worktree and builds
into a temp dir, so the upstream stays clean. It configures a Release build with
Ninja, `GODARK_BUILD_TESTS=OFF`, and `GODARK_BUILD_EXAMPLES=OFF`, then writes
`sdk/lib/libgodark.a.sha256`. Use an OpenSSL with `openssl/hpke.h`
(`OPENSSL_ROOT_DIR`). Check the vendored archive with:

```bash
echo "$(cat sdk/lib/libgodark.a.sha256)  sdk/lib/libgodark.a" | sha256sum -c -
```

A rebuild matches byte for byte only with the same compiler, OpenSSL, protobuf,
and Boost. `scripts/package.sh` rebuilds from `sdk/UPSTREAM_REF` and compares. The same script is invoked by
`.github/workflows/auto-bump-sdk-pin.yml` when `gq-godark/gdx-cpp-sdk` fires a
`gdx-sdk-changed` dispatch — a rolling PR (`auto/bump-sdk-pin`) is opened or
refreshed automatically, and merging it triggers a new tagged release.
