/*
 * 240p Dream & t240.xex (v3.2)
 * Desarrollado por: tupapa2712
 * "Por mÃƒÂ¡s que otros se basen en la lÃƒÂ³gica, los datos, la verdad y el conocimiento, yo sigo creyendo en mi mismo"
 */

#include <xtl.h>
#include <ppcintrinsics.h>
#include <stdio.h>
#include <string.h>

#include "sr_timing.h"

typedef long NTSTATUS;

typedef struct _STRING {
    USHORT Length;
    USHORT MaximumLength;
    PCHAR Buffer;
} ANSI_STRING, *PANSI_STRING;

typedef struct _OBJECT_ATTRIBUTES {
    HANDLE RootDirectory;
    PANSI_STRING ObjectName;
    ULONG Attributes;
} OBJECT_ATTRIBUTES, *POBJECT_ATTRIBUTES;

typedef struct _IO_STATUS_BLOCK {
    union {
        NTSTATUS Status;
        PVOID Pointer;
    };
    ULONG_PTR Information;
} IO_STATUS_BLOCK, *PIO_STATUS_BLOCK;

typedef union _LARGE_INTEGER_K {
    struct {
        ULONG LowPart;
        LONG HighPart;
    };
    LONGLONG QuadPart;
} LARGE_INTEGER_K, *PLARGE_INTEGER_K;

#ifdef __cplusplus
extern "C" {
#endif
VOID RtlInitAnsiString(PANSI_STRING DestinationString, const char* SourceString);
NTSTATUS NtOpenFile(PHANDLE FileHandle, ULONG DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes,
                    PIO_STATUS_BLOCK IoStatusBlock, ULONG ShareAccess, ULONG OpenOptions);
NTSTATUS NtCreateFile(PHANDLE FileHandle, ULONG DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes,
                      PIO_STATUS_BLOCK IoStatusBlock, PLARGE_INTEGER_K AllocationSize, ULONG FileAttributes,
                      ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions);
NTSTATUS NtReadFile(HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
                    PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER_K ByteOffset);
NTSTATUS NtWriteFile(HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
                     PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER_K ByteOffset);
NTSTATUS NtClose(HANDLE Handle);
NTSTATUS KeDelayExecutionThread(ULONG WaitMode, BOOLEAN Alertable, PLARGE_INTEGER_K Interval);
NTSTATUS ExCreateThread(PHANDLE ThreadHandle, ULONG StackSize, PULONG ThreadId,
                        PVOID ApiThreadStartup, PVOID StartRoutine, PVOID Parameter, ULONG CreationFlags);
VOID XapiThreadStartup(VOID (*StartRoutine)(PVOID), PVOID StartContext);
NTSTATUS XexGetModuleHandle(const char* ModuleName, PHANDLE ModuleHandle);
NTSTATUS XexGetProcedureAddress(HANDLE ModuleHandle, ULONG Ordinal, PVOID* Address);
BOOLEAN MmIsAddressValid(PVOID VirtualAddress);
VOID HalReturnToFirmware(ULONG Routine);
VOID HalSendSMCMessage(PVOID Input, PVOID Output);
NTSTATUS ObReferenceObjectByHandle(HANDLE Handle, PVOID ObjectType, PVOID* Object);
VOID ObDereferenceObject(PVOID Object);
LONG KeSetPriorityThread(PVOID Thread, LONG Priority);
#ifdef __cplusplus
}
#endif

typedef DWORD (*FN_XAM_INPUT_GET_STATE)(DWORD dwUserIndex, DWORD dwFlags, XINPUT_STATE* pState);

typedef VOID  (*FN_VD_WRITE_ANA)(DWORD reg, DWORD val);
typedef VOID  (*FN_CGPU_WRITE)(DWORD reg, DWORD val);
typedef DWORD (*FN_MMIO_RD)(DWORD addr);
typedef VOID  (*FN_MMIO_WR)(DWORD val, DWORD addr);

#define VdWriteAna  ((FN_VD_WRITE_ANA)0x800BFB10)
#define CGpuWrite   ((FN_CGPU_WRITE)0x800C0190)
#define GadgetRd    ((FN_MMIO_RD)0x800C8E48)
#define GadgetWr    ((FN_MMIO_WR)0x8010B270)

#define DREAM_BEACON_MAGIC   0x53323430u /* 'S240' */
#define DREAM_BEACON_VERSION 6u   /* v4 adds wide/geometry/modeline fields */
#define PLUGIN_VERSION_HEX   0x00030200u /* v3.2 */

#define DREAM_CMD_AUTO     0u
#define DREAM_CMD_240P     1u
#define DREAM_CMD_480I     2u
#define DREAM_CMD_POWEROFF 3u
#define DREAM_CMD_288P     4u  /* PAL-50: raster progresivo 288p o 240p (312 lineas/campo) */
#define DREAM_CMD_DIAG     5u  /* v3.1: escribir un volcado CRTC de solo lectura */
#define DREAM_CMD_WIDE     6u  /* v3.1: raster ancho real (width en el beacon) */

#define VIDEO_MODE_480I     0
#define VIDEO_MODE_240P     1
#define VIDEO_MODE_1280X240 2
#define VIDEO_MODE_1920X240 3
#define VIDEO_MODE_2560X240 4
#define VIDEO_MODE_288P     5  /* PAL-50 288p real (312 lineas totales) */
#define VIDEO_MODE_PAL240   6  /* PAL-50 240p (reserva, 312 lineas totales) */

static DWORD mmio_read(DWORD off) {
    DWORD val;
    __sync();
    val = GadgetRd(0x7FC80000u + off);
    __emit(0x7C0006AC); /* eieio */
    return val;
}

static void mmio_write(DWORD off, DWORD val) {
    __sync();
    GadgetWr(val, 0x7FC80000u + off);
    __emit(0x7C0006AC); /* eieio */
}

typedef struct _KPATCH {
    DWORD addr;
    DWORD val;
} KPATCH;

/* v3.1 brightness fix (issue #2): HANA registers 0x26 and 0x28 are analog
 * video levels (black level, brightness, contrast / DAC calibration), not
 * timing.  They depend on the console model and on the user's "Black level"
 * setting in the dashboard.  The old code forced hardcoded values from one
 * console dump (both in these kernel tables and in hana_write_4), which made
 * the image look brighter and discarded the user's setting until the next
 * 240p switch.  We no longer patch or write those two registers at all: the
 * kernel/dashboard keeps owning them and 240p only changes timings. */
static const KPATCH g_patches_240p[] = {
    { 0x800582C8, 0x2601820C },
    { 0x800582CC, 0x23232323 },
    { 0x800D04C0, 0x392A0000 },
    { 0x800CF540, 0x60000000 },
    { 0x800CF544, 0x60000000 },
};

static const KPATCH g_patches_480i[] = {
    { 0x800582C8, 0x2651B20D },
    { 0x800582CC, 0x67672323 },
    { 0x800D04C0, 0x392A0001 },
    { 0x800CF540, 0x81610050 },
    { 0x800CF544, 0x556B4B6C },
};

static int   g_active_mode    = VIDEO_MODE_480I;
static int   g_native_mode    = VIDEO_MODE_2560X240; /* Fixed 2560x240 Super-Resolution for native 360 & XBLA */

__declspec(noinline) static void patch_word_icache(DWORD addr, DWORD val) {
    volatile DWORD* ptr = (volatile DWORD*)addr;
    *ptr = val;
    __dcbst(0, (void*)addr);
    __sync();
    __emit(0x7C001FAC); /* icbi r0, r3 */
    __sync();
    __emit(0x4C00012C); /* isync */
}

static void apply_patches(const KPATCH* p, int count) {
    int i;
    for (i = 0; i < count; i++) {
        patch_word_icache(p[i].addr, p[i].val);
    }
}

static void hana_write_both(DWORD reg, DWORD val) {
    DWORD orig7938;
    LARGE_INTEGER_K delay5ms;
    delay5ms.QuadPart = -50000LL;
    VdWriteAna(reg, val);
    KeDelayExecutionThread(0, FALSE, &delay5ms);
    orig7938 = mmio_read(0x7938);
    mmio_write(0x7938, orig7938 & ~1u);
    mmio_write(0x7910, 1u);
    mmio_write(0x7900, 1u);
    CGpuWrite(reg, val);
    mmio_write(0x7938, orig7938);
}

/* Writes only the digital video timing registers (0x15/0x16) of the 240p or
 * 480i mode.  HANA 0x26/0x28 (analog levels / black level) are intentionally
 * left untouched so the console keeps its own calibration and the user's
 * dashboard setting. */
static void hana_write_2(DWORD v15, DWORD v16) {
    DWORD orig7938;
    hana_write_both(0x15u, v15);
    hana_write_both(0x16u, v16);
    orig7938 = mmio_read(0x7938);
    mmio_write(0x7938, orig7938 & ~1u);
    mmio_write(0x7910, 1u);
    mmio_write(0x7900, 1u);
    CGpuWrite(0x00u, 0x0000005Eu);
    mmio_write(0x7938, orig7938);
}

static int   g_sharp_applied = 0;
static DWORD g_sharp_6584    = 0;
static DWORD g_sharp_6594    = 0;

static int is_240p_active(void) {
    return (*(volatile DWORD*)0x800582C8 == 0x2601820Cu) ? 1 : 0;
}

/* Writes Xenos D1SCL 100% pure Nearest-Neighbor (FilterType 7, unity = 512)
 * into coefficient RAM (0x6578 = bank_index, 0x657C = data port).
 *  - bank_index 0x00000000 = Vertical   (v_taps = (r6594 & 7) + 1)
 *  - bank_index 0x00020000 = Horizontal (h_taps = ((r6594 >> 8) & 0xF) + 1)
 * Must be called with D1SCL locked (0x65CC = 0x00010000) and disabled (0x6590 = 0). */
static void write_nearest_coefs(DWORD taps, DWORD bank_index) {
    int total, lo_idx, hi_idx, phase, idx;
    if (taps < 1u || taps > 10u) return;
    mmio_write(0x6578, bank_index);
    total  = 16 * (int)taps;
    lo_idx = (total - 16) / 2;
    hi_idx = (total + 16) / 2;
    for (phase = 0; phase < 9; phase++) {
        for (idx = (int)taps - 1; idx >= 0; idx -= 2) {
            int tap_lo = idx;
            int tap_hi = idx - 1;
            DWORD w_lo = (tap_lo * 16 + phase >= lo_idx && tap_lo * 16 + phase < hi_idx) ? 512u : 0u;
            DWORD w_hi = (tap_hi >= 0 && tap_hi * 16 + phase >= lo_idx && tap_hi * 16 + phase < hi_idx) ? 512u : 0u;
            DWORD hi_valid = (tap_hi >= 0) ? 0x80000000u : 0u;
            DWORD word = hi_valid | (w_hi << 19) | 0x00008000u | (w_lo << 3);
            mmio_write(0x657C, word);
        }
    }
}

/* Writes a 50/50 2-tap vertical deflicker filter (256 + 256 = 512) into Bank 0
 * when restoring 480i so interlaced dashboards/menus have zero interlace twitter. */
static void write_480i_v_deflicker_coefs(DWORD v_taps) {
    int phase, idx, center_lo, center_hi;
    if (v_taps < 2u || v_taps > 10u) return;
    center_lo = (int)v_taps / 2;
    center_hi = center_lo - 1;
    mmio_write(0x6578, 0x00000000u);
    for (phase = 0; phase < 9; phase++) {
        for (idx = (int)v_taps - 1; idx >= 0; idx -= 2) {
            int tap_lo = idx;
            int tap_hi = idx - 1;
            DWORD w_lo = (tap_lo == center_lo || tap_lo == center_hi) ? 256u : 0u;
            DWORD w_hi = (tap_hi >= 0 && (tap_hi == center_lo || tap_hi == center_hi)) ? 256u : 0u;
            DWORD hi_valid = (tap_hi >= 0) ? 0x80000000u : 0u;
            DWORD word = hi_valid | (w_hi << 19) | 0x00008000u | (w_lo << 3);
            mmio_write(0x657C, word);
        }
    }
}

/* v2.23: set every tick by WorkerThread -> 1 while a live 'S240' 240p Dream beacon exists. */
static int g_in_dream = 0;

/* v3.1: espera de arranque por proceso de core.  Cambiar a 240p mientras el
 * core crea su device D3D hacia que el primer lanzamiento fallara (y que
 * xbox64 se quedara en negro).  Se mantiene 480i unos ticks y luego se
 * aplica el raster. */
static PVOID g_last_beacon = NULL;
static int   g_core_boot_wait = 0;

/* v3.1: consola arrancada en 480p (monitor progresivo). No se toca el modo. */
static int g_native_480p = 0;

/* v3.1: lectura de los registros ANA (PLL de video) por el canal SMC.
 * Mismo protocolo que libxenon: mensaje 0x11 / 0x10, subcomando 5. */
static int smc_ana_read(int addr, DWORD *val)
{
    unsigned char in[16];
    unsigned char out[16];
    int i;
    for (i = 0; i < 16; i++) { in[i] = 0; out[i] = 0; }
    in[0] = 0x11;
    in[1] = 0x10;
    in[2] = 5;
    in[3] = 0x80 | 0x70;
    in[5] = 0xF0;
    in[6] = (unsigned char)addr;
    HalSendSMCMessage(in, out);
    if (out[1] != 0) return -1;
    *val = (DWORD)out[4] | ((DWORD)out[5] << 8) |
           ((DWORD)out[6] << 16) | ((DWORD)out[7] << 24);
    return 0;
}

#define V_INC_240P_MAX 0x00900000u /* 0x65C4 <= this -> native 240p source (1.0 = 0x00800000) */

/* Odd-field V_INIT (0x65DC) and Even-field V_INIT (0x65C8) for 240p anti-bounce.
 *  RUTA A (240p Dream / native 240p source): identical to v2.22 -> 0x65DC = v_init - 0x00010000.
 *  RUTA B (native 360 / XBLA, 480p-720p source):
 *    - shift = ((v_inc >> 7) + 0x800u) & ~0xFFFu (aligned to HW register step).
 *    - Floor of 0x00020000 on odd field (0x65DC) for 5-tap scaler:
 *      if v_init >= shift + 0x00020000: even = v_init, odd = v_init - shift
 *      if v_init < shift + 0x00020000:  odd = 0x00020000, even = 0x00020000 + shift. */
static void calc_v_inits(DWORD v_init_in, DWORD* p_even, DWORD* p_odd) {
    DWORD v_inc = mmio_read(0x65C4);
    if (g_in_dream || v_inc <= V_INC_240P_MAX) {
        /* RUTA A: exact v2.22 behaviour */
        *p_even = v_init_in;
        *p_odd  = (v_init_in >= 0x00010000u) ? (v_init_in - 0x00010000u) : v_init_in;
        return;
    }

    /* RUTA B: native 360 / XBLA games */
    {
        DWORD raw_shift = v_inc >> 7;
        /* Hardware registers 0x65C8 / 0x65DC mask off low fractional bits (~0xFFF). Round cleanly. */
        DWORD shift = (raw_shift + 0x800u) & ~0xFFFu;
        if (shift == 0u) shift = 0x00010000u;

        if (v_init_in >= (shift + 0x00020000u)) {
            *p_even = v_init_in;
            *p_odd  = v_init_in - shift;
        } else {
            /* 720p 16:9 / letterbox: lift both fields so 5-tap filter has safe headroom */
            *p_odd  = 0x00020000u;
            *p_even = 0x00020000u + shift;
        }
    }
}

static void sync_240p_mmio(void) {
    DWORD d, r6584, r6594, v_inc, src_w, v_taps, h_taps;
    DWORD cur_even, want_even, want_odd;
    int need_coefs;

    r6584  = mmio_read(0x6584);
    r6594  = mmio_read(0x6594);
    v_inc  = mmio_read(0x65C4);

    /* Never touch CRTC/scaler locks while the GPU is mid-reset or blanked */
    if (!g_in_dream && (r6584 == 0u || r6594 == 0u || v_inc == 0u)) {
        return;
    }

    src_w  = (r6584 >> 16) & 0xFFFFu;
    v_taps = (r6594 & 0x7u) + 1u;
    h_taps = ((r6594 >> 8) & 0xFu) + 1u;
    need_coefs = (r6594 != 0u && (!g_sharp_applied || r6584 != g_sharp_6584 || r6594 != g_sharp_6594)) ? 1 : 0;

    mmio_write(0x60E8, 1);
    mmio_write(0x65CC, 0x00010000);
    mmio_write(0x6010, 0x20B);
    mmio_write(0x6030, 1);
    mmio_write(0x6528, 0); /* D1MODE_DATA_FORMAT = 0 (Progressive, per 0x800C5DF8) */

    d = mmio_read(0x6538) & 0xFFFFu;
    mmio_write(0x6538, (d << 16) | d);

    cur_even = mmio_read(0x65C8);
    calc_v_inits(cur_even, &want_even, &want_odd);

    if (cur_even != want_even) {
        mmio_write(0x65C8, want_even);
    }
    mmio_write(0x65DC, want_odd);

    /* Only disable scaler and reload coefficient RAM when geometry/taps actually changed.
     * Avoids interrupting active D1SCL scanout during minor V_INIT/field resyncs. */
    if (need_coefs) {
        mmio_write(0x6590, 0);
        write_nearest_coefs(v_taps, 0x00000000u);
        if (src_w > 0u && src_w <= 640u) {
            write_nearest_coefs(h_taps, 0x00020000u);
        }
        mmio_write(0x6590, 1);
        g_sharp_6584    = r6584;
        g_sharp_6594    = r6594;
        g_sharp_applied = 1;
    }

    mmio_write(0x6578, 0);
    mmio_write(0x65CC, 0);
    mmio_write(0x60E8, 0);
}

static int needs_240p_mmio_sync(void) {
    DWORD r6538 = mmio_read(0x6538);
    DWORD r65c8 = mmio_read(0x65C8);
    DWORD r65dc = mmio_read(0x65DC);
    DWORD r6584 = mmio_read(0x6584);
    DWORD r6594 = mmio_read(0x6594);
    DWORD want_even, want_odd;
    if (!g_in_dream && (r6584 == 0u || r6594 == 0u || mmio_read(0x65C4) == 0u)) {
        return 0;
    }
    calc_v_inits(r65c8, &want_even, &want_odd);
    if (mmio_read(0x6010) != 0x20Bu ||
        mmio_read(0x6030) != 1u ||
        mmio_read(0x6528) != 0u ||
        (r6538 >> 16) != (r6538 & 0xFFFFu) ||
        r65c8 != want_even ||
        r65dc != want_odd ||
        !g_sharp_applied ||
        r6584 != g_sharp_6584 ||
        r6594 != g_sharp_6594 ||
        mmio_read(0x6578) != 0u) {
        return 1;
    }
    return 0;
}

static int   g_saved_480i_valid = 0;
static DWORD g_saved_6014       = 0x00260206u;
static DWORD g_saved_6018       = 0x00060000u;
static DWORD g_saved_6528       = 0u;
static DWORD g_saved_6538       = 0u;
static DWORD g_saved_6584       = 0u;
static DWORD g_saved_6594       = 0u;
static DWORD g_saved_65c8       = 0u;
static DWORD g_saved_65dc       = 0u;

static void save_480i_mmio_snapshot(void) {
    if (mmio_read(0x6010) == 0x20Cu && mmio_read(0x6110) != 0u) {
        g_saved_6014 = mmio_read(0x6014);
        g_saved_6018 = mmio_read(0x6018);
        g_saved_6528 = mmio_read(0x6528);
        g_saved_6538 = mmio_read(0x6538);
        g_saved_6584 = mmio_read(0x6584);
        g_saved_6594 = mmio_read(0x6594);
        g_saved_65c8 = mmio_read(0x65C8);
        g_saved_65dc = mmio_read(0x65DC);
        g_saved_480i_valid = 1;
    }
}

static void enable_240p_mode(int mode) {
    if (mode <= 0) mode = VIDEO_MODE_240P;

    /* Snapshot native 480i CRTC/scaler registers before switching so disable_240p() can restore them cleanly */
    if (!is_240p_active()) {
        save_480i_mmio_snapshot();
    }

    apply_patches(g_patches_240p, 5);
    hana_write_2(0x2601820Cu, 0x23232323u);

    g_sharp_applied = 0;
    sync_240p_mmio();
    g_active_mode = mode;
}

static void disable_240p(void) {
    DWORD even_cnt, even_v_init, odd_v_init, r6584, r6594, v_taps, cur_surf, orig7938;
    int snap_matches;
    LARGE_INTEGER_K delay20ms;
    delay20ms.QuadPart = -200000LL; /* 20ms (~1 NTSC frame) for clean interlaced sync latch */

    apply_patches(g_patches_480i, 5);
    hana_write_2(0x2651B20Du, 0x67672323u);

    r6584  = mmio_read(0x6584);
    r6594  = mmio_read(0x6594);
    v_taps = (r6594 & 0x7u) + 1u;
    snap_matches = (g_saved_480i_valid && r6584 == g_saved_6584 && r6594 == g_saved_6594) ? 1 : 0;

    /* 1. Restore Xenos CRTC + D1SCL to exact 480i interlaced timings */
    mmio_write(0x60E8, 1);
    mmio_write(0x65CC, 0x00010000);
    mmio_write(0x6010, 0x20C);
    mmio_write(0x6014, g_saved_480i_valid ? g_saved_6014 : 0x00260206u);
    mmio_write(0x6018, g_saved_480i_valid ? g_saved_6018 : 0x00060000u);
    mmio_write(0x6030, 1);
    mmio_write(0x6528, g_saved_480i_valid ? g_saved_6528 : 0u);

    if (snap_matches && g_saved_6538 != 0u) {
        mmio_write(0x6538, g_saved_6538);
    } else {
        even_cnt = mmio_read(0x6538) & 0xFFFFu;
        mmio_write(0x6538, ((even_cnt + 1u) << 16) | even_cnt);
    }

    if (snap_matches && (g_saved_65c8 != 0u || g_saved_65dc != 0u)) {
        mmio_write(0x65C8, g_saved_65c8);
        mmio_write(0x65DC, g_saved_65dc);
    } else {
        even_v_init = mmio_read(0x65C8);
        odd_v_init = (even_v_init == 0x00040000u) ? 0x00060000u : (even_v_init + 0x00020000u);
        mmio_write(0x65DC, odd_v_init);
    }

    if (r6594 != 0u) {
        mmio_write(0x6590, 0);
        write_480i_v_deflicker_coefs(v_taps);
        mmio_write(0x6590, 1);
    }

    mmio_write(0x6578, 0);
    mmio_write(0x65CC, 0);
    mmio_write(0x60E8, 0);

    /* 2. Force a clean framebuffer present latch (0x6110) + HANA commit after 1 frame
     * so 480i locks cleanly without flicker or needing the Xbox Guide button. */
    KeDelayExecutionThread(0, FALSE, &delay20ms);
    cur_surf = mmio_read(0x6110);
    if (cur_surf != 0u) {
        mmio_write(0x6110, cur_surf);
    }
    orig7938 = mmio_read(0x7938);
    mmio_write(0x7938, orig7938 & ~1u);
    mmio_write(0x7910, 1u);
    mmio_write(0x7900, 1u);
    CGpuWrite(0x00u, 0x0000005Eu);
    mmio_write(0x7938, orig7938);

    g_saved_480i_valid = 0;
    g_sharp_applied = 0;
    g_active_mode = VIDEO_MODE_480I;
}

/* ==== v3.1: 1280x240 / 1920x240 / 2560x240 real raster ====================
 *
 * Phase 2/3 of the 240p Sync plan.  These modes keep the 15.7 kHz line rate
 * and only widen the active part of the line, which is what a 15 kHz CRT
 * needs.  Two pieces have to change together:
 *
 *   1. HANA pixel PLL (ANA registers 0xD0..0xD3).  The values below are the
 *      known-good per-mode ANA dumps from libxenon's hardware captures:
 *        27.00 MHz -> 480p profile
 *        74.25 MHz -> 720p profile
 *      (54 MHz has no captured profile yet, so 1920/2560 use 74.25 MHz.)
 *   2. Xenos CRTC horizontal registers 0x6000/0x6004/0x6008.
 *
 * The vertical 240p conversion is the same proven trick used by v3.0
 * (0x6010 = 524, 0x6030 = 1, 0x6528 = 0).  Every experiment auto-reverts
 * after 10 seconds unless the user confirms with A, so a mode the TV does
 * not accept cannot leave the console in a black screen.
 * ======================================================================== */

typedef struct _WIDE_MODE {
    int    width;
    int    height;         /* active lines: 240 (NTSC) or 288 (PAL) */
    int    clock_mhz;      /* 27 = 27.00 MHz, 74 = 74.25 MHz */
    int    htotal;
    int    hsync_start;
    int    hsync_end;
    int    hblank_start;
    int    hblank_end;
    DWORD  vtotal_reg;     /* 0x6010: total lines - 1 */
    DWORD  vblank_reg;     /* 0x6014 */
    DWORD  vsync_reg;      /* 0x6018 */
} WIDE_MODE;

static const WIDE_MODE g_wide_modes[] = {
    /* 1280x240: PLL VGA real (25.175 MHz) / 1600 = 15.734 kHz, 80% activo. */
    { 1280, 240, 25, 1600, 0, 0, 0, 0, 0x20Bu, 0x00260206u, 0x00060000u },
    /* 2560x240: 74.25 MHz / 4720 = 15.731 kHz, 54% activo. */
    { 2560, 240, 74, 4720, 0, 0, 0, 0, 0x20Bu, 0x00260206u, 0x00060000u },
    /* 1920 se sirve con el raster de 2560. */
    { 1920, 240, 74, 4720, 0, 0, 0, 0, 0x20Bu, 0x00260206u, 0x00060000u },
    /* ---- PAL 288p (312 lineas, 50 Hz) ---- */
    { 1280, 288, 25, 1612, 0, 0, 0, 0, 0x26Fu, 0x002C026Cu, 0x00060000u },
    { 2560, 288, 74, 4752, 0, 0, 0, 0, 0x26Fu, 0x002C026Cu, 0x00060000u },
    { 1920, 288, 74, 4752, 0, 0, 0, 0, 0x26Fu, 0x002C026Cu, 0x00060000u },
};

/* 54 MHz variants: same geometry as the engine proposes, used only with the
 * experimental PLL candidates (see g_pll_profiles sel 1/2). */
static const WIDE_MODE g_wide54_modes[] = {
    { 2560, 240, 54, 3432, 2640, 2900, 2560, 3432, 0x20Bu, 0x00260206u, 0x00060000u },
    { 2560, 288, 54, 3456, 2670, 3016, 2560, 3456, 0x26Fu, 0x002C026Cu, 0x00060000u },
};

typedef struct _PLL_PROFILE {
    int   clock_mhz;
    int   sel;          /* 0 = auto/known, 1/2 = 54 MHz candidates */
    DWORD c0, c1;       /* ANA 0x0C / 0x0D: banco del PLL */
    DWORD d0, d1, d2, d3;
} PLL_PROFILE;

/* Captured ANA PLL register values (libxenon per-mode hardware dumps).
 * The two 54 MHz entries are HYPOTHESES: 54 MHz is not an official Xbox 360
 * mode, so no dump exists.  They are only used by the experimental test and
 * always auto-revert after 10 s unless the user confirms with A. */
static const PLL_PROFILE g_pll_profiles[] = {
    /* 0x0C/0x0D seleccionan el banco del PLL; despues se escriben D0..D3.
     * El valor 0x860000D0 de 0x0C es el que usa ESTA consola en 480p (volcado
     * real); D0..D3 son los de la familia Corona, que coincide en 0x0D-0x0F. */
    { 13, 0, 0xD8000000u, 0x00000001u, 0x44ECF050u, 0x006E0654u, 0x02D98327u, 0x1B02659Du },
    { 25, 0, 0x860000D0u, 0x00000009u, 0x44904830u, 0x008F0510u, 0x02D90E38u, 0x1B02659Du },
    { 27, 0, 0x860000D0u, 0x00000009u, 0x44904830u, 0x008F0510u, 0x02D90E38u, 0x1B02659Du },
    { 74, 0, 0x8E0000D0u, 0x00000009u, 0x44BC2040u, 0x00B60870u, 0x02D91462u, 0x1B02659Du },
    { 54, 1, 0x860000D0u, 0x00000009u, 0x44904830u, 0x008F0510u, 0x02D90E38u, 0x1B02659Du },
    { 54, 2, 0x8E0000D0u, 0x00000009u, 0x44BC2040u, 0x00B60870u, 0x02D91462u, 0x1B02659Du },
};

static int   g_wide_active      = 0;
static int   g_wide_width       = 0;
static int   g_wide_test        = 0;   /* 1 = waiting for A confirmation */
static int   g_wide_test_ticks  = 0;
static DWORD g_wide_saved_6000  = 0;
static DWORD g_wide_saved_6004  = 0;
static DWORD g_wide_saved_6008  = 0;
static DWORD g_wide_saved_600C  = 0;
static DWORD g_wide_saved_pll[4] = { 0, 0, 0, 0 };

static int wide_norm_w(int width) {
    return (width == 1920) ? 2560 : width;
}

static const WIDE_MODE *wide_find(int width, int height) {
    int i;
    /* 1920x240 at 74.25 MHz only has a 40.7% active window (the worst of all
     * wide modes).  2560 uses the same clock with a much better 54.2%, so a
     * 1920 request is served with the 2560 raster.  The core texture is still
     * 1920 wide; only the scanout timing changes. */
    if (width == 1920) width = 2560;
    for (i = 0; i < (int)(sizeof(g_wide_modes) / sizeof(g_wide_modes[0])); i++) {
        if (g_wide_modes[i].width == width && g_wide_modes[i].height == height) {
            return &g_wide_modes[i];
        }
    }
    return NULL;
}

static const PLL_PROFILE *pll_find_sel(int clock_mhz, int sel) {
    int i;
    for (i = 0; i < (int)(sizeof(g_pll_profiles) / sizeof(g_pll_profiles[0])); i++) {
        if (g_pll_profiles[i].clock_mhz == clock_mhz &&
            g_pll_profiles[i].sel == sel) {
            return &g_pll_profiles[i];
        }
    }
    return NULL;
}

static const PLL_PROFILE *pll_find(int clock_mhz) {
    return pll_find_sel(clock_mhz, 0);
}

/* ANA-only write: no CGpuWrite mirror, the PLL lives in HANA only. */
static void ana_write_only(DWORD reg, DWORD val) {
    LARGE_INTEGER_K delay2ms;
    delay2ms.QuadPart = -20000LL;
    VdWriteAna(reg, val);
    KeDelayExecutionThread(0, FALSE, &delay2ms);
}

static void wide_pll_apply(const PLL_PROFILE *p);
static void pll_program(DWORD c0, DWORD c1, DWORD d0, DWORD d1, DWORD d2, DWORD d3);

static DWORD g_pll_orig[6] = { 0, 0, 0, 0, 0, 0 };
static int   g_pll_orig_valid = 0;

/* Guardamos el PLL real de la consola leyendolo por SMC antes de tocarlo.
 * Restaurarlo es obligatorio: si nos quedamos con el PLL de 1:1, al salir del
 * juego el CRTC vuelve a 480i pero el reloj de pixeles sigue siendo el ancho
 * y el TV pierde la sincronia (imagen distorsionada permanente). */
static int g_pll_changed = 0;

/* v3.1 final: SIN acceso SMC en caliente.  Leer el PLL por SMC desde el hilo
 * del plugin bloqueaba la consola al cambiar de resolucion en el OSD.  Como
 * el 1:1 ancho ya no existe, el PLL solo se toca en modos SD y alli no hace
 * falta leerlo: no se cambia el reloj. */
static void wide_pll_save(void) {
    g_pll_orig_valid = 0;
}

static void wide_pll_restore(void) {
    if (!g_pll_changed) return;
    g_pll_changed = 0;
    if (g_pll_orig_valid) {
        /* Con la MISMA secuencia de reset: si solo se devuelven los valores,
         * el PLL sigue emitiendo el reloj ancho y el menu queda distorsionado
         * hasta reiniciar. */
        pll_program(g_pll_orig[0], g_pll_orig[1],
                    g_pll_orig[2], g_pll_orig[3], g_pll_orig[4], g_pll_orig[5]);
        return;
    }
    wide_pll_apply(pll_find(13));
}

/* ==== diagnostico ANA (PLL) =============================================
 * Guardamos el PLL real en SD (al arrancar) y el leido de vuelta despues de
 * programar un modo ancho.  El launcher lo escribe en t240_diag.txt, asi
 * sabemos si las escrituras ANA se aceptan y si el reloj cambia de verdad. */
static const DWORD g_ana_regs[6] = { 0x0Cu, 0x0Du, 0xD0u, 0xD1u, 0xD2u, 0xD3u };
static DWORD g_ana_sd[6]   = { 0, 0, 0, 0, 0, 0 };
static DWORD g_ana_wide[6] = { 0, 0, 0, 0, 0, 0 };
static int   g_ana_sd_valid = 0;
static int   g_ana_wide_valid = 0;

static void ana_dump6(DWORD *out) {
    int i;
    for (i = 0; i < 6; i++) {
        DWORD v = 0;
        if (smc_ana_read((int)g_ana_regs[i], &v) != 0) v = 0xDEADBEEFu;
        out[i] = v;
    }
}
static void ana_wait_ms(int ms) {
    LARGE_INTEGER_K d;
    d.QuadPart = -(LONGLONG)ms * 10000LL;
    KeDelayExecutionThread(0, FALSE, &d);
}

/* Secuencia REAL de arranque del PLL de HANA (la que usa libxenon para los
 * modos progresivos).  Sin el pulso de reset en 0xCD/0xCF el chip acepta los
 * divisores pero NO los aplica.  Se usa tanto para entrar como para volver. */
static void pll_program(DWORD c0, DWORD c1, DWORD d0, DWORD d1, DWORD d2, DWORD d3) {
    DWORD rd = 0, rd2 = 0, r30;
    (void)smc_ana_read(0xCD, &rd);
    ana_write_only(0xCDu, 0x62u);
    ana_write_only(0xD0u, d0 & ~0x04000000u);
    ana_write_only(0xD1u, d1);
    if (smc_ana_read(0xD2, &rd2) == 0)
        ana_write_only(0xD2u, (rd2 & 0xFFFF0000u) | (d2 & 0x0000FFFFu));
    else
        ana_write_only(0xD2u, d2);
    ana_write_only(0xCFu, 0x0854ACC0u);
    ana_wait_ms(1);
    if (smc_ana_read(0xCD, &rd) == 0) ana_write_only(0xCDu, rd | 0x10u);
    ana_wait_ms(1);
    if (smc_ana_read(0xCD, &rd) == 0) ana_write_only(0xCDu, rd & ~0x40u);
    ana_wait_ms(1);
    ana_write_only(0xD3u, 0x1B0A659Du);
    ana_wait_ms(1);
    ana_write_only(0xD3u, d3);
    if (smc_ana_read(0xCF, &rd) == 0) {
        r30 = rd | 0x40000000u;
        ana_write_only(0xCFu, r30);
        ana_wait_ms(1);
        ana_write_only(0xCFu, r30 & ~0x40000000u);
        ana_write_only(0xCFu, r30 & ~0x08000000u);
    }
    if (d0 & 0x04000000u) {
        if (smc_ana_read(0xD0, &rd) == 0)
            ana_write_only(0xD0u, rd | 0x04000000u);
    }
    ana_write_only(0x0Du, c1);
    ana_write_only(0x0Cu, c0);
}

static void wide_pll_apply(const PLL_PROFILE *p) {
    if (!p) return;
    if (p->clock_mhz < 20) {
        /* Modo SD: el reloj de pixeles no se toca.  Escribir el PLL aqui
         * desestabilizaba la salida y el SMC colgaba la consola. */
        return;
    }
    pll_program(p->c0, p->c1, p->d0, p->d1, p->d2, p->d3);
    g_pll_changed = 1;
}
static DWORD g_wide_vtotal_reg = 0;   /* actual 0x6010 value (refresh matched) */
static DWORD g_core_fps_x100  = 0;    /* core fps * 100, from the beacon */
static int   g_wide_pll_sel   = 0;    /* 0 auto, 1/2 = 54 MHz candidates */
static int   g_wide_hold      = 0;    /* 1 = per-game override, no auto-revert */
static int   g_wide_engine    = 0;    /* 1 = modeline computed by sr_timing */
static WIDE_MODE g_wide_cur;          /* exact mode currently programmed */
static int   g_crt_vactive    = 0;    /* real active lines, 0 = 240/288 */
static int   g_crt_hsize      = 100;  /* horizontal zoom % */
static int   g_crt_hshift     = 0;    /* signed pixels */
static int   g_crt_vshift     = 0;    /* signed lines */
static int   g_ml_valid       = 0;    /* manual modeline requested */
static DWORD g_ml_clock       = 0;
static DWORD g_ml_htotal      = 0;
static DWORD g_ml_hsync_s     = 0;
static DWORD g_ml_hsync_e     = 0;
static DWORD g_ml_vtotal_hl   = 0;

/* Refresh-matched vertical total.
 * The Xenos generator counts half-lines, so   vfreq = 2 * hfreq / vtotal.
 * 59.94 Hz -> 525 half-lines (0x20C), 60.05 -> 524 (0x20B), PAL 50 -> 625. */
static double wide_clock_hz(int mhz);

static DWORD wide_vtotal_for(const WIDE_MODE *m) {
    double pclk = wide_clock_hz(m->clock_mhz);
    double hfreq = pclk / (double)m->htotal;
    double fps = (double)g_core_fps_x100 / 100.0;
    int hl;

    if (fps < 45.0 || fps > 75.0) return m->vtotal_reg;
    /* PAL: keep the proven 312-line raster (624 half-lines, 50.08 Hz).
     * Only NTSC uses the refresh-matched half-line total. */
    if (fps < 55.0) return m->vtotal_reg;

    hl = (int)floor(2.0 * hfreq / fps + 0.5);
    if (hl < m->height * 2 + 2) hl = m->height * 2 + 2;
    return (DWORD)(hl - 1);
}

static double wide_clock_hz(int mhz) {
    if (mhz == 25) return 25.175e6;
    if (mhz == 27) return 27.0e6;
    if (mhz == 54) return 54.0e6;
    if (mhz >= 70) return 74.25e6;
    return 13.5e6;
}

/* Timing horizontal real de 15 kHz: sync 4.7 us, back porch 5.7 us, activo y
 * el resto como front porch.  Asi el pulso de sincronismo mide lo que espera
 * un TV (0.6 us con 16 px a 25 MHz NO engancha) y la ventana activa queda
 * centrada. */
static void wide_h_regs(const WIDE_MODE *m, DWORD *out_total, DWORD *out_blank,
                        DWORD *out_sync, int *out_lead) {
    double clk = wide_clock_hz(m->clock_mhz);
    int sync = (int)(clk * 4.7e-6 + 0.5);
    int back = (int)(clk * 5.7e-6 + 0.5);
    int lead = sync + back;
    int max_lead = m->htotal - m->width - 16;
    if (sync < 16) sync = 16;
    if (max_lead < 16) max_lead = 16;
    if (lead > max_lead) lead = max_lead;
    *out_total = (DWORD)(m->htotal - 1);
    *out_blank = ((DWORD)lead << 16) | (DWORD)(lead + m->width);
    *out_sync  = (DWORD)sync << 16;
    if (out_lead) *out_lead = lead;
}
static void wide_write_h(const WIDE_MODE *m) {
    DWORD vtotal = g_wide_engine ? m->vtotal_reg : wide_vtotal_for(m);
    DWORD htotal_reg, hblank_reg, hsync_reg;
    if (vtotal != 0u) g_wide_vtotal_reg = vtotal;
    wide_h_regs(m, &htotal_reg, &hblank_reg, &hsync_reg, NULL);
    mmio_write(0x60E8, 1);
    mmio_write(0x65CC, 0x00010000);
    mmio_write(0x6000, htotal_reg);
    mmio_write(0x6004, hblank_reg);
    mmio_write(0x6008, hsync_reg);
    mmio_write(0x600C, 0);
    mmio_write(0x6010, (vtotal != 0u) ? vtotal : m->vtotal_reg);
    mmio_write(0x6014, m->vblank_reg);
    mmio_write(0x6018, m->vsync_reg);
    mmio_write(0x601C, 0);
    mmio_write(0x6030, 1);
    mmio_write(0x6528, 0);
    mmio_write(0x65CC, 0);
    mmio_write(0x60E8, 0);
}
/* True when the CRTC no longer holds the wide H timing we programmed. */
static int wide_needs_sync(void) {
    const WIDE_MODE *m;
    if (!g_wide_active) return 0;
    m = &g_wide_cur;
    if (!m->htotal) return 0;
    if (mmio_read(0x6000) != (DWORD)(m->htotal - 1)) return 1;
    {
        DWORD t, b, s;
        wide_h_regs(m, &t, &b, &s, NULL);
        if (mmio_read(0x6004) != b) return 1;
        if (mmio_read(0x6008) != s) return 1;
    }
    if (mmio_read(0x6010) != ((g_wide_vtotal_reg != 0u) ? g_wide_vtotal_reg : m->vtotal_reg)) return 1;
    return 0;
}

static void enable_wide_240p(int width, int height) {
    const WIDE_MODE *m = NULL;
    const PLL_PROFILE *p;
    int i;

    /* 54 MHz candidates only make sense at 2560 (the only mode that needs it) */
    if (g_wide_pll_sel > 0 && width >= 1920) {
        for (i = 0; i < (int)(sizeof(g_wide54_modes) / sizeof(g_wide54_modes[0])); i++) {
            if (g_wide54_modes[i].height == ((height == 288) ? 288 : 240)) {
                m = &g_wide54_modes[i];
                break;
            }
        }
    }
    if (!m) m = wide_find(width, height);
    if (!m && height != 240 && height != 288) return;
    if (!m) m = wide_find(width, 240);
    if (!m) return;
    /* v3.1 final: sin raster ancho (ventana del codificador = 640). */
    if (m->width > 640) return;
    width = m->width;

    if (!g_wide_active) {
        g_wide_saved_6000 = mmio_read(0x6000);
        g_wide_saved_6004 = mmio_read(0x6004);
        g_wide_saved_6008 = mmio_read(0x6008);
        g_wide_saved_600C = mmio_read(0x600C);
        wide_pll_save();
    }

    if (!is_240p_active()) save_480i_mmio_snapshot();

    apply_patches(g_patches_240p, 5);
    hana_write_2(0x2601820Cu, 0x23232323u);

    p = pll_find_sel(m->clock_mhz, (m->clock_mhz == 54) ? g_wide_pll_sel : 0);
    wide_pll_apply(p);
    g_wide_engine = 0;
    g_wide_cur = *m;
    wide_write_h(m);

    g_sharp_applied = 0;
    g_wide_active = 1;
    g_wide_width  = m->width;
    /* Per-game overrides (wide_hold) must stay until the game exits; manual
     * menu tests keep the 10 s auto-revert safety. */
    g_wide_test   = g_wide_hold ? 0 : 1;
    g_wide_test_ticks = 0;
    g_active_mode = (m->width >= 2560) ? VIDEO_MODE_2560X240
                  : (m->width >= 1920) ? VIDEO_MODE_1920X240
                                       : VIDEO_MODE_1280X240;
    if (m->height == 288) g_active_mode = VIDEO_MODE_288P;
}

/* v3.1: real 1:1 modeline for native widths (256..1024).
 *
 * The timing engine (sr_timing.c) computes the exact horizontal timing for the
 * requested width at the 15 kHz line rate, and the plugin programs it with the
 * captured 13.5 / 27 MHz PLL profiles.  Vertical keeps the proven 240/288-line
 * trick, which is exactly what a 15 kHz CRT expects for a 224/240-line game.
 * No downscaling, no fake super-resolution: the raster really is that wide. */
static int enable_modeline_1to1(int width, int height) {
    sr_source src;
    sr_request req;
    sr_mode m;
    const sr_monitor *mon;
    const PLL_PROFILE *p;
    DWORD vblank, vsync;
    double fps;

    if (width < 256) width = 256;
    if (width > 1024) width = 1024;
    width = (width + 7) & ~7;
    if (height != 240 && height != 288) height = 240;

    mon = (height == 288) ? sr_monitor_pal() : sr_monitor_ntsc();
    fps = (g_core_fps_x100 > 0) ? (double)g_core_fps_x100 / 100.0
                                : (height == 288 ? 50.0 : 59.94);

    memset(&src, 0, sizeof(src));
    src.width = width;
    src.height = height;
    src.refresh = fps;
    memset(&req, 0, sizeof(req));
    req.target_width = width;
    /* Real per-game vertical: 224/240/256/288 lines instead of always 240. */
    if (g_crt_vactive >= 200 && g_crt_vactive <= 288) {
        req.target_height = g_crt_vactive;
    } else {
        req.target_height = (height == 288) ? 288 : 240;
    }
    req.allow_interlace = 0;
    req.max_clock = 3;
    req.h_size_pct = (g_crt_hsize > 0) ? g_crt_hsize : 100;
    req.h_shift    = g_crt_hshift;
    req.v_shift    = g_crt_vshift;

    if (sr_calc(&src, &req, mon, &m) != 0) return 0;
    if (m.pclock_mhz > 28.0 && m.pclock_mhz < 60.0 && g_wide_pll_sel == 0) {
        /* 54 MHz is not derivable: fall back to the known 74.25 profile. */
        req.force_clock = 4;
        if (sr_calc(&src, &req, mon, &m) != 0) return 0;
    }
    if (m.hactive < width) width = m.hactive;

    if (m.pclock_mhz < 20.0)      p = pll_find(13);
    else if (m.pclock_mhz < 40.0) p = pll_find(27);
    else if (m.pclock_mhz < 60.0) p = pll_find_sel(54, g_wide_pll_sel);
    else                          p = pll_find(74);
    if (!p) return 0;

    if (!g_wide_active) {
        g_wide_saved_6000 = mmio_read(0x6000);
        g_wide_saved_6004 = mmio_read(0x6004);
        g_wide_saved_6008 = mmio_read(0x6008);
        g_wide_saved_600C = mmio_read(0x600C);
        wide_pll_save();
    }
    if (!is_240p_active()) save_480i_mmio_snapshot();

    apply_patches(g_patches_240p, 5);
    hana_write_2(0x2601820Cu, 0x23232323u);
    wide_pll_apply(p);

    /* Vertical blanking.  For a real per-game line count the window is
     * centred inside the total; otherwise the proven kernel values are kept. */
    if (m.vactive != ((height == 288) ? 288 : 240) && m.vtotal > m.vactive + 2) {
        int blank = m.vtotal - m.vactive;
        int bend  = blank / 2;
        int bstart = m.vtotal - bend;
        vblank = ((DWORD)bend << 16) | (DWORD)bstart;
    } else {
        vblank = (height == 288) ? 0x002C026Cu : 0x00260206u;
    }
    vsync  = 0x00060000u;

    g_wide_cur.width        = m.hactive;
    g_wide_cur.height       = height;
    g_wide_cur.clock_mhz    = (int)(m.pclock_mhz + 0.5);
    g_wide_cur.htotal       = m.htotal;
    g_wide_cur.hsync_start  = m.hsync_start;
    g_wide_cur.hsync_end    = m.hsync_end;
    g_wide_cur.hblank_start = m.hblank_start;
    g_wide_cur.hblank_end   = m.hblank_end;
    g_wide_cur.vtotal_reg   = (DWORD)(m.vhalflines - 1);
    g_wide_cur.vblank_reg   = vblank;
    g_wide_cur.vsync_reg    = vsync;

    g_wide_engine = 1;
    wide_write_h(&g_wide_cur);

    g_sharp_applied = 0;
    g_wide_active = 1;
    g_wide_width  = m.hactive;
    g_wide_test   = g_wide_hold ? 0 : 1;
    g_wide_test_ticks = 0;
    g_active_mode = (height == 288) ? VIDEO_MODE_288P : VIDEO_MODE_240P;
    return 1;
}

/* Manual modeline (Arcade OSD style).  The frontend parses
 *   modeline=640x240,13.5,858,660,723,524
 * and sends the raw numbers here; the plugin validates them and programs the
 * CRT exactly.  Only the four captured PLL clocks are accepted. */
static int enable_modeline_raw(int width, int height) {
    const PLL_PROFILE *p;
    DWORD vblank, vsync;
    int clk = (int)g_ml_clock;

    if (!g_ml_valid) return 0;
    if (width < 256 || width > 2560) return 0;
    if (height != 240 && height != 288) height = 240;
    if (g_ml_htotal <= (DWORD)width + 8u || g_ml_htotal > 8192u) return 0;
    if (g_ml_hsync_s < (DWORD)width || g_ml_hsync_e <= g_ml_hsync_s ||
        g_ml_hsync_e > g_ml_htotal) return 0;
    if (g_ml_vtotal_hl < (DWORD)(height * 2 + 2)) return 0;

    if (clk >= 1300 && clk < 1800)      p = pll_find(13);
    else if (clk >= 2500 && clk < 3000) p = pll_find(27);
    else if (clk >= 5000 && clk < 6000) p = pll_find_sel(54, g_wide_pll_sel);
    else if (clk >= 7000 && clk <= 7600) p = pll_find(74);
    else return 0;
    if (!p) return 0;

    if (!g_wide_active) {
        g_wide_saved_6000 = mmio_read(0x6000);
        g_wide_saved_6004 = mmio_read(0x6004);
        g_wide_saved_6008 = mmio_read(0x6008);
        g_wide_saved_600C = mmio_read(0x600C);
        wide_pll_save();
    }
    if (!is_240p_active()) save_480i_mmio_snapshot();

    apply_patches(g_patches_240p, 5);
    hana_write_2(0x2601820Cu, 0x23232323u);
    wide_pll_apply(p);

    if (g_crt_vactive >= 200 && g_crt_vactive <= 288) {
        int lines = g_ml_vtotal_hl / 2;
        if (lines > g_crt_vactive + 2) {
            int bend = (lines - g_crt_vactive) / 2;
            int bstart = lines - bend;
            vblank = ((DWORD)bend << 16) | (DWORD)bstart;
        } else {
            vblank = (height == 288) ? 0x002C026Cu : 0x00260206u;
        }
    } else {
        vblank = (height == 288) ? 0x002C026Cu : 0x00260206u;
    }
    vsync = 0x00060000u;

    g_wide_cur.width        = width;
    g_wide_cur.height       = height;
    g_wide_cur.clock_mhz    = clk / 100;
    g_wide_cur.htotal       = (int)g_ml_htotal;
    g_wide_cur.hsync_start  = (int)g_ml_hsync_s;
    g_wide_cur.hsync_end    = (int)g_ml_hsync_e;
    g_wide_cur.hblank_start = width;
    g_wide_cur.hblank_end   = (int)g_ml_htotal;
    g_wide_cur.vtotal_reg   = (DWORD)(g_ml_vtotal_hl - 1);
    g_wide_cur.vblank_reg   = vblank;
    g_wide_cur.vsync_reg    = vsync;

    g_wide_engine = 1;
    wide_write_h(&g_wide_cur);

    g_sharp_applied = 0;
    g_wide_active = 1;
    g_wide_width  = width;
    g_wide_test   = g_wide_hold ? 0 : 1;
    g_wide_test_ticks = 0;
    g_active_mode = (height == 288) ? VIDEO_MODE_288P : VIDEO_MODE_240P;
    return 1;
}

static void disable_wide_240p(void) {
    if (!g_wide_active) return;

    /* Put the horizontal registers back first, then run the normal 480i
     * restore so the vertical/scaler path is identical to v3.0. */
    /* Restore the 13.5 MHz ANA profile first, then the horizontal CRTC.
     * The 480i dump is the exact value set the kernel uses at boot. */
    wide_pll_restore();

    mmio_write(0x6000, g_wide_saved_6000);
    mmio_write(0x6004, g_wide_saved_6004);
    mmio_write(0x6008, g_wide_saved_6008);
    mmio_write(0x600C, g_wide_saved_600C);

    g_wide_active = 0;
    g_wide_width  = 0;
    g_wide_test   = 0;
    g_wide_test_ticks = 0;

    disable_240p();
}

/* Called from the worker loop: confirm or auto-revert the wide experiment. */
static void wide_test_tick(int a_pressed) {
    if (!g_wide_active || !g_wide_test) return;
    if (a_pressed) {
        g_wide_test = 0;   /* user confirmed: keep the mode */
        return;
    }
    g_wide_test_ticks++;
    if (g_wide_test_ticks >= 200) {   /* 200 * 50 ms = 10 s */
        disable_wide_240p();
    }
}

/* ==== PAL-50 288p / 240p real =============================================
 *
 * A diferencia del camino NTSC 240p, este NO parchea codigo del kernel.  El
 * frontend cambia el kernel a PAL-50 con VdSetDisplayModeOverride
 * (SDL_XBOX_SetRefreshOverride(50)), asi que la PLL de HANA, el sincronismo
 * horizontal y la codificacion de color ya son PAL.  Aqui solo se convierte
 * el raster de 576i a progresivo con el MISMO truco que usa el camino
 * NTSC 240p (que ya funciona en hardware):
 *
 *   NTSC 480i -> 240p           PAL-50 576i -> 288p / 240p
 *   ------------------------    ----------------------------
 *   0x6010  525 -> 524          625 -> 624   (una linea menos)
 *   0x6014  activas (240*2)     activas = field*2 (576 o 480)
 *   0x6528  1 -> 0  (progres.)  1 -> 0
 *   0x6030  1       (entrelaz.) 1
 *   0x65DC  V_INIT impar        V_INIT impar
 *
 * Clave: 0x6030 = 1 mantiene el generador en modo entrelazado, asi que sigue
 * sacando 2 campos por cuadro (312 lineas/campo a 50 Hz = 15.600 Hz, la
 * frecuencia de linea PAL).  Pero 0x6528 = 0 hace que el DATO sea progresivo:
 * los dos campos muestran las mismas lineas y el resultado es progresivo real,
 * sin parpadeo.  El backbuffer (640x288 o 640x240) hace que el D1SCL escale
 * field -> field*2 y cada linea del juego se vea una sola vez.
 *
 * Se guarda una instantanea del PAL-50 para restaurarla al salir, y el
 * WorkerThread reescribe los registros si el kernel los toca. */

/* 624 lineas totales = 312 por campo a 50 Hz (625-1, igual que NTSC 525-1).
 * Se deriva del valor que dejo el kernel para no romper si la consola usa
 * otro total (p.ej. 525 a 50 Hz en una consola NTSC). */
#define PAL_TOTAL_DEFAULT 0x26Fu

static int   g_pal288_active   = 0;
static int   g_pal_field_lines = 288; /* 288 = 288p real, 240 = 240p@50 de reserva */
static int   g_pal_saved_valid = 0;
static DWORD g_pal_saved_6010  = 0x270u;      /* 625 lineas - 1 */
static DWORD g_pal_saved_6014  = 0x002C026Cu; /* vsync 44, 576 activas */
static DWORD g_pal_saved_6018  = 0x00060000u;
static DWORD g_pal_saved_6030  = 1u;
static DWORD g_pal_saved_6528  = 1u;
static DWORD g_pal_saved_65c8  = 0u;
static DWORD g_pal_saved_65dc  = 0u;

static void pal_save(void) {
    DWORD r6010 = mmio_read(0x6010);
    DWORD r6014 = mmio_read(0x6014);

    /* Caso borde: el core pasa a 50 fps a mitad de partida y el plugin aun
     * tenia el raster NTSC 240p.  El frontend ya cambio el kernel a PAL-50,
     * pero disable_240p() acaba de reescribir los registros con el snapshot
     * NTSC.  Si el total o el vsync son de NTSC, no los usemos como base del
     * PAL: tomamos los valores estandar de PAL-50. */
    if (r6010 == 0x20Bu || r6010 == 0x20Cu || (r6014 >> 16) < 0x20u) {
        g_pal_saved_6010 = 0x270u;
        g_pal_saved_6014 = 0x002C026Cu;
        g_pal_saved_6018 = 0x00060000u;
    } else {
        g_pal_saved_6010 = r6010;
        g_pal_saved_6014 = r6014;
        g_pal_saved_6018 = mmio_read(0x6018);
    }
    g_pal_saved_6030 = mmio_read(0x6030);
    g_pal_saved_6528 = mmio_read(0x6528);
    g_pal_saved_65c8 = mmio_read(0x65C8);
    g_pal_saved_65dc = mmio_read(0x65DC);
    g_pal_saved_valid = 1;
}

/* Total de lineas que escribe el truco: una menos que el modo del kernel,
 * exactamente como el camino 240p NTSC (525 -> 524). */
static DWORD pal_total_reg(void) {
    DWORD t = g_pal_saved_valid ? g_pal_saved_6010 : 0x270u;
    if (t == 0u) t = 0x270u;
    return t - 1u;
}

/* 0x6014: para 288p se deja el del PAL-50 del kernel (activas 576 = 288/campo),
 * igual que el 240p NTSC deja las activas de 480i.  Para 240p@50 se recalcula
 * con el mismo vsync y 240 lineas activas por campo. */
static DWORD pal_expected_6014(int field_lines) {
    DWORD saved = g_pal_saved_valid ? g_pal_saved_6014 : 0x002C026Cu;
    DWORD vsync = saved >> 16;
    if (field_lines >= 288) return saved;
    return (vsync << 16) | ((DWORD)(field_lines * 2) + vsync);
}

static void pal_write_crtc(int field_lines) {
    DWORD d, r6584, r6594, src_w, v_taps, h_taps, cur_even, want_even, want_odd;
    int need_coefs;

    r6584 = mmio_read(0x6584);
    r6594 = mmio_read(0x6594);
    src_w  = (r6584 >> 16) & 0xFFFFu;
    v_taps = (r6594 & 0x7u) + 1u;
    h_taps = ((r6594 >> 8) & 0xFu) + 1u;
    need_coefs = (r6594 != 0u && (!g_sharp_applied || r6584 != g_sharp_6584 || r6594 != g_sharp_6594)) ? 1 : 0;

    mmio_write(0x60E8, 1);
    mmio_write(0x65CC, 0x00010000);
    mmio_write(0x6010, pal_total_reg());
    mmio_write(0x6014, pal_expected_6014(field_lines));
    mmio_write(0x6018, g_pal_saved_valid ? g_pal_saved_6018 : 0x00060000u);
    mmio_write(0x6030, 1u);
    mmio_write(0x6528, 0u); /* D1MODE_DATA_FORMAT = progresivo */

    /* Misma alineacion de V_SYNC_A que el camino 240p */
    d = mmio_read(0x6538) & 0xFFFFu;
    mmio_write(0x6538, (d << 16) | d);

    /* V_INIT del campo impar: idÃƒÂ©ntico al camino 240p (RUTA A) */
    cur_even = mmio_read(0x65C8);
    calc_v_inits(cur_even, &want_even, &want_odd);
    if (cur_even != want_even) mmio_write(0x65C8, want_even);
    mmio_write(0x65DC, want_odd);

    /* Coeficientes nearest-neighbour para 1:1 nitido */
    if (need_coefs) {
        mmio_write(0x6590, 0);
        write_nearest_coefs(v_taps, 0x00000000u);
        if (src_w > 0u && src_w <= 640u) {
            write_nearest_coefs(h_taps, 0x00020000u);
        }
        mmio_write(0x6590, 1);
        g_sharp_6584    = r6584;
        g_sharp_6594    = r6594;
        g_sharp_applied = 1;
    }

    mmio_write(0x6578, 0);
    mmio_write(0x65CC, 0);
    mmio_write(0x60E8, 0);
}

static int pal_needs_sync(int field_lines) {
    if (mmio_read(0x6010) != pal_total_reg()) return 1;
    if (mmio_read(0x6014) != pal_expected_6014(field_lines)) return 1;
    if (mmio_read(0x6528) != 0u) return 1;
    if (mmio_read(0x6030) != 1u) return 1;
    if (!g_sharp_applied) return 1;
    return 0;
}

static void pal_enable(int field_lines) {
    if (!g_pal288_active) {
        pal_save();
        g_pal288_active = 1;
        g_sharp_applied = 0;
    }
    g_pal_field_lines = field_lines;
    pal_write_crtc(field_lines);
    g_active_mode = (field_lines <= 240) ? VIDEO_MODE_PAL240 : VIDEO_MODE_288P;
}

static void pal_disable(void) {
    if (!g_pal288_active) return;
    g_pal288_active = 0;
    if (g_pal_saved_valid) {
        mmio_write(0x60E8, 1);
        mmio_write(0x65CC, 0x00010000);
        mmio_write(0x6010, g_pal_saved_6010);
        mmio_write(0x6014, g_pal_saved_6014);
        mmio_write(0x6018, g_pal_saved_6018);
        mmio_write(0x6030, g_pal_saved_6030);
        mmio_write(0x6528, g_pal_saved_6528);
        mmio_write(0x65C8, g_pal_saved_65c8);
        mmio_write(0x65DC, g_pal_saved_65dc);
        mmio_write(0x6578, 0);
        mmio_write(0x65CC, 0);
        mmio_write(0x60E8, 0);
    }
    g_pal_saved_valid = 0;
    g_sharp_applied = 0;
    g_active_mode = VIDEO_MODE_480I;
}

/* Restaura cualquier modo 240p Dream activo (NTSC 240p o PAL 288p). */
static void dream_video_restore_480i(void) {
    if (g_wide_active) {
        /* Wide modes also changed the pixel PLL: disable_wide_240p restores
         * the 13.5 MHz profile and the saved horizontal registers. */
        disable_wide_240p();
        return;
    }
    if (g_pal288_active) pal_disable();
    if (is_240p_active()) disable_240p();
}

static DWORD dream_active_video_mode(void) {
    return (DWORD)((is_240p_active() || g_pal288_active) ? g_active_mode : VIDEO_MODE_480I);
}

/* Forced hardware shutdown:
 *  1. Always restores kernel AV tables, scanout MMIO, and HANA to clean 480i first.
 *  2. Tries standard kernel S5 HalReturnToFirmware(5) on a helper thread (clean HDD/dash teardown).
 *  3. If S5 does not cut power within 1.5s, falls back to HalReturnToFirmware(0) & SMC 0x82 0x01 / 0x82 0x04 0x31.
 */
static DWORD WINAPI S5PowerThread(LPVOID lpParam) {
    (void)lpParam;
    HalReturnToFirmware(5);
    return 0;
}

static void force_power_off(int touch_hana) {
    unsigned char smc_cmd[16];
    HANDLE hPwr = NULL;
    ULONG tid = 0;
    LARGE_INTEGER_K delay150ms;
    LARGE_INTEGER_K delay1500ms;
    int i;
    delay150ms.QuadPart  = -1500000LL;
    delay1500ms.QuadPart = -15000000LL;

    if (g_wide_active) {
        /* Restore the 13.5 MHz PLL before the kernel/AV teardown. */
        if (touch_hana) {
            disable_wide_240p();
        } else {
            wide_pll_apply(pll_find(13));
            g_wide_active = 0;
        }
        if (is_240p_active()) disable_240p();
    } else if (is_240p_active()) {
        if (touch_hana) {
            disable_240p();
        } else {
            apply_patches(g_patches_480i, 5);
            mmio_write(0x6010, 0x20C);
        }
    }
    if (g_pal288_active) {
        if (touch_hana) {
            pal_disable();
        } else {
            mmio_write(0x6010, g_pal_saved_valid ? g_pal_saved_6010 : 0x270u);
            mmio_write(0x6014, g_pal_saved_valid ? g_pal_saved_6014 : 0x002C026Cu);
            mmio_write(0x6528, g_pal_saved_valid ? g_pal_saved_6528 : 1u);
        }
    }
    KeDelayExecutionThread(0, FALSE, &delay150ms);

    /* Attempt clean S5 powerdown first (now safe because 480i is restored) */
    if (ExCreateThread(&hPwr, 0, &tid, (PVOID)XapiThreadStartup, (PVOID)S5PowerThread, NULL, 2) >= 0 && hPwr != NULL) {
        NtClose(hPwr);
    }
    KeDelayExecutionThread(0, FALSE, &delay1500ms);

    /* If still powered on after 1.5s, force direct SMC cut */
    for (i = 0; i < 16; i++) {
        smc_cmd[i] = 0;
    }
    smc_cmd[0] = 0x82;
    smc_cmd[1] = 0x04;
    smc_cmd[2] = 0x31;
    smc_cmd[3] = 0x00;
    HalSendSMCMessage(smc_cmd, NULL);
    KeDelayExecutionThread(0, FALSE, &delay150ms);
    HalReturnToFirmware(0);
}

/* ==== 240p Dream Live Bidirectional IPC ('S240' v3) ==== */

typedef struct _DREAM240_IPC {
    DWORD magic;        /* 0x53323430 'S240' */
    DWORD version;      /* 3 (or 2 compat) */
    DWORD is_menu;      /* 1 = default.xex (640x480 480i), 0 = core .xex */
    DWORD width;        /* backbuffer width */
    DWORD height;       /* backbuffer height */
    DWORD in_game;      /* 1 = core .xex running */
    DWORD cmd;          /* Emulator -> Plugin: 0=auto, 1=force 240p, 2=force 480i, 3=poweroff */
    DWORD plugin_ver;   /* Plugin -> Emulator: PLUGIN_VERSION_HEX when connected */
    DWORD plugin_mode;  /* Plugin -> Emulator: active VIDEO_MODE_* */
    DWORD wide_req;     /* Emulator -> Plugin: 1280/1920/2560 with cmd 6 */
    DWORD refresh_x100; /* Emulator -> Plugin: core fps * 100 (0 = unknown) */
    DWORD pll_sel;      /* Emulator -> Plugin: 0 auto, 1/2 = 54 MHz candidates */
    DWORD wide_hold;    /* Emulator -> Plugin: 1 = per-game override, no revert */
    DWORD vactive;      /* Emulator -> Plugin: real active lines (0 = 240/288) */
    DWORD hsize_pct;    /* Emulator -> Plugin: horizontal zoom, 100 = native */
    DWORD hshift;       /* Emulator -> Plugin: horizontal shift, signed pixels */
    DWORD vshift;       /* Emulator -> Plugin: vertical shift, signed lines */
    DWORD ml_valid;     /* Emulator -> Plugin: 1 = manual modeline below */
    DWORD ml_clock_x100;/* manual pixel clock * 100 */
    DWORD ml_htotal;    /* manual H total */
    DWORD ml_hsync_s;   /* manual hsync start */
    DWORD ml_hsync_e;   /* manual hsync end */
    DWORD ml_vtotal_hl; /* manual vertical total in half-lines */
    DWORD diag6000, diag6004, diag6008, diag600C;
    DWORD diag6010, diag6014, diag6018, diag6030, diagHana;
    DWORD ana[16];
} DREAM240_IPC;

static DWORD read_le32(const BYTE* p) {
    return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) | ((DWORD)p[3] << 24);
}

static WORD read_le16(const BYTE* p) {
    return (WORD)p[0] | ((WORD)p[1] << 8);
}

typedef struct _DREAM_REFS {
    DWORD pe_stamp;
    DWORD entry_point;
    volatile DREAM240_IPC* pBeacon;
    DWORD beacon_ver;
    int scanned;
} DREAM_REFS;

static DREAM_REFS g_dream = { 0, 0, NULL, 0, 0 };
static int g_scan_retries = 0;

static void scan_dream_binary(void) {
    const BYTE* base = (const BYTE*)0x82000000u;
    DWORD e_lfanew, pe_stamp, entry_point, opt_size, num_sec;
    DWORD data_start = 0, data_end = 0;
    const BYTE* nt;
    const BYTE* sec;
    DWORD i, addr;

    if (!MmIsAddressValid((PVOID)base) || base[0] != 'M' || base[1] != 'Z') {
        g_dream.scanned = 0;
        g_dream.pBeacon = NULL;
        g_dream.beacon_ver = 0;
        g_scan_retries = 0;
        return;
    }
    e_lfanew = read_le32(base + 0x3C);
    if (e_lfanew < 0x40u || e_lfanew > 0x400u) return;
    nt = base + e_lfanew;
    if (!MmIsAddressValid((PVOID)nt) || nt[0] != 'P' || nt[1] != 'E') return;

    pe_stamp = read_le32(nt + 8);
    num_sec = read_le16(nt + 6);
    opt_size = read_le16(nt + 20);
    entry_point = read_le32(nt + 40);

    if (g_dream.scanned && g_dream.pe_stamp == pe_stamp && g_dream.entry_point == entry_point) {
        if (g_dream.pBeacon != NULL) {
            if (MmIsAddressValid((PVOID)g_dream.pBeacon) &&
                g_dream.pBeacon->magic == DREAM_BEACON_MAGIC) {
                return;
            }
            g_dream.pBeacon = NULL;
            g_dream.beacon_ver = 0;
            g_scan_retries = 0;
        } else if (g_scan_retries >= 60) {
            return;
        }
        g_scan_retries++;
    } else {
        g_scan_retries = 0;
    }

    g_dream.pe_stamp = pe_stamp;
    g_dream.entry_point = entry_point;
    g_dream.pBeacon = NULL;
    g_dream.beacon_ver = 0;
    g_dream.scanned = 1;

    sec = nt + 24 + opt_size;
    for (i = 0; i < num_sec && i < 16; i++) {
        const BYTE* sh = sec + i * 40u;
        DWORD vsize, vaddr;
        if (!MmIsAddressValid((PVOID)sh)) break;
        vsize = read_le32(sh + 8);
        vaddr = 0x82000000u + read_le32(sh + 12);
        if (sh[0] == '.' && sh[1] == 'd' && sh[2] == 'a' && sh[3] == 't') {
            data_start = vaddr;
            data_end = vaddr + vsize;
        }
    }

    if (data_start >= 0x82010000u && data_end > data_start + 64u) {
        for (addr = data_start; addr < data_end - sizeof(DREAM240_IPC); addr += 4u) {
            DWORD ver;
            if ((addr & 0xFFFu) == 0u || addr == data_start) {
                if (!MmIsAddressValid((PVOID)addr)) {
                    addr = (addr & ~0xFFFu) + 0xFFCu;
                    continue;
                }
            }
            if (*(const DWORD*)addr == DREAM_BEACON_MAGIC) {
                ver = *(const DWORD*)(addr + 4u);
                if (ver == 6u || ver == 5u || ver == 4u || ver == 3u || ver == 2u) {
                    g_dream.pBeacon = (volatile DREAM240_IPC*)addr;
                    g_dream.beacon_ver = ver;
                    break;
                }
            }
        }
    }
}

static volatile DWORD g_diag[4] = { 0x5432344Fu, 0, 0, 0 }; /* "T24O", pXamInputGetState, last_rc_btn, toggles */

typedef struct _T240_LIVE {
    DWORD magic;       /* 0x544C4956 'TLIV' */
    DWORD cmd;         /* 0=idle, 1=apply live params, 2=clear override */
    DWORD h15;
    DWORD h16;
    DWORD h26;
    DWORD h28;
    DWORD r6010;
    DWORD r6014;
    DWORD r6018;
    DWORD r6030;
    DWORD r6528;       /* 0xFFFFFFFF -> untouched */
    DWORD r6538;       /* 0 -> auto (d<<16)|d */
    DWORD r65dc;       /* 0xFFFFFFFF -> auto r65c8 */
    DWORD mmio_6010;
    DWORD mmio_6014;
    DWORD mmio_6018;
    DWORD mmio_6030;
    DWORD mmio_6528;
    DWORD mmio_6538;
    DWORD mmio_6584;
    DWORD mmio_6594;
    DWORD mmio_65c4;
    DWORD mmio_65c8;
    DWORD mmio_65dc;
} T240_LIVE;

static volatile T240_LIVE g_live = {
    0x544C4956u, 0u,
    0x2601820Cu, 0x00000000u, 0u, 0u, /* h26/h28 kept for layout, unused */
    0x20Bu, 0u, 0u, 1u, 0u, 0u, 0xFFFFFFFFu,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u
};
static int g_live_override = 0;

/* ================================================================== */
/*  v3.1 diagnostic log ("240p Sync" hardware mapping)                */
/*                                                                    */
/*  Read-only: it never writes CRTC/HANA registers.  It records the   */
/*  real horizontal/vertical CRTC state in every mode the console     */
/*  goes through, so the true 1280x240 / 2560x240 timings can be      */
/*  derived from the hardware instead of guessed.                     */
/* ================================================================== */

static HANDLE g_diag_h      = INVALID_HANDLE_VALUE;
static int    g_diag_lines  = 0;

static void diag_open(void)
{
    ANSI_STRING name;
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK iosb;
    LARGE_INTEGER_K size;
    HANDLE h = INVALID_HANDLE_VALUE;
    NTSTATUS st;

    if (g_diag_h != INVALID_HANDLE_VALUE) return;

    size.QuadPart = 0;
    oa.RootDirectory = NULL;
    oa.Attributes = 0x40; /* OBJ_CASE_INSENSITIVE */

    RtlInitAnsiString(&name, "\\??\\Hdd1:\\t240_diag.txt");
    oa.ObjectName = &name;
    st = NtCreateFile(&h, 0x40000000u /* GENERIC_WRITE */, &oa, &iosb, &size,
                      0x80u, 0x3u, 5u /* FILE_OVERWRITE_IF */, 0x60u);
    if (st < 0 || h == INVALID_HANDLE_VALUE) {
        RtlInitAnsiString(&name, "\\??\\Device\\Harddisk0\\Partition1\\t240_diag.txt");
        oa.ObjectName = &name;
        st = NtCreateFile(&h, 0x40000000u, &oa, &iosb, &size,
                          0x80u, 0x3u, 5u, 0x60u);
    }
    if (st < 0 || h == INVALID_HANDLE_VALUE) {
        return;
    }
    g_diag_h = h;
}

static void diag_close(void)
{
    if (g_diag_h != INVALID_HANDLE_VALUE) {
        NtClose(g_diag_h);
        g_diag_h = INVALID_HANDLE_VALUE;
    }
}

static void diag_write(const char *s)
{
    IO_STATUS_BLOCK iosb;
    DWORD len;

    if (g_diag_h == INVALID_HANDLE_VALUE || !s) return;
    len = (DWORD)strlen(s);
    if (len == 0) return;
    NtWriteFile(g_diag_h, NULL, NULL, NULL, &iosb, (PVOID)s, len, NULL);
}

static void diag_line(const char *s)
{
    if (g_diag_lines > 4000) return;
    diag_write(s);
    diag_write("\r\n");
    g_diag_lines++;
}

/* ==================================================================
 *  Combinacion de botones configurable (issue #1)
 *
 *  Se lee Hdd1:\t240.ini. Ejemplo:
 *
 *      ; comentario
 *      combo=START+BACK
 *
 *  Botones: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT
 *  (se pueden unir con '+').  Sin fichero, o si no reconoce ningun
 *  boton, se mantiene la combinacion de siempre: LT+RT+L3+R3.
 * ================================================================== */
static WORD g_combo_btn = 0;
static int  g_combo_lt  = 1;
static int  g_combo_rt  = 1;
static int  g_combo_diag = 0;

static void combo_set_default(void)
{
    g_combo_btn = XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
    g_combo_lt = 1;
    g_combo_rt = 1;
}

static char combo_upper(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    return c;
}

static int combo_equal(const char *s, int len, const char *tok)
{
    int i;
    for (i = 0; i < len; i++) {
        if (tok[i] == 0) return 0;
        if (combo_upper(s[i]) != combo_upper(tok[i])) return 0;
    }
    return tok[len] == 0;
}

static int combo_token(const char *s, int len, WORD *btn, int *lt, int *rt)
{
    while (len > 0 && (*s == ' ' || *s == '\t')) { s++; len--; }
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) len--;
    if (len <= 0) return 0;

#define COMBO_IS(t) combo_equal(s, len, t)
    if (COMBO_IS("LT")) { *lt = 1; return 1; }
    if (COMBO_IS("RT")) { *rt = 1; return 1; }
    if (COMBO_IS("LB")) { *btn |= XINPUT_GAMEPAD_LEFT_SHOULDER; return 1; }
    if (COMBO_IS("RB")) { *btn |= XINPUT_GAMEPAD_RIGHT_SHOULDER; return 1; }
    if (COMBO_IS("A"))  { *btn |= XINPUT_GAMEPAD_A; return 1; }
    if (COMBO_IS("B"))  { *btn |= XINPUT_GAMEPAD_B; return 1; }
    if (COMBO_IS("X"))  { *btn |= XINPUT_GAMEPAD_X; return 1; }
    if (COMBO_IS("Y"))  { *btn |= XINPUT_GAMEPAD_Y; return 1; }
    if (COMBO_IS("BACK") || COMBO_IS("SELECT")) { *btn |= XINPUT_GAMEPAD_BACK; return 1; }
    if (COMBO_IS("START")) { *btn |= XINPUT_GAMEPAD_START; return 1; }
    if (COMBO_IS("L3")) { *btn |= XINPUT_GAMEPAD_LEFT_THUMB; return 1; }
    if (COMBO_IS("R3")) { *btn |= XINPUT_GAMEPAD_RIGHT_THUMB; return 1; }
    if (COMBO_IS("UP") || COMBO_IS("DU")) { *btn |= XINPUT_GAMEPAD_DPAD_UP; return 1; }
    if (COMBO_IS("DOWN") || COMBO_IS("DD")) { *btn |= XINPUT_GAMEPAD_DPAD_DOWN; return 1; }
    if (COMBO_IS("LEFT") || COMBO_IS("DL")) { *btn |= XINPUT_GAMEPAD_DPAD_LEFT; return 1; }
    if (COMBO_IS("RIGHT") || COMBO_IS("DR")) { *btn |= XINPUT_GAMEPAD_DPAD_RIGHT; return 1; }
#undef COMBO_IS
    return 0;
}

static int combo_read_file(const char *path, char *buf, int cap)
{
    ANSI_STRING name;
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK iosb;
    LARGE_INTEGER_K size;
    LARGE_INTEGER_K off;
    HANDLE h = INVALID_HANDLE_VALUE;
    NTSTATUS st;

    size.QuadPart = 0;
    oa.RootDirectory = NULL;
    oa.Attributes = 0x40; /* OBJ_CASE_INSENSITIVE */
    RtlInitAnsiString(&name, path);
    oa.ObjectName = &name;
    st = NtCreateFile(&h, 0x80000000u /* GENERIC_READ */, &oa, &iosb, &size,
                      0x80u, 0x3u, 1u /* FILE_OPEN */, 0x60u);
    if (st < 0 || h == INVALID_HANDLE_VALUE) return 0;
    off.QuadPart = 0;
    st = NtReadFile(h, NULL, NULL, NULL, &iosb, buf, (ULONG)(cap - 1), &off);
    NtClose(h);
    if (st < 0) return 0;
    if (iosb.Information >= (ULONG_PTR)(cap - 1)) iosb.Information = (ULONG_PTR)(cap - 1);
    buf[iosb.Information] = 0;
    return (int)iosb.Information;
}

/* ==================================================================
 *  v3.2: detectar la combinacion pulsando los botones (T240Combo)
 *
 *  T240Combo escribe Hdd1:\t240_learn.ini con "learn=1".
 *   - El plugin espera a que no haya ningun boton pulsado y escribe
 *     "learn=2" (listo).
 *   - Captura la siguiente combinacion mantenida ~1 s y la guarda en
 *     Hdd1:\t240_learn.txt ("combo=..."); despues deja "learn=0".
 *  Mientras aprende no cambia el modo de video.
 * ================================================================== */
#define LEARN_TRIGGER_PATH  "\\??\\Hdd1:\\t240_learn.ini"
#define LEARN_TRIGGER_ALT   "\\??\\Device\\Harddisk0\\Partition1\\t240_learn.ini"
#define LEARN_RESULT_PATH   "\\??\\Hdd1:\\t240_learn.txt"
#define LEARN_RESULT_ALT    "\\??\\Device\\Harddisk0\\Partition1\\t240_learn.txt"
#define LEARN_BTN_MASK (XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN | \
                        XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT | \
                        XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK | \
                        XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB | \
                        XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER | \
                        XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | \
                        XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y)

typedef struct { WORD bit; const char *name; } COMBO_NAME;
static const COMBO_NAME g_combo_names[] = {
    { XINPUT_GAMEPAD_A, "A" },
    { XINPUT_GAMEPAD_B, "B" },
    { XINPUT_GAMEPAD_X, "X" },
    { XINPUT_GAMEPAD_Y, "Y" },
    { XINPUT_GAMEPAD_LEFT_SHOULDER, "LB" },
    { XINPUT_GAMEPAD_RIGHT_SHOULDER, "RB" },
    { 0, "LT" }, /* bit 0 = disparador izquierdo */
    { 0, "RT" }, /* bit 0 = disparador derecho */
    { XINPUT_GAMEPAD_BACK, "BACK" },
    { XINPUT_GAMEPAD_START, "START" },
    { XINPUT_GAMEPAD_LEFT_THUMB, "L3" },
    { XINPUT_GAMEPAD_RIGHT_THUMB, "R3" },
    { XINPUT_GAMEPAD_DPAD_UP, "UP" },
    { XINPUT_GAMEPAD_DPAD_DOWN, "DOWN" },
    { XINPUT_GAMEPAD_DPAD_LEFT, "LEFT" },
    { XINPUT_GAMEPAD_DPAD_RIGHT, "RIGHT" },
};

static int combo_format(WORD btn, int lt, int rt, char *out, int cap)
{
    int i, n = 0;
    if (cap <= 0) return 0;
    out[0] = 0;
    for (i = 0; i < (int)(sizeof(g_combo_names) / sizeof(g_combo_names[0])); i++) {
        int on;
        if (g_combo_names[i].bit == 0) {
            on = (g_combo_names[i].name[0] == 'L') ? lt : rt;
        } else {
            on = (btn & g_combo_names[i].bit) != 0;
        }
        if (!on) continue;
        if (n > 0 && n + 1 < cap) out[n++] = '+';
        {
            const char *nm = g_combo_names[i].name;
            while (*nm && n + 1 < cap) out[n++] = *nm++;
        }
    }
    out[n] = 0;
    return n;
}

static int combo_write_file(const char *path, const char *text)
{
    ANSI_STRING name;
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK iosb;
    LARGE_INTEGER_K size;
    HANDLE h = INVALID_HANDLE_VALUE;
    NTSTATUS st;

    size.QuadPart = 0;
    oa.RootDirectory = NULL;
    oa.Attributes = 0x40; /* OBJ_CASE_INSENSITIVE */
    RtlInitAnsiString(&name, path);
    oa.ObjectName = &name;
    st = NtCreateFile(&h, 0x40000000u /* GENERIC_WRITE */, &oa, &iosb, &size,
                      0x80u, 0x3u, 5u /* FILE_OVERWRITE_IF */, 0x60u);
    if (st < 0 || h == INVALID_HANDLE_VALUE) return 0;
    st = NtWriteFile(h, NULL, NULL, NULL, &iosb, (PVOID)text, (ULONG)strlen(text), NULL);
    NtClose(h);
    return st >= 0;
}

static void learn_write_trigger(const char *text)
{
    if (!combo_write_file(LEARN_TRIGGER_PATH, text))
        combo_write_file(LEARN_TRIGGER_ALT, text);
}

static void learn_write_result(const char *text)
{
    if (!combo_write_file(LEARN_RESULT_PATH, text))
        combo_write_file(LEARN_RESULT_ALT, text);
}

/* 0 = sin peticion, 1 = pidiendo captura, 2 = listo para capturar */
static int learn_read_state(void)
{
    char buf[64];
    char *p;
    int got = combo_read_file(LEARN_TRIGGER_PATH, buf, (int)sizeof(buf));
    if (!got) got = combo_read_file(LEARN_TRIGGER_ALT, buf, (int)sizeof(buf));
    if (!got) return 0;

    p = buf;
    while (*p) {
        char *line = p, *end, *q, *eq;
        while (*p && *p != '\r' && *p != '\n') p++;
        end = p;
        while (*p == '\r' || *p == '\n') p++;
        q = line;
        while (q < end && (*q == ' ' || *q == '\t')) q++;
        if (q >= end || *q == ';' || *q == '#' || *q == '[') continue;
        eq = q;
        while (eq < end && *eq != '=') eq++;
        if (eq >= end) continue;
        {
            int klen = (int)(eq - q);
            while (klen > 0 && (q[klen - 1] == ' ' || q[klen - 1] == '\t')) klen--;
            if (klen == 5 && combo_equal(q, 5, "learn")) {
                char *v = eq + 1;
                while (v < end && (*v == ' ' || *v == '\t')) v++;
                if (v < end) {
                    if (*v == '1') return 1;
                    if (*v == '2') return 2;
                }
            }
        }
    }
    return 0;
}

static void combo_load_config(void)
{
    char buf[512];
    char *p;
    WORD fileBtn = 0;
    int fileLt = 0, fileRt = 0, fileFound = 0;
    int got = combo_read_file("\\??\\Hdd1:\\t240.ini", buf, (int)sizeof(buf));

    if (!got)
        got = combo_read_file("\\??\\Device\\Harddisk0\\Partition1\\t240.ini", buf, (int)sizeof(buf));
    if (!got) {
        combo_set_default();
        return;
    }

    p = buf;
    while (*p) {
        char *line = p, *end, *q, *eq, *t;
        while (*p && *p != '\r' && *p != '\n') p++;
        end = p;
        while (*p == '\r' || *p == '\n') p++;

        q = line;
        while (q < end && (*q == ' ' || *q == '\t')) q++;
        if (q >= end || *q == ';' || *q == '#' || *q == '[') continue;
        eq = q;
        while (eq < end && *eq != '=') eq++;
        if (eq >= end) continue;
        {
            int klen = (int)(eq - q);
            while (klen > 0 && (q[klen - 1] == ' ' || q[klen - 1] == '\t')) klen--;
            if (!(klen == 5 && combo_equal(q, 5, "combo"))) continue;
        }

        {
            WORD b = 0;
            int l = 0, r = 0, any = 0;
            t = eq + 1;
            while (t < end) {
                char *ts = t;
                while (t < end && *t != '+' && *t != ',') t++;
                if (combo_token(ts, (int)(t - ts), &b, &l, &r)) any = 1;
                if (t < end) t++;
            }
            if (any) {
                fileBtn = b;
                fileLt = l;
                fileRt = r;
                fileFound = 1;
            }
        }
    }

    if (!fileFound) {
        combo_set_default();
        return;
    }
    g_combo_btn = fileBtn;
    g_combo_lt = fileLt;
    g_combo_rt = fileRt;
    if (!g_combo_diag) {
        g_combo_diag = 1;
        diag_line("combo: leido de t240.ini");
    }
}

/* ==================================================================
 *  Compatibilidad con AnyLink
 *
 *  AnyLink (plugin5) instala sus hooks de XInput al arrancar cada
 *  titulo. Si t240 empieza a preguntar por el mando (XamInputGetState)
 *  mientras AnyLink los esta instalando/validando, la validacion de
 *  AnyLink puede fallar y sus mandos virtuales dejan de funcionar
 *  (los originales de 360 no se ven afectados). Por eso, si launch.ini
 *  lleva AnyLink, t240 espera a ver su hook al principio de
 *  XamInputGetState antes de leer el mando. Sin AnyLink no espera.
 * ================================================================== */
static int launch_ini_has_anylink(void)
{
    static char buf[12288];
    int n = combo_read_file("\\??\\Hdd1:\\launch.ini", buf, (int)sizeof(buf));
    if (n <= 0)
        n = combo_read_file("\\??\\Device\\Harddisk0\\Partition1\\launch.ini", buf, (int)sizeof(buf));
    if (n <= 0) return 0;
    {
        const char *needle = "anylink360";
        int i, k;
        for (i = 0; i + 10 <= n; i++) {
            for (k = 0; k < 10; k++) {
                char c = buf[i + k];
                if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                if (c != needle[k]) break;
            }
            if (k == 10) return 1;
        }
    }
    return 0;
}

static int xam_input_is_hooked(void *fn)
{
    DWORD op;
    if (fn == NULL) return 0;
    op = *(volatile DWORD*)fn;
    /* b / ba / bl / bla: 0x48xxxxxx */
    return (op & 0xFC000000u) == 0x48000000u;
}

static const char *diag_mode_name(int mode)
{
    switch (mode) {
    case VIDEO_MODE_480I:      return "480i";
    case VIDEO_MODE_240P:      return "240p";
    case VIDEO_MODE_1280X240:  return "1280x240";
    case VIDEO_MODE_1920X240:  return "1920x240";
    case VIDEO_MODE_2560X240:  return "2560x240";
    case VIDEO_MODE_288P:      return "288p";
    case VIDEO_MODE_PAL240:    return "PAL240";
    default:                   return "?";
    }
}

static void diag_dump(const char *tag)
{
    char line[512];

    if (g_diag_h == INVALID_HANDLE_VALUE) return;

    sprintf(line,
            "[%s] mode=%s 6000=%08X 6004=%08X 6008=%08X 600C=%08X "
            "6010=%08X 6014=%08X 6018=%08X 601C=%08X 6020=%08X 6028=%08X 6030=%08X",
            tag, diag_mode_name(g_active_mode),
            (unsigned)mmio_read(0x6000), (unsigned)mmio_read(0x6004),
            (unsigned)mmio_read(0x6008), (unsigned)mmio_read(0x600C),
            (unsigned)mmio_read(0x6010), (unsigned)mmio_read(0x6014),
            (unsigned)mmio_read(0x6018), (unsigned)mmio_read(0x601C),
            (unsigned)mmio_read(0x6020), (unsigned)mmio_read(0x6028),
            (unsigned)mmio_read(0x6030));
    diag_line(line);

    sprintf(line,
            "   6110=%08X 6528=%08X 6538=%08X 6584=%08X 6594=%08X "
            "65C4=%08X 65C8=%08X 65DC=%08X 60E8=%08X hana_shadow=%08X",
            (unsigned)mmio_read(0x6110), (unsigned)mmio_read(0x6528),
            (unsigned)mmio_read(0x6538), (unsigned)mmio_read(0x6584),
            (unsigned)mmio_read(0x6594), (unsigned)mmio_read(0x65C4),
            (unsigned)mmio_read(0x65C8), (unsigned)mmio_read(0x65DC),
            (unsigned)mmio_read(0x60E8),
            (unsigned)(*(volatile DWORD*)0x800582C8));
    diag_line(line);
}

static void diag_plan(void)
{
    sr_source src;
    sr_request req;
    sr_mode m;
    char line[256];
    int w;

    diag_line("--- 240p Sync modeline proposals (computed, not applied) ---");

    src.width = 320; src.height = 240;

    src.refresh = 59.94;
    for (w = 640; w <= 2560; w *= 2) {
        memset(&req, 0, sizeof(req));
        req.target_width = w;
        req.allow_interlace = 1;
        req.max_clock = 3;
        if (sr_calc(&src, &req, sr_monitor_ntsc(), &m) == 0) {
            sprintf(line, "NTSC %4d: %s", w, m.text);
            diag_line(line);
        }
    }

    src.refresh = 50.0;
    src.height = 288;
    for (w = 640; w <= 2560; w *= 2) {
        memset(&req, 0, sizeof(req));
        req.target_width = w;
        req.allow_interlace = 1;
        req.max_clock = 3;
        if (sr_calc(&src, &req, sr_monitor_pal(), &m) == 0) {
            sprintf(line, "PAL  %4d: %s", w, m.text);
            diag_line(line);
        }
    }

    src.width = 640; src.height = 480; src.refresh = 59.94;
    memset(&req, 0, sizeof(req));
    req.allow_interlace = 1;
    req.max_clock = 3;
    if (sr_calc(&src, &req, sr_monitor_ntsc(), &m) == 0) {
        sprintf(line, "NTSC 480i: %s", m.text);
        diag_line(line);
    }
}

static void diag_tick(DWORD tick)
{
    static DWORD last_6010 = 0xFFFFFFFFu;
    static DWORD last_6030 = 0xFFFFFFFFu;
    static DWORD last_6584 = 0xFFFFFFFFu;
    static int   started = 0;
    DWORD r6010, r6030, r6584;

    if (!g_in_dream || mmio_read(0x6110) == 0u) return;

    if (g_diag_h == INVALID_HANDLE_VALUE) {
        if ((tick % 400u) != 0u) return;   /* retry every ~20 s */
        diag_open();
        if (g_diag_h == INVALID_HANDLE_VALUE) return;
    }

    if (!started) {
        char line[128];
        strcpy(line, "=== 240p Dream / t240.xex v3.2 diagnostic (read-only) ===");
        diag_line(line);
        diag_plan();
        started = 1;
        diag_dump("boot");
        last_6010 = mmio_read(0x6010);
        last_6030 = mmio_read(0x6030);
        last_6584 = mmio_read(0x6584);
        return;
    }

    r6010 = mmio_read(0x6010);
    r6030 = mmio_read(0x6030);
    r6584 = mmio_read(0x6584);

    if (r6010 != last_6010 || r6030 != last_6030 || r6584 != last_6584) {
        diag_dump("change");
        last_6010 = r6010;
        last_6030 = r6030;
        last_6584 = r6584;
    } else if ((tick % 600u) == 0u) {
        diag_dump("heartbeat");
    }
}


static void update_live_telemetry(void) {
    g_live.mmio_6010 = mmio_read(0x6010);
    g_live.mmio_6014 = mmio_read(0x6014);
    g_live.mmio_6018 = mmio_read(0x6018);
    g_live.mmio_6030 = mmio_read(0x6030);
    g_live.mmio_6528 = mmio_read(0x6528);
    g_live.mmio_6538 = mmio_read(0x6538);
    g_live.mmio_6584 = mmio_read(0x6584);
    g_live.mmio_6594 = mmio_read(0x6594);
    g_live.mmio_65c4 = mmio_read(0x65C4);
    g_live.mmio_65c8 = mmio_read(0x65C8);
    g_live.mmio_65dc = mmio_read(0x65DC);
}

static void process_live_cmd(void) {
    DWORD cmd = g_live.cmd;
    if (cmd == DREAM_CMD_DIAG) {
        g_live.cmd = 0u;
        diag_open();
        diag_dump("manual");
        return;
    }
    if (cmd == 2u) {
        g_live.cmd = 0u;
        g_live_override = 0;
        sync_240p_mmio();
        update_live_telemetry();
        return;
    }
    if (cmd == 1u) {
        DWORD d, v_init, live_even, live_odd;
        g_live.cmd = 0u;
        g_live_override = 1;
        hana_write_2(g_live.h15, g_live.h16);
        mmio_write(0x60E8, 1);
        mmio_write(0x65CC, 0x00010000);
        mmio_write(0x6010, g_live.r6010);
        if (g_live.r6014 != 0u) mmio_write(0x6014, g_live.r6014);
        if (g_live.r6018 != 0u) mmio_write(0x6018, g_live.r6018);
        mmio_write(0x6030, g_live.r6030);
        if (g_live.r6528 != 0xFFFFFFFFu) mmio_write(0x6528, g_live.r6528);
        d = mmio_read(0x6538) & 0xFFFFu;
        mmio_write(0x6538, (g_live.r6538 != 0u) ? g_live.r6538 : ((d << 16) | d));
        v_init = mmio_read(0x65C8);
        calc_v_inits(v_init, &live_even, &live_odd);
        if (g_live.r65dc != 0xFFFFFFFFu) {
            mmio_write(0x65DC, g_live.r65dc);
        } else {
            if (v_init != live_even) mmio_write(0x65C8, live_even);
            mmio_write(0x65DC, live_odd);
        }
        mmio_write(0x6578, 0);
        mmio_write(0x65CC, 0);
        mmio_write(0x60E8, 0);
        update_live_telemetry();
    }
}

#define NATIVE_STATE_OFF        0
#define NATIVE_STATE_BOOT_WAIT  1
#define NATIVE_STATE_ACTIVE     2
#define NATIVE_STATE_RECOVERING 3

static DWORD WINAPI WorkerThread(LPVOID lpParam) {
    LARGE_INTEGER_K delay50ms;
    LARGE_INTEGER_K delay17ms;
    LARGE_INTEGER_K delay2s;
    FN_XAM_INPUT_GET_STATE pXamInputGetState = NULL;
    DWORD init_5b4;
    int combo_240_held = 0;
    int kernel_pwr_ticks = 0;
    int manual_override = 0;
    int dream_owned = 0;
    int dream_wait_ticks = 0;
    int native_state = NATIVE_STATE_OFF;
    int title_has_flipped = 0;
    DWORD last_surf = 0;
    int boot_ticks = 0;
    int boot_flips = 0;
    int boot_stable_ticks = 0;
    int stall_ticks = 0;
    int blank_ticks = 0;
    int rec_ticks = 0;
    int rec_flips = 0;
    int rec_burst_count = 0;
    int rec_burst_window = 0;
    int sync_debounce = 0;
    DWORD deb_6010 = 0;
    DWORD deb_6584 = 0;
    DWORD deb_6594 = 0;
    DWORD deb_65c4 = 0;
    DWORD last_beacon_stamp = 0;
    DWORD last_beacon_ep = 0;
    DWORD tick = 0;
    int input_ready = 0;
    int anylink_present = -1;
    int input_wait_ticks = 0;
    int learn_on = 0;
    int learn_armed = 0;
    int learn_have = 0;
    int learn_hold = 0;
    int learn_ticks = 0;
    WORD learn_btn = 0;
    int learn_lt = 0, learn_rt = 0;

    delay50ms.QuadPart = -500000LL;
    delay17ms.QuadPart = -170000LL;
    delay2s.QuadPart = -20000000LL;
    (void)lpParam;

    /* Wait briefly at DashLaunch boot */
    KeDelayExecutionThread(0, FALSE, &delay2s);

    init_5b4 = *(volatile DWORD*)0x801705B4u;
    g_native_480p = (((mmio_read(0x6030) & 1u) == 0u) &&
                     ((mmio_read(0x6010) & 0xFFFFu) > 400u)) ? 1 : 0;
    if (g_native_480p) {
        g_diag[3] |= 0x40000000u;
    }

    for (;;) {
        XINPUT_STATE xs;

        KeDelayExecutionThread(0, FALSE, &delay50ms);
        tick++;
        if ((tick % 100u) == 1u) {
            combo_load_config();
        }
        if ((tick % 10u) == 1u) {
            int lst = learn_read_state();
            if (lst == 1) {
                if (!learn_on) {
                    learn_on = 1;
                    learn_armed = 0;
                    learn_have = 0;
                    learn_hold = 0;
                    learn_ticks = 0;
                    diag_line("learn: start");
                }
            } else if (lst == 2) {
                if (!learn_on) {
                    learn_on = 1;
                    learn_armed = 1;
                    learn_have = 0;
                    learn_hold = 0;
                    learn_ticks = 0;
                    diag_line("learn: start (armed)");
                }
            } else if (learn_on) {
                learn_on = 0;
                learn_armed = 0;
                diag_line("learn: stop");
            }
        }

        if (rec_burst_window > 0) {
            rec_burst_window--;
            if (rec_burst_window == 0) {
                rec_burst_count = 0;
            }
        }

        process_live_cmd();
        diag_tick(tick);
        if ((tick % 10u) == 0u && mmio_read(0x6110) != 0u) {
            update_live_telemetry();
        }

        /* Kernel shutdown watchdog (physical Power button / Guide -> Turn Off):
         * Restore 480i immediately when kernel DPC 0x801705B4 fires shutdown, WITHOUT blocking the loop. */
        if ((*(volatile DWORD*)0x801705B4u != init_5b4)) {
            dream_video_restore_480i();
            kernel_pwr_ticks++;
            if (kernel_pwr_ticks == 30) {
                force_power_off(0);
            }
        } else {
            kernel_pwr_ticks = 0;
        }

        /* Dynamically resolve XamInputGetState (zero static xam.xex imports) */
        if (pXamInputGetState == NULL) {
            HANDLE hXam = NULL;
            if (XexGetModuleHandle("xam.xex", &hXam) >= 0 && hXam != NULL) {
                PVOID proc = NULL;
                if (XexGetProcedureAddress(hXam, 401, &proc) >= 0 && proc != NULL) {
                    pXamInputGetState = (FN_XAM_INPUT_GET_STATE)proc;
                    g_diag[1] = (DWORD)proc;
                }
            }
        }

        /* Controller shortcut:
         *  - LT + RT + L3 + R3 (simultaneous) -> Native 360/XBLA toggle 2560x240 <-> 480i (outside 240p Dream)
         */
        /* Si AnyLink esta en launch.ini, esperar a que instale su hook de
         * XInput (rama al princio de XamInputGetState) antes de leer el
         * mando; asi no se pisa su instalacion/validacion. Sin AnyLink,
         * se lee como siempre. Tope de 20 s por si el hook nunca aparece. */
        if (pXamInputGetState != NULL && !input_ready) {
            if (anylink_present < 0) {
                anylink_present = launch_ini_has_anylink();
            }
            if (!anylink_present) {
                input_ready = 1;
            } else {
                input_wait_ticks++;
                if (xam_input_is_hooked((void*)pXamInputGetState) || input_wait_ticks > 400) {
                    input_ready = 1;
                }
            }
        }
        if (pXamInputGetState != NULL && input_ready) {
            DWORD u;
            int now_240 = 0;
            int a_now = 0;
            WORD sticks = g_combo_btn;
            WORD learn_b = 0;
            int learn_l = 0, learn_r = 0;
            for (u = 0; u < 4; u++) {
                DWORD rc = pXamInputGetState(u, 0, &xs);
                if (rc != 0) {
                    rc = pXamInputGetState(u, 0x000000FFu, &xs);
                }
                if (u == 0) {
                    g_diag[2] = (rc == 0)
                        ? (((DWORD)xs.Gamepad.bLeftTrigger << 24) | ((DWORD)xs.Gamepad.bRightTrigger << 16) | (DWORD)xs.Gamepad.wButtons)
                        : (0xE0000000u | (rc & 0xFFFFu));
                }
                if (rc == 0 && learn_on) {
                    if (xs.Gamepad.bLeftTrigger > 100) learn_l = 1;
                    if (xs.Gamepad.bRightTrigger > 100) learn_r = 1;
                    learn_b |= (WORD)(xs.Gamepad.wButtons & LEARN_BTN_MASK);
                }
                if (rc == 0 && (xs.Gamepad.wButtons & XINPUT_GAMEPAD_A)) {
                    a_now = 1;
                }
                if (rc == 0 && (!g_combo_lt || xs.Gamepad.bLeftTrigger > 100) &&
                    (!g_combo_rt || xs.Gamepad.bRightTrigger > 100) &&
                    ((xs.Gamepad.wButtons & sticks) == sticks)) {
                    now_240 = 1;
                    if (!learn_on) break;
                }
            }
            wide_test_tick(a_now);

            if (learn_on) {
                int any = (learn_b != 0 || learn_l || learn_r);
                if (now_240) combo_240_held = 1; else combo_240_held = 0;
                learn_ticks++;
                if (!learn_armed) {
                    if (!any) {
                        learn_armed = 1;
                        learn_have = 0;
                        learn_hold = 0;
                        learn_write_trigger("learn=2\r\n");
                        diag_line("learn: armed");
                    }
                } else if (learn_ticks > 1600) {
                    learn_write_trigger("learn=0\r\n");
                    learn_on = 0;
                    learn_armed = 0;
                    diag_line("learn: timeout");
                } else if (!any) {
                    learn_have = 0;
                    learn_hold = 0;
                } else if (learn_have && learn_b == learn_btn &&
                           learn_l == learn_lt && learn_r == learn_rt) {
                    learn_hold++;
                    if (learn_hold >= 20) {
                        char combo[96];
                        char out[128];
                        char dl[160];
                        combo_format(learn_btn, learn_lt, learn_rt, combo, (int)sizeof(combo));
                        strcpy(out, "combo=");
                        strcat(out, combo);
                        strcat(out, "\r\n");
                        learn_write_result(out);
                        learn_write_trigger("learn=0\r\n");
                        strcpy(dl, "learn: captured ");
                        strcat(dl, combo);
                        diag_line(dl);
                        combo_240_held = 1;
                        learn_on = 0;
                        learn_armed = 0;
                        learn_have = 0;
                        learn_hold = 0;
                    }
                } else {
                    learn_btn = learn_b;
                    learn_lt = learn_l;
                    learn_rt = learn_r;
                    learn_have = 1;
                    learn_hold = 0;
                }
            }

            if (!learn_on) {
                if (now_240 && !combo_240_held) {
                    combo_240_held = 1;
                    if (g_dream.pBeacon == NULL) {
                        g_diag[3]++;
                        dream_owned = 0;
                        if (is_240p_active() || g_pal288_active || native_state != NATIVE_STATE_OFF) {
                            manual_override = 0;
                            native_state = NATIVE_STATE_OFF;
                            g_live_override = 0;
                            dream_video_restore_480i();
                        } else {
                            manual_override = 1;
                            native_state = NATIVE_STATE_ACTIVE;
                            g_live_override = 0;
                            stall_ticks = 0;
                            blank_ticks = 0;
                            sync_debounce = 0;
                            enable_240p_mode(g_native_mode);
                        }
                    }
                } else if (!now_240) {
                    combo_240_held = 0;
                }
            }
        }

        /* Direct 240p Dream Emulator Control ('S240' v3 IPC) & Native 360/XBLA Title Persistence */
        scan_dream_binary();
        {
            static int prev_in_dream = 0;
            g_in_dream = (g_dream.pBeacon != NULL && MmIsAddressValid((PVOID)g_dream.pBeacon) &&
                          g_dream.pBeacon->magic == DREAM_BEACON_MAGIC) ? 1 : 0;
            /* v3.1: leaving the game must ALWAYS return to 480i.  240p/288p and
             * the wide rasters are not readable in the menu, so this transition
             * is the last line of defence if a command was missed. */
            if (prev_in_dream && !g_in_dream) {
                dream_video_restore_480i();
                native_state = NATIVE_STATE_OFF;
                manual_override = 0;
                dream_owned = 0;
            }
            prev_in_dream = g_in_dream;
        }

        /* If title image is momentarily unmapped during XamLoaderLaunchTitle, disarm 240p immediately */
        if (!g_dream.scanned) {
            if (!g_in_dream) {
                dream_video_restore_480i();
            }
            if (manual_override) {
                native_state = NATIVE_STATE_BOOT_WAIT;
                boot_ticks = 0;
                boot_flips = 0;
                boot_stable_ticks = 0;
                title_has_flipped = 0;
                last_surf = 0;
            }
            continue;
        }

        if (g_dream.scanned &&
            (g_dream.pe_stamp != last_beacon_stamp || g_dream.entry_point != last_beacon_ep)) {
            last_beacon_stamp = g_dream.pe_stamp;
            last_beacon_ep = g_dream.entry_point;
            dream_wait_ticks = 0;
            g_saved_480i_valid = 0;
            g_sharp_applied = 0;
            title_has_flipped = 0;
            last_surf = 0;
            boot_ticks = 0;
            boot_flips = 0;
            boot_stable_ticks = 0;
            stall_ticks = 0;
            blank_ticks = 0;
            rec_ticks = 0;
            rec_flips = 0;
            sync_debounce = 0;
            rec_burst_count = 0;
            rec_burst_window = 0;

            /* On any non-Dream title launch: ALWAYS drop to stock 480i first so D3D9 / VdSetDisplayMode
             * initializes without freezing on the initial loading screen. */
            if (!g_in_dream) {
                dream_video_restore_480i();
                native_state = manual_override ? NATIVE_STATE_BOOT_WAIT : NATIVE_STATE_OFF;
            }
        }

        if (g_dream.pBeacon != NULL && MmIsAddressValid((PVOID)g_dream.pBeacon) &&
            g_dream.pBeacon->magic == DREAM_BEACON_MAGIC) {
            DWORD b_menu = g_dream.pBeacon->is_menu;
            DWORD b_w = g_dream.pBeacon->width;
            DWORD b_h = g_dream.pBeacon->height;
            DWORD b_cmd = (g_dream.beacon_ver >= 3u) ? g_dream.pBeacon->cmd : DREAM_CMD_AUTO;
            g_core_fps_x100 = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->refresh_x100 : 0u;
            /* Diagnostico fiable: el launcher lo escribe a disco. */
            if (g_dream.beacon_ver >= 5u) {
                g_dream.pBeacon->diag6000 = mmio_read(0x6000);
                g_dream.pBeacon->diag6004 = mmio_read(0x6004);
                g_dream.pBeacon->diag6008 = mmio_read(0x6008);
                g_dream.pBeacon->diag600C = mmio_read(0x600C);
                g_dream.pBeacon->diag6010 = mmio_read(0x6010);
                g_dream.pBeacon->diag6014 = mmio_read(0x6014);
                g_dream.pBeacon->diag6018 = mmio_read(0x6018);
                g_dream.pBeacon->diag6030 = mmio_read(0x6030);
                g_dream.pBeacon->diagHana  = *(volatile DWORD*)0x800582C8u;
            }
            /* v3.1: PLL real en SD y lectura de vuelta tras programar ancho. */
            if (g_dream.beacon_ver >= 6u) {
                int ai;
                if (!g_ana_sd_valid) { ana_dump6(g_ana_sd); g_ana_sd_valid = 1; }
                for (ai = 0; ai < 6; ai++) g_dream.pBeacon->ana[ai] = g_ana_sd[ai];
                for (ai = 0; ai < 6; ai++) g_dream.pBeacon->ana[6 + ai] = g_ana_wide_valid ? g_ana_wide[ai] : 0u;
            }
            g_wide_pll_sel  = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->pll_sel : 0;
            g_wide_hold     = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->wide_hold : 0;
            g_crt_vactive   = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->vactive : 0;
            g_crt_hsize     = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->hsize_pct : 100;
            g_crt_hshift    = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->hshift : 0;
            g_crt_vshift    = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->vshift : 0;
            g_ml_valid      = (g_dream.beacon_ver >= 4u) ? (int)g_dream.pBeacon->ml_valid : 0;
            g_ml_clock      = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->ml_clock_x100 : 0u;
            g_ml_htotal     = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->ml_htotal : 0u;
            g_ml_hsync_s    = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->ml_hsync_s : 0u;
            g_ml_hsync_e    = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->ml_hsync_e : 0u;
            g_ml_vtotal_hl  = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->ml_vtotal_hl : 0u;

            /* Publish live plugin status back to 240p Dream memory */
            if (g_dream.beacon_ver >= 3u) {
                g_dream.pBeacon->plugin_ver = PLUGIN_VERSION_HEX;
                g_dream.pBeacon->plugin_mode = dream_active_video_mode();
            }

            if (g_native_480p) {
                /* Solo captura de diagnostico: no programar nada. */
                continue;
            }
            if (b_cmd == DREAM_CMD_POWEROFF) {
                g_dream.pBeacon->cmd = DREAM_CMD_AUTO;
                force_power_off(1);
            } else if (b_cmd == DREAM_CMD_DIAG) {
                g_dream.pBeacon->cmd = DREAM_CMD_AUTO;
                diag_open();
                diag_dump("manual");
            } else if (b_cmd == DREAM_CMD_AUTO && g_wide_hold &&
                       ((g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->wide_req : 0u) >= 256u) {
                /* True 1:1: the frontend asks for the core's native width and
                 * the plugin programs a real modeline for it.  Per-game
                 * overrides also come through here and never auto-revert. */
                DWORD req_w = g_dream.pBeacon->wide_req;
                int req_h = (b_h >= 288u) ? 288 : 240;
                /* Geometry changes (Arcade OSD) force a reprogram of the same
                 * modeline so H/V size and position apply live. */
                static int last_hs = -999, last_hsh = -999, last_vsh = -999, last_va = -1;
                const int geo_changed = (g_crt_hsize != last_hs || g_crt_hshift != last_hsh ||
                                          g_crt_vshift != last_vsh || g_crt_vactive != last_va);
                /* v3.1 final: sin 1:1 ancho; cualquier peticion > 640 se sirve
                 * con el raster probado de 640 para no romper la sincronia. */
                if (req_w > 640u) req_w = 640u;
                if (!g_wide_active || g_wide_width != wide_norm_w((int)req_w) || geo_changed) {
                    if (mmio_read(0x6110) != 0u || dream_wait_ticks >= 20) {
                        last_hs = g_crt_hsize; last_hsh = g_crt_hshift;
                        last_vsh = g_crt_vshift; last_va = g_crt_vactive;
                        if (g_pal288_active) pal_disable();
                        dream_owned = 1;
                        manual_override = 0;
                        native_state = NATIVE_STATE_OFF;
                        if (g_ml_valid) {
                            enable_modeline_raw((int)req_w, req_h);
                        } else if (req_w < 1280u) {
                            enable_modeline_1to1((int)req_w, req_h);
                        } else {
                            enable_wide_240p((int)req_w, req_h);
                        }
                    } else {
                        dream_wait_ticks++;
                    }
                } else if (wide_needs_sync()) {
                    wide_write_h(&g_wide_cur);
                    wide_write_h(&g_wide_cur);
                }
            } else if (b_cmd == DREAM_CMD_WIDE) {
                /* v3.1: real wide raster experiment (1280/1920/2560 x 240).
                 * Auto-reverts after 10 s unless A is pressed. */
                DWORD req_w = (g_dream.beacon_ver >= 4u) ? g_dream.pBeacon->wide_req : 0u;
                DWORD req_h = b_h;
                g_dream.pBeacon->cmd = DREAM_CMD_AUTO;
                if (req_w >= 1280u) {
                    if (g_pal288_active) pal_disable();
                    dream_owned = 1;
                    manual_override = 0;
                    native_state = NATIVE_STATE_OFF;
                    enable_wide_240p((int)req_w, (req_h >= 288u) ? 288 : 240);
                }
            } else if (b_cmd == DREAM_CMD_480I) {
                dream_owned = 0;
                manual_override = 0;
                native_state = NATIVE_STATE_OFF;
                if (g_wide_active) {
                    disable_wide_240p();
                } else {
                    dream_video_restore_480i();
                }
            } else if (b_cmd == DREAM_CMD_288P && b_w > 0u) {
                /* PAL-50: el frontend ya cambio el panel a 50 Hz.  Con
                 * backbuffer 288 -> 288p real; con 240 -> 240p@50 (reserva).
                 * Aqui solo se convierte el raster. */
                int field_lines = (b_h > 0u && b_h <= 256u) ? 240 : 288;
                dream_owned = 1;
                manual_override = 0;
                native_state = NATIVE_STATE_OFF;
                if (b_w >= 1280u) {
                    /* v3.1: PAL 1:1 wide (2560x288 etc.).  The wide path owns
                     * the whole raster, so do not run the 640x288 PAL path. */
                    if (!g_wide_active || g_wide_width != wide_norm_w((int)b_w)) {
                        if (g_pal288_active) pal_disable();
                        g_live_override = 0;
                        enable_wide_240p((int)b_w, 288);
                    } else if (wide_needs_sync()) {
                        wide_write_h(wide_find((int)b_w, 288));
                    }
                } else {
                    if (g_wide_active) {
                        disable_wide_240p();
                    } else if (is_240p_active()) {
                        disable_240p();
                    }
                    if (!g_pal288_active || g_pal_field_lines != field_lines) {
                        pal_enable(field_lines);
                    } else if (pal_needs_sync(field_lines)) {
                        pal_write_crtc(field_lines);
                    }
                }
            } else if (b_cmd == DREAM_CMD_240P && b_w > 0u) {
                int res_mode = VIDEO_MODE_240P;
                int wide_h = (b_h >= 288u) ? 288 : 240;
                if (g_pal288_active) pal_disable();
                dream_owned = 1;
                manual_override = 0;
                native_state = NATIVE_STATE_OFF;
                if (b_w >= 1280u) {
                    /* v3.1: backbuffer >= 1280 means the frontend asked for a
                     * real wide raster (1:1 mode). */
                    if (!g_wide_active || g_wide_width != wide_norm_w((int)b_w)) {
                        g_live_override = 0;
                        enable_wide_240p((int)b_w, wide_h);
                    } else if (wide_needs_sync()) {
                        wide_write_h(wide_find((int)b_w, wide_h));
                    }
                } else {
                    if (g_wide_active) disable_wide_240p();
                    if (b_w >= 1900u) res_mode = VIDEO_MODE_1920X240;
                    else if (b_w >= 1200u) res_mode = VIDEO_MODE_1280X240;
                    if (!is_240p_active() || g_active_mode != res_mode) {
                        g_live_override = 0;
                        enable_240p_mode(res_mode);
                    } else if (!g_live_override && needs_240p_mmio_sync()) {
                        sync_240p_mmio();
                    }
                }
            } else if (b_w > 0u && b_h > 0u) {
                manual_override = 0;
                native_state = NATIVE_STATE_OFF;
                if (b_menu != 0u || b_h > 288u) {
                    dream_owned = 0;
                    if (g_wide_active) disable_wide_240p();
                    else dream_video_restore_480i();
                } else {
                    int res_mode = VIDEO_MODE_240P;
                    int wide_h = (b_h >= 288u) ? 288 : 240;
                    if (g_pal288_active) pal_disable();
                    dream_owned = 1;

                    if (b_w >= 1280u) {
                        if (!g_wide_active || g_wide_width != wide_norm_w((int)b_w)) {
                            if (mmio_read(0x6110) != 0u || dream_wait_ticks >= 20) {
                                g_live_override = 0;
                                enable_wide_240p((int)b_w, wide_h);
                            } else {
                                dream_wait_ticks++;
                            }
                        } else if (wide_needs_sync()) {
                            wide_write_h(wide_find((int)b_w, wide_h));
                        }
                    } else {
                        if (g_wide_active) disable_wide_240p();
                        if (b_w >= 1900u) res_mode = VIDEO_MODE_1920X240;
                        else if (b_w >= 1200u) res_mode = VIDEO_MODE_1280X240;

                        if (!is_240p_active() || g_active_mode != res_mode) {
                            if (mmio_read(0x6110) != 0u || dream_wait_ticks >= 20) {
                                g_live_override = 0;
                                enable_240p_mode(res_mode);
                            } else {
                                dream_wait_ticks++;
                            }
                        } else if (!g_live_override && needs_240p_mmio_sync()) {
                            sync_240p_mmio();
                        }
                    }
                }
            }

            if (g_dream.beacon_ver >= 3u) {
                g_dream.pBeacon->plugin_mode = dream_active_video_mode();
            }
            continue;
        } else {
            int want_native_240p = manual_override ? 1 : 0;
            dream_wait_ticks = 0;
            if (dream_owned) {
                dream_owned = 0;
                if (!want_native_240p) {
                    dream_video_restore_480i();
                }
            }

            if (!want_native_240p) {
                native_state = NATIVE_STATE_OFF;
                dream_video_restore_480i();
            } else {
                DWORD cur_surf = mmio_read(0x6110);
                DWORD r6584 = mmio_read(0x6584);
                DWORD r6594 = mmio_read(0x6594);
                DWORD r65c4 = mmio_read(0x65C4);
                int scanout_ready = (cur_surf != 0u && r6584 != 0u && r6594 != 0u && r65c4 != 0u) ? 1 : 0;

                if (native_state == NATIVE_STATE_OFF) {
                    native_state = NATIVE_STATE_BOOT_WAIT;
                    boot_ticks = 0;
                    boot_flips = 0;
                    boot_stable_ticks = 0;
                }

                if (native_state == NATIVE_STATE_BOOT_WAIT) {
                    /* Keep stock 480i until the new title finishes D3D init and actively presents frames */
                    dream_video_restore_480i();
                    boot_ticks++;
                    if (scanout_ready) {
                        boot_stable_ticks++;
                        if (last_surf != 0u && cur_surf != last_surf) {
                            boot_flips++;
                            title_has_flipped = 1;
                        }
                        last_surf = cur_surf;
                        if ((boot_ticks >= 50 && boot_flips >= 10) ||
                            (boot_ticks >= 160 && boot_stable_ticks >= 20)) {
                            enable_240p_mode(g_native_mode);
                            native_state = NATIVE_STATE_ACTIVE;
                            stall_ticks = 0;
                            blank_ticks = 0;
                            sync_debounce = 0;
                        }
                    } else {
                        boot_stable_ticks = 0;
                        last_surf = 0;
                    }
                } else if (native_state == NATIVE_STATE_RECOVERING) {
                    /* Temporarily in 480i to release a VBlank/transition stall; re-engage 240p once healthy flips resume */
                    dream_video_restore_480i();
                    rec_ticks++;
                    if (scanout_ready) {
                        if (last_surf != 0u && cur_surf != last_surf) {
                            rec_flips++;
                            title_has_flipped = 1;
                        }
                        last_surf = cur_surf;
                        if (rec_flips >= 8 && rec_ticks >= 12) {
                            enable_240p_mode(g_native_mode);
                            native_state = NATIVE_STATE_ACTIVE;
                            stall_ticks = 0;
                            blank_ticks = 0;
                            sync_debounce = 0;
                        }
                    } else {
                        last_surf = 0;
                    }
                } else {
                    /* NATIVE_STATE_ACTIVE: 2560x240 engaged with transition stabilization + stall auto-recovery */
                    if (cur_surf == 0u) {
                        blank_ticks++;
                        sync_debounce = 0;
                        if (blank_ticks >= 10) {
                            /* Blanked >= 500ms (display reset / scene load): drop to 480i until flips resume */
                            dream_video_restore_480i();
                            native_state = NATIVE_STATE_RECOVERING;
                            rec_ticks = 0;
                            rec_flips = 0;
                            blank_ticks = 0;
                            stall_ticks = 0;
                            last_surf = 0;
                        }
                    } else {
                        blank_ticks = 0;
                        if (last_surf != 0u && cur_surf != last_surf) {
                            title_has_flipped = 1;
                            stall_ticks = 0;
                        } else if (title_has_flipped) {
                            stall_ticks++;
                            /* Anti-aliasing 17ms double-check (~1 NTSC frame) before declaring a stall */
                            if (stall_ticks >= 20) {
                                DWORD peek_surf;
                                KeDelayExecutionThread(0, FALSE, &delay17ms);
                                peek_surf = mmio_read(0x6110);
                                if (peek_surf != 0u && peek_surf != cur_surf) {
                                    cur_surf = peek_surf;
                                    stall_ticks = 0;
                                }
                            }
                            {
                                int stall_thresh = (rec_burst_count >= 3) ? 60 : 30;
                                if (stall_ticks >= stall_thresh) {
                                    /* Confirmed presentation stall: auto-restore 480i in background to unstick game */
                                    dream_video_restore_480i();
                                    native_state = NATIVE_STATE_RECOVERING;
                                    rec_ticks = 0;
                                    rec_flips = 0;
                                    stall_ticks = 0;
                                    sync_debounce = 0;
                                    rec_burst_count++;
                                    rec_burst_window = 300;
                                }
                            }
                        }
                        last_surf = cur_surf;

                        /* Debounced MMIO/HANA sync while active (never race an in-flight VdSetDisplayMode) */
                        if (native_state == NATIVE_STATE_ACTIVE && scanout_ready) {
                            if (!is_240p_active()) {
                                enable_240p_mode(g_native_mode);
                                sync_debounce = 0;
                            } else if (needs_240p_mmio_sync()) {
                                DWORD r6010 = mmio_read(0x6010);
                                if (sync_debounce == 0 ||
                                    r6010 != deb_6010 || r6584 != deb_6584 ||
                                    r6594 != deb_6594 || r65c4 != deb_65c4) {
                                    deb_6010 = r6010;
                                    deb_6584 = r6584;
                                    deb_6594 = r6594;
                                    deb_65c4 = r65c4;
                                    sync_debounce = 1;
                                } else {
                                    sync_debounce++;
                                    if (sync_debounce >= 2) {
                                        if (r6010 != 0x20Bu) {
                                            hana_write_2(0x2601820Cu, 0x23232323u);
                                        }
                                        sync_240p_mmio();
                                        sync_debounce = 0;
                                    }
                                }
                            } else {
                                sync_debounce = 0;
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}

BOOL APIENTRY DllMain(HANDLE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    (void)hModule;
    (void)lpReserved;
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        HANDLE hThread = NULL;
        ULONG tid = 0;
        NTSTATUS st = ExCreateThread(&hThread, 0, &tid, (PVOID)XapiThreadStartup, (PVOID)WorkerThread, NULL, 2);
        if (st >= 0 && hThread != NULL) {
            PVOID pThread = NULL;
            if (ObReferenceObjectByHandle(hThread, NULL, &pThread) >= 0 && pThread != NULL) {
                KeSetPriorityThread(pThread, 20); /* Beat Genesis-Plus-GX prio 17 on proc 2 */
                ObDereferenceObject(pThread);
            }
            NtClose(hThread);
        }
    }
    if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        diag_close();
    }
    return TRUE;
}
