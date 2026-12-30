#include <eosio/action.hpp>
#include <eosio/asset.hpp>
#include <eosio/crypto.hpp>
#include <eosio/eosio.hpp>
#include <eosio/system.hpp>
#include <string>
#include <tuple>
#include <vector>

using namespace eosio;

/**
 * Educational P2P NFT-for-FT Escrow Trade Contract with Commit-Reveal, Timeouts & Refunds.
 *
 * Teaches:
 * - Two-party atomic NFT (AtomicAssets) <-> FT (eosio.token) escrow without a centralized orderbook
 * - eosio::sha256 commit-reveal settlement lock (seller commits sha256(secret_bytes) at offer creation
 *   and reveals only after both legs are funded, preventing front-running of off-chain agreed trades)
 * - Strict get_first_receiver() checks on BOTH atomicassets::transfer and token_contract::transfer
 * - Permissionless timeout refund() (deferred-transaction alternative) returning any funded legs
 * - RAM hygiene: erasing settled or refunded trade rows
 *
 * Educational example — not deployed on mainnet and not audited.
 */
CONTRACT wax_p2p_escrow : public contract {
public:
    using contract::contract;

    static constexpr name AA_CONTRACT = "atomicassets"_n;
    static constexpr uint32_t MIN_TTL = 300;        // 5 minutes
    static constexpr uint32_t MAX_TTL = 86400 * 7;  // 7 days

    struct [[eosio::table]] trade_row {
        uint64_t trade_id = 0;
        name seller;
        name buyer;
        uint64_t nft_asset_id = 0;
        name token_contract;
        asset price;
        checksum256 commit_hash{};
        uint32_t expires_sec = 0;
        bool nft_funded = false;
        bool ft_funded = false;

        uint64_t primary_key() const { return trade_id; }
    };

    using trades_table = multi_index<"trades"_n, trade_row>;

    // Seller creates the P2P trade offer (paying RAM) and commits sha256(secret_bytes).
    [[eosio::action]]
    void createoffer(
        uint64_t trade_id,
        const name& seller,
        const name& buyer,
        uint64_t nft_asset_id,
        const name& token_contract,
        const asset& price,
        const checksum256& commit_hash,
        uint32_t ttl_sec
    ) {
        require_auth(seller);
        check(is_account(buyer) && buyer != seller, "buyer must be a distinct existing account");
        check(is_account(token_contract), "token_contract does not exist");
        check(nft_asset_id > 0, "nft_asset_id must be positive");
        check(price.is_valid() && price.amount > 0, "price must be positive");
        check(ttl_sec >= MIN_TTL && ttl_sec <= MAX_TTL, "ttl_sec must be 5m..7d");

        trades_table trades(get_self(), get_self().value);
        check(trades.find(trade_id) == trades.end(), "trade_id already exists");

        const uint32_t now = current_time_point().sec_since_epoch();
        trades.emplace(seller, [&](auto& t) {
            t.trade_id = trade_id;
            t.seller = seller;
            t.buyer = buyer;
            t.nft_asset_id = nft_asset_id;
            t.token_contract = token_contract;
            t.price = price;
            t.commit_hash = commit_hash;
            t.expires_sec = now + ttl_sec;
            t.nft_funded = false;
            t.ft_funded = false;
        });
    }

    // Seller funds the NFT leg by transferring nft_asset_id with memo "escrow:<trade_id>".
    [[eosio::on_notify("atomicassets::transfer")]]
    void on_nft_fund(const name& from, const name& to, const std::vector<uint64_t>& asset_ids, const std::string& memo) {
        if (from == get_self() || to != get_self()) return;
        check(get_first_receiver() == AA_CONTRACT, "unexpected nft contract");
        check(asset_ids.size() == 1, "transfer exactly one NFT");

        const uint64_t trade_id = parse_escrow_memo(memo);
        trades_table trades(get_self(), get_self().value);
        auto it = trades.find(trade_id);
        check(it != trades.end(), "trade not found");
        check(current_time_point().sec_since_epoch() < it->expires_sec, "trade expired");
        check(from == it->seller, "only seller may fund NFT leg");
        check(!it->nft_funded, "NFT leg already funded");
        check(asset_ids[0] == it->nft_asset_id, "wrong nft_asset_id");

        trades.modify(it, same_payer, [&](auto& t) { t.nft_funded = true; });
    }

    // Buyer funds the FT leg by transferring exact price with memo "escrow:<trade_id>".
    [[eosio::on_notify("*::transfer")]]
    void on_ft_fund(const name& from, const name& to, const asset& quantity, const std::string& memo) {
        if (from == get_self() || to != get_self()) return;
        if (get_first_receiver() == AA_CONTRACT) return;

        const uint64_t trade_id = parse_escrow_memo(memo);
        trades_table trades(get_self(), get_self().value);
        auto it = trades.find(trade_id);
        check(it != trades.end(), "trade not found");
        check(current_time_point().sec_since_epoch() < it->expires_sec, "trade expired");
        check(get_first_receiver() == it->token_contract, "unexpected token contract");
        check(from == it->buyer, "only buyer may fund FT leg");
        check(!it->ft_funded, "FT leg already funded");
        check(quantity == it->price, "FT amount/symbol must match exact price");

        trades.modify(it, same_payer, [&](auto& t) { t.ft_funded = true; });
    }

    // Seller reveals secret_hex matching commit_hash once both legs are funded -> atomic swap!
    [[eosio::action]]
    void settle(uint64_t trade_id, const std::string& secret_hex) {
        trades_table trades(get_self(), get_self().value);
        auto it = trades.find(trade_id);
        check(it != trades.end(), "trade not found");
        require_auth(it->seller);
        check(current_time_point().sec_since_epoch() < it->expires_sec, "trade expired; call refund");
        check(it->nft_funded && it->ft_funded, "both NFT and FT legs must be funded");

        const std::vector<char> raw = decode_hex(secret_hex);
        const checksum256 computed = sha256(raw.data(), static_cast<uint32_t>(raw.size()));
        check(computed == it->commit_hash, "secret does not match commit_hash");

        const name seller = it->seller;
        const name buyer = it->buyer;
        const uint64_t aid = it->nft_asset_id;
        const name token_contract = it->token_contract;
        const asset price = it->price;

        trades.erase(it); // RAM hygiene

        action(
            permission_level{get_self(), "active"_n},
            AA_CONTRACT,
            "transfer"_n,
            std::make_tuple(get_self(), buyer, std::vector<uint64_t>{aid}, std::string("p2p escrow nft delivery"))
        ).send();

        action(
            permission_level{get_self(), "active"_n},
            token_contract,
            "transfer"_n,
            std::make_tuple(get_self(), seller, price, std::string("p2p escrow ft payout"))
        ).send();
    }

    // Refund & cancel:
    // - After expires_sec: permissionless (anyone can trigger refund).
    // - Before expires_sec: seller or buyer may cancel if at least one leg is still unfunded.
    [[eosio::action]]
    void refund(uint64_t trade_id) {
        trades_table trades(get_self(), get_self().value);
        auto it = trades.find(trade_id);
        check(it != trades.end(), "trade not found");

        const uint32_t now = current_time_point().sec_since_epoch();
        const bool expired = now >= it->expires_sec;
        if (!expired) {
            check(!(it->nft_funded && it->ft_funded), "both legs funded; wait for settle or expiry");
            check(has_auth(it->seller) || has_auth(it->buyer), "requires seller or buyer authority before expiry");
        }

        const name seller = it->seller;
        const name buyer = it->buyer;
        const uint64_t aid = it->nft_asset_id;
        const name token_contract = it->token_contract;
        const asset price = it->price;
        const bool return_nft = it->nft_funded;
        const bool return_ft = it->ft_funded;

        trades.erase(it); // RAM hygiene

        if (return_nft) {
            action(
                permission_level{get_self(), "active"_n},
                AA_CONTRACT,
                "transfer"_n,
                std::make_tuple(get_self(), seller, std::vector<uint64_t>{aid}, std::string("p2p escrow nft refund"))
            ).send();
        }
        if (return_ft) {
            action(
                permission_level{get_self(), "active"_n},
                token_contract,
                "transfer"_n,
                std::make_tuple(get_self(), buyer, price, std::string("p2p escrow ft refund"))
            ).send();
        }
    }

private:
    static uint64_t parse_escrow_memo(const std::string& memo) {
        const std::string prefix = "escrow:";
        check(memo.size() > prefix.size() && memo.compare(0, prefix.size(), prefix) == 0, "memo must be 'escrow:<trade_id>'");
        const std::string s = memo.substr(prefix.size());
        check(s.size() <= 20, "trade_id too long");
        uint64_t val = 0;
        for (char c : s) {
            check(c >= '0' && c <= '9', "trade_id must be digits");
            val = val * 10ULL + static_cast<uint64_t>(c - '0');
        }
        return val;
    }

    static uint8_t hex_nibble(char c) {
        if (c >= '0' && c <= '9') return static_cast<uint8_t>(c - '0');
        if (c >= 'a' && c <= 'f') return static_cast<uint8_t>(10 + (c - 'a'));
        check(false, "secret_hex must be lowercase hex");
        return 0;
    }

    static std::vector<char> decode_hex(const std::string& hex) {
        check(hex.size() >= 8 && hex.size() <= 64 && (hex.size() % 2) == 0, "bad secret_hex length");
        std::vector<char> out;
        out.reserve(hex.size() / 2);
        for (size_t i = 0; i < hex.size(); i += 2) {
            out.push_back(static_cast<char>((hex_nibble(hex[i]) << 4) | hex_nibble(hex[i + 1])));
        }
        return out;
    }
};
