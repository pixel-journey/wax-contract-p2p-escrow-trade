import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { canOpen, canRefund, canReveal, deadSeconds, material, prefixed } from "../src/escrow.mjs";

describe("the same second is not the same rule", () => {
  it("opens only when reveal is strictly after now and strictly before refund", () => {
    assert.equal(canOpen(1000, 1000, 2000), false);
    assert.equal(canOpen(1000, 1001, 1001), false);
    assert.equal(canOpen(1000, 1001, 1002), true);
  });

  it("leaves a dead second when the deadlines are adjacent", () => {
    const reveal = 1001;
    const refund = 1002;
    assert.equal(deadSeconds(reveal, refund), 1);
    assert.equal(canReveal(1001, reveal), true);
    assert.equal(canRefund(1001, refund), false);
    assert.equal(canReveal(1002, reveal), false);
    assert.equal(canRefund(1002, refund), false);
    assert.equal(canRefund(1003, refund), true);
  });

  it("concatenates ab|c and a|bc into the same material", () => {
    assert.equal(material("ab", "c"), material("a", "bc"));
    assert.notEqual(prefixed("ab", "c"), prefixed("a", "bc"));
  });
});
