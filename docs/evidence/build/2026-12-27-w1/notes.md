# S3 W1 build evidence — notes (2026-12-27)

- Repro (WSL Ubuntu-24.04, gcc 13.3.0), from repo root:
  `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -c src/common/*.c src/led/*.c`
  and the same with `-Wconversion` appended. Both exit 0, 0 warnings (see `compile.log`).
- Objects go to a temp dir outside the repo and are discarded; only sources are committed.
- Smoke result reported by driver-engineer came from a temporary harness under %TEMP% (not in repo);
  it will be formalized by test-engineer in S4 (`tests/host/**`). Harness source is intentionally not committed here.
- S3 exit "host-test log" status: compile log archived; formal per-case test results pending S4.
