#pragma once
#include <citro2d.h>

#define ACCOUNTS_CANCEL (-1)
#define ACCOUNTS_ADD    (-2)

/* Modal list. Returns a slot to switch to, or one of the values above. */
int screen_accounts_run(C3D_RenderTarget *bottom, C2D_TextBuf buf);
