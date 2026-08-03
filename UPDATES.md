# Updates

Running log of milestones, successful runs, and notable changes. Newest at the top.

---

## 2026-08-03 — First successful historical pull (GLBX.MDP3 trades)

**Status:** green — exit code 0  
**Mode:** Historical API (free credits), not live  
**Auth:** `.env` → `DATABENTO_API_KEY` (loaded from `..\.env` relative to cwd)

### Request

| Field | Value |
|-------|--------|
| Dataset | `GLBX.MDP3` |
| Schema | Trades (`mbp-0` / trade records) |
| Range | `2022-06-10T14:30` → `2022-06-10T14:40` |
| Symbols | `ESM2`, `NQZ2` |
| Result | **10 907** trades read; first 20 printed |

### Console (abbreviated)

```
=== exchange_parse boot (HISTORICAL) ===
Free credits cover historical usage. Live CME needs a paid live license.
loaded .env from "..\.env" (1 new vars)
API key present (len=32, prefix=db-...)
Building Historical client...
TimeseriesGetRange GLBX.MDP3 2022-06-10T14:30 .. 2022-06-10T14:40 symbols=ESM2,NQZ2 schema=Trades
[1] ESM2 : TradeMsg { price = 3903.00, size = 1, side = Ask, ... }
[2] ESM2 : TradeMsg { price = 3903.00, size = 26, side = Ask, ... }
...
[20] ESM2 : TradeMsg { price = 3902.50, size = 2, side = Ask, ... }
Done. trades_read=10907 (printed first 20 only)
exit code 0
```

### Sample trade fields (from print)

- `hd.ts_event` / `ts_recv` — nanosecond event & receive timestamps  
- `price` — e.g. 3903.00 → 3902.50 over first second of the window  
- `size`, `side` (Bid/Ask aggressor), `action = Trade`  
- `instrument_id = 3403` mapped to symbol `ESM2`  
- `sequence` — exchange/gateway sequence  

### Full first-20 dump (as captured)

```
[1] ESM2 : TradeMsg {
    hd = RecordHeader { length = 12, rtype = mbp-0, publisher_id = 1, instrument_id = 3403, ts_event = 2022-06-10T14:30:00.147438917Z },
    price = 3903.000000000, size = 1, action = Trade, side = Ask, flags = 0, depth = 0,
    ts_recv = 2022-06-10T14:30:00.147690408Z, ts_in_delta = 18517, sequence = 65509430
}
[2] ESM2 : size = 26, side = Ask, sequence = 65509434
[3] ESM2 : size = 1, side = Bid, sequence = 65509445
[4] ESM2 : size = 3, side = Bid, sequence = 65509448
[5]–[7] ESM2 @ 3903.00 mixed Bid/Ask
[8] ESM2 : price = 3902.75, size = 1, side = Ask
[9] ESM2 : price = 3903.00, size = 1, side = Bid
[10]–[16] ESM2 @ 3902.75
[17]–[20] ESM2 : price = 3902.50, side = Ask (clustered ts_event)
Done. trades_read=10907 (printed first 20 only)
exit code 0
```

### Implications for you (app code, not infra)

- Historical path + key + credits path is proven.  
- Next product work is yours: book, handlers, choice of schema/range, live when licensed.  
- Live `GLBX.MDP3` still blocked without a paid live license (credits ≠ live).

---

## Earlier infra (see also `HISTORY.md`)

- CMake FetchContent + vcpkg (`openssl`, `zstd`)  
- `.env` loader for `DATABENTO_API_KEY`  
- VS solution wiring (`exchange_parse.sln`)  
- Default sample switched Historical ← Live after live-license auth failure  
