#include "screen_accounts.h"

#include <3ds.h>
#include <stdio.h>

#include "../accounts.h"
#include "ui.h"

#define ROWS 4
#define ROW_H 40.0f
#define TOP 36.0f

static void row(C2D_TextBuf buf, float y, const char *text, bool selected,
                u32 color)
{
	if (selected)
		C2D_DrawRectSolid(8.0f, y + 2.0f, 0.0f, 304.0f, ROW_H - 4.0f,
		                  C2D_Color32(0x40, 0x40, 0x40, 0xFF));
	ui_text(buf, text, 18.0f, ui_baseline(y + 12.0f, TY_ROW_NAME),
	        TY_ROW_NAME, 284.0f, color);
}

int screen_accounts_run(C3D_RenderTarget *bottom, C2D_TextBuf buf)
{
	int slots[ACCOUNTS_MAX];
	int count = accounts_list(slots, ACCOUNTS_MAX);
	int sel = 0;
	bool confirm = false;

	while (aptMainLoop()) {
		hidScanInput();
		const u32 down = hidKeysDown();
		const int active = accounts_active();
		const int first = sel >= ROWS ? sel - ROWS + 1 : 0;
		int chosen = -1;

		if (down & KEY_TOUCH) {
			touchPosition t;
			hidTouchRead(&t);
			if (t.py < TOP && t.px < 60)
				return ACCOUNTS_CANCEL;
			const int r = t.py >= TOP ? (int)((t.py - TOP) / ROW_H) : ROWS;
			if (r < ROWS && first + r <= count)
				chosen = sel = first + r;
		}
		if (down & (KEY_DDOWN | KEY_CPAD_DOWN))
			sel = sel < count ? sel + 1 : 0, confirm = false;
		if (down & (KEY_DUP | KEY_CPAD_UP))
			sel = sel > 0 ? sel - 1 : count, confirm = false;
		if (down & KEY_A)
			chosen = sel;
		if (down & KEY_B)
			return ACCOUNTS_CANCEL;
		if ((down & KEY_X) && sel < count && slots[sel] != active) {
			if (confirm) {
				accounts_remove(slots[sel]);
				count = accounts_list(slots, ACCOUNTS_MAX);
				sel = 0;
			}
			confirm = !confirm;
		}
		if (chosen == count)
			return ACCOUNTS_ADD;
		if (chosen >= 0)
			return slots[chosen] == active ? ACCOUNTS_CANCEL : slots[chosen];

		C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
		C2D_TextBufClear(buf);
		C2D_TargetClear(bottom, C2D_Color32(0x12, 0x12, 0x12, 0xFF));
		C2D_SceneBegin(bottom);
		ui_text(buf, "< BACK", 12.0f, ui_baseline(12.0f, TY_MICRO),
		        TY_MICRO, 60.0f, C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF));
		ui_text(buf, confirm ? "Press X again to remove" : "X: remove",
		        150.0f, ui_baseline(12.0f, TY_MICRO), TY_MICRO, 165.0f,
		        confirm ? C2D_Color32(0x1D, 0xB9, 0x54, 0xFF) : C2D_Color32(0xA0, 0xA0, 0xA0, 0xFF));
		const int start = sel >= ROWS ? sel - ROWS + 1 : 0;
		for (int r = 0; r < ROWS && start + r <= count; r++) {
			const int i = start + r;
			char name[80] = "+ Add account";
			if (i < count)
				accounts_name(slots[i], name, sizeof name);
			row(buf, TOP + r * ROW_H, name, i == sel,
			    i < count && slots[i] == active ? C2D_Color32(0x1D, 0xB9, 0x54, 0xFF) : C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF));
		}
		C3D_FrameEnd(0);
	}
	return ACCOUNTS_CANCEL;
}
