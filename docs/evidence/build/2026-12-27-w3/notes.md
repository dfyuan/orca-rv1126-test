# S3 W3 build evidence — notes (2026-12-27)

- Repro (WSL Ubuntu-24.04, gcc 13.3.0-6ubuntu2~24.04.2), from repo root: the two commands in `compile.log` cover `src/common`, `src/led`, `src/audio`, `src/imu`, `src/wifi`, `src/usb`, `src/battery`, `src/camera` (44 `.c` files, incl. the new W3 CAM-01..05 sources).
- Result: command 1 (no `-Wconversion`) exit 0, 44 objects, 0 warnings; command 2 (with `-Wconversion`) exit 0, 44 objects, 0 warnings.
- Scope: W3 = CAM-01..05 (`src/camera/**`: cam_seq, cam_load, cam_profile_gen, cam_temp_hook, cam_hal_mock, cam_error, `profiles/ov4689_reference.csv`) + WP-S3-DTS-01 comment-level fix on 6 `dts/rv1126-poc-*.dtsi` files.
- Objects were written to a mktemp dir under /tmp outside the repo and discarded; only sources and this evidence are committed.
- NOT_RUN: DTS compile — no `dtc` invocation and no platform DTS context, the 6 dtsi files are verified by content only (sha256 in `compile.log`).
- NOT_RUN: S4 formal unit tests (`tests/host/**`); per-module self-tests from driver-engineer were temporary smoke harnesses under %TEMP% and are not committed.
- Formal compile is `-c` only; no link step and no `-pthread` was added (W3 camera smoke is a separate temporary harness, not part of this log).
- Evidence: `docs/evidence/build/2026-12-27-w3/compile.log` (file list, sha256 of all `src/camera/**` + 6 dtsi, both command runs).
- CAM-02 generation + compile evidence: see `docs/evidence/build/2026-12-27-w3/gen-compile.log` (`ov4689_reference.csv` -> generated C via `cam_profile_gen_c`, 57 lines, sha256 recorded; temp harness/generated file not committed).
- CAM-02 gen-compile result: generator exit 0; generated C compiled with `-std=c11 -Wall -Wextra -Wpedantic -Werror -c` and with `+ -Wconversion` — both exit 0, 0 warnings, 1 object each.
