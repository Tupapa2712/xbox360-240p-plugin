/*
 * 240p Sync - portable CRT modeline engine for 240p Dream (v3.1)
 *
 * This is an original implementation written for the Xbox 360 port.
 * It follows the same *ideas* as classic modeline generators (monitor
 * ranges, integer scaling, blanking budgets) but shares no code with
 * SwitchRes.  It only computes timings; programming the CRTC/HANA is
 * done by t240.c.
 *
 * All units are explicit in the field names.  No floating point is
 * required by the caller.
 */

#ifndef SR_TIMING_H
#define SR_TIMING_H

#ifdef __cplusplus
extern "C" {
#endif

#define SR_MAX_CLOCKS 4

typedef struct sr_monitor {
    const char *name;
    double hfreq_min;          /* Hz */
    double hfreq_max;          /* Hz */
    double vfreq_min;          /* Hz */
    double vfreq_max;          /* Hz */
    int    prog_lines_min;     /* active lines, progressive */
    int    prog_lines_max;
    int    int_lines_min;      /* active lines, interlaced */
    int    int_lines_max;
    double hfront_us;          /* horizontal front porch, microseconds */
    double hsync_us;           /* horizontal sync pulse, microseconds */
    double hback_us;           /* horizontal back porch, microseconds */
    double vfront_ms;          /* vertical front porch, milliseconds */
    double vsync_ms;           /* vertical sync pulse, milliseconds */
    double vback_ms;           /* vertical back porch, milliseconds */
} sr_monitor;

typedef struct sr_source {
    int    width;              /* native width of the emulated system */
    int    height;             /* native height (224, 240, 288...) */
    double refresh;            /* native refresh (59.94, 50.0...) */
} sr_source;

typedef struct sr_request {
    int target_width;          /* 0 = automatic, else 640/1280/1920/2560 */
    int target_height;         /* 0 = automatic, else 240/288/480 */
    int allow_interlace;       /* 1 = 480i allowed when the source needs it */
    int integer_only;          /* 1 = never stretch horizontally */
    int max_clock;             /* index into sr_clocks(), 0..SR_MAX_CLOCKS-1 */
    int force_clock;           /* 0 = auto, else clock index + 1 (1..4) */
    int h_size_pct;            /* 100 = native, 90..110 = zoom */
    int h_shift;               /* pixels, + = right */
    int v_shift;               /* lines, + = down */
} sr_request;

typedef struct sr_mode {
    int    valid;
    int    hactive;
    int    htotal;
    int    hsync_start;
    int    hsync_end;
    int    hblank_start;
    int    hblank_end;
    int    vactive;
    int    vtotal;             /* lines; 525 for 480i */
    int    vsync_start;
    int    vsync_end;
    int    vblank_start;
    int    vblank_end;
    int    interlace;
    int    clock_idx;
    double pclock_mhz;
    double hfreq;              /* Hz */
    double vfreq;              /* Hz */
    int    x_scale;            /* integer horizontal scale (floor) */
    int    y_scale;            /* integer vertical scale (floor) */
    int    stretch;            /* 1 = fractional scaling needed */
    int    true_sr;            /* 1 = hactive > 640 (real wide raster) */
    int    lines_per_field;    /* CRTC half-line count helper */
    int    vhalflines;         /* CRTC 0x6010 = vhalflines - 1 (both modes) */
    char   text[128];          /* human readable summary */
} sr_mode;

const sr_monitor *sr_monitor_ntsc(void);
const sr_monitor *sr_monitor_pal(void);
const sr_monitor *sr_monitor_generic15(void);
const sr_monitor *sr_monitor_arcade15(void);
const sr_monitor *sr_monitor_arcade15ex(void);

/* Parse a SwitchRes-style CRT range:
 *   "15625-15750, 49.50-65.00, 2.000, 4.700, 8.000"
 * (h freq, v freq, h front, h sync, h back; microseconds).
 * Returns 0 on success.  The string is not stored. */
int sr_monitor_from_range(sr_monitor *out, const char *range);

int  sr_clock_count(void);
double sr_clock_mhz(int index);
int  sr_clock_for_width(int width, double hfreq, const sr_monitor *mon);

int  sr_calc(const sr_source *src, const sr_request *req,
             const sr_monitor *mon, sr_mode *out);

void sr_format(const sr_mode *mode, char *buf, int buflen);

#ifdef __cplusplus
}
#endif

#endif /* SR_TIMING_H */
