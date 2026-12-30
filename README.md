# WAX P2P NFT/FT Escrow Trade Contract (Commit-Reveal, Timeouts & Refunds)

An educational WAX / Antelope C++17 smart contract demonstrating a **two-party P2P NFT-for-FT escrow trade** with `eosio::sha256` commit-reveal settlement, strict notification verification, and permissionless timeout refunds.

- **Status**: Educational example — **not deployed on WAX mainnet and not audited**.
- **Existing WAX primitives first**: For everyday NFT trades on WAX, prefer AtomicAssets' native `createoffer` / `acceptoffer` or established marketplaces such as **AtomicHub** and **NFTHive**.

## Lifecycle

1. `createoffer`: Seller creates the trade row (paying RAM) with `commit_hash = sha256(secret_bytes)` and `ttl_sec`.
2. Funding: Seller sends the NFT via `atomicassets::transfer` (`memo: "escrow:<id>"`); buyer sends exact FT via `token_contract::transfer` (`memo: "escrow:<id>"`).
3. `settle`: Seller reveals `secret_hex`; contract verifies `eosio::sha256`, atomically delivers NFT -> buyer and FT -> seller, and erases the row.
4. `refund`: Permissionless once `now >= expires_sec` (replacing deprecated deferred transactions), returning any funded legs to their original owners.

## Running Tests & Compilation

```bash
npm test
```

## Read More

- [WAX AtomicAssets Docs](https://docs.wax.io/build/tutorials/howto_atomicassets)
- [Antelope Crypto & Notifications](https://docs.antelope.io/)

MIT — Pixel Journey
