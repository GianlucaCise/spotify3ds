#include "lyrics_sync.h"

#include <stdio.h>

#define SYNC_PATH "sdmc:/spotify/lyrics_sync.cfg"
#define SYNC_STEP 100
#define SYNC_MAX  10000

static int s_offset_ms;

static void set_offset(int value)
{
	if (value < -SYNC_MAX || value > SYNC_MAX)
		return;
	s_offset_ms = value;

	FILE *f = fopen(SYNC_PATH, "w");
	if (f) {
		fprintf(f, "%d\n", value);
		fclose(f);
	}
}

void lyrics_sync_load(void)
{
	FILE *f = fopen(SYNC_PATH, "r");
	int value = 0;

	if (!f)
		return;
	if (fscanf(f, "%d", &value) == 1 && value >= -SYNC_MAX &&
	    value <= SYNC_MAX)
		s_offset_ms = value;
	fclose(f);
}

void lyrics_sync_adjust(int steps)
{
	set_offset(s_offset_ms + steps * SYNC_STEP);
}

void lyrics_sync_reset(void)
{
	set_offset(0);
}

int lyrics_sync_offset(void)
{
	return s_offset_ms;
}

uint32_t lyrics_sync_position(long progress_ms)
{
	const long position = progress_ms + s_offset_ms;
	return position > 0 ? (uint32_t)position : 0;
}

long lyrics_sync_seek_target(uint32_t line_ms)
{
	const long target = (long)line_ms - s_offset_ms;
	return target > 0 ? target : 0;
}
