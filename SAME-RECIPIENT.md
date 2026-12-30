# 9999 and 10000 pay the recipient the same 9900

The tax here is `100` bps. One bps of that tax is the burn. The rest of the tax goes to the treasury.

| Gross | Tax | Burn | Treasury | Recipient |
| --- | --- | --- | --- | --- |
| `9999` | `99` | `0` | `99` | `9900` |
| `10000` | `100` | `1` | `99` | `9900` |

`floor(99 * 1 / 100)` is `0`, so a tax of `99` burns nothing. `floor(100 * 1 / 100)` is `1`. The extra unit of gross becomes the first burned unit. The recipient does not see it, and the treasury stays at `99`.

This file does not transfer a token.
