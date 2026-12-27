# S5 host-side fault-injection evidence (2026-12-27)

- Author: test-engineer. Environment: WSL Ubuntu 24.04.5 LTS, gcc 13.3.0 (C11 + pthread, `-Wall -Wextra -Wpedantic -Werror`).
- Scope: host-side only (PoC). No board/hardware/real-device run is claimed; all ST-*/board items stay NOT_RUN (see `docs/integration/record.md`).
- Entry: `cd tests/host && make clean && make run`; `make fault_inj`; per module `./build/fault_inj <MOD>`.
- S4 regression re-run: `TOTAL: 42 UTs, passed=42 failed=0 assertions=2716`, exit 0 (`run.log`). No UT assertion was changed; no `src/**` file was modified.
- Fault-injection driver: `tests/host/fault_inj_main.c` (700 lines), separate binary `build/fault_inj` via new `Makefile` target `fault_inj` (Makefile 43 lines). Not part of the 42-UT binary.
- Result: 8/8 modules PASS, 129 checks, exit 0 (`fault_inj_all.log` + 8 per-module logs).

## Injection mechanisms actually used

| Module | Log | Seam | Result |
|---|---|---|---|
| SYS | `fault_inj_sys.log` | shared `fault_inject` registry point `watchdog.timeout` | PASS (14 checks) |
| LED | `fault_inj_led.log` | `led_sink_guard` virtual-clock blocking sink (no `fault_inject_point_t` in LED) | PASS (8 checks) |
| CAM | `fault_inj_cam.log` | `cam_hal_mock_inject` HAL FAIL on step 2 (retry + budget abort) | PASS (18 checks) |
| AUD | `fault_inj_aud.log` | shared `fault_inject` registry point `aud.open` | PASS (16 checks) |
| IMU | `fault_inj_imu.log` | `imu_hal_mock_set_chip_id` / `set_read_status` + bad-length report | PASS (15 checks) |
| WIF | `fault_inj_wif.log` | embedded `fault_inject` points `wif.ops.connect`, `wif.cred.erase` | PASS (20 checks) |
| USB | `fault_inj_usb.log` | power-sink `COMMON_ERR_IO` + VBUS bounce/cancel samples | PASS (23 checks) |
| BAT | `fault_inj_bat.log` | `bat_charger_mock_set_status` illegal combo + `set_nack` | PASS (15 checks) |

Only SYS/AUD/WIF expose `fault_inject_point_t`; LED/CAM/IMU/USB/BAT use their existing module mock injection seams (there is no registry point to arm, and `src/**` was not modified to add one).

## Files

- `tests/host/fault_inj_main.c` sha256 `5eeff644e2bcd5e1f8dd6155b2804358752932e8b4579e6043b10651cb86d505`
- `tests/host/Makefile` sha256 `ef7fc228dec8a34d0329f08e8a4ea9185b8568050dca8b1f227ec3a03e1e9c9b`
- Logs: `run.log`, `fault_inj_all.log`, `fault_inj_{sys,led,cam,aud,imu,wif,usb,bat}.log`
- `tests/host/build/` is a generated artifact and is not tracked.

## sha256 manifest (tests/host/**, excluding build/; docs/integration/record.md)

- `tests/host/harness.c` `dcaad9ee33a02d2a001835912d243928950d569af7a332a556b656c988753bbe`
- `tests/host/run.sh` `b3c4f28dfb885afdf4f538552baf6fc4eacc5bf9d948bebd37be1e716e800f32`
- `tests/host/test_harness.h` `7c56221000f756a467f18c073184fd9fe9c0ae82c872453f2cd3693601229870`
- `tests/host/test_main.c` `597afd0c49cc106f62d3ef85451506118978717a5e4cc35b98e06cca51bf2bd3`
- `tests/host/test_sys.c` `457f4c81b7b5acb1e5f0a9d175bea2132d024a6bb04c12083c9443a1798b6258`
- `tests/host/test_led.c` `c34e9d6e4e0d348bbdc9d87ac3c9f7e8c48b40080ba80f913b0f38c309be84dd`
- `tests/host/test_audio.c` `e45f524116521b235c1fd7aa0ffbaf03322f1068b1c5bcd89aec224e351a9f45`
- `tests/host/test_imu.c` `c6538795298aa9a36576d61120793c7d0eb6986151f0727907a67fcd45eef44c`
- `tests/host/test_wifi.c` `7aec45697406ded39aa12b6155a58d8e3e4a39bde83098d3c22b43afeaf7c354`
- `tests/host/test_usb.c` `9a09f66690715f5a0e6fdc8cbf4f6f5b841f254a8404e37b502aeacb6b0532c6`
- `tests/host/test_battery.c` `eed9c920f44c4c5257e0f318dea95460086e882e56463b068e8708938cebbdc3`
- `tests/host/test_camera.c` `394ab3b30cffa4c0bc8fb4e87eaa30b0f3e68d546df5ded85fdb564d60b13dbe`
- `docs/integration/record.md` `5e77bb76adb7026f99e5d528322b4b4ec6e933acdb380608f8d562b295beeafd`
