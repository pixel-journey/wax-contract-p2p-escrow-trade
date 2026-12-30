import { createHash } from "node:crypto";

export function commitHashHex(secretHex) {
  if (!/^[0-9a-f]{8,64}$/.test(secretHex) || secretHex.length % 2 !== 0) {
    throw new Error("bad secretHex");
  }
  return createHash("sha256").update(Buffer.from(secretHex, "hex")).digest("hex");
}

export function canSettle(trade, secretHex, nowSec) {
  if (nowSec >= trade.expiresSec) throw new Error("trade expired");
  if (!trade.nftFunded || !trade.ftFunded) throw new Error("both legs must be funded");
  if (commitHashHex(secretHex) !== trade.commitHash) throw new Error("secret mismatch");
  return true;
}

export function canRefund(trade, caller, nowSec) {
  if (nowSec >= trade.expiresSec) return { allowed: true, reason: "expired-permissionless" };
  if (trade.nftFunded && trade.ftFunded) throw new Error("wait for settle or expiry");
  if (caller !== trade.seller && caller !== trade.buyer) throw new Error("unauthorized");
  return { allowed: true, reason: "party-cancel" };
}
