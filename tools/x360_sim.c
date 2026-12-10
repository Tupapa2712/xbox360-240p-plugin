/*
 * x360_sim - internal video-path simulator for 240p Dream / t240.xex
 *
 * It models, on the PC, the same chain the console runs:
 *
 *   core AV info -> frontend width selection -> 'S240' beacon
 *                -> plugin mode decision -> HANA PLL + Xenos CRTC
 *                -> 15 kHz CRT signal
 *
 * The goal is to catch timing/PLL/logic gaps without hardware: line rate,
 * frame rate, active window, porch sizes, refresh matching and the
 * unsupported cases (unknown clock, missing PLL profile).
 *
 * Build (VS2010):
 *   vcvars32.bat
 *   cl /nologo /W3 /O2 tools\x360_sim.c src\sr_timing.c /Fe"build\x360_sim.exe"
 */

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#include "../src/sr_timing.h"

#define SIM_MAX_WARN 8

typedef struct {
    const char *name;
    int    width;          /* active pixels */
    int    height;         /* active lines */
    int    pclk_mhz_x100;  /* 1350, 2700, 5400, 7425 */
    int    htotal;
    int    hsync_start;
    int    hsync_end;
    int    hblank_start;
    int    hblank_end;
    int    vhalflines;     /* 0x6010 value + 1 */
    int    interlace;
    const char *pll_profile;   /* captured ANA profile name, NULL = none */
} sim_mode;

typedef struct {
    int    ok;
    int    warnings;
    char   warn[SIM_MAX_WARN][160];
    double hfreq;
    double vfreq;
    double active_ratio;
    double hsync_us;
    double hfront_us;
    double hback_us;
} sim_result;

/* ---- plugin tables (must stay in sync with src/t240.c) ---------------- */

static const sim_mode g_modes[] = {
    /* legacy proven 240p: 13.5 MHz, 640 active */
    { "640x240p  legacy", 640, 240, 1350,  858,  660,  723,  640,  858, 524, 0, "480i/13.5" },
    /* wide NTSC 240p */
    { "1280x240p NTSC",  1280, 240, 2700, 1716, 1320, 1446, 1280, 1716, 524, 0, "480p/27.0" },
    { "1920x240p NTSC",  1920, 240, 7425, 4720, 2010, 2356, 1920, 4720, 524, 0, "720p/74.25" },
    { "2560x240p NTSC",  2560, 240, 7425, 4720, 2670, 3016, 2560, 4720, 524, 0, "720p/74.25" },
    /* wide PAL 288p */
    { "1280x288p PAL",   1280, 288, 2700, 1728, 1320, 1446, 1280, 1728, 624, 0, "480p/27.0" },
    { "1920x288p PAL",   1920, 288, 7425, 4752, 2010, 2356, 1920, 4752, 624, 0, "720p/74.25" },
    { "2560x288p PAL",   2560, 288, 7425, 4752, 2670, 3016, 2560, 4752, 624, 0, "720p/74.25" },
    /* 480i reference */
    { "640x480i ref",     640, 480, 1350,  858,  660,  723,  640,  858, 525, 1, "480i/13.5" },
};

static void add_warn(sim_result *r, const char *fmt, ...)
{
    va_list ap;
    if (r->warnings >= SIM_MAX_WARN) return;
    va_start(ap, fmt);
    vsprintf(r->warn[r->warnings], fmt, ap);
    va_end(ap);
    r->warnings++;
}

static const sr_monitor *pick_monitor(int preset)
{
    switch (preset) {
    case 0: return sr_monitor_ntsc();
    case 1: return sr_monitor_pal();
    case 2: return sr_monitor_generic15();
    case 3: return sr_monitor_arcade15();
    case 4: return sr_monitor_arcade15ex();
    default: return sr_monitor_generic15();
    }
}

/*
 * Validate one programmed mode as the CRT would see it.
 * htotal/vhalflines are the values actually written to the registers.
 */
static void sim_eval(const sim_mode *m, int preset, sim_result *r)
{
    const sr_monitor *mon = pick_monitor(preset);
    double pclk = m->pclk_mhz_x100 / 100.0e0 * 1.0e6;
    double hblank, vsync_field;
    int hblank_px;

    memset(r, 0, sizeof(*r));
    r->ok = 1;

    if (m->htotal <= 0 || m->vhalflines <= 0) {
        r->ok = 0;
        return;
    }

    r->hfreq = pclk / (double)m->htotal;
    /* Interlace generator: two fields per frame, vfreq = 2 * hfreq / total */
    r->vfreq = (m->interlace ? r->hfreq : r->hfreq * 2.0) / (double)(m->interlace ? m->vhalflines / 2 : m->vhalflines);
    r->active_ratio = (double)m->width / (double)m->htotal;

    r->hsync_us  = (m->hsync_end - m->hsync_start) * 1.0e6 / pclk;
    r->hfront_us = (m->hsync_start - m->hblank_start) * 1.0e6 / pclk;
    r->hback_us  = (m->hblank_end - m->hsync_end) * 1.0e6 / pclk;

    hblank_px = m->hblank_end - m->hblank_start;
    if (hblank_px != m->htotal - m->width) {
        r->ok = 0;
        add_warn(r, "blank window %d does not match htotal-active %d",
                 hblank_px, m->htotal - m->width);
    }
    if (m->hblank_start != m->width || m->hblank_end != m->htotal) {
        r->ok = 0;
        add_warn(r, "blank not at %d..%d", m->width, m->htotal);
    }
    if (m->hsync_start < m->hblank_start || m->hsync_end > m->hblank_end) {
        r->ok = 0;
        add_warn(r, "hsync %d..%d outside blank window", m->hsync_start, m->hsync_end);
    }
    if (r->hsync_us < 3.0 || r->hsync_us > 6.0) {
        add_warn(r, "h sync width %.2f us out of 3..6 us", r->hsync_us);
    }
    if (r->hfront_us < 0.5 || r->hfront_us > 3.0) {
        add_warn(r, "h front porch %.2f us out of 0.5..3 us", r->hfront_us);
    }
    if (r->hback_us < 1.0) {
        add_warn(r, "h back porch %.2f us too small", r->hback_us);
    }
    if (r->hfreq < mon->hfreq_min * 0.995 || r->hfreq > mon->hfreq_max * 1.005) {
        r->ok = 0;
        add_warn(r, "line rate %.2f Hz outside monitor range", r->hfreq);
    }
    if (r->vfreq < mon->vfreq_min * 0.99 || r->vfreq > mon->vfreq_max * 1.01) {
        r->ok = 0;
        add_warn(r, "frame rate %.3f Hz outside monitor range", r->vfreq);
    }
    if (m->height > mon->prog_lines_max && !m->interlace) {
        r->ok = 0;
        add_warn(r, "%d active lines above monitor progressive max", m->height);
    }
    if (m->interlace && m->height > mon->int_lines_max) {
        r->ok = 0;
        add_warn(r, "%d active lines above monitor interlace max", m->height);
    }
    if (!m->pll_profile) {
        add_warn(r, "no captured PLL profile for %.2f MHz", m->pclk_mhz_x100 / 100.0);
    }

    /* Reference frame rate: NTSC 59.94, PAL 50.00. */
    vsync_field = (mon->hfreq_min == mon->hfreq_max) ? mon->hfreq_min : 0.0;
    if (vsync_field > 0.0) {
        double target = (vsync_field > 15700.0 && vsync_field < 15740.0) ? 59.94 : 50.0;
        double err = (r->vfreq - target) / target * 100.0;
        if (fabs(err) > 0.05) {
            add_warn(r, "refresh %.3f Hz vs %.2f target (%+.3f%%)",
                     r->vfreq, target, err);
        }
    }
}

static void print_result(const sim_mode *m, const sim_result *r)
{
    int i;
    printf("%-18s pclk %5.2f  Htot %4d  %.3f kHz  %.2f Hz  active %4.1f%%  sync %4.2fus  %s\n",
           m->name, m->pclk_mhz_x100 / 100.0, m->htotal,
           r->hfreq / 1000.0, r->vfreq, r->active_ratio * 100.0,
           r->hsync_us, r->ok ? "OK" : "FAIL");
    for (i = 0; i < r->warnings; i++) {
        printf("    ! %s\n", r->warn[i]);
    }
}

/*
 * Refresh-matched vertical total.
 * The interlace generator counts half-lines: vfreq = 2 * hfreq / halflines,
 * therefore halflines = round(2 * hfreq / vfreq).
 */
static int matched_vhalflines(int pclk_x100, int htotal, double vfreq)
{
    double pclk = pclk_x100 / 100.0 * 1.0e6;
    double hfreq = pclk / (double)htotal;
    long hl = (long)floor(2.0 * hfreq / vfreq + 0.5);
    if (hl < 1) hl = 1;
    return (int)hl;
}

static void report_refresh_matching(void)
{
    static const struct { const char *name; int w; int pclk; int htotal; double fps; } cases[] = {
        { "NTSC 1280x240 59.94", 1280, 2700, 1716, 59.94 },
        { "NTSC 1280x240 60.05", 1280, 2700, 1716, 60.054 },
        { "NTSC 1280x240 60.09", 1280, 2700, 1716, 60.098 },
        { "NTSC 2560x240 59.94", 2560, 7425, 4720, 59.94 },
        { "NTSC 2560x240 60.09", 2560, 7425, 4720, 60.098 },
        { "PAL  1280x288 50.00", 1280, 2700, 1728, 50.00 },
        { "PAL  1280x288 50.08", 1280, 2700, 1728, 50.08 },
    };
    int i;
    printf("\n=== Refresh matching (vtotal auto) ===\n");
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        int hl = matched_vhalflines(cases[i].pclk, cases[i].htotal, cases[i].fps);
        double pclk = cases[i].pclk / 100.0 * 1.0e6;
        double hfreq = pclk / (double)cases[i].htotal;
        double vfreq = 2.0 * hfreq / (double)hl;
        printf("%-22s fps %6.3f -> vtotal %3d lines (reg 0x%03X) -> %7.3f Hz  (%+.3f%%)\n",
               cases[i].name, cases[i].fps, hl / 2, hl - 1, vfreq,
               (vfreq - cases[i].fps) / cases[i].fps * 100.0);
    }
}

static void report_engine_crosscheck(void)
{
    static const struct { int w; int h; double fps; int preset; } cases[] = {
        { 320, 240, 59.94, 0 },
        { 320, 240, 59.94, 1 },
        { 256, 224, 60.09, 0 },
        { 640, 480, 59.94, 0 },
    };
    int i;
    printf("\n=== sr_timing cross-check ===\n");
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        sr_source src;
        sr_request req;
        sr_mode out;
        const sr_monitor *mon = pick_monitor(cases[i].preset);
        memset(&req, 0, sizeof(req));
        req.max_clock = 3;
        req.allow_interlace = 1;
        src.width = cases[i].w;
        src.height = cases[i].h;
        src.refresh = cases[i].fps;
        if (sr_calc(&src, &req, mon, &out) == 0) {
            printf("%s %dx%d @ %.2f -> %s\n", mon->name, cases[i].w, cases[i].h,
                   cases[i].fps, out.text);
        } else {
            printf("%s %dx%d @ %.2f -> no mode\n", mon->name, cases[i].w, cases[i].h,
                   cases[i].fps);
        }
    }
}

/*
 * Full decision chain: core AV info -> frontend width -> beacon -> plugin.
 * This is the part that used to be checked only on hardware.
 */
static void report_decision_chain(void)
{
    static const struct { int w; int h; double fps; } cores[] = {
        { 256, 224, 60.098 },   /* NES / SNES 256 */
        { 320, 224, 59.940 },   /* Genesis / arcade 320 */
        { 384, 224, 59.940 },   /* SNES hi-res / arcade */
        { 512, 240, 59.940 },   /* PCE / arcade 512 */
        { 640, 480, 59.940 },   /* 480i source */
    };
    int i, mode;

    static const int wideTargets[2] = { 1280, 2560 };
    printf("\n=== Decision chain (frontend -> beacon -> plugin) ===\n");
    printf("%-10s %-6s %-11s %-11s %-27s %s\n",
           "core", "fps", "mode", "backbuffer", "plugin mode", "notes");

    for (i = 0; i < (int)(sizeof(cores) / sizeof(cores[0])); i++) {
        for (mode = 0; mode < 3; mode++) {
            int chosen;
            const char *modeName;
            const char *plugin;
            char notes[96];

            if (mode == 0) {
                /* legacy automatic: native width, same thresholds as salvia.cpp */
                modeName = "legacy";
                if (cores[i].w <= 256)      chosen = 256;
                else if (cores[i].w <= 320) chosen = 320;
                else if (cores[i].w <= 640) chosen = 640;
                else if (cores[i].w <= 1280) chosen = 1280;
                else if (cores[i].w <= 1920) chosen = 1920;
                else                         chosen = 2560;
                if (chosen >= 1280) {
                    plugin = "legacy 240p + downscale";
                    sprintf(notes, "super-res render, 640 scanout");
                } else if (chosen == 640) {
                    plugin = "legacy 240p 640";
                    sprintf(notes, "13.5 MHz");
                } else {
                    plugin = "legacy 240p native";
                    sprintf(notes, "13.5 MHz, integer x");
                }
            } else {
                int target = wideTargets[mode - 1];
                int mon = (cores[i].fps < 55.0) ? 1 : 0;
                sim_result r;
                sim_mode m;
                const sim_mode *base;

                modeName = (target == 1280) ? "1:1 @1280" : "1:1 @2560";
                chosen = target;
                base = (target == 1280)
                    ? (mon ? &g_modes[4] : &g_modes[1])
                    : (mon ? &g_modes[6] : &g_modes[3]);
                m = *base;
                if (cores[i].fps > 45.0 && cores[i].fps < 75.0) {
                    m.vhalflines = matched_vhalflines(m.pclk_mhz_x100, m.htotal, cores[i].fps);
                }
                sim_eval(&m, mon, &r);
                plugin = "wide H + PLL";
                sprintf(notes, "%.3f Hz, vtotal 0x%03X%s",
                        r.vfreq, m.vhalflines - 1, r.ok ? "" : " (CHECK)");
            }
            printf("%-10s %-6.2f %-11s %-11d %-27s %s\n",
                   cores[i].w == 640 ? "640x480" : (cores[i].w == 512 ? "512x240" : "320x224"),
                   cores[i].fps, modeName, chosen, plugin, notes);
        }
    }

    printf("\nNote: 1:1 uses the global CRT width (1280/1920/2560) and keeps it,\n");
    printf("the per-game native auto is skipped so the raster is never shrunk.\n");
}

static void report_gaps(void)
{
    printf("\n=== Active window summary ===\n");
    printf("Ideal CRT active window is ~74.6%% (640/858).\n");
    printf("1280 @ 27 MHz  -> %.1f%%  (ideal)\n", 1280.0 / 1716.0 * 100.0);
    printf("1920 @ 74.25   -> %.1f%%  (needs 54 MHz for 74.6%%)\n", 1920.0 / 4720.0 * 100.0);
    printf("2560 @ 74.25   -> %.1f%%  (needs 54 MHz for 74.6%%)\n", 2560.0 / 4720.0 * 100.0);
    printf("Missing: captured 54 MHz ANA profile (0xD0..0xD3).\n");
}

int main(void)
{
    int i;

    printf("=== 240p Dream / t240.xex internal video-path simulator ===\n\n");

    printf("--- NTSC TV (15.734 kHz) ---\n");
    for (i = 0; i < (int)(sizeof(g_modes) / sizeof(g_modes[0])); i++) {
        sim_result r;
        if (g_modes[i].height > 240) continue;
        sim_eval(&g_modes[i], 0, &r);
        print_result(&g_modes[i], &r);
    }

    printf("\n--- PAL TV (15.625 kHz) ---\n");
    for (i = 0; i < (int)(sizeof(g_modes) / sizeof(g_modes[0])); i++) {
        sim_result r;
        if (g_modes[i].height < 288 || g_modes[i].interlace) continue;
        sim_eval(&g_modes[i], 1, &r);
        print_result(&g_modes[i], &r);
    }

    printf("\n--- Arcade 15 kHz EX (PAL games) ---\n");
    for (i = 0; i < (int)(sizeof(g_modes) / sizeof(g_modes[0])); i++) {
        sim_result r;
        if (g_modes[i].height != 288 || g_modes[i].interlace) continue;
        sim_eval(&g_modes[i], 4, &r);
        print_result(&g_modes[i], &r);
    }

    report_refresh_matching();
    report_decision_chain();
    report_engine_crosscheck();
    report_gaps();

    printf("\nDone.\n");
    return 0;
}
