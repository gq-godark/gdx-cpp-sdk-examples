# Changelog — GoDark C++ SDK & Examples

All notable release updates for [`gq-godark/gdx-cpp-sdk-examples`](https://github.com/gq-godark/gdx-cpp-sdk-examples) are documented in this file.

- **Status & DevNet reset notices:** [status.godarkdex.com/announcements](https://status.godarkdex.com/announcements) and [GoDark Telegram](https://t.me/+H4ntBs4AWVg2Nzdh)
- **Documentation:** [docs.godarkdex.com/docs/sdks](https://docs.godarkdex.com/docs/sdks)

---

## [`v0.2.0-devnet`](https://github.com/gq-godark/gdx-cpp-sdk-examples/releases/tag/v0.2.0-devnet) & [`v0.2.0-testnet`](https://github.com/gq-godark/gdx-cpp-sdk-examples/releases/tag/v0.2.0-testnet) — 2026-12-15

### Added
- **Environment-pinned release tags & standalone `.zip` bundles:** Self-contained `godark-cpp-sdk-v0.2.0-devnet.zip` (for `https://app.devnet.godark-dex.com` / `https://api.devnet.godark-dex.com`) and `godark-cpp-sdk-v0.2.0-testnet.zip` (for `https://app.godark-dex.com` / `https://api.godark-dex.com`) with baked HPKE X25519 static keys and pre-generated protobuf bindings.
- **High-frequency bulk & mass quoting (`mass_quote`, `batch_modify`, `batch_cancel`, `cancel_all`):** Atomic two-sided quote updates up to 20 legs per call (`post_only` + self-trade prevention) and multi-order batch operations.
- **Ed25519 API key authentication & private order recovery:** PKCS#8 PEM Ed25519 signing for REST and WebSocket sessions plus order recovery by `client_order_id`.
- **Cross-platform onboarding guides:** Step-by-step Linux, macOS, and Windows setup instructions and `.env.example` templates.

### Notes
- Before MainNet, DevNet performs periodic clean-slate resets without backwards-compatibility shims; after a reset, register a fresh DevNet account, claim test USDC from `https://faucet.devnet.godark-dex.com`, deposit into **Trading Balance**, and create a new API key.
- Public package registry distribution (pre-packaged CMake / vcpkg archive) ships with the upcoming `0.3.0` SDK release line; on `v0.2.0-devnet` and `v0.2.0-testnet`, consume the vendored SDK from git tag or release `.zip`.

---

## [`v0.2.0-build.71`](https://github.com/gq-godark/gdx-cpp-sdk-examples/releases/tag/v0.2.0-build.71) — 2026-10-04

### Added
- Initial market-maker C++ SDK and runnable trading examples (`quickstart`, `full_trader`, `rest_client`) with HPKE Base + AES-256-GCM sealed WebSocket order entry (`place_order`, `modify_order`, `cancel_order`) and public market-data subscriptions.
