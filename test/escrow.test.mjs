import test from "node:test";
import assert from "node:assert/strict";
import { commitHashHex, canSettle, canRefund } from "../src/escrow.mjs";

test("commit-reveal settle succeeds with matching preimage and rejects wrong secret", () => {
  const secret = "deadbeef01020304";
  const trade = {
    seller: "alice.wax",
    buyer: "bob.wax",
    commitHash: commitHashHex(secret),
    expiresSec: 2000,
    nftFunded: true,
    ftFunded: true,
  };
  assert.equal(canSettle(trade, secret, 1500), true);
  assert.throws(() => canSettle(trade, "deadbeef01020305", 1500), /secret mismatch/);
  assert.throws(() => canSettle(trade, secret, 2000), /trade expired/);
});

test("refund is permissionless after expiry and party-only when partially funded", () => {
  const partial = { seller: "alice.wax", buyer: "bob.wax", expiresSec: 2000, nftFunded: true, ftFunded: false };
  assert.throws(() => canRefund(partial, "eve.wax", 1500), /unauthorized/);
  assert.equal(canRefund(partial, "alice.wax", 1500).reason, "party-cancel");
  assert.equal(canRefund(partial, "eve.wax", 2000).reason, "expired-permissionless");
});
