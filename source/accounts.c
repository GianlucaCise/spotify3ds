#include "accounts.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "net/http.h"
#include "spotify/auth.h"
#include "spotify/json.h"

#define ROOT  "sdmc:/spotify/"
#define DIRP  ROOT "accounts"
#define CREDS ROOT "creds.cfg"

static void slot_path(char *out, size_t n, int slot, const char *ext)
{
	snprintf(out, n, DIRP "/%d.%s", slot, ext);
}

static bool exists(const char *path)
{
	FILE *f = fopen(path, "r");
	if (f)
		fclose(f);
	return f != NULL;
}

static bool copy_file(const char *from, const char *to)
{
	char tmp[96], buf[1024];
	snprintf(tmp, sizeof tmp, "%s.tmp", to);
	FILE *in = fopen(from, "rb");
	FILE *out = in ? fopen(tmp, "wb") : NULL;
	bool ok = out != NULL;
	size_t n;
	while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0)
		ok = fwrite(buf, 1, n, out) == n;
	if (out && fclose(out) != 0)
		ok = false;
	if (in)
		fclose(in);
	if (ok) {
		remove(to);
		ok = rename(tmp, to) == 0;
	}
	return ok;
}

static void set_active(int slot)
{
	FILE *f = fopen(DIRP "/active", "w");
	if (f) {
		fprintf(f, "%d\n", slot);
		fclose(f);
	}
}

int accounts_active(void)
{
	int slot = 0;
	FILE *f = fopen(DIRP "/active", "r");
	if (f) {
		if (fscanf(f, "%d", &slot) != 1)
			slot = 0;
		fclose(f);
	}
	return slot;
}

int accounts_list(int *slots, int max)
{
	int count = 0;
	char path[64];
	for (int i = 0; i < ACCOUNTS_MAX && count < max; i++) {
		slot_path(path, sizeof path, i, "cfg");
		if (exists(path))
			slots[count++] = i;
	}
	return count;
}

void accounts_save_active(void)
{
	char path[64];
	slot_path(path, sizeof path, accounts_active(), "cfg");
	copy_file(CREDS, path);
}

void accounts_init(void)
{
	mkdir(DIRP, 0777);
	if (exists(CREDS)) {
		accounts_save_active();
		set_active(accounts_active());
	}
}

void accounts_adopt_new(void)
{
	char path[64];
	for (int i = 0; i < ACCOUNTS_MAX; i++) {
		slot_path(path, sizeof path, i, "cfg");
		if (exists(path))
			continue;
		if (copy_file(CREDS, path))
			set_active(i);
		return;
	}
}

/* Search history and indexes belong to whoever made them. */
static void clear_private_cache(void)
{
	remove(ROOT "searches-library.txt");
	remove(ROOT "searches-tracks.txt");
	DIR *d = opendir(ROOT "searchidx");
	if (!d)
		return;
	struct dirent *e;
	char path[320];
	while ((e = readdir(d)) != NULL) {
		snprintf(path, sizeof path, ROOT "searchidx/%s", e->d_name);
		remove(path);
	}
	closedir(d);
}

bool accounts_switch(int slot)
{
	char path[64];
	accounts_save_active();
	slot_path(path, sizeof path, slot, "cfg");
	if (!copy_file(path, CREDS))
		return false;
	set_active(slot);
	clear_private_cache();
	return true;
}

void accounts_remove(int slot)
{
	char path[64];
	if (slot == accounts_active())
		return;
	slot_path(path, sizeof path, slot, "cfg");
	remove(path);
	slot_path(path, sizeof path, slot, "name");
	remove(path);
}

void accounts_name(int slot, char *out, int outlen)
{
	char path[64];
	slot_path(path, sizeof path, slot, "name");
	FILE *f = fopen(path, "r");
	if (!f || !fgets(out, outlen, f))
		snprintf(out, outlen, "Account %d", slot + 1);
	else
		out[strcspn(out, "\r\n")] = '\0';
	if (f)
		fclose(f);
}

void accounts_fetch_name(void)
{
	char path[64], err[96] = "";
	slot_path(path, sizeof path, accounts_active(), "name");
	if (exists(path) || !auth_load(err, sizeof err))
		return;
	const char *token = auth_token(err, sizeof err);
	http_response r;
	if (!token || !http_request("api.spotify.com", "GET", "/v1/me", token,
	                            NULL, NULL, &r, err, sizeof err))
		return;
	if (r.status == 200) {
		json_doc *d = json_doc_parse((const char *)r.body, r.body_len, NULL);
		char *name = NULL;
		size_t n = 0;
		if (d && json_doc_str_alloc(d, "display_name", 63, &name, &n) ==
		             JSON_ALLOC_OK) {
			FILE *f = fopen(path, "w");
			if (f) {
				fprintf(f, "%s\n", name);
				fclose(f);
			}
			free(name);
		}
		json_doc_free(d);
	}
	http_free(&r);
}
