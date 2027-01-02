/*
 * Moves every file the app installed (listed in switch/OpenPak-Home/rescue.txt) from
 * atmosphere/contents into a new backup, which the app can load again. Nothing is deleted
 * except title flags that have nothing left to do and folders left empty.
 * GPL-2.0, like the rest of the payload.
 */
#include <string.h>
#include <libs/fatfs/ff.h>
#include <mem/heap.h>
#include <utils/sprintf.h>
#include "disable.h"

#define APP      "switch/OpenPak-Home"
#define CONTENTS "atmosphere/contents"
#define UH       "switch/.packages/OpenPak HOME"
#define PATH_LEN 512
#define LIST_MAX 0x40000

static int exists(const char *path)
{
	FILINFO fno;
	return f_stat(path, &fno) == FR_OK;
}

static void make_parents(const char *path)
{
	char dir[PATH_LEN];
	strcpy(dir, path);
	for (char *p = strchr(dir, '/'); p; p = strchr(p + 1, '/'))
	{
		*p = 0;
		f_mkdir(dir);
		*p = '/';
	}
}

static int write_file(const char *path, const char *text)
{
	FIL f;
	UINT done = 0;
	if (f_open(&f, path, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
		return 0;
	int ok = f_write(&f, text, strlen(text), &done) == FR_OK && done == strlen(text);
	return f_close(&f) == FR_OK && ok;
}

// The newest backup name, so that the new one sorts after it even if the clock is behind.
static void backup_name(const char *now, char *out)
{
	DIR dir;
	FILINFO fno;
	char newest[32] = "";

	if (f_opendir(&dir, APP "/backups") == FR_OK)
	{
		while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0])
			if (strlen(fno.fname) == 15 && fno.fname[8] == '-' && strcmp(fno.fname, newest) > 0)
				strcpy(newest, fno.fname);
		f_closedir(&dir);
	}

	strcpy(out, now);
	if (strcmp(now, newest) <= 0)
	{
		strcpy(out, newest);
		for (int i = 14; i > 8; i--) // Count the time up by one.
		{
			if (out[i] < '9')
			{
				out[i]++;
				break;
			}
			out[i] = '0';
		}
	}
}

// Whether the folder holds a file anywhere below it.
static int has_files(char *path, u32 depth)
{
	DIR dir;
	FILINFO fno;
	int any = 0;
	u32 len = strlen(path);

	if (f_opendir(&dir, path) != FR_OK)
		return 0;
	while (!any && f_readdir(&dir, &fno) == FR_OK && fno.fname[0])
	{
		if (!(fno.fattrib & AM_DIR))
			any = 1;
		else if (depth < 8 && len + strlen(fno.fname) + 2 < PATH_LEN)
		{
			path[len] = '/';
			strcpy(path + len + 1, fno.fname);
			any = has_files(path, depth + 1);
			path[len] = 0;
		}
	}
	f_closedir(&dir);

	return any;
}

// Remove the folders above a moved file as long as they are empty.
static void prune(const char *file)
{
	char dir[PATH_LEN];
	strcpy(dir, file);
	for (char *p = strrchr(dir, '/'); p && (u32)(p - dir) > strlen(CONTENTS); p = strrchr(dir, '/'))
	{
		*p = 0;
		if (f_unlink(dir) != FR_OK) // Fails while something is in it.
			break;
	}
}

// A title's fsmitm.flag goes when no file is left in its romfs folder.
static void drop_flag(const char *rel, const char *backup)
{
	char flag[PATH_LEN], saved[PATH_LEN], romfs[PATH_LEN];
	char tid[17];

	memcpy(tid, rel, 16);
	tid[16] = 0;
	s_printf(flag, CONTENTS "/%s/fsmitm.flag", tid);
	s_printf(romfs, CONTENTS "/%s/romfs", tid);
	if (!exists(flag) || has_files(romfs, 0))
		return;

	s_printf(saved, APP "/backups/%s/" CONTENTS "/%s/fsmitm.flag", backup, tid);
	make_parents(saved);
	if (write_file(saved, ""))
	{
		f_unlink(flag);
		prune(flag);
	}
}

// A listed path: "<16 hex digits>/...", staying inside its title.
static int usable(const char *rel)
{
	return strlen(rel) > 17 && strlen(rel) < 200 && rel[16] == '/' && !strstr(rel, "..");
}

off_result_t design_off(const char *now)
{
	FIL f;
	UINT got = 0;
	char name[32], src[PATH_LEN], dst[PATH_LEN], system[64] = "";
	u32 moved = 0, failed = 0;

	if (f_open(&f, APP "/rescue.txt", FA_READ) != FR_OK)
		return OFF_NOTHING;
	u32 size = f_size(&f);
	if (!size || size > LIST_MAX)
	{
		f_close(&f);
		return OFF_NOTHING;
	}
	char *list = malloc(size + 1);
	int read_ok = f_read(&f, list, size, &got) == FR_OK && got == size;
	f_close(&f);
	if (!read_ok)
	{
		free(list);
		return OFF_FAILED;
	}
	list[size] = 0;

	backup_name(now, name);

	for (char *line = list, *next; line; line = next)
	{
		next = strchr(line, '\n');
		if (next)
			*next++ = 0;

		if (!strncmp(line, "system ", 7) && strlen(line) < sizeof(system) - 2)
			strcpy(system, line);
		if (!usable(line))
			continue;

		s_printf(src, CONTENTS "/%s", line);
		if (!exists(src))
			continue;
		s_printf(dst, APP "/backups/%s/" CONTENTS "/%s", name, line);
		make_parents(dst);
		if (f_rename(src, dst) == FR_OK)
		{
			moved++;
			prune(src);
			drop_flag(line, name);
		}
		else
			failed++;
	}
	free(list);

	if (moved)
	{
		if (system[0])
		{
			strcat(system, "\n");
			s_printf(dst, APP "/backups/%s/info.txt", name);
			write_file(dst, system);
		}
		// The Ultrahand package still holds a copy that "Turn design on" would bring back.
		if (exists(UH))
		{
			s_printf(dst, APP "/backups/%s/ultrahand-package", name);
			f_rename(UH, dst);
		}
		if (!failed)
			f_unlink(APP "/installed.txt");
	}

	if (failed)
		return OFF_FAILED;

	return moved ? OFF_DONE : OFF_NOTHING;
}

off_result_t icon_modules_off(void)
{
	static const char *const tids[] = {
		"00FF69636F6EFF00", // sys-icon
		"00FF747765616BFF", // sys-tweak, sys-ticon
	};
	char flag[PATH_LEN];
	u32 off = 0, failed = 0;

	for (u32 i = 0; i < sizeof(tids) / sizeof(tids[0]); i++)
	{
		s_printf(flag, CONTENTS "/%s/flags/boot2.flag", tids[i]);
		if (!exists(flag))
			continue;
		if (f_unlink(flag) == FR_OK)
			off++;
		else
			failed++;
	}

	if (failed)
		return OFF_FAILED;

	return off ? OFF_DONE : OFF_NOTHING;
}
