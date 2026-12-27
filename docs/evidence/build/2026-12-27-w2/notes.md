# S3 W2 build evidence — notes (2026-12-27)

- Repro (WSL Ubuntu-24.04, gcc 13.3.0-6ubuntu2~24.04.2), from repo root: the two commands in `compile.log` cover `src/common`, `src/led`, `src/audio`, `src/imu`, `src/wifi`, `src/usb`, `src/battery` (37 `.c` files) plus `docs/design/notes/wif-bcmdhd-config.md` (WIF-05) in scope.
- Result: command 1 (no `-Wconversion`) exit 0, 37 objects, 0 warnings; command 2 (with `-Wconversion`) exit 0, 37 objects, 0 warnings.
- Objects were written to a mktemp dir outside the repo and discarded; only sources and this evidence are committed.
- Formal compile is `-c` only; no link step and no `-pthread` was added. The AUD pthread smoke is a separate temporary harness and is not part of this compile log.
- NOT_RUN: S4 formal unit tests (`tests/host/**`) are not run yet; per-module self-tests reported by driver-engineer were temporary smoke harnesses under %TEMP% and are not committed. Formal test evidence is pending test-engineer (S4).
- NOT_RUN: no DTS change in W2, so no DTS compile/DTB was run here; no board/hardware verification was performed.
- Repro evidence: `docs/evidence/build/2026-12-27-w2/compile.log` (sha256 in commit, file list + hashes of all W2 module sources).
- FU-W2-01/02 复跑覆盖（2026-12-27）：`fu-compile.log` 重跑两轮全量编译（新增 `power_evt.h` 后仍为 37 个 `.c`），两轮均 exit 0 / 0 告警 / 37 对象；含 13 个新增或改动源文件的 sha256。
- 覆盖点：`common/power_evt.h` + `common_types.{h,c}`（`COMMON_ERR_IO`、`COMMON_ERR_COUNT` 8→9）、`usb/{usb_types.h,usb_vbus_sm.c,usb_power_if.c}`、`battery/{bat_types.h,bat_chg_sm.c}`、`wifi/{wif_types.h,wif_cred.h,wif_cred_mock.c,wif_ops_mock.c,wif_sm.c}`。
