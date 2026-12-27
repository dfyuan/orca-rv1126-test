# S4 host unit-test evidence (2026-12-27)

- Environment: WSL Ubuntu 24.04.5 LTS, gcc 13.3.0 (`cc` -> gcc 13.3.0), C11 + pthread.
- Entry: `cd tests/host && make clean && make run` (`run.sh` wraps `make run`).
- Result: `TOTAL: 42 UTs, passed=42 failed=0 assertions=2716`, make run exit=0.
- Includes UT-IMU-04 high-water clamp fix (`src/imu/imu_queue.c`) and AUD lock-free `_Static_assert` (`src/audio/aud_types.h`).
- Source full compile: round 1 `-Wall -Wextra -Wpedantic -Werror` exit=0, 44 objects, 0 warnings; round 2 adds `-Wconversion` exit=0, 44 objects, 0 warnings.
- sha256 of tests/host sources and the two changed src files are listed in `run.log` section 4.
- NOT RUN / not covered here: dtc/DTB compile, board-level bring-up, image build, OTA. No hardware results claimed.
- `tests/host/build/` is a generated artifact (gitignored) and is not committed.
