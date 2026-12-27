# S3 W1 build evidence — notes (2026-12-27)

- Repro (WSL Ubuntu-24.04, gcc 13.3.0), from repo root:
  `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -c src/common/*.c src/led/*.c`
  and the same with `-Wconversion` appended. Both exit 0, 0 warnings (see `compile.log`).
- Objects go to a temp dir outside the repo and are discarded; only sources are committed.
- Smoke result reported by driver-engineer came from a temporary harness under %TEMP% (not in repo);
  it will be formalized by test-engineer in S4 (`tests/host/**`). Harness source is intentionally not committed here.
- S3 exit "host-test log" status: compile log archived; formal per-case test results pending S4.

## W1 second batch (2026-12-27, W1b)
- Covers FU-LED-01 (`src/led/led_types.h`, `led_policy.c`, `led_sm.c`), SYS-02 (`src/common/watchdog_policy.{h,c}`), and 6 DTS drafts (`dts/rv1126-poc-{led,cam,imu,wif,usb,bat}.dtsi`).
- Re-run on WSL Ubuntu-24.04 gcc 13.3.0: both commands exit 0, 10 objects each, 0 warnings / 0 errors (see `compile-2.log`, with sha256 of 5 source + 6 dts files).
- DTS drafts are NOT compiled and no DTB generated — `dts_compile: NOT_RUN`; real board values still pending verification by hw-reviewer/owner.
- Temporary smoke harness (pass=144 fail=0, driver-engineer report) is not committed; formal host tests remain S4.

## dts 实际行数（wc -l 实测）

Command (WSL Ubuntu-24.04, repo root):

```
wc -l dts/rv1126-poc-led.dtsi dts/rv1126-poc-cam.dtsi dts/rv1126-poc-imu.dtsi dts/rv1126-poc-wif.dtsi dts/rv1126-poc-usb.dtsi dts/rv1126-poc-bat.dtsi
```

```
   57 dts/rv1126-poc-led.dtsi
   59 dts/rv1126-poc-cam.dtsi
   38 dts/rv1126-poc-imu.dtsi
   44 dts/rv1126-poc-wif.dtsi
   54 dts/rv1126-poc-usb.dtsi
   62 dts/rv1126-poc-bat.dtsi
  314 total
```

Settles the earlier 200 vs 314 discrepancy: actual total is 314 lines (per-file: led 57, cam 59, imu 38, wif 44, usb 54, bat 62).
