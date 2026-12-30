/**
 * Host mirror of the deadline rules in contracts/src/escrow.cpp.
 * Not a chain. Not a hash of a live transaction.
 */

export function canOpen(now, revealDeadline, refundDeadline) {
  if (![now, revealDeadline, refundDeadline].every(Number.isInteger)) {
    throw new Error("deadlines must be integers");
  }
  return revealDeadline < refundDeadline && revealDeadline > now;
}

/** Inclusive: the reveal deadline second is still open. */
export function canReveal(now, revealDeadline) {
  return now <= revealDeadline;
}

/** Exclusive: the refund deadline second is not yet open. */
export function canRefund(now, refundDeadline) {
  return now > refundDeadline;
}

/**
 * Seconds after the reveal deadline, through the refund deadline, where
 * neither reveal nor refund is allowed. Adjacent deadlines leave 1.
 */
export function deadSeconds(revealDeadline, refundDeadline) {
  if (revealDeadline >= refundDeadline) throw new Error("reveal must be before refund");
  return refundDeadline - revealDeadline;
}

/** The skeleton concatenates terms and salt with no separator. */
export function material(terms, salt) {
  return terms + salt;
}

/** A length prefix makes the same pair of strings unambiguous. */
export function prefixed(terms, salt) {
  return `${terms.length}:${terms}|${salt.length}:${salt}`;
}
