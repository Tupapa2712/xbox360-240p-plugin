/*
 * sim_deep - deep simulation for the three items that were left "hardware only":
 *
 *   [A] Register-level round trip: encode 0x6000/0x6004/0x6008/0x6010 the way
 *       t240.c does, decode them like the Xenos CRTC does, and check that the
 *       CRT would see the intended timing (blanking, sync, line/frame rate).
 *   [B] EDRAM budget for the 1:1 backbuffer (640/1280/1920/2560 x 240/288),
 *       including the 1280x720 frontend overlay and the game texture.
 *   [C] 54 MHz PLL study: prove whether the captured ANA dumps are enough to
 *       derive the 54 MHz profile, and enumerate the candidate profiles.
 *
 * Build:
 *   cl /nologo /W3 /O2 tools\sim_deep.c src\sr_timing.c /Fe"build\sim_deep.exe"
 */

#include <stdio.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/* [A] CRTC register round trip                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    int    htotal, hactive;
    int    hblank_start, hblank_end;
    int    hsync_start, hsync_end;
    int    vhalflines, vactive;
    int    interlace;
    double pclk_mhz;
} mode_desc;

typedef struct {
    unsigned r6000, r6004, r6008, r6010, r6030, r6528;
} crtc_regs;

static void encode(const mode_desc *m, crtc_regs *r)
{
    r->r6000 = (unsigned)(m->htotal - 1);
    r->r6004 = ((unsigned)m->hblank_end << 16) | (unsigned)m->hblank_start;
    r->r6008 = ((unsigned)m->hsync_end << 16) | (unsigned)m->hsync_start;
    r->r6010 = (unsigned)(m->vhalflines - 1);
    r->r6030 = 1u;
    r->r6528 = 0u;
}

static void decode(const crtc_regs *r, mode_desc *m)
{
    m->htotal       = (int)(r->r6000 & 0xFFFF) + 1;
    m->hblank_start = (int)(r->r6004 & 0xFFFF);
    m->hblank_end   = (int)(r->r6004 >> 16);
    m->hsync_start  = (int)(r->r6008 & 0xFFFF);
    m->hsync_end    = (int)(r->r6008 >> 16);
    m->vhalflines   = (int)(r->r6010 & 0xFFFF) + 1;
    m->interlace    = (r->r6030 != 0);
}

static int g_fail = 0;

static void roundtrip(const char *name, const mode_desc *src)
{
    crtc_regs r;
    mode_desc d;
    double pclk, hfreq, vfreq, hs_us, fp_us, bp_us, active_pct;
    int ok;

    memset(&r, 0, sizeof(r));
    encode(src, &r);
    memset(&d, 0, sizeof(d));
    decode(&r, &d);

    pclk  = src->pclk_mhz * 1.0e6;
    hfreq = pclk / (double)d.htotal;
    /* Interlace generator: two fields per frame in half-lines. */
    vfreq = 2.0 * hfreq / (double)d.vhalflines;
    hs_us = (d.hsync_end - d.hsync_start) * 1.0e6 / pclk;
    fp_us = (d.hsync_start - d.hblank_start) * 1.0e6 / pclk;
    bp_us = (d.hblank_end - d.hsync_end) * 1.0e6 / pclk;
    active_pct = 100.0 * d.hblank_start / (double)d.htotal;

    ok = (d.htotal == src->htotal &&
          d.hblank_start == src->hactive &&
          d.hblank_end == src->htotal &&
          d.hsync_start >= d.hblank_start &&
          d.hsync_end <= d.hblank_end &&
          hs_us > 3.0 && hs_us < 6.0 &&
          fp_us > 0.4 && fp_us < 3.0 &&
          bp_us > 0.8 &&
          active_pct > 35.0 && active_pct < 90.0);

    printf("%-16s regs 6000=%04X 6004=%08X 6008=%08X 6010=%03X | "
           "Htot %4d blank %4d..%4d sync %4d..%4d | %.3f kHz %.3f Hz | "
           "act %4.1f%% hs %.2fus fp %.2fus bp %.2fus | %s\n",
           name, r.r6000, r.r6004, r.r6008, r.r6010,
           d.htotal, d.hblank_start, d.hblank_end, d.hsync_start, d.hsync_end,
           hfreq / 1000.0, vfreq, active_pct, hs_us, fp_us, bp_us,
           ok ? "CRT LOCK" : "NO LOCK");

    if (!ok) g_fail++;
}

static void test_register_roundtrip(void)
{
    static const mode_desc modes[] = {
        {  858,  640,  640,  858,  660,  723, 524, 240, 0, 13.50 }, /* legacy 240p   */
        {  858,  640,  640,  858,  660,  723, 525, 480, 1, 13.50 }, /* 480i reference */
        { 1716, 1280, 1280, 1716, 1320, 1446, 524, 240, 0, 27.00 }, /* 1280x240      */
        { 4720, 1920, 1920, 4720, 2010, 2356, 524, 240, 0, 74.25 }, /* 1920x240      */
        { 4720, 2560, 2560, 4720, 2670, 3016, 524, 240, 0, 74.25 }, /* 2560x240      */
        { 1728, 1280, 1280, 1728, 1320, 1446, 624, 288, 0, 27.00 }, /* 1280x288 PAL  */
        { 4752, 2560, 2560, 4752, 2670, 3016, 624, 288, 0, 74.25 }, /* 2560x288 PAL  */
        { 3432, 2560, 2560, 3432, 2640, 2900, 524, 240, 0, 54.00 }, /* 2560@54 theory */
    };
    int i;
    printf("=== [A] CRTC register round trip (t240 encoding -> CRT decode) ===\n");
    for (i = 0; i < (int)(sizeof(modes) / sizeof(modes[0])); i++) {
        roundtrip(modes[i].htotal == 3432 ? "2560@54 (theory)" : "mode", &modes[i]);
    }
}

/* ------------------------------------------------------------------ */
/* [B] EDRAM budget                                                   */
/* ------------------------------------------------------------------ */

#define EDRAM_BYTES (10u * 1024u * 1024u)

typedef struct {
    const char *name;
    int w, h;
} surface;

static unsigned surface_bytes(int w, int h, int bpp)
{
    unsigned bytes = (unsigned)w * (unsigned)h * (unsigned)(bpp / 8);
    /* Render targets live in EDRAM tiles; round up to 4 KiB. */
    return (bytes + 4095u) & ~4095u;
}

static void edram_case(const char *name, int bb_w, int bb_h, int rt_w, int rt_h)
{
    unsigned bb = surface_bytes(bb_w, bb_h, 32);
    unsigned overlay = surface_bytes(1280, 720, 32);
    unsigned game = surface_bytes(640, bb_h, 16);
    unsigned rt = (rt_w > 0) ? surface_bytes(rt_w, rt_h, 32) : 0;
    unsigned total = bb + overlay + game + rt;
    unsigned pct = (unsigned)(total * 100ull / EDRAM_BYTES);

    printf("%-34s bb %6u + overlay %6u + game %5u + rt %6u = %7u B  (%2u%% of 10 MiB)  %s\n",
           name, bb, overlay, game, rt, total, pct,
           total <= EDRAM_BYTES ? "FITS" : "OVER");
    if (total > EDRAM_BYTES) g_fail++;
}

static void test_edram(void)
{
    printf("\n=== [B] EDRAM budget (10 MiB, 4 KiB tile aligned) ===\n");
    edram_case("640x240  legacy (RT 640)", 640, 240, 640, 240);
    edram_case("1280x240 1:1 (no RT)", 1280, 240, 0, 0);
    edram_case("1920x240 1:1 (no RT)", 1920, 240, 0, 0);
    edram_case("2560x240 1:1 (no RT)", 2560, 240, 0, 0);
    edram_case("2560x240 legacy (bb 640 + RT 2560)", 640, 240, 2560, 240);
    edram_case("2560x288 1:1 PAL (no RT)", 2560, 288, 0, 0);
}

/* ------------------------------------------------------------------ */
/* [C] 54 MHz PLL study                                               */
/* ------------------------------------------------------------------ */

typedef struct {
    int clock_x100;
    unsigned d0, d1, d2, d3, d4;
} ana_dump;

static void test_pll_study(void)
{
    static const ana_dump dumps[] = {
        /* TV modes */
        { 1350, 0x00055A9Du, 0x001F4A9Fu, 0x002CFE1Fu, 0x09832017u, 0x0990E00Eu },
        { 2700, 0x00055A9Du, 0x001F4A9Fu, 0x002CFE1Fu, 0x00205218u, 0x00115A17u },
        { 7425, 0x00069B18u, 0x00069B18u, 0x002CFE1Fu, 0x09832017u, 0x0990E00Eu },
        /* VGA modes from the same hardware dumps: d3/d4 are shared by every
         * VGA mode, so they encode the output path, not the pixel clock. */
        { 2517, 0x000562DEu, 0x001162DEu, 0x002CFE1Fu, 0x00205218u, 0x00115A17u },
        { 6500, 0x000551D4u, 0x000551D4u, 0x002CFE1Fu, 0x00205218u, 0x00115A17u },
        { 7950, 0x000582D8u, 0x000582D8u, 0x002CFE1Fu, 0x00205218u, 0x00115A17u },
    };
    int i;

    printf("\n=== [C] 54 MHz PLL study ===\n");
    printf("Captured ANA profiles (d0..d4):\n");
    for (i = 0; i < (int)(sizeof(dumps) / sizeof(dumps[0])); i++) {
        printf("  %7.2f MHz: %08X %08X %08X %08X %08X\n",
               dumps[i].clock_x100 / 100.0,
               dumps[i].d0, dumps[i].d1, dumps[i].d2, dumps[i].d3, dumps[i].d4);
    }

    printf("\nAnalysis:\n");
    printf("  All VGA modes share d3/d4 = 00205218/00115A17.\n");
    printf("  All TV modes  share d3/d4 = 09832017/0990E00E.\n");
    printf("  => d3/d4 select the output path (VGA vs TV), not the clock.\n");
    printf("  13.50 and 27.00 share d0/d1 => d0/d1 is the DVE clock, and 13.5\n");
    printf("  is produced by 2x pixel repetition on a 27 MHz DVE clock.\n");
    printf("  d0/d1 is not linear (27 -> 00055A9D, 74.25 -> 00069B18), so the\n");
    printf("  54 MHz profile cannot be interpolated from the captured dumps.\n");

    /* What a 54 MHz mode would need, independent of the PLL bytes. */
    {
        double hfreq = 54.0e6 / 3432.0;
        double vfreq = 2.0 * hfreq / 524.0;
        printf("\n54 MHz mode targets (if the profile existed):\n");
        printf("  H total 3432 -> %.3f kHz, %.3f Hz, active %.1f%%\n",
               hfreq / 1000.0, vfreq, 100.0 * 2560.0 / 3432.0);
        printf("  2560x240 would then be geometrically ideal (74.6%%).\n");
    }

    printf("\nCandidate profiles to test with ONE hardware dump of any 54 MHz mode:\n");
    printf("  A) keep 27 MHz d0/d1, change divider pair (most likely: 54 = 2x27)\n");
    printf("  B) scale 74.25 d0/d1 by 54/74.25 (only if the PLL is linear)\n");
    printf("  C) full 0xD0..0xD7 block from the dump (safest)\n");
    printf("Current fallback keeps 74.25 MHz (54.2%% active), which fits the CRT.\n");
}

int main(void)
{
    printf("=== 240p Dream deep simulation ===\n\n");
    test_register_roundtrip();
    test_edram();
    test_pll_study();
    printf("\n---------------------------------------------\n");
    printf("DEEP SIM %s (failures=%d)\n", g_fail == 0 ? "OK" : "FAIL", g_fail);
    printf("---------------------------------------------\n");
    return g_fail == 0 ? 0 : 1;
}
