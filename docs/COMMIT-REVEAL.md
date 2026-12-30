# Commit-reveal for P2P escrow (educational)

> **Trust:** `educational-reference`. This page does not contain a compiled contract.

| Phase | Purpose |
| --- | --- |
| Commit | Party posts `sha256(terms || salt)` |
| Reveal | Party posts terms + salt; contract checks the hash |
| Timeout | After expiry, either side (or anyone) can trigger refund |

**Gates**

- The hash does **not** prove ownership of NFTs or tokens. Those must be transferred into the contract (or proven via notify) before the reveal is accepted.
- Salt must be high-entropy; a weak salt is guessable.
- Timeouts use chain time, not wall-clock time from the client.

## What this page will not claim

- That a commit alone locks assets.
- A production settlement algorithm.
- A broadcast from this repository.
