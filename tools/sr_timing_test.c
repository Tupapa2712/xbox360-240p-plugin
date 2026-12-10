/*
 * PC test harness for the portable 240p Sync timing engine.
 * Build (VS2010):
 *   vcvars32.bat && cl /nologo /W3 /O2 tools\sr_timing_test.c src\sr_timing.c /Fe:build\sr_timing_test.exe
 */

#include <stdio.h>
#include <string.h>

#include "../src/sr_timing.h"

static int g_fail = 0;

static void check(const char *label, const sr_source *src, const sr_request *req,
                  const sr_monitor *mon, int expect_w, int expect_v,
                  int expect_interlace, double expect_clock)
{
    sr_mode m;
    int rc = sr_calc(src, req, mon, &m);

    printf("%-34s ", label);
    if (rc != 0 || !m.valid) {
        printf("FAIL (no mode)\n");
        g_fail++;
        return;
    }
    printf("%s\n", m.text);

    if (expect_w > 0 && m.hactive != expect_w) {
        printf("   !! expected width %d, got %d\n", expect_w, m.hactive);
        g_fail++;
    }
    if (expect_v > 0 && m.vactive != expect_v) {
        printf("   !! expected height %d, got %d\n", expect_v, m.vactive);
        g_fail++;
    }
    if (expect_interlace >= 0 && m.interlace != expect_interlace) {
        printf("   !! expected interlace %d, got %d\n", expect_interlace, m.interlace);
        g_fail++;
    }
    if (expect_clock > 0.0 && (m.pclock_mhz < expect_clock - 0.01 ||
                               m.pclock_mhz > expect_clock + 0.01)) {
        printf("   !! expected clock %.3f, got %.3f\n", expect_clock, m.pclock_mhz);
        g_fail++;
    }
    if (m.hsync_end > m.htotal || m.hsync_start <= m.hactive) {
        printf("   !! horizontal timings overlap\n");
        g_fail++;
    }
    if (m.vsync_end > m.vtotal || m.vsync_start < m.vactive) {
        printf("   !! vertical timings overlap\n");
        g_fail++;
    }
}

int main(void)
{
    sr_source src;
    sr_request req;
    sr_mode m;

    printf("=== 240p Sync timing engine test ===\n\n");

    /* --- NTSC, automatic width ------------------------------------ */
    memset(&req, 0, sizeof(req));
    req.allow_interlace = 1;
    req.max_clock = 3;

    src.width = 320; src.height = 224; src.refresh = 59.94;
    check("NTSC 320x224 auto", &src, &req, sr_monitor_ntsc(), 640, 240, 0, 13.5);

    src.width = 256; src.height = 240; src.refresh = 59.94;
    check("NTSC 256x240 auto", &src, &req, sr_monitor_ntsc(), 640, 240, 0, 13.5);

    src.width = 640; src.height = 480; src.refresh = 59.94;
    check("NTSC 640x480 auto (480i)", &src, &req, sr_monitor_ntsc(), 640, 480, 1, 13.5);

    src.width = 384; src.height = 224; src.refresh = 59.94;
    check("NTSC 384x224 auto", &src, &req, sr_monitor_ntsc(), 768, 240, 0, 27.0);

    /* --- NTSC, forced widths -------------------------------------- */
    src.width = 320; src.height = 240; src.refresh = 59.94;

    req.target_width = 640;
    check("NTSC 320x240 -> 640", &src, &req, sr_monitor_ntsc(), 640, 240, 0, 13.5);

    req.target_width = 1280;
    check("NTSC 320x240 -> 1280", &src, &req, sr_monitor_ntsc(), 1280, 240, 0, 27.0);

    req.target_width = 1920;
    check("NTSC 320x240 -> 1920", &src, &req, sr_monitor_ntsc(), 1920, 240, 0, 54.0);

    req.target_width = 2560;
    check("NTSC 320x240 -> 2560", &src, &req, sr_monitor_ntsc(), 2560, 240, 0, 54.0);

    /* --- PAL ------------------------------------------------------ */
    src.width = 320; src.height = 224; src.refresh = 50.0;
    req.target_width = 0;
    check("PAL 320x224 auto (288p)", &src, &req, sr_monitor_pal(), 640, 288, 0, 13.5);

    req.target_width = 1280;
    check("PAL 320x224 -> 1280 (288p)", &src, &req, sr_monitor_pal(), 1280, 288, 0, 27.0);

    req.target_width = 2560;
    check("PAL 320x224 -> 2560 (288p)", &src, &req, sr_monitor_pal(), 2560, 288, 0, 54.0);

    src.width = 640; src.height = 576; src.refresh = 50.0;
    req.target_width = 0;
    check("PAL 640x576 auto (576i)", &src, &req, sr_monitor_pal(), 640, 576, 1, 13.5);

    /* --- integer-only mode ---------------------------------------- */
    memset(&req, 0, sizeof(req));
    req.allow_interlace = 1;
    req.max_clock = 3;
    req.integer_only = 1;
    src.width = 256; src.height = 224; src.refresh = 59.94;
    check("NTSC 256x224 integer", &src, &req, sr_monitor_ntsc(), 768, 240, 0, 27.0);

    /* --- dump clock widths ---------------------------------------- */
    printf("\nClock capacity at 15.734 kHz (NTSC):\n");
    {
        int i;
        for (i = 0; i < sr_clock_count(); i++) {
            double clk = sr_clock_mhz(i);
            int ht = (int)(clk * 1000000.0 / 15734.26);
            int mb = (int)((1.5 + 4.7 + 4.7) * clk);
            printf("  %.2f MHz -> htotal %d, min blanking %d px, max active %d\n",
                   clk, ht, mb, ht - mb);
        }
    }

    /* --- explicit htotal check ------------------------------------ */
    req.target_width = 1280;
    sr_calc(&src, &req, sr_monitor_ntsc(), &m);
    printf("\n1280x240 CRTC proposal: H_TOTAL=%d, H_BLANK=%d..%d, H_SYNC=%d..%d\n",
           m.htotal - 1, m.hblank_start, m.hblank_end - 1,
           m.hsync_start, m.hsync_end - 1);

    printf("\n%s (%d failure%s)\n", g_fail ? "FAILED" : "OK",
           g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
