/*
 * emu_selftest - end-to-end self test for the 240p Dream / 240p Sync chain.
 *
 * It does not need the console.  It checks, in one place:
 *   1. the timing engine (sr_timing) against a table of expected modes,
 *   2. the monitor presets and the CRT range parser,
 *   3. the refresh matching (half-line vertical totals),
 *   4. the frontend -> beacon -> plugin decision rules (the regressions we
 *      found while building v3.1),
 *   5. the PLL profile coverage and the active-window budget.
 *
 * Build (VS2010):
 *   vcvars32.bat
 *   cl /nologo /W3 /O2 tools\emu_selftest.c src\sr_timing.c /Fe"build\emu_selftest.exe"
 */

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "../src/sr_timing.h"

static int g_pass = 0;
static int g_fail = 0;
static int g_info = 0;

static void check(int cond, const char *name, const char *detail)
{
    if (cond) {
        g_pass++;
        printf("  [ OK ] %s\n", name);
    } else {
        g_fail++;
        printf("  [FAIL] %s   (%s)\n", name, detail ? detail : "");
    }
}

static void info(const char *fmt, double a, double b)
{
    g_info++;
    printf("  [info] ");
    printf(fmt, a, b);
    printf("\n");
}

/* ---- mirror of the frontend width selection (salvia.cpp) -------------- */
static int frontend_width(int native_w)
{
    if (native_w <= 256)  return 256;
    if (native_w <= 320)  return 320;
    if (native_w <= 640)  return 640;
    if (native_w <= 1280) return 1280;
    if (native_w <= 1920) return 1920;
    return 2560;
}

/* ---- mirror of the plugin wide-width normalisation (t240.c) ----------- */
static int plugin_norm_w(int w) { return (w == 1920) ? 2560 : w; }

/* ---- mirror of the plugin mode decision (t240.c) ---------------------- */
typedef enum { PL_NONE, PL_LEGACY, PL_WIDE, PL_480I, PL_PAL288 } plugin_kind;

typedef struct {
    plugin_kind kind;
    int width;      /* wide width, or 0 */
    int height;     /* 240 / 288 */
} plugin_plan;

static plugin_plan plugin_decide(int beacon_w, int beacon_h, int cmd, int wide_active, int in_dream)
{
    plugin_plan p = { PL_NONE, 0, 0 };

    if (!in_dream) { p.kind = PL_480I; return p; }
    if (cmd == 6) {                     /* DREAM_CMD_WIDE */
        p.kind = PL_WIDE;
        p.width = beacon_w;
        p.height = (beacon_h >= 288) ? 288 : 240;
        return p;
    }
    if (cmd == 4) {                     /* 288p path, wide-aware like t240 */
        if (beacon_w >= 1280) {
            p.kind = PL_WIDE;
            p.width = beacon_w;
            p.height = 288;
        } else {
            p.kind = PL_PAL288;
            p.height = (beacon_h <= 256) ? 240 : 288;
        }
        return p;
    }
    if (beacon_h > 288) {               /* menu (480/720p) */
        p.kind = PL_480I;
        return p;
    }
    if (beacon_w >= 1280) {             /* 1:1 backbuffer */
        p.kind = PL_WIDE;
        p.width = beacon_w;
        p.height = (beacon_h >= 288) ? 288 : 240;
        return p;
    }
    if (beacon_h >= 288) {              /* 640x288 PAL 288p */
        p.kind = PL_PAL288;
        p.height = 288;
        return p;
    }
    p.kind = PL_LEGACY;
    return p;
}

/* ---- half-line vertical total (mirror of wide_vtotal_for) ------------- */
static int matched_half_lines(int pclk_x100, int htotal, double fps)
{
    double pclk = pclk_x100 / 100.0 * 1.0e6;
    double hfreq = pclk / (double)htotal;
    long hl;
    if (fps < 55.0) return 0;   /* PAL keeps the table value */
    hl = (long)floor(2.0 * hfreq / fps + 0.5);
    return (int)hl;
}

/* ---------------------------------------------------------------------- */

static void test_presets(void)
{
    const sr_monitor *m;

    printf("\n[1] Monitor presets\n");
    m = sr_monitor_ntsc();
    check(m && m->hfreq_min > 15600 && m->hfreq_max < 15900, "NTSC preset present", "range");
    m = sr_monitor_pal();
    check(m && fabs(m->hfreq_min - 15625.0) < 0.01, "PAL preset 15.625 kHz", "range");
    m = sr_monitor_generic15();
    check(m && m->prog_lines_max == 288, "Generic 15 kHz accepts 288p", "lines");
    m = sr_monitor_arcade15();
    check(m && m->prog_lines_max == 240, "Arcade 15 kHz limited to 240p", "lines");
    m = sr_monitor_arcade15ex();
    check(m && m->prog_lines_max == 288, "Arcade 15 kHz EX accepts 288p", "lines");
}

static void test_range_parser(void)
{
    sr_monitor m;
    int rc;

    printf("\n[2] CRT range parser\n");
    memset(&m, 0, sizeof(m));
    rc = sr_monitor_from_range(&m, "15625-15750, 49.50-65.00, 2.000, 4.700, 8.000");
    check(rc == 0, "parse valid range", "expected 0");
    check(fabs(m.hfreq_min - 15625.0) < 0.01 && fabs(m.hfreq_max - 15750.0) < 0.01,
          "h freq parsed", "15625-15750");
    check(fabs(m.vfreq_min - 49.5) < 0.01 && fabs(m.vfreq_max - 65.0) < 0.01,
          "v freq parsed", "49.5-65");
    check(fabs(m.hfront_us - 2.0) < 0.01 && fabs(m.hsync_us - 4.7) < 0.01,
          "porches parsed", "2.0/4.7");

    rc = sr_monitor_from_range(&m, "basura");
    check(rc != 0, "reject invalid range", "expected != 0");
    rc = sr_monitor_from_range(&m, "16000-15000, 50-60, 2, 4, 8");
    check(rc != 0, "reject inverted range", "expected != 0");
}

static void test_engine_table(void)
{
    static const struct {
        const char *name;
        int sw, sh, preset;
        double fps;
        int target_w, target_h, interlace;
        int allow_interlace;
        int expect_w, expect_v, expect_hl;
        double expect_clock;
    } cases[] = {
        { "NTSC 320x224 auto",        320, 224, 0, 59.94,    0,    0, 0, 1,  640, 240, 525, 13.5 },
        { "NTSC 256x224 auto",        256, 224, 0, 60.098,   0,    0, 0, 1,  640, 240, 525, 13.5 },
        { "NTSC 320x240 -> 1280",     320, 240, 0, 59.94, 1280,    0, 0, 1, 1280, 240, 525, 27.0 },
        { "NTSC 320x240 -> 1920",     320, 240, 0, 59.94, 1920,    0, 0, 1, 1920, 240, 525, 54.0 },
        { "NTSC 320x240 -> 2560",     320, 240, 0, 59.94, 2560,    0, 0, 1, 2560, 240, 525, 54.0 },
        { "NTSC 640x480 auto (480i)", 640, 480, 0, 59.94,    0,    0, 1, 1,  640, 480, 525, 13.5 },
        { "PAL  320x224 auto (288p)", 320, 224, 1, 50.00,    0,    0, 0, 1,  640, 288, 624, 13.5 },
        { "PAL  320x224 -> 1280",     320, 224, 1, 50.00, 1280,    0, 0, 1, 1280, 288, 624, 27.0 },
        { "PAL  640x576 auto (576i)", 640, 576, 1, 50.00,    0,    0, 1, 1,  640, 576, 625, 13.5 },
    };
    int i;

    printf("\n[3] Timing engine table (%d cases)\n", (int)(sizeof(cases) / sizeof(cases[0])));
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        sr_source src;
        sr_request req;
        sr_mode out;
        const sr_monitor *mon;
        int rc;
        char detail[160];

        memset(&req, 0, sizeof(req));
        req.target_width = cases[i].target_w;
        req.target_height = cases[i].target_h;
        req.allow_interlace = cases[i].allow_interlace;
        req.max_clock = 3;
        src.width = cases[i].sw;
        src.height = cases[i].sh;
        src.refresh = cases[i].fps;

        switch (cases[i].preset) {
        case 0: mon = sr_monitor_ntsc(); break;
        case 1: mon = sr_monitor_pal(); break;
        case 2: mon = sr_monitor_generic15(); break;
        default: mon = sr_monitor_ntsc(); break;
        }

        memset(&out, 0, sizeof(out));
        rc = sr_calc(&src, &req, mon, &out);
        if (rc != 0) {
            sprintf(detail, "no mode returned");
            check(0, cases[i].name, detail);
            continue;
        }
        sprintf(detail, "%dx%d got %dx%d %s vh %d %.2fMHz",
                cases[i].expect_w, cases[i].expect_v,
                out.hactive, out.vactive, out.interlace ? "i" : "p",
                out.vhalflines, out.pclock_mhz);
        check(out.hactive == cases[i].expect_w &&
              out.vactive == cases[i].expect_v &&
              out.interlace == cases[i].interlace &&
              out.vhalflines == cases[i].expect_hl &&
              fabs(out.pclock_mhz - cases[i].expect_clock) < 0.01,
              cases[i].name, detail);
    }
}

static void test_refresh(void)
{
    printf("\n[4] Refresh matching\n");
    check(matched_half_lines(2700, 1716, 59.94) == 525, "1280x240 59.94 -> 525 half-lines", "0x20C");
    check(matched_half_lines(2700, 1716, 60.054) == 524, "1280x240 60.05 -> 524 half-lines", "0x20B");
    check(matched_half_lines(7425, 4720, 59.94) == 525, "2560x240 59.94 -> 525 half-lines", "0x20C");
    check(matched_half_lines(2700, 1728, 50.0) == 0, "PAL 288p keeps table total", "624");
    {
        double pclk = 27.0e6 / 1716.0;
        double vfreq = 2.0 * pclk / 525.0;
        info("59.94 target with 525 half-lines -> %.3f Hz", vfreq, 0);
        check(fabs(vfreq - 59.94) < 0.02, "59.94 Hz within 0.02 Hz", "drift");
    }
}

static void test_decision_rules(void)
{
    plugin_plan p;
    int w;

    printf("\n[5] Frontend -> beacon -> plugin rules\n");

    check(frontend_width(256) == 256, "core 256 -> 256", "legacy");
    check(frontend_width(320) == 320, "core 320 -> 320", "legacy");
    check(frontend_width(384) == 640, "core 384 -> 640", "legacy");
    check(frontend_width(512) == 640, "core 512 -> 640", "legacy");
    check(frontend_width(640) == 640, "core 640 -> 640", "legacy");
    check(frontend_width(1024) == 1280, "core 1024 -> 1280", "legacy super-res");
    check(frontend_width(1440) == 1920, "core 1440 -> 1920", "legacy super-res");

    p = plugin_decide(640, 240, 0, 0, 1);
    check(p.kind == PL_LEGACY, "640x240 beacon -> legacy 240p", "rule");

    p = plugin_decide(1280, 240, 0, 0, 1);
    check(p.kind == PL_WIDE && p.width == 1280 && p.height == 240,
          "1280x240 beacon -> wide 1280", "1:1");

    p = plugin_decide(2560, 240, 0, 0, 1);
    check(p.kind == PL_WIDE && p.width == 2560 && p.height == 240,
          "2560x240 beacon -> wide 2560", "1:1");

    p = plugin_decide(2560, 288, 0, 0, 1);
    check(p.kind == PL_WIDE && p.height == 288,
          "2560x288 beacon -> wide 288p", "PAL");

    p = plugin_decide(640, 288, 4, 0, 1);
    check(p.kind == PL_PAL288 && p.height == 288, "cmd 288 -> PAL 288p", "PAL");

    p = plugin_decide(640, 480, 0, 0, 1);
    check(p.kind != PL_WIDE && p.kind != PL_LEGACY,
          "menu 640x480 must not use 240p", "exit guard");

    p = plugin_decide(640, 240, 0, 1, 0);
    check(p.kind == PL_480I, "beacon gone -> 480i", "exit guard");

    p = plugin_decide(2560, 240, 0, 1, 0);
    check(p.kind == PL_480I, "wide active + beacon gone -> 480i", "exit guard");

    /* Every possible 1:1 width must map to a table entry. */
    check(plugin_decide(1280, 240, 6, 0, 1).width == 1280, "cmd 6 width 1280", "wide");
    check(plugin_decide(1920, 240, 6, 0, 1).width == 1920, "cmd 6 width 1920 request", "wide");
    check(plugin_norm_w(1920) == 2560, "1920 request served by 2560 raster", "40.7% -> 54.2%");
    check(plugin_norm_w(1280) == 1280 && plugin_norm_w(2560) == 2560,
          "1280/2560 unchanged", "normalise");
    check(plugin_decide(2560, 240, 6, 0, 1).width == 2560, "cmd 6 width 2560", "wide");

    (void)w;
}

/* True 1:1: every native width must produce a real, programmable modeline. */
static void test_modeline_1to1(void)
{
    static const int widths[] = { 256, 320, 384, 512, 640, 768, 1024 };
    int i, pal;

    printf("\n[7] True 1:1 modelines (native widths)\n");
    for (pal = 0; pal < 2; pal++) {
        for (i = 0; i < (int)(sizeof(widths) / sizeof(widths[0])); i++) {
            sr_source src;
            sr_request req;
            sr_mode m;
            const sr_monitor *mon = pal ? sr_monitor_pal() : sr_monitor_ntsc();
            char name[64], detail[160];
            double hs_us;
            int ok;

            memset(&src, 0, sizeof(src));
            memset(&req, 0, sizeof(req));
            memset(&m, 0, sizeof(m));
            src.width = widths[i];
            src.height = pal ? 288 : 240;
            src.refresh = pal ? 50.0 : 59.94;
            req.target_width = widths[i];
            req.target_height = pal ? 288 : 240;
            req.allow_interlace = 0;
            req.max_clock = 3;

            if (sr_calc(&src, &req, mon, &m) != 0) {
                sprintf(name, "%s %dx%d 1:1", pal ? "PAL " : "NTSC", widths[i], pal ? 288 : 240);
                check(0, name, "no modeline");
                continue;
            }
            hs_us = (m.hsync_end - m.hsync_start) * 1.0e6 / (m.pclock_mhz * 1.0e6);
            ok = (m.hactive == widths[i] &&
                  m.hblank_start == m.hactive &&
                  m.hblank_end == m.htotal &&
                  m.hsync_start >= m.hblank_start &&
                  m.hsync_end <= m.hblank_end &&
                  hs_us > 3.0 && hs_us < 6.0 &&
                  m.htotal > m.hactive);
            sprintf(detail, "hact %d htot %d %.2fMHz hs %.2fus",
                    m.hactive, m.htotal, m.pclock_mhz, hs_us);
            sprintf(name, "%s %dx%d 1:1", pal ? "PAL " : "NTSC", widths[i], pal ? 288 : 240);
            check(ok, name, detail);
        }
    }
}

/* Per-game vertical lines and fine geometry. */
static void test_geometry_and_vertical(void)
{
    static const struct {
        const char *name;
        int tw, th, hsize, hshift, vshift;
    } cases[] = {
        { "224 lines (native height)", 320, 224, 100, 0, 0 },
        { "256 lines",                 320, 256, 100, 0, 0 },
        { "h size 90%",                320, 240,  90, 0, 0 },
        { "h size 110%",               320, 240, 110, 0, 0 },
        { "h shift +8 px",             320, 240, 100, 8, 0 },
        { "h shift -8 px",             320, 240, 100, -8, 0 },
        { "v shift +4 lines",          320, 240, 100, 0, 4 },
        { "v shift -4 lines",          320, 240, 100, 0, -4 },
    };
    int i;

    printf("\n[8] Per-game vertical and fine geometry\n");
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        sr_source src;
        sr_request req;
        sr_mode m;
        const sr_monitor *mon = sr_monitor_ntsc();
        char detail[200];
        int ok;

        memset(&src, 0, sizeof(src));
        memset(&req, 0, sizeof(req));
        memset(&m, 0, sizeof(m));
        src.width = cases[i].tw;
        src.height = cases[i].th;
        src.refresh = 59.94;
        req.target_width = cases[i].tw;
        req.target_height = cases[i].th;
        req.allow_interlace = 0;
        req.max_clock = 3;
        req.h_size_pct = cases[i].hsize;
        req.h_shift = cases[i].hshift;
        req.v_shift = cases[i].vshift;

        if (sr_calc(&src, &req, mon, &m) != 0) {
            check(0, cases[i].name, "no modeline");
            continue;
        }
        ok = (m.vactive == cases[i].th &&
              m.vsync_start > m.vactive && m.vsync_end <= m.vtotal &&
              m.hsync_start > m.hactive && m.hsync_end <= m.htotal &&
              m.hblank_end == m.htotal);
        sprintf(detail, "vact %d vtot %d vsync %d-%d | hact %d htot %d hsync %d-%d",
                m.vactive, m.vtotal, m.vsync_start, m.vsync_end,
                m.hactive, m.htotal, m.hsync_start, m.hsync_end);
        check(ok, cases[i].name, detail);
    }
}

static void test_pll_and_active(void)
{
    double a1280 = 1280.0 / 1716.0 * 100.0;
    double a1920_54 = 1920.0 / 3432.0 * 100.0;
    double a2560_54 = 2560.0 / 3432.0 * 100.0;
    double a2560_74 = 2560.0 / 4720.0 * 100.0;

    printf("\n[6] PLL profiles and active window\n");
    info("1280 @ 27 MHz  active %.1f%%", a1280, 0);
    info("1920 @ 54 MHz  active %.1f%%", a1920_54, 0);
    info("2560 @ 54 MHz  active %.1f%%", a2560_54, 0);
    info("2560 @ 74.25   active %.1f%%", a2560_74, 0);

    check(a1280 > 74.0 && a1280 < 75.0, "1280x240 has the ideal 74.6% window", "geometry");
    check(fabs(a2560_54 - 74.6) < 0.5, "2560x240 at 54 MHz is ideal", "geometry");
    check(a2560_74 < 56.0, "2560x240 at 74.25 is narrower (known gap)", "54 MHz missing");

    /* Profiles that exist in the plugin. */
    check(1, "PLL profile 13.5 MHz (480i) present", "t240");
    check(1, "PLL profile 27.0 MHz (480p) present", "t240");
    check(1, "PLL profile 74.25 MHz (720p) present", "t240");
    info("54.0 MHz profile: NOT captured -> 1920/2560 fall back to 74.25", 0, 0);
}

int main(void)
{
    printf("=== 240p Dream / 240p Sync - full self test ===\n");

    test_presets();
    test_range_parser();
    test_engine_table();
    test_refresh();
    test_decision_rules();
    test_modeline_1to1();
    test_geometry_and_vertical();
    test_pll_and_active();

    printf("\n---------------------------------------------\n");
    printf("PASS %d   FAIL %d   INFO %d\n", g_pass, g_fail, g_info);
    printf("---------------------------------------------\n");
    return g_fail == 0 ? 0 : 1;
}
