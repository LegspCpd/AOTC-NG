/* SPDX-License-Identifier: GPL-3.0-or-later
   Copyright 2026 the ScarletNX contributors */
#ifndef SNX_ANDROID_GLES2_CLIP_H
#define SNX_ANDROID_GLES2_CLIP_H
/* One axis of a blit clipped to the images it reads and writes: the source interval [s0, s1] maps onto the
   destination interval [d0, d1], either way round (a reversed interval mirrors the axis). The result is the largest
   part of the blit inside [0, ss] and [0, ds] that keeps the mapping; false when nothing of it is inside. */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

static inline bool g2_clip_axis(int* s0, int* s1, int ss, int* d0, int* d1, int ds) {
    int64_t a = *s0, b = *s1, c = *d0, e = *d1;
    bool srev = a > b, drev = c > e;
    if (srev) {
        int64_t t = a;
        a = b, b = t;
    }
    if (drev) {
        int64_t t = c;
        c = e, e = t;
    }
    if (a >= b || c >= e) return false;
    int64_t ca = a > 0 ? a : 0, cb = b < ss ? b : ss;
    int64_t cc = c > 0 ? c : 0, ce = e < ds ? e : ds;
    if (ca >= cb || cc >= ce) return false;
    double scale = (double)(e - c) / (double)(b - a);
    double lo, hi;
    if (srev == drev) { /* a maps to c, b maps to e */
        lo = (double)a + (double)(cc - c) / scale;
        hi = (double)a + (double)(ce - c) / scale;
    } else { /* a maps to e, b maps to c */
        lo = (double)a + (double)(e - ce) / scale;
        hi = (double)a + (double)(e - cc) / scale;
    }
    if (lo < (double)ca) lo = (double)ca;
    if (hi > (double)cb) hi = (double)cb;
    if (lo >= hi) return false;
    int64_t ia = (int64_t)ceil(lo - 1e-9), ib = (int64_t)floor(hi + 1e-9);
    if (ia < ca) ia = ca;
    if (ib > cb) ib = cb;
    if (ia >= ib) return false;
    double da = srev == drev ? (double)c + (double)(ia - a) * scale : (double)e - (double)(ia - a) * scale;
    double db = srev == drev ? (double)c + (double)(ib - a) * scale : (double)e - (double)(ib - a) * scale;
    int64_t ic = (int64_t)floor(da + 0.5), ie = (int64_t)floor(db + 0.5);
    if (ic > ie) {
        int64_t t = ic;
        ic = ie, ie = t;
    }
    if (ic < cc) ic = cc;
    if (ie > ce) ie = ce;
    if (ic >= ie) return false;
    *s0 = (int)(srev ? ib : ia), *s1 = (int)(srev ? ia : ib);
    *d0 = (int)(drev ? ie : ic), *d1 = (int)(drev ? ic : ie);
    return true;
}

#endif
