#pragma once

#include <stdint.h>

/* User-adjustable timing offset for synchronised lyrics, shared by every
 * track and by both lyrics screens. Positive values show lyrics earlier. */

void lyrics_sync_load(void);
void lyrics_sync_adjust(int steps); /* one step is 100 ms */
void lyrics_sync_reset(void);
int  lyrics_sync_offset(void);

/* Playback position to use when picking the highlighted line. */
uint32_t lyrics_sync_position(long progress_ms);
/* Where to seek when the line stamped line_ms is tapped. */
long lyrics_sync_seek_target(uint32_t line_ms);
