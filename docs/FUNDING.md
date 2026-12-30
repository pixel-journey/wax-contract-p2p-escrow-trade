# Funding is not the hash

> **Trust:** `educational-reference`. `contracts/src/escrow.cpp` is not compiled.

| Signal | What it proves |
| --- | --- |
| `sha256(terms \|\| salt)` | The party knew those bytes at reveal time |
| `maker_funded` / `taker_funded` | The contract recorded a receipt |
| `reveal` success | Hash matched and the reveal window was still open |
| `refund` | Refund deadline has passed and the deal is not settled |

The skeleton **does not** set the funded flags. A real contract sets them only inside `on_notify` for `eosio.token::transfer` or `atomicassets::transfer`, after checking:

- `to` is this contract
- memo identifies the deal id
- quantity or asset ids match the revealed terms

Clearing the row in `refund` is not the same as sending NFTs or tokens back. That send is a separate action the host must add and test.

See [COMMIT-REVEAL.md](COMMIT-REVEAL.md).

## What this page will not claim

- That opening a deal locks assets.
- A production settlement or refund path.
- A broadcast from this repository.
