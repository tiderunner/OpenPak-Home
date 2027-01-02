/*
 * OpenPak HOME rescue payload.
 * "Disable design" moves the app's files into a backup the app can load again.
 * "Icon modules off" keeps sys-icon, sys-tweak and sys-ticon from starting.
 *
 * Start-up and payload launching follow hekate's bootloader/main.c:
 * Copyright (c) 2018 naehrwert, Copyright (c) 2018-2026 CTCaer
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */
#include <string.h>
#include <bdk.h>
#include <libs/compr/lz.h>
#include "art.h"
#include "disable.h"

extern void pivot_stack(u32 stack_top);

// Same addresses hekate uses to start another payload.
#define RELOC_META_OFF      0x7C
#define PATCHED_RELOC_SZ    0x94
#define PATCHED_RELOC_STACK 0x40007000
#define PATCHED_RELOC_ENTRY 0x40010000
#define EXT_PAYLOAD_ADDR    0xC0000000
#define RCM_PAYLOAD_ADDR    (EXT_PAYLOAD_ADDR + ALIGN(PATCHED_RELOC_SZ, 0x10))

#define SCREEN_W 1280
#define SCREEN_H 720
#define CARD     280
#define IDLE_MS  180000 // Power off after three minutes without a button.

enum { ITEM_DISABLE, ITEM_ICONS, ITEM_HEKATE, ITEM_OFF, ITEM_COUNT };
static const u16 card_x[ITEM_COUNT] = {26, 342, 658, 974};
static const u16 card_y = 230;

static u32 *fb;
static u32 background;

// The panel is portrait (720x1280), the console is held in landscape.
static inline void px(u32 x, u32 y, u32 color) { fb[(SCREEN_W - 1 - x) * SCREEN_H + y] = color; }

static u8 *pixels; // Room for one unpacked picture.

static void image(const u8 *lz, u32 len, const u32 *pal, u32 w, u32 h, u32 x0, u32 y0)
{
	LZ_Uncompress(lz, pixels, len);
	for (u32 y = 0; y < h; y++)
		for (u32 x = 0; x < w; x++)
			px(x0 + x, y0 + y, pal[pixels[y * w + x]]);
}

#define IMAGE(name, constant, x, y) image(name##_lz, sizeof(name##_lz), name##_pal, constant##_W, constant##_H, x, y)

// Six colour steps around the wheel, without floating point.
static u32 wheel(u32 pos)
{
	u32 p = (pos % 560) * 6, step = p / 560, f = (p % 560) * 178 / 560;
	u32 lo = 77, up = lo + f, down = 255 - f;
	switch (step)
	{
	case 0:  return 0xFF000000 | (255 << 16) | (up << 8) | lo;
	case 1:  return 0xFF000000 | (down << 16) | (255 << 8) | lo;
	case 2:  return 0xFF000000 | (lo << 16) | (255 << 8) | up;
	case 3:  return 0xFF000000 | (lo << 16) | (down << 8) | 255;
	case 4:  return 0xFF000000 | (up << 16) | (lo << 8) | 255;
	default: return 0xFF000000 | (255 << 16) | (lo << 8) | down;
	}
}

// Ring around a card; on = false paints it back to the background.
static void ring(u32 item, bool on)
{
	for (u32 o = 5; o < 11; o++)
	{
		u32 x0 = card_x[item] - o, y0 = card_y - o, side = CARD - 1 + 2 * o;
		for (u32 k = 0; k <= side; k++)
		{
			u32 bg = background;
			px(x0 + k, y0,        on ? wheel(k) : bg);
			px(x0 + k, y0 + side, on ? wheel(k + side) : bg);
			px(x0,        y0 + k, on ? wheel(k) : bg);
			px(x0 + side, y0 + k, on ? wheel(side + k) : bg);
		}
	}
}

static void draw_menu(u32 sel)
{
	IMAGE(main_screen, MAIN_SCREEN, 0, 0);
	background = main_screen_pal[pixels[0]];
	ring(sel, true);
}

// Wait for all buttons to be let go, then for the next press. 0 after IDLE_MS.
static u8 next_press(void)
{
	while (btn_read())
		msleep(10);

	u32 start = get_tmr_ms();
	while (get_tmr_ms() - start < IDLE_MS)
	{
		u8 btn = btn_read();
		if (btn)
		{
			msleep(30);
			return btn;
		}
		msleep(10);
	}

	return 0;
}

static void power_off(void)
{
	sd_end();
	power_set_state(POWER_OFF_RESET);
}

// Start hekate again. Only returns if that was not possible.
static void back_to_hekate(void)
{
	u32 size = 0;
	if (sd_mount())
		return;

	void *buf = sd_file_read("bootloader/update.bin", &size);
	if (!buf)
		return;
	if (size > 0x30000)
	{
		free(buf);
		return;
	}
	sd_end();

	memcpy((void *)RCM_PAYLOAD_ADDR, buf, size);

	memcpy((u8 *)EXT_PAYLOAD_ADDR, (u8 *)IPL_LOAD_ADDR, PATCHED_RELOC_SZ);
	volatile reloc_meta_t *relocator = (reloc_meta_t *)(EXT_PAYLOAD_ADDR + RELOC_META_OFF);
	relocator->start = PATCHED_RELOC_ENTRY - ALIGN(PATCHED_RELOC_SZ, 0x10);
	relocator->stack = PATCHED_RELOC_STACK;
	relocator->end   = PATCHED_RELOC_ENTRY + ALIGN(size, 0x10);
	relocator->ep    = PATCHED_RELOC_ENTRY;

	hw_deinit(false);

	void (*payload)() = (void *)EXT_PAYLOAD_ADDR;
	(*payload)();
}

#define SHOW(name, constant) IMAGE(name, constant, (SCREEN_W - constant##_W) / 2, 220)

static u8 wait_button(void)
{
	u8 btn = next_press();
	if (!btn)
		power_off();

	return btn;
}

// After the result is on the screen: back to hekate if it worked, else wait for power.
static void finish(off_result_t res)
{
	if (res == OFF_DONE)
	{
		// Only returns if that was not possible.
		msleep(3000);
		back_to_hekate();
		SHOW(dlg_nohekate, DLG_NOHEKATE);
	}
	else if (res == OFF_FAILED)
		SHOW(dlg_failed, DLG_FAILED);

	while (!(wait_button() & BTN_POWER))
		;
}

// Ask, then move the files. Power says yes, a volume button says no.
static void disable_design(void)
{
	SHOW(dlg_ask, DLG_ASK);
	if (!(wait_button() & BTN_POWER))
		return;

	char now[32];
	rtc_time_t time;
	max77620_rtc_prep_read();
	msleep(20);
	max77620_rtc_get_time(&time);
	s_printf(now, "%04d%02d%02d-%02d%02d%02d", time.year, time.month, time.day, time.hour, time.min, time.sec);

	SHOW(dlg_work, DLG_WORK);
	off_result_t res = sd_mount() ? OFF_FAILED : design_off(now);
	sd_end(); // Write everything out before the power can be cut.

	if (res == OFF_DONE)
		SHOW(dlg_done, DLG_DONE);
	else if (res == OFF_NOTHING)
		SHOW(dlg_nothing, DLG_NOTHING);
	finish(res);
}

// Ask, then keep the icon modules from starting.
static void disable_icons(void)
{
	SHOW(dlg_icons_ask, DLG_ICONS_ASK);
	if (!(wait_button() & BTN_POWER))
		return;

	SHOW(dlg_work, DLG_WORK);
	off_result_t res = sd_mount() ? OFF_FAILED : icon_modules_off();
	sd_end(); // Write everything out before the power can be cut.

	if (res == OFF_DONE)
		SHOW(dlg_icons_done, DLG_ICONS_DONE);
	else if (res == OFF_NOTHING)
		SHOW(dlg_icons_nothing, DLG_ICONS_NOTHING);
	finish(res);
}

void ipl_main()
{
	hw_init();
	pivot_stack(IPL_LOAD_ADDR);
	heap_init((void *)IPL_HEAP_START);

	display_init();
	bpmp_clk_rate_set(BPMP_CLK_DEFAULT_BOOST);
	sd_mount();

	fb = display_init_window_a_pitch();
	gfx_init_ctxt(fb, SCREEN_H, SCREEN_W, SCREEN_H);
	gfx_con_init();

	pixels = malloc(SCREEN_W * SCREEN_H);

	u32 sel = ITEM_DISABLE;
	draw_menu(sel);

	display_backlight_pwm_init();
	display_backlight_brightness(100, 1000);

	while (true)
	{
		u8 btn = next_press();

		if (!btn)
			power_off();

		if (btn & (BTN_VOL_UP | BTN_VOL_DOWN))
		{
			ring(sel, false);
			sel = (sel + ((btn & BTN_VOL_UP) ? 1 : ITEM_COUNT - 1)) % ITEM_COUNT;
			ring(sel, true);
		}
		else if (btn & BTN_POWER)
		{
			if (sel == ITEM_OFF)
				power_off();

			if (sel == ITEM_HEKATE)
			{
				back_to_hekate();
				SHOW(dlg_nohekate, DLG_NOHEKATE);
				while (!(wait_button() & BTN_POWER))
					;
			}
			else if (sel == ITEM_ICONS)
				disable_icons();
			else
				disable_design();

			draw_menu(sel);
		}
	}
}
