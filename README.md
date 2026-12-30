# Transfer tax: burn and treasury legs

> **Domain:** fee-on-transfer token math  
> **Sources:** [SOURCES.md](SOURCES.md)  
> **Catalog:** `px-contract-examples-vault` (private; not this public course)

**Goal:** `tax = floor(gross * taxBps / 10000)`, then split tax into **burn** and **treasury** so `burn + treasury + recipient === gross`.

**Code under test:** `npm test` (unit + multi-hop composition).

**Docs:** [docs.wax.io](https://docs.wax.io/). Token shape: [eosio.token](https://github.com/eosio/eosio.contracts).

## Learning materials

| Doc | Role |
| --- | --- |
| [EDUCATION.md](EDUCATION.md) | Beginner → masterclass |
| [WORKED-EXAMPLES.md](WORKED-EXAMPLES.md) | 5% split, dust, pure burn/treasury |
| [TIPS.md](TIPS.md) | Config patterns and mistakes |
| [SECURITY.md](SECURITY.md) | Conservation and production gaps |
| [SOURCES.md](SOURCES.md) | Official + related |

## What is true (executed)

| Rule | Result |
| --- | --- |
| Valid config | tax/burn/treasury/recipient conserve |
| burnBpsOfTax > taxBps | refused |
| Multi-hop | nets + burns + treasury = start |
| applyToSupply | supply decreases by burn only |

```bash
npm test
```

MIT — Pixel Journey


## C++ Smart Contract (`contracts/src/px_tax_burn_treasury.cpp`)

This repository now includes a compiling Antelope / WAX C++17 contract (`px_tax_burn_treasury`) built deterministically in CI via `waxteam/cdt:v5.0.3wax02-v4.1.0`.

- **Status**: Educational mechanics example — not deployed on WAX mainnet and not audited. Makes no claims about token value or market outcomes.
- **Exact conservation**: `tax = floor(gross * tax_bps / 10000)`, `burn = floor(tax * burn_share_bps / 10000)`, `treasury = tax - burn`, `net = gross - tax`, asserting `burn + treasury + net == gross` and decrementing `supply` by `burn`.

### Read More

- [WAX Developer Docs — Smart Contracts](https://docs.wax.io/build/dapp-development/smart-contract-quickstart/)
- [Antelope Asset & Multi-Index Docs](https://docs.antelope.io/)
