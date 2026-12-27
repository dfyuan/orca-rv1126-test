#include "aud_types.h"

/* Built-in gain map table (WP-S3-AUD-02, design.md §4.3/§4.6).
 *
 * Intentionally empty: gain range/step values (dB -> codec register step) are
 * UNK-AUD-05 (unknowns.md). A row may only be added once a sourced codec
 * datasheet gives it, and every row must carry:
 *   codec  - the codec assumption (ADR-06): rk809_codec example
 *            K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:793 or es8311 example
 *            K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:266; selection
 *            UNK-AUD-04, so no row can be attributed yet;
 *   source - the datasheet page (or UNK id) the row came from.
 * Until then lookup reports AUD_ERR_NOT_CONFIGURED; nothing is guessed here. */

const aud_gain_entry_t *const aud_gain_default_entries = NULL;
const size_t aud_gain_default_count = 0;
