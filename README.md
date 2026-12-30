# wax-contract-p2p-escrow-trade

**Trust:** `educational-reference`. Not deployed. Not audited. C++ is uncompiled in this tree.

Educational WAX/Antelope C++ skeleton for a P2P NFT/FT escrow trade that uses:

- `eosio::sha256` commit-reveal for settlement terms
- Timeouts for both sides
- Permissionless refunds after timeout

## Honesty gates

- No WASM is produced here. No account is created. No broadcast.
- Commit-reveal does not replace on-chain ownership or balance checks.
- Timeouts must be measured against `current_time_point()` on the live chain, not a host clock.
- AtomicAssets transfers and token transfers require the proper `require_recipient` / notify patterns.

## Layout (planned)

| Path | Role |
| --- | --- |
| `contracts/src/escrow.cpp` | Educational skeleton |
| `docs/` | Commit-reveal and timeout notes |

Reveal at the deadline is allowed. Refund at the deadline is refused. Adjacent deadlines leave a dead second. `"ab"` + `"c"` is the same material as `"a"` + `"bc"`. [docs/SAME-SECOND.md](docs/SAME-SECOND.md). `npm test` runs the host mirror. The C++ is still uncompiled.

## Related

- [wax-contract-testing-patterns](https://github.com/pixel-journey/wax-contract-testing-patterns)
- [wax-atomicassets-v2-action-previews](https://github.com/pixel-journey/wax-atomicassets-v2-action-previews)

## What this repo will not claim

- A production-ready, deployed, or audited escrow.
- That a hash commitment alone settles a trade.
- A broadcast from this repository.
