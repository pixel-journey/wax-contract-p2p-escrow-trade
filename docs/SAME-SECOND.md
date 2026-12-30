# The reveal second is still open. The refund second is not.

The skeleton in `contracts/src/escrow.cpp` uses two different comparisons.

| Check | Comparison | At the deadline |
| --- | --- | --- |
| Open | `reveal_deadline > now` and `reveal_deadline < refund_deadline` | A deadline equal to now is refused |
| Reveal | `now <= reveal_deadline` | The deadline second is allowed |
| Refund | `now > refund_deadline` | The deadline second is refused |

Open a deal at time `1000` with reveal `1001` and refund `1002`.

| Now | Reveal | Refund |
| --- | --- | --- |
| 1001 | yes | no |
| 1002 | no | no |
| 1003 | no | yes |

Second `1002` is dead. `deadSeconds` is `refund - reveal`, here `1`. Making the deadlines adjacent does not make one second do both jobs.

The reveal action concatenates `terms + salt` with no separator. `"ab"` with salt `"c"` is the same material as `"a"` with salt `"bc"`. A length prefix does not collide. The skeleton does not use that prefix. A matching hash is still not a funded trade: `revealed` is not `settled`, and this file never sets `settled`.

This page does not compile the contract and does not broadcast.
