/**
 * Educational P2P escrow skeleton.
 * Not compiled. Not deployed. Not audited.
 *
 * A sha256 commitment does not lock assets. The contract only treats a trade
 * as funded after it has recorded a token or NFT receipt in its own table.
 * Timeouts use current_time_point(), not a client clock.
 * Reveal is inclusive (<= deadline). Refund is exclusive (> deadline).
 * Adjacent deadlines leave one second where neither action is allowed.
 * terms + salt has no separator: "ab"|"c" matches "a"|"bc". See docs/SAME-SECOND.md.
 *
 * Re-check action names against the live eosio.token and atomicassets ABIs.
 */

#include <eosio/eosio.hpp>
#include <eosio/crypto.hpp>
#include <eosio/asset.hpp>

using namespace eosio;

CONTRACT escrow : public contract {
public:
  using contract::contract;

  ACTION open(name maker,
              name taker,
              checksum256 commitment,
              uint32_t reveal_deadline,
              uint32_t refund_deadline) {
    require_auth(maker);
    check(maker != taker, "maker and taker must differ");
    check(reveal_deadline < refund_deadline, "reveal must be before refund");
    const uint32_t now = current_time_point().sec_since_epoch();
    check(reveal_deadline > now, "reveal deadline is in the past");

    deals_t deals(get_self(), get_self().value);
    const uint64_t id = deals.available_primary_key();
    deals.emplace(maker, [&](auto& row) {
      row.id = id;
      row.maker = maker;
      row.taker = taker;
      row.commitment = commitment;
      row.reveal_deadline = reveal_deadline;
      row.refund_deadline = refund_deadline;
      row.maker_funded = false;
      row.taker_funded = false;
      row.revealed = false;
    });
  }

  /**
   * Reveal terms. Hash check only. Settlement still requires both funded flags,
   * which this skeleton does not set — a real contract sets them from
   * eosio.token and atomicassets notifications after verifying memo/ids.
   */
  ACTION reveal(name party, uint64_t deal_id, std::string terms, std::string salt) {
    require_auth(party);
    deals_t deals(get_self(), get_self().value);
    auto it = deals.find(deal_id);
    check(it != deals.end(), "unknown deal");
    check(party == it->maker || party == it->taker, "not a party");
    check(!it->revealed, "already revealed");

    const uint32_t now = current_time_point().sec_since_epoch();
    check(now <= it->reveal_deadline, "reveal window closed");

    const std::string material = terms + salt;
    const checksum256 got = sha256(material.data(), material.size());
    check(got == it->commitment, "commitment mismatch");

    deals.modify(it, same_payer, [&](auto& row) {
      row.revealed = true;
    });
  }

  /**
   * Permissionless refund after refund_deadline if the deal was not settled.
   * This skeleton only clears the row. A real contract must also send assets back.
   */
  ACTION refund(uint64_t deal_id) {
    deals_t deals(get_self(), get_self().value);
    auto it = deals.find(deal_id);
    check(it != deals.end(), "unknown deal");
    const uint32_t now = current_time_point().sec_since_epoch();
    check(now > it->refund_deadline, "refund window not open");
    check(!it->settled, "already settled");
    deals.erase(it);
  }

private:
  TABLE deal {
    uint64_t id;
    name maker;
    name taker;
    checksum256 commitment;
    uint32_t reveal_deadline;
    uint32_t refund_deadline;
    bool maker_funded;
    bool taker_funded;
    bool revealed;
    bool settled = false;

    uint64_t primary_key() const { return id; }
  };

  using deals_t = multi_index<"deals"_n, deal>;
};
