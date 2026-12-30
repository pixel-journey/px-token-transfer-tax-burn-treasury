import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { breakdown } from "./tax.ts";

const cfg = { taxBps: 100, burnBpsOfTax: 1 };

describe("9999 and 10000 pay the same recipient", () => {
  it("starts the burn on the extra unit", () => {
    const under = breakdown(9999n, cfg);
    const exact = breakdown(10000n, cfg);
    assert.equal(under.tax, 99n);
    assert.equal(under.burn, 0n);
    assert.equal(under.toTreasury, 99n);
    assert.equal(under.toRecipient, 9900n);
    assert.equal(exact.tax, 100n);
    assert.equal(exact.burn, 1n);
    assert.equal(exact.toTreasury, 99n);
    assert.equal(exact.toRecipient, 9900n);
  });
});
