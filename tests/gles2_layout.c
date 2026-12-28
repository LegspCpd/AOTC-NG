/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The pack layout of glReadPixels/glReadnPixels and the clipping of a blit to the images it reads and writes. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "android/bridge/gles2_clip.h"
#include "android/bridge/gles2_pack.h"

static void pack(void) {
    G2PackLayout l;
    /* tight rows: width * height * 4 */
    assert(g2_pack_layout(0, 0, 0, 4, 3, 2, &l));
    assert(l.row == 12 && l.stride == 12 && l.offset == 0 && l.end == 24);
    /* alignment pads the stride: 3 pixels of 4 bytes at 8 are 16 */
    assert(g2_pack_layout(0, 0, 0, 8, 3, 2, &l));
    assert(l.row == 12 && l.stride == 16 && l.offset == 0 && l.end == 28);
    assert(g2_pack_layout(0, 0, 0, 1, 5, 3, &l));
    assert(l.row == 20 && l.stride == 20 && l.end == 60);
    /* a row length widens the stride; skipped rows and pixels move the first row */
    assert(g2_pack_layout(5, 2, 1, 4, 3, 2, &l));
    assert(l.row == 12 && l.stride == 20 && l.offset == 44 && l.end == 76);
    /* a zero width or height needs nothing */
    assert(g2_pack_layout(0, 3, 3, 4, 0, 2, &l));
    assert(l.end == 0);
    assert(g2_pack_layout(0, 3, 3, 4, 2, 0, &l));
    assert(l.end == 0);
    /* negative pack state is refused, as glPixelStorei refuses it */
    assert(!g2_pack_layout(-1, 0, 0, 4, 3, 2, &l));
    assert(!g2_pack_layout(0, -1, 0, 4, 3, 2, &l));
    assert(!g2_pack_layout(0, 0, -1, 4, 3, 2, &l));
    assert(!g2_pack_layout(0, 0, 0, 0, 3, 2, &l));
    /* layouts past SIZE_MAX are refused rather than wrapped */
    assert(!g2_pack_layout(INT32_MAX, INT32_MAX, 0, 8, 1, 2, &l));
    assert(!g2_pack_layout(INT32_MAX, INT32_MAX, INT32_MAX, 8, 1, 1, &l));
}

static void clip(void) {
    int s0, s1, d0, d1;
    /* inside both images: unchanged */
    s0 = 0, s1 = 10, d0 = 0, d1 = 10;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 0 && s1 == 10 && d0 == 0 && d1 == 10);
    /* the source starts left of the image: the part inside maps to the matching destination part */
    s0 = -5, s1 = 5, d0 = 0, d1 = 10;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 0 && s1 == 5 && d0 == 5 && d1 == 10);
    /* the source ends right of the image */
    s0 = 60, s1 = 70, d0 = 0, d1 = 10;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 60 && s1 == 64 && d0 == 0 && d1 == 4);
    /* the destination starts left of its image: the source shrinks to the matching part */
    s0 = 0, s1 = 10, d0 = -5, d1 = 5;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 5 && s1 == 10 && d0 == 0 && d1 == 5);
    /* the destination ends right of its image */
    s0 = 0, s1 = 10, d0 = 60, d1 = 70;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 0 && s1 == 4 && d0 == 60 && d1 == 64);
    /* a reversed source (a flipped image) keeps its direction */
    s0 = 10, s1 = 0, d0 = 0, d1 = 10;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 10 && s1 == 0 && d0 == 0 && d1 == 10);
    s0 = 70, s1 = 60, d0 = 0, d1 = 10;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 64 && s1 == 60 && d0 == 6 && d1 == 10);
    s0 = 70, s1 = -10, d0 = 0, d1 = 80;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 80));
    assert(s0 == 64 && s1 == 0 && d0 == 6 && d1 == 70);
    /* a reversed destination too */
    s0 = 0, s1 = 10, d0 = 10, d1 = 0;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 0 && s1 == 10 && d0 == 10 && d1 == 0);
    s0 = 0, s1 = 10, d0 = 70, d1 = 60;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 6 && s1 == 10 && d0 == 64 && d1 == 60);
    /* scaled: the scale is kept while both sides clip */
    s0 = 0, s1 = 50, d0 = -25, d1 = 75;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 13 && s1 == 44 && d0 == 1 && d1 == 63);
    /* nothing inside either image */
    s0 = 100, s1 = 110, d0 = 0, d1 = 10;
    assert(!g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    s0 = 0, s1 = 10, d0 = 100, d1 = 110;
    assert(!g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    s0 = 5, s1 = 5, d0 = 0, d1 = 10;
    assert(!g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    /* extreme guest coordinates do not overflow */
    s0 = INT32_MIN, s1 = INT32_MAX, d0 = INT32_MIN, d1 = INT32_MAX;
    assert(g2_clip_axis(&s0, &s1, 64, &d0, &d1, 64));
    assert(s0 == 0 && s1 == 64 && d0 == 0 && d1 == 64);
}

int main(void) {
    pack();
    clip();
    puts("gles2 layout passed");
    return 0;
}
