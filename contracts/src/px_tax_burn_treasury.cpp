#include <eosio/asset.hpp>
#include <eosio/eosio.hpp>
#include <eosio/singleton.hpp>
#include <string>

using namespace eosio;

/**
 * Educational Transfer-Tax (Burn + Treasury Split) Token Mechanics Contract for WAX / Antelope.
 *
 * Teaches:
 * - Pure supply-conservation accounting: burn + treasury + recipient == gross on every transfer
 * - __uint128_t floor math:
 *     tax      = floor(gross * tax_bps / 10000)
 *     burn     = floor(tax * burn_share_bps / 10000)
 *     treasury = tax - burn
 *     net      = gross - tax
 * - Atomic supply decrement when burn > 0 (retire mechanics)
 * - No value or price claims — purely mechanical token-ledger accounting
 *
 * Educational example — not deployed on mainnet and not audited.
 */
CONTRACT px_tax_burn_treasury : public contract {
public:
    using contract::contract;

    static constexpr uint64_t BPS_DENOM = 10000ULL;
    static constexpr uint64_t MAX_TAX_BPS = 2000ULL; // 20% educational cap

    struct [[eosio::table]] tax_config {
        name issuer;
        name treasury;
        symbol token_symbol;
        uint64_t max_supply = 0;
        uint64_t supply = 0;
        uint64_t total_burned = 0;
        uint64_t tax_bps = 0;        // e.g. 500 = 5.00%
        uint64_t burn_share_bps = 0; // share of tax burned (0..10000); remainder goes to treasury
    };

    struct [[eosio::table]] bal_row {
        name owner;
        uint64_t balance = 0;

        uint64_t primary_key() const { return owner.value; }
    };

    using config_singleton = singleton<"taxcfg"_n, tax_config>;
    using balances_table = multi_index<"balances"_n, bal_row>;

    [[eosio::action]]
    void init(
        const name& issuer,
        const name& treasury,
        const asset& max_supply,
        uint64_t tax_bps,
        uint64_t burn_share_bps
    ) {
        require_auth(get_self());
        check(is_account(issuer) && is_account(treasury), "issuer and treasury must exist");
        check(max_supply.is_valid() && max_supply.amount > 0, "max_supply must be positive");
        check(tax_bps <= MAX_TAX_BPS, "tax_bps exceeds 20% cap");
        check(burn_share_bps <= BPS_DENOM, "burn_share_bps exceeds 10000");

        config_singleton cs(get_self(), get_self().value);
        check(!cs.exists(), "already initialized");

        tax_config cfg{};
        cfg.issuer = issuer;
        cfg.treasury = treasury;
        cfg.token_symbol = max_supply.symbol;
        cfg.max_supply = static_cast<uint64_t>(max_supply.amount);
        cfg.tax_bps = tax_bps;
        cfg.burn_share_bps = burn_share_bps;
        cs.set(cfg, get_self());
    }

    [[eosio::action]]
    void issue(const asset& quantity) {
        config_singleton cs(get_self(), get_self().value);
        check(cs.exists(), "not initialized");
        auto cfg = cs.get();
        require_auth(cfg.issuer);
        check(quantity.symbol == cfg.token_symbol && quantity.amount > 0, "invalid quantity");

        const uint64_t amt = static_cast<uint64_t>(quantity.amount);
        check(amt <= cfg.max_supply - cfg.supply, "exceeds max_supply");
        cfg.supply += amt;
        cs.set(cfg, get_self());
        add_balance(cfg.issuer, amt, cfg.issuer);
    }

    [[eosio::action]]
    void transfer(const name& from, const name& to, const asset& quantity, const std::string& memo) {
        check(from != to, "cannot transfer to self");
        require_auth(from);
        check(is_account(to), "recipient does not exist");
        check(memo.size() <= 256, "memo too long");

        config_singleton cs(get_self(), get_self().value);
        check(cs.exists(), "not initialized");
        auto cfg = cs.get();
        check(quantity.symbol == cfg.token_symbol && quantity.amount > 0, "invalid quantity");

        const uint64_t gross = static_cast<uint64_t>(quantity.amount);
        const uint64_t tax = static_cast<uint64_t>((static_cast<__uint128_t>(gross) * cfg.tax_bps) / BPS_DENOM);
        const uint64_t burn = static_cast<uint64_t>((static_cast<__uint128_t>(tax) * cfg.burn_share_bps) / BPS_DENOM);
        const uint64_t treas = tax - burn;
        const uint64_t net = gross - tax;
        check(burn + treas + net == gross, "conservation invariant violated");

        sub_balance(from, gross);
        if (net > 0) add_balance(to, net, from);
        if (treas > 0) add_balance(cfg.treasury, treas, from);
        if (burn > 0) {
            cfg.supply -= burn;
            cfg.total_burned += burn;
            cs.set(cfg, get_self());
        }
    }

private:
    void sub_balance(const name& owner, uint64_t amt) {
        balances_table tbl(get_self(), get_self().value);
        auto it = tbl.find(owner.value);
        check(it != tbl.end() && it->balance >= amt, "insufficient balance");
        tbl.modify(it, same_payer, [&](auto& r) { r.balance -= amt; });
    }

    void add_balance(const name& owner, uint64_t amt, const name& payer) {
        balances_table tbl(get_self(), get_self().value);
        auto it = tbl.find(owner.value);
        if (it == tbl.end()) {
            tbl.emplace(payer, [&](auto& r) {
                r.owner = owner;
                r.balance = amt;
            });
        } else {
            tbl.modify(it, same_payer, [&](auto& r) { r.balance += amt; });
        }
    }
};
