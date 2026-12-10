/*
 * 240p Sync - portable CRT modeline engine for 240p Dream (v3.1)
 *
 * Original implementation.  See sr_timing.h for the API contract.
 *
 * Design notes
 * ------------
 * The Xbox 360 does not expose a free-running pixel clock generator to
 * user code: HANA/PLL combinations are fixed and the kernel mode tables
 * are closed.  What we *can* do is keep one of the clocks the console
 * already generates (13.5, 27, 54 or 74.25 MHz) and change the CRTC
 * horizontal total.  The line rate stays at 15.7 kHz, so a standard
 * 15 kHz CRT keeps its sync, while the number of pixels per line grows.
 *
 * This engine therefore works "clock first": for every available clock
 * it computes the horizontal total that keeps the requested line rate,
 * and then checks whether the requested active width (plus the minimum
 * blanking budget) fits inside that total.
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sr_timing.h"

/* ------------------------------------------------------------------ */
/* helpers                                                            */
/* ------------------------------------------------------------------ */

static double sr_round(double v)
{
    return floor(v + 0.5);
}

/* Round to nearest integer but resolve .5 downwards.  This is what the
 * classic 262-line NTSC / 312-line PAL rasters expect. */
static int sr_near_int(double v)
{
    return (int)floor(v + 0.4995);
}

static int sr_round8(int v)
{
    if (v < 0) return 0;
    return (v + 4) & ~7;
}

static int sr_round_even(int v)
{
    if (v & 1) v++;
    return v;
}

static double sr_clamp(double v, double lo, double hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int sr_clamp_i(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* ------------------------------------------------------------------ */
/* monitor presets                                                    */
/* ------------------------------------------------------------------ */

static const sr_monitor g_ntsc = {
    "NTSC",
    15734.26, 15734.26,
    59.94, 59.94,
    192, 240,
    448, 480,
    1.500, 4.700, 4.700,
    0.191, 0.191, 0.953
};

static const sr_monitor g_pal = {
    "PAL",
    15625.00, 15625.00,
    50.00, 50.00,
    192, 288,
    448, 576,
    1.500, 4.700, 5.800,
    0.064, 0.160, 1.056
};

static const sr_monitor g_generic15 = {
    "Generic 15 kHz",
    15625.00, 15750.00,
    49.50, 65.00,
    192, 288,
    448, 576,
    2.000, 4.700, 8.000,
    0.064, 0.192, 1.024
};

/* Arcade 15 kHz: typical Wells-Gardner / Hantarex range.  No 288p on most
 * arcade monitors, so the progressive limit stays at 240 lines. */
static const sr_monitor g_arcade15 = {
    "Arcade 15 kHz",
    15625.00, 15750.00,
    55.00, 65.00,
    192, 240,
    448, 480,
    1.500, 4.700, 4.700,
    0.064, 0.160, 1.024
};

/* Arcade 15 kHz extended: also accepts 50 Hz, used by PAL arcade boards. */
static const sr_monitor g_arcade15ex = {
    "Arcade 15 kHz EX",
    15625.00, 16200.00,
    49.50, 65.00,
    192, 288,
    448, 576,
    1.500, 4.700, 4.700,
    0.064, 0.160, 1.024
};

const sr_monitor *sr_monitor_ntsc(void)      { return &g_ntsc; }
const sr_monitor *sr_monitor_pal(void)       { return &g_pal; }
const sr_monitor *sr_monitor_generic15(void) { return &g_generic15; }
const sr_monitor *sr_monitor_arcade15(void)  { return &g_arcade15; }
const sr_monitor *sr_monitor_arcade15ex(void){ return &g_arcade15ex; }

int sr_monitor_from_range(sr_monitor *out, const char *range)
{
    double hmin = 0, hmax = 0, vmin = 0, vmax = 0;
    double hf = 0, hs = 0, hb = 0;
    int fields;

    if (!out || !range) return -1;
    fields = sscanf(range, "%lf-%lf, %lf-%lf, %lf, %lf, %lf",
                    &hmin, &hmax, &vmin, &vmax, &hf, &hs, &hb);
    if (fields < 5 || hmin <= 0.0 || hmax < hmin || vmin <= 0.0 || vmax < vmin) {
        return -1;
    }
    if (fields < 7) {
        hf = 2.000; hs = 4.700; hb = 8.000;
    }

    out->name        = "Custom range";
    out->hfreq_min   = hmin;
    out->hfreq_max   = hmax;
    out->vfreq_min   = vmin;
    out->vfreq_max   = vmax;
    out->prog_lines_min = 192;
    out->prog_lines_max = (vmax >= 55.0) ? 240 : 288;
    out->int_lines_min  = 448;
    out->int_lines_max  = (vmin <= 55.0) ? 576 : 480;
    out->hfront_us   = hf;
    out->hsync_us    = hs;
    out->hback_us    = hb;
    out->vfront_ms   = 0.064;
    out->vsync_ms    = 0.192;
    out->vback_ms    = 1.024;
    return 0;
}

/* ------------------------------------------------------------------ */
/* clock table                                                        */
/* ------------------------------------------------------------------ */

static const double g_clocks[SR_MAX_CLOCKS] = {
    13.5,   /* 480i / 240p, 858 total at 15.7 kHz */
    27.0,   /* 480p; 1716 total at 15.7 kHz       */
    54.0,   /* 2x 27 MHz                          */
    74.25   /* 720p; 4720 total at 15.7 kHz       */
};

int sr_clock_count(void) { return SR_MAX_CLOCKS; }

double sr_clock_mhz(int index)
{
    if (index < 0 || index >= SR_MAX_CLOCKS) return 0.0;
    return g_clocks[index];
}

/* Returns the lowest clock index able to carry `width` active pixels at
 * `hfreq`, or -1 when no clock fits. */
int sr_clock_for_width(int width, double hfreq, const sr_monitor *mon)
{
    int i;
    if (!mon || hfreq <= 0.0) return -1;
    for (i = 0; i < SR_MAX_CLOCKS; i++) {
        double clock_hz = g_clocks[i] * 1000000.0;
        int htotal = sr_round_even(sr_near_int(clock_hz / hfreq));
        int min_blank = (int)ceil((mon->hfront_us + mon->hsync_us + mon->hback_us)
                                  * g_clocks[i]);
        if (htotal - min_blank >= width) return i;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* automatic target width                                             */
/* ------------------------------------------------------------------ */

static int sr_auto_width(const sr_source *src, const sr_request *req,
                         int max_active, int interlace)
{
    int w = src->width;

    if (w <= 0) w = 320;

    /* Interlaced sources (480i/576i) stay at their native width: the
     * classic 640x480i raster is the reference and does not need a
     * wider scan. */
    if (interlace) {
        w = w < 640 ? 640 : sr_round8(w);
        if (w > max_active) w = max_active;
        return w;
    }

    if (req->integer_only) {
        int k = 1;
        while (w * k < 640 && k < 8) k++;
        w = sr_round8(w * k);
    } else {
        int doubled = sr_round8(w * 2);
        w = doubled > 640 ? doubled : 640;
    }

    if (w > max_active) w = max_active;
    w = sr_round8(w);
    if (w < 256) w = 256;
    return w;
}

/* ------------------------------------------------------------------ */
/* sr_calc                                                            */
/* ------------------------------------------------------------------ */

int sr_calc(const sr_source *src, const sr_request *req,
            const sr_monitor *mon, sr_mode *out)
{
    double nominal_hfreq, vfreq_target, hfreq, vfreq;
    double clock_mhz;
    int i, clock_idx, found, forced_clock;
    int interlace, vactive, vtotal, vback;
    int htotal, hactive, hfront, hsync, hback, min_blank;
    int desired_w, max_active, max_clock;
    int vfront_lines, vsync_lines;

    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    if (!src || !mon || src->width <= 0 || src->height <= 0) return -1;

    /* ---- vertical refresh ---------------------------------------- */
    vfreq_target = src->refresh > 0.0 ? src->refresh : 60.0;
    vfreq_target = sr_clamp(vfreq_target, mon->vfreq_min, mon->vfreq_max);

    nominal_hfreq = (mon->hfreq_min + mon->hfreq_max) * 0.5;

    /* ---- raster height and scan mode ----------------------------- */
    interlace = 0;
    if (req->target_height > 0) {
        /* An explicit per-game height is honoured even if it exceeds the
         * preset's progressive maximum (e.g. 256 lines on a 240p TV): the
         * frame-rate and sync validation below rejects the impossible ones. */
        vactive = req->target_height;
        if (vactive < mon->prog_lines_min) vactive = mon->prog_lines_min;
        if (vactive > mon->int_lines_max) {
            vactive = mon->int_lines_max;
        }
    } else if (src->height > mon->prog_lines_max) {
        if (req->allow_interlace && mon->int_lines_max > 0) {
            interlace = 1;
            vactive = sr_clamp_i(src->height, mon->int_lines_min,
                                 mon->int_lines_max);
        } else {
            vactive = mon->prog_lines_max;
        }
    } else {
        vactive = mon->prog_lines_max;   /* 240 or 288 */
    }

    /* ---- total vertical lines ------------------------------------ */
    if (interlace) {
        vtotal = sr_near_int((2.0 * nominal_hfreq) / vfreq_target);
        if (vtotal < vactive + 2) vtotal = vactive + 2;
        hfreq = (vfreq_target * 0.5) * vtotal;
        vfreq = (hfreq * 2.0) / vtotal;
    } else {
        vtotal = sr_near_int(nominal_hfreq / vfreq_target);
        /* PAL 288p: the raster is validated on hardware with an even total
         * (312 lines -> 50.08 Hz).  A 313-line total would move every
         * vertical blank by half a line, so keep it even from the start. */
        if (vfreq_target < 55.0) vtotal &= ~1;
        if (vtotal < vactive + 2) vtotal = vactive + 2;
        hfreq = nominal_hfreq;
        vfreq = hfreq / vtotal;
    }

    /* Keep the line rate inside the monitor window. */
    if (hfreq < mon->hfreq_min) hfreq = mon->hfreq_min;
    if (hfreq > mon->hfreq_max) hfreq = mon->hfreq_max;
    vfreq = interlace ? (hfreq * 2.0) / vtotal : hfreq / vtotal;

    /* ---- vertical blanking --------------------------------------- */
    vfront_lines = sr_near_int(mon->vfront_ms * (hfreq / 1000.0));
    vsync_lines  = sr_near_int(mon->vsync_ms  * (hfreq / 1000.0));
    if (interlace) {
        vfront_lines *= 2;
        vsync_lines  *= 2;
    }
    if (vfront_lines < 1) vfront_lines = 1;
    if (vsync_lines  < 1) vsync_lines  = 1;
    vback = vtotal - vactive - vfront_lines - vsync_lines;
    if (vback < 1) {
        int need = 1 - vback;
        vsync_lines -= need;
        if (vsync_lines < 1) {
            need = 2 - vsync_lines;
            vsync_lines = 1;
            vfront_lines -= need;
            if (vfront_lines < 1) vfront_lines = 1;
        }
        vback = vtotal - vactive - vfront_lines - vsync_lines;
        if (vback < 0) vback = 0;
    }

    /* ---- horizontal: pick a clock that fits ---------------------- */
    max_clock = sr_clamp_i(req->max_clock, 0, SR_MAX_CLOCKS - 1);
    forced_clock = sr_clamp_i(req->force_clock - 1, -1, SR_MAX_CLOCKS - 1);
    if (forced_clock >= 0) max_clock = forced_clock;

    /* First pass: minimum blanking for the widest clock, to know the
     * absolute ceiling for automatic width. */
    {
        double clk = g_clocks[max_clock];
        double clock_hz = clk * 1000000.0;
        int ht = sr_round_even(sr_near_int(clock_hz / hfreq));
        int mb = (int)ceil((mon->hfront_us + mon->hsync_us + mon->hback_us) * clk);
        max_active = ht - mb;
        if (max_active < 256) max_active = 256;
    }

    if (req->target_width > 0) {
        desired_w = sr_round8(req->target_width);
    } else {
        desired_w = sr_auto_width(src, req, max_active, interlace);
    }

    clock_idx = -1;
    htotal = 0;
    min_blank = 0;
    found = 0;
    for (i = (forced_clock >= 0 ? forced_clock : 0); i <= max_clock; i++) {
        double clock_hz = g_clocks[i] * 1000000.0;
        int ht = sr_round_even(sr_near_int(clock_hz / hfreq));
        int mb = (int)ceil((mon->hfront_us + mon->hsync_us + mon->hback_us)
                           * g_clocks[i]);
        if (ht > desired_w + mb) {
            clock_idx = i;
            htotal = ht;
            min_blank = mb;
            found = 1;
            break;
        }
    }

    if (!found) {
        /* Nothing fits: use the widest clock and shrink the raster. */
        clock_idx = max_clock;
        clock_mhz = g_clocks[clock_idx];
        htotal = sr_round_even(sr_near_int((clock_mhz * 1000000.0) / hfreq));
        min_blank = (int)ceil((mon->hfront_us + mon->hsync_us + mon->hback_us)
                              * clock_mhz);
        desired_w = htotal - min_blank;
        desired_w = sr_round8(desired_w);
    }

    clock_mhz = g_clocks[clock_idx];
    hactive = desired_w;
    if (hactive > htotal - min_blank) hactive = sr_round8(htotal - min_blank);
    if (hactive < 256) hactive = 256;
    if (hactive > htotal - 16) hactive = htotal - 16;

    /* Geometry: horizontal size (zoom) as a percentage of the native width.
     * It changes the active window inside the same H total, so the line rate
     * does not move and the CRT stays locked. */
    if (req->h_size_pct > 0 && req->h_size_pct != 100) {
        int pct = sr_clamp_i(req->h_size_pct, 80, 115);
        int scaled = sr_round8((hactive * pct) / 100);
        if (scaled >= 256 && scaled <= htotal - min_blank && scaled <= htotal - 16) {
            hactive = scaled;
        }
    }

    /* Distribute the blanking budget.  The front porch and sync keep
     * their nominal duration (in pixels); the back porch absorbs the
     * rounding so that H_TOTAL stays exact. */
    hfront = sr_near_int(mon->hfront_us * clock_mhz);
    hsync  = sr_near_int(mon->hsync_us  * clock_mhz);
    if (hfront < 1) hfront = 1;
    if (hsync  < 1) hsync  = 1;
    hback = htotal - hactive - hfront - hsync;
    while (hback < 1 && hfront > 1) { hfront--; hback++; }
    while (hback < 1 && hsync  > 1) { hsync--;  hback++; }

    /* ---- fill the result ----------------------------------------- */
    out->valid        = 1;
    out->hactive      = hactive;
    out->htotal       = htotal;
    out->hblank_start = hactive;
    out->hblank_end   = htotal;
    out->hsync_start  = hactive + hfront;
    out->hsync_end    = hactive + hfront + hsync;
    out->vactive      = vactive;
    out->vtotal       = vtotal;
    out->vblank_start = vactive;
    out->vblank_end   = vtotal;
    out->vsync_start  = vactive + vfront_lines;
    out->vsync_end    = vactive + vfront_lines + vsync_lines;

    /* Geometry: shifting the sync pulse moves the picture on the CRT without
     * touching the line/frame rate (this is how real modelines centre an
     * image).  Clamped so the pulse always stays inside the blanking. */
    if (req->h_shift) {
        int hs = sr_clamp_i(out->hsync_start + req->h_shift, hactive + 1, htotal - 1);
        int he = sr_clamp_i(out->hsync_end   + req->h_shift, hs + 1, htotal);
        out->hsync_start = hs;
        out->hsync_end   = he;
    }
    if (req->v_shift) {
        int vs = sr_clamp_i(out->vsync_start + req->v_shift, vactive + 1, vtotal - 1);
        int ve = sr_clamp_i(out->vsync_end   + req->v_shift, vs + 1, vtotal);
        out->vsync_start = vs;
        out->vsync_end   = ve;
    }
    out->interlace    = interlace;
    out->clock_idx    = clock_idx;
    out->pclock_mhz   = clock_mhz;
    out->hfreq        = hfreq;
    out->vfreq        = vfreq;
    out->x_scale      = hactive / src->width;
    out->y_scale      = vactive / src->height;
    if (out->x_scale < 1) out->x_scale = 1;
    if (out->y_scale < 1) out->y_scale = 1;
    out->stretch      = ((hactive % src->width) != 0 ||
                         (vactive % src->height) != 0) ? 1 : 0;
    out->true_sr      = (hactive > 640) ? 1 : 0;
    out->lines_per_field = interlace ? (vtotal / 2) : vtotal;

    /* The Xenos interlace generator always counts half-lines, even for
     * progressive modes, so the exact frame rate can be matched with
     * half-line resolution:
     *      vfreq = 2 * hfreq / vhalflines      ->     0x6010 = vhalflines - 1
     * For 59.94 Hz this yields 525 (instead of 524), which is exactly the
     * difference between the traditional 60.05 Hz trick and real NTSC. */
    out->vhalflines = sr_near_int(2.0 * hfreq / vfreq_target);
    {
        /* Interlaced: one blank line per field is enough.  Progressive: the
         * generator still counts half-lines, so 2 per active line. */
        int min_hl = interlace ? (out->vactive + 2) : (out->vactive * 2 + 2);
        if (out->vhalflines < min_hl) out->vhalflines = min_hl;
    }
    /* PAL: the proven 288p raster uses 624 half-lines (312 lines, 50.08 Hz).
     * Deriving 625 from a 50.00 target would add a half line to a mode that
     * is already validated on hardware, so force the total to be even. */
    if (!interlace && vfreq_target < 55.0) {
        out->vhalflines = out->vtotal * 2;  /* 312 lines -> 624 half-lines */
        out->vfreq = (2.0 * hfreq) / (double)out->vhalflines;
    }
    /* The half-line total is what the hardware actually counts, so report
     * the exact frame rate derived from it (59.94 instead of 60.05). */
    out->vfreq = (2.0 * hfreq) / (double)out->vhalflines;

    /* Sanity checks: never return a mode that cannot sync. */
    if (out->hsync_end > htotal || out->hsync_start <= hactive ||
        out->vsync_end > vtotal || out->vsync_start < vactive) {
        out->valid = 0;
    }
    if (out->hfreq < mon->hfreq_min * 0.999 ||
        out->hfreq > mon->hfreq_max * 1.001) {
        out->valid = 0;
    }
    if (out->vfreq < mon->vfreq_min - 0.5 ||
        out->vfreq > mon->vfreq_max + 0.5) {
        out->valid = 0;
    }

    sr_format(out, out->text, (int)sizeof(out->text));
    return out->valid ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* formatting                                                         */
/* ------------------------------------------------------------------ */

void sr_format(const sr_mode *m, char *buf, int buflen)
{
    if (!buf || buflen <= 0) return;
    if (!m || !m->valid) {
        strcpy(buf, "invalid");
        return;
    }
    sprintf(buf, "%dx%d%c %.3fkHz %.3fHz %.3fMHz htot %d hsync %d-%d vtot %d",
            m->hactive, m->vactive, m->interlace ? 'i' : 'p',
            m->hfreq / 1000.0, m->vfreq, m->pclock_mhz,
            m->htotal, m->hsync_start, m->hsync_end, m->vtotal);
    buf[buflen - 1] = '\0';
}
