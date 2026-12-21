/* Unit tests for the PPC runtime and Toolbox layer, linked with the full runtime and generated code. */
#include <stdio.h>
#include <string.h>
#include "qd.h"
#include "wm.h"

void ppc_custom_NumToString(void);
void ppc_custom_StringToNum(void);
void ppc_custom_Gestalt(void);
void t_CopyMask(uint32_t op);

static int failures, checks;

#define CHECK(cond)                                                                 \
    do {                                                                            \
        checks++;                                                                   \
        if (!(cond)) {                                                              \
            failures++;                                                             \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                           \
    } while (0)

static void test_ppc_helpers(void) {
    CHECK(ppc_rlwinm(0x12345678u, 0, 0, 31) == 0x12345678u);
    CHECK(ppc_rlwinm(0x80000000u, 0, 0, 0) == 0x80000000u);
    CHECK(ppc_rlwinm(0x12345678u, 8, 24, 31) == 0x00000012u);
    ppc.xer_ca = 0;
    uint32_t r = ppc_adde(0xFFFFFFFFu, 1);
    CHECK(r == 0 && ppc.xer_ca == 1);
    r = ppc_adde(3, 4);
    CHECK(r == 8 && ppc.xer_ca == 0);
    CHECK(ppc_subf(3, 10) == 7);
    ppc_subfc(3, 10);
    CHECK(ppc.xer_ca == 1);
    ppc_subfc(10, 3);
    CHECK(ppc.xer_ca == 0);
    CHECK(ppc_cntlzw(0) == 32);
    CHECK(ppc_cntlzw(0x80000000u) == 0);
    CHECK(ppc_cntlzw(1) == 31);
    ppc.xer_ca = 0;
    CHECK(ppc_srawi((uint32_t)-8, 2) == (uint32_t)-2);
    CHECK(ppc.xer_ca == 0);
    ppc_srawi((uint32_t)-7, 1);
    CHECK(ppc.xer_ca == 1);
    CHECK(ppc_divw(100, 7, 0) == 14);
    CHECK(ppc_divwu(0xFFFFFFFFu, 2, 0) == 0x7FFFFFFFu);
}

static void test_regions(void) {
    HRgn a, b, out;
    hr_init(&a);
    hr_init(&b);
    hr_init(&out);
    hr_from_rect(&a, mkrect(0, 0, 10, 10));
    hr_from_rect(&b, mkrect(5, 5, 15, 15));
    hr_op(&out, &a, &b, HR_SECT);
    Rect r = hr_bbox(&out);
    CHECK(r.top == 5 && r.left == 5 && r.bottom == 10 && r.right == 10);
    hr_op(&out, &a, &b, HR_DIFF);
    CHECK(hr_contains(&out, 1, 1));
    CHECK(!hr_contains(&out, 6, 6));
    hr_op(&out, &a, &b, HR_UNION);
    r = hr_bbox(&out);
    CHECK(r.top == 0 && r.left == 0 && r.bottom == 15 && r.right == 15);
    CHECK(!hr_contains(&out, 12, 2));
    hr_free(&a);
    hr_free(&b);
    hr_free(&out);

    uint32_t h = rgn_new();
    rgn_set_rect(h, mkrect(10, 20, 30, 40));
    Point p = {20, 30};
    CHECK(rgn_pt_in(h, p));
    p.v = 30;
    CHECK(!rgn_pt_in(h, p));
    rgn_offset(h, 5, -5);
    Rect rb = rgn_bbox(h);
    CHECK(rb.top == 5 && rb.left == 25 && rb.bottom == 25 && rb.right == 45);
    rgn_dispose(h);
}

static void test_resources(void) {
    uint32_t len = 0;
    const uint8_t *p = rsrc_raw(FOURCC('P', 'I', 'C', 'T'), 802, &len);
    CHECK(p != NULL && len == 7294);
    p = rsrc_raw(FOURCC('P', 'I', 'C', 'T'), 131, &len);
    CHECK(p != NULL && len == 2574);
    p = rsrc_raw(FOURCC('P', 'I', 'C', 'T'), 128, &len);
    CHECK(p != NULL && len == 82);
    p = rsrc_raw(FOURCC('M', 'E', 'N', 'U'), 129, &len);
    CHECK(p != NULL && len == 116);
    uint32_t h = rsrc_get(FOURCC('P', 'I', 'C', 'T'), 131);
    CHECK(h != 0 && deref(h) != 0);
}

static Surface test_screen_surface(void) {
    Surface s = {display_draw_page(), display_row_bytes(), display_depth(), display_bounds(), qd_display_ctab()};
    return s;
}

static uint32_t screen_rgb(int x, int y) {
    Surface s = test_screen_surface();
    return surf_get_rgb(&s, x, y);
}

static void fill_screen(uint32_t rgb) {
    Surface s = test_screen_surface();
    uint32_t raw = qd_rgb_to_raw(s.depth, s.ctab, rgb);
    for (int y = 0; y < SCREEN_H; y++)
        for (int x = 0; x < SCREEN_W; x++)
            qd_surface_put_raw(&s, x, y, raw);
}

static uint32_t test_pixmap(uint32_t pixels, int row_bytes, Rect bounds, int depth) {
    uint32_t pm = sys_alloc(50);
    WR32(pm, pixels);
    WR16(pm + 4, 0x8000 | row_bytes);
    wr_rect(pm + 6, bounds);
    WR16(pm + 32, depth);
    return pm;
}

static void test_copymask_explicit_destination(void) {
    fill_screen(0x808080);
    uint32_t g = sys_alloc(4);
    WR32(LAYOUT_A5, g);
    uint32_t port = sys_alloc(PORT_SIZE + 16);
    port_init(port, 0);
    qd_set_port(port);

    Rect srcb = mkrect(0, 0, 2, 2);
    uint32_t srcpix = sys_alloc(2 * 8);
    for (int i = 0; i < 4; i++) WR32(srcpix + i * 4, 0xFFFFFF);
    uint32_t srcpm = test_pixmap(srcpix, 8, srcb, 32);

    uint32_t maskbits = sys_alloc(14);
    uint32_t maskpix = sys_alloc(2);
    WR8(maskpix, 0xC0);
    WR8(maskpix + 1, 0xC0);
    WR32(maskbits, maskpix);
    WR16(maskbits + 4, 1);
    wr_rect(maskbits + 6, srcb);

    Rect dstb = mkrect(0, 0, 8, 8);
    uint32_t dstpix = sys_alloc(8 * 32);
    uint32_t dstpm = test_pixmap(dstpix, 32, dstb, 32);

    uint32_t sr = sys_alloc(8), mr = sys_alloc(8), dr = sys_alloc(8);
    wr_rect(sr, srcb);
    wr_rect(mr, srcb);
    wr_rect(dr, mkrect(3, 3, 5, 5));
    uint32_t sp = sys_alloc(128);
    uint32_t saved_a7 = cpu.a[7];
    cpu.a[7] = sp;
    WR32(cpu.a[7], dr); cpu.a[7] += 4;
    WR32(cpu.a[7], mr); cpu.a[7] += 4;
    WR32(cpu.a[7], sr); cpu.a[7] += 4;
    WR32(cpu.a[7], dstpm); cpu.a[7] += 4;
    WR32(cpu.a[7], maskbits); cpu.a[7] += 4;
    WR32(cpu.a[7], srcpm); cpu.a[7] += 4;
    cpu.a[7] = sp;
    t_CopyMask(0);
    cpu.a[7] = saved_a7;

    CHECK(RD32(dstpix + 3 * 32 + 3 * 4) == 0xFFFFFF);
    CHECK(RD32(dstpix + 4 * 32 + 4 * 4) == 0xFFFFFF);
    CHECK(screen_rgb(3, 3) == 0x808080);
}

static void test_pict_rendering(void) {
    uint32_t g = sys_alloc(4);
    WR32(LAYOUT_A5, g);
    uint32_t port = sys_alloc(PORT_SIZE + 16);
    port_init(port, 0);
    qd_set_port(port);
    CHECK(qd_port() == port);

    /* Version 2 PICT 400: 16-bit DirectBits splash logo using packType 3. */
    fill_screen(0x808080);
    uint32_t pic = rsrc_get(FOURCC('P', 'I', 'C', 'T'), 400);
    qd_draw_picture(pic, mkrect(0, 0, 140, 176));
    CHECK(screen_rgb(22, 4) == 0x31CD00);
    CHECK(screen_rgb(73, 65) == 0x3131FF);
    CHECK(screen_rgb(75, 72) == 0xFFC500);
    CHECK(screen_rgb(20, 20) == 0x000000);

    /* Version 1 PICT 802: 300x300 1-bit icon sheet. */
    fill_screen(0xFFFFFF);
    pic = rsrc_get(FOURCC('P', 'I', 'C', 'T'), 802);
    qd_draw_picture(pic, mkrect(0, 0, 300, 300));
    int black = 0, white = 0;
    for (int y = 0; y < 300; y++)
        for (int x = 0; x < 300; x++) {
            uint32_t c = screen_rgb(x, y);
            if (c == 0x000000) black++;
            else if (c == 0xFFFFFF) white++;
        }
    CHECK(black > 1000);
    CHECK(white > 1000);

    /* Version 2 PICT 131: white strip with a patterned horizontal separator line. */
    fill_screen(0x808080);
    pic = rsrc_get(FOURCC('P', 'I', 'C', 'T'), 131);
    qd_draw_picture(pic, mkrect(0, 0, 1, 330));
    int line_black = 0, line_white = 0;
    for (int x = 0; x < 330; x++) {
        uint32_t c = screen_rgb(x, 0);
        if (c == 0x000000) line_black++;
        else if (c == 0xFFFFFF) line_white++;
    }
    CHECK(line_black > 20);
    CHECK(line_white > 20);

    /* Version 1 PICT 128: patterned 5x440 rule used above dialog headings. */
    fill_screen(0x808080);
    pic = rsrc_get(FOURCC('P', 'I', 'C', 'T'), 128);
    qd_draw_picture(pic, mkrect(0, 0, 8, 264));
    int changed = 0;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 264; x++)
            if (screen_rgb(x, y) != 0x808080) changed++;
    CHECK(changed > 200);
}

static void test_numbers_and_strings(void) {
    memset(&ppc, 0, sizeof ppc);
    uint32_t buf = sys_alloc(64);
    ppc.r[3] = (uint32_t)-1234;
    ppc.r[4] = buf;
    ppc_custom_NumToString();
    char s[64];
    pstr_to_c(buf, s, sizeof s);
    CHECK(strcmp(s, "-1234") == 0);
    uint32_t out = sys_alloc(4);
    ppc.r[3] = buf;
    ppc.r[4] = out;
    ppc_custom_StringToNum();
    CHECK((int32_t)RD32(out) == -1234);

    ppc.r[3] = FOURCC('s', 'y', 's', 'v');
    ppc.r[4] = out;
    ppc_custom_Gestalt();
    CHECK(ppc.r[3] == 0 && RD32(out) != 0);
    ppc.r[3] = 0;
    ppc.r[4] = 0;
    ppc.r[3] = FOURCC('n', 'o', 'p', 'e');
    ppc_custom_Gestalt();
    CHECK((int32_t)ppc.r[3] == -5551);
}

/* A Pascal routine with nine arguments, like NewControl: the ninth comes from the caller's stack
 * frame, not from a register, and the last argument is on top of the 68k stack. */
static uint32_t seen[9];
static void t_NineArgs(uint32_t op) {
    (void)op;
    seen[8] = pop_l();
    for (int i = 7; i >= 3; i--) seen[i] = (uint16_t)pop_w();
    for (int i = 2; i >= 0; i--) seen[i] = pop_l();
    ret_l(0xCAFE0009u);
}

static void test_bridge_passes_arguments_beyond_the_eighth(void) {
    uint32_t saved_r1 = ppc.r[1], saved_a7 = cpu.a[7];
    for (int i = 0; i < 8; i++) ppc.r[3 + i] = 0x100u + (uint32_t)i;
    ppc.r[11] = 0xBAD0BAD0u;
    WR32(ppc.r[1] + 24 + 4 * 8, 0x12345678u);
    ppc_bridge(t_NineArgs, "LLLWWWWWL", 'L');
    CHECK(ppc.r[3] == 0xCAFE0009u);
    CHECK(seen[0] == 0x100u && seen[2] == 0x102u && seen[3] == 0x103u && seen[7] == 0x107u);
    CHECK(seen[8] == 0x12345678u);
    CHECK(ppc.r[1] == saved_r1 && cpu.a[7] == saved_a7);
}

static void test_imports_are_bound_by_name(void) {
    CHECK(ppc_import_is_bound("NewControl"));
    CHECK(ppc_import_is_bound("sqrt"));
    CHECK(!ppc_import_is_bound("NoSuchToolboxCall"));
    ppc_import_bridge("NoSuchToolboxCall", t_NineArgs, "LLLWWWWWL", 'L');
    CHECK(ppc_import_is_bound("NoSuchToolboxCall"));
}

int main(void) {
    rt_init(true, 1, NULL);
    test_ppc_helpers();
    test_bridge_passes_arguments_beyond_the_eighth();
    test_imports_are_bound_by_name();
    test_regions();
    test_resources();
    test_copymask_explicit_destination();
    test_pict_rendering();
    test_numbers_and_strings();
    fprintf(stderr, "%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
