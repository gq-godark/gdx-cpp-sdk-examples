# GoDark C++ SDK Examples

> **Latest Releases (`v0.2.0-devnet` & `v0.2.0-testnet` — 2026-12-15):** `main` tracks upcoming `0.3.0` staging. To integrate against live GoDark environments today, clone `-b v0.2.0-devnet` (DevNet) or `-b v0.2.0-testnet` (TestNet), or download the pre-packaged `.zip` bundles from [**GitHub Releases**](https://github.com/gq-godark/gdx-cpp-sdk-examples/releases). See [`CHANGELOG.md`](./CHANGELOG.md) for release notes and DevNet reset policy.

Official GoDark C++ SDK (`godark::GodarkClient` / `godark::GodarkRestClient`) and runnable dark-pool trading examples. The prebuilt `x86_64` Ubuntu 24.04 static library (`sdk/lib/libgodark.a`), public headers (`sdk/include/godark/`), and CMake package config (`sdk/lib/cmake/godark/`) ship directly in this repository — either download the self-contained [`godark-cpp-sdk-v0.2.0-testnet.zip`](https://github.com/gq-godark/gdx-cpp-sdk-examples/releases/tag/v0.2.0-testnet) release bundle or clone `-b v0.2.0-testnet` directly.

- **Requirements:** Linux `x86_64` Ubuntu 24.04 (native, Windows WSL2 Ubuntu 24.04, or macOS `linux/amd64` Docker), C++20 (`g++ >= 13`), CMake `>= 3.25`, Ninja, Boost, Protobuf, `nlohmann-json`, and **OpenSSL `>= 3.2`** (`openssl/hpke.h`).

## Onboarding (TestNet)

1. Open the GoDark TestNet app: `https://app.godark-dex.com`
2. Sign up, fund your wallet via Circle's faucet at `https://faucet.circle.com` (select **Solana Devnet** for USDC, plus Solana Devnet SOL for network fees), and deposit USDC into your **Trading Balance** (collateral vault).
3. Go to **Settings → API Key Management → Create API Key** and save:
   - **API Key ID** (`gdk_...`)
   - **Ed25519 Private Key** (`PKCS#8 PEM`, displayed once)
4. Copy `.env.example` to `.env` and set `GODARK_API_KEY_ID` and `GODARK_PRIVATE_KEY_PATH` (or single-line `GODARK_PRIVATE_KEY`). `GODARK_EDGE_URL`, `GODARK_REST_URL`, and `GDX_HPKE_STATIC_PUBLIC_KEY` are already pre-configured for TestNet on `v0.2.0-testnet` (for DevNet `https://app.devnet.godark-dex.com`, clone `-b v0.2.0-devnet` instead).

## Install, build, and run

> **Pre-packaged Release `.zip` option:** Prefer a standalone archive without `git`? Download [`godark-cpp-sdk-v0.2.0-testnet.zip`](https://github.com/gq-godark/gdx-cpp-sdk-examples/releases/tag/v0.2.0-testnet), run `unzip godark-cpp-sdk-v0.2.0-testnet.zip && cd godark-cpp-sdk-v0.2.0-testnet`, copy `.env.example` to `.env`, and run `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENSSL_ROOT_DIR=/usr/local/openssl-3.3 && cmake --build build -j`.

> **OpenSSL ≥ 3.2 requirement:** Encrypted HPKE sessions require `openssl/hpke.h` (`OSSL_HPKE_*`), introduced in OpenSSL 3.2. Because Ubuntu 24.04's default `libssl-dev` ships OpenSSL 3.0.13, install OpenSSL 3.3 once into `/usr/local/openssl-3.3` (or point `CMAKE_TOOLCHAIN_FILE` at `vcpkg` using the bundled `vcpkg.json`).

### Linux (`x86_64`, Ubuntu 24.04)

```bash
# 1. System toolchain + libraries (one-time)
sudo apt-get update
sudo apt-get install -y \
    git perl build-essential cmake ninja-build curl ca-certificates \
    libboost-dev libboost-system-dev \
    libprotobuf-dev protobuf-compiler nlohmann-json3-dev zlib1g-dev

# 2. Build OpenSSL 3.3 with HPKE support into /usr/local/openssl-3.3 (one-time)
if [ ! -f /usr/local/openssl-3.3/include/openssl/hpke.h ]; then
  curl -sL https://github.com/openssl/openssl/releases/download/openssl-3.3.1/openssl-3.3.1.tar.gz | tar xz
  (cd openssl-3.3.1 && ./config --prefix=/usr/local/openssl-3.3 --openssldir=/usr/local/openssl-3.3 --libdir=lib shared && make -j"$(nproc)" && sudo make install_sw)
  rm -rf openssl-3.3.1
fi

# 3. Clone, configure .env, compile all examples, and run
git clone -b v0.2.0-testnet https://github.com/gq-godark/gdx-cpp-sdk-examples.git
cd gdx-cpp-sdk-examples
cp .env.example .env
# Save your Ed25519 private key to ./godark-key.pem (chmod 600 godark-key.pem), then set in .env:
#   GODARK_API_KEY_ID=gdk_...
#   GODARK_PRIVATE_KEY_PATH=./godark-key.pem

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENSSL_ROOT_DIR=/usr/local/openssl-3.3
cmake --build build -j

export LD_LIBRARY_PATH=/usr/local/openssl-3.3/lib:${LD_LIBRARY_PATH:-}
./build/examples/quickstart
./build/examples/full_trader_example
./build/examples/rest_client_example
```

### Windows (WSL2 — Ubuntu 24.04)

Because `sdk/lib/libgodark.a` is an `x86_64` Linux archive and `examples/dotenv.hpp` uses POSIX headers, install WSL2 Ubuntu 24.04 from PowerShell (reboot if prompted on first WSL install):

```powershell
wsl --install -d Ubuntu-24.04
```

Then open the **Ubuntu 24.04** terminal and run the exact Linux commands above.

### macOS (Apple Silicon or Intel via Docker Desktop)

Install [Docker Desktop for Mac](https://www.docker.com/products/docker-desktop/) (`xcode-select --install` provides `git`), build a reusable `x86_64` Ubuntu 24.04 toolchain image once so OpenSSL 3.3 is cached, then compile and run any example:

```bash
git clone -b v0.2.0-testnet https://github.com/gq-godark/gdx-cpp-sdk-examples.git
cd gdx-cpp-sdk-examples
cp .env.example .env
# Save your Ed25519 private key to ./godark-key.pem and set GODARK_API_KEY_ID + GODARK_PRIVATE_KEY_PATH in .env

# 1. One-time toolchain image build:
docker build --platform linux/amd64 -t godark-cpp-ubuntu24 - <<'EOF'
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y \
      git perl build-essential cmake ninja-build curl ca-certificates \
      libboost-dev libboost-system-dev libprotobuf-dev protobuf-compiler nlohmann-json3-dev zlib1g-dev && \
    curl -sL https://github.com/openssl/openssl/releases/download/openssl-3.3.1/openssl-3.3.1.tar.gz | tar xz && \
    cd openssl-3.3.1 && ./config --prefix=/usr/local/openssl-3.3 --openssldir=/usr/local/openssl-3.3 --libdir=lib shared && \
    make -j"$(nproc)" && make install_sw && cd / && rm -rf /openssl-3.3.1 /var/lib/apt/lists/*
ENV LD_LIBRARY_PATH=/usr/local/openssl-3.3/lib
EOF

# 2. Configure & compile all example binaries into ./build:
docker run --rm --platform linux/amd64 -v "$PWD":/work -w /work godark-cpp-ubuntu24 \
  bash -lc 'cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENSSL_ROOT_DIR=/usr/local/openssl-3.3 && cmake --build build -j'

# 3. Run quickstart, full_trader_example, or rest_client_example:
docker run --rm -it --platform linux/amd64 -v "$PWD":/work -w /work godark-cpp-ubuntu24 ./build/examples/quickstart
docker run --rm -it --platform linux/amd64 -v "$PWD":/work -w /work godark-cpp-ubuntu24 ./build/examples/full_trader_example
docker run --rm -it --platform linux/amd64 -v "$PWD":/work -w /work godark-cpp-ubuntu24 ./build/examples/rest_client_example
```

## Examples

| Binary | Source | Purpose |
| --- | --- | --- |
| `./build/examples/quickstart` | `examples/quickstart.cpp` | Ed25519-signed WebSocket login → `subscribe({"orders"})` → post-only `LIMIT` sell priced off the live mark → cancel |
| `./build/examples/full_trader_example` | `examples/full_trader_example.cpp` | Callbacks, post-only place / modify / cancel, mass quote / batch cancel |
| `./build/examples/rest_client_example` | `examples/rest_client_example.cpp` | Ed25519-signed REST, encrypted account / position / open-order snapshots, public market reads |
| `./build/examples/full_trader_rest` | `examples/full_trader_rest.cpp` | One-shot HPKE REST snapshots and post-only place / modify / cancel |

## Bulk / Mass Quoting & Batch Orders

Both the WebSocket client and REST client natively support market-maker bulk operations (demonstrated in `full_trader_example` and `full_trader_rest`):

- **Mass Quote (`mass_quote` / `massQuote` / `MassQuote`):** Submit **1–20** two-sided `LIMIT` (`GTC` / `GTD`) legs on one symbol in a single encrypted batch; pass `cancel_order_id` (`cancelOrderId` / `CancelOrderID`) per leg on refresh ticks for atomic cancel-replace.
- **Batch Modify (`batch_modify` / `batchModify` / `BatchModify`):** Post-only bulk amend of **1–20** resting orders (quantity-only decreases preserve FIFO queue priority).
- **Batch Cancel (`batch_cancel` / `batchCancel` / `BatchCancel`) & Cancel All (`cancel_all_orders` / `cancelAllOrders` / `CancelAllOrders`):** Cancel **1–20** resting order IDs in one batch, or pull all resting orders for a symbol / account over WebSocket.

All prices and sizes on the trading API are **decimal strings** (`"0.001"`, `"67500.5"`). In the bundled examples, `GODARK_ACCOUNT` is resolved automatically via WebSocket login if omitted in `.env`. See [`SDK_REFERENCE.md`](./SDK_REFERENCE.md) for the full client reference.
