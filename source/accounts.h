#pragma once
#include <stdbool.h>

/* creds.cfg stays the live account (auth code is unchanged). Every account
 * also has a slot in /spotify/accounts, refreshed before leaving it so that a
 * rotated token is never lost. Call these only while the worker is stopped. */
#define ACCOUNTS_MAX 100

void accounts_init(void);
void accounts_fetch_name(void); /* needs network */
void accounts_save_active(void);
void accounts_adopt_new(void);  /* creds.cfg now holds a new account */
bool accounts_switch(int slot);
void accounts_remove(int slot);
int  accounts_list(int *slots, int max);
int  accounts_active(void);
void accounts_name(int slot, char *out, int outlen);
