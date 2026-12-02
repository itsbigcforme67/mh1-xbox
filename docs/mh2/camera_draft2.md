# MH Dos (MH2): camera drafts, part 2 (2 Dec 2026)

- **What this is:** the gaps of docs/mh2/camera_draft.md ("2.11 Not read, and needed" and its "not drafted" notes), read
  from the asm and drafted. Same layout, same macros, same struct names (CAMW, CAMS, CAMD_STD, CAMD_AIM, CAMD_STG,
  CAMD_DEMO, CAMQUAKE as in section 1.3 of that file). Read that file first.
- **Read only.** Nothing was built, compiled or run. No draft here has been through a compiler. Nothing is byte-checked.
- **Source:** our split asm of MH2 JP 1.04 (asm/mh2/sub_main/text: files sub_main_31A2E0, 31D9A0, 31FEF4, 322AD8, 32898C;
  asm/mh2/main/text/main_193F44; the sub_main data files for Demo_cam_tbl and three jump tables),
  objdump of build/mh2/sub_main.elf for the three carried functions that are no longer in the asm, config/mh2/*,
  docs/survey/mh2_map.csv (names only), include/cam.h, include/hit3.h, include/hit.h, src/main/cam/, src/main/hit/f_sphr.c.
  The community repo was not opened.
- **Marks:**
  - **[V]** verified from the asm by me in this pass (I read the function's loads, stores, branches and calls).
  - **[D]** taken from camera_draft.md or the 4 Nov note; not re-read.
  - **[G]** guessed.
- **Names:** ours where the thing is the same. New functions keep the split's label `sub_main_func_00XXXXXX`.
- **Draft C:** written by me from MH2's asm. A reading aid that should behave the same; not a matching attempt. Where a
  float argument sits among the others in a prototype is a guess (the PS2 ABI passes floats in f12, f13 wherever they stand);
  the pointer order is as read.

## 0. Corrections to camera_draft.md found on the way

1. **[V]** `sub_main_func_00330570` returns 0 or 1 (it is `hit_poly_num != 0`), and it writes `out` **only on a hit**. The
   draft's guess was right. Its mask argument is used as 16 bits.
2. **[V]** The sweep is **not** symmetric: the first point (`from`) must be inside the wall field or the function returns 0
   at once; the second point (`to`) is first clipped into the field. See 1.2.
3. **[V]** cam_sub_stg has **lost** the two "ease the angle back" branches of G (the `else if (d->vx != 0)` and
   `else if (d->vy != 0)` parts). vx and vy are still written but nothing reads them in this function. See 2.
4. **[V]** k_HitEmCamera skips more hit bodies than G: five flag tests on four bytes of the body entry. See 4.1.
5. **[V]** `CameraWork_mh2_005D7FE4` is a wrong pairing. See 7.
6. **[V]** The demo block (CAMD_DEMO in the draft) has more fields than the 4 Nov note saw. New layout in 5.1; use it in
   place of the draft's `x54b[0x28]`, `x7C[4]`, `loop`, `x84`.
7. **[V]** point_camera: a word of Demo_cam_tbl is either a script pointer (camera numbers 0..0x43) or a small id
   (camera numbers 0x44..0x8B) that main 0x194630 looks up in 16 loaded slots. The quest-clear cameras 0x86, 0x87, 0x8A
   are loaded ones; camera 7 is built in. See 5.2.
8. **[V]** cmd_set_pos is not "same" as G: its modes 4 and 5 are swapped. cam_sub_demo is not "same" either: a new
   request sets move = 1, pos_mode = 4, tar_mode = 4. See 5.4.

## 1. The swept-sphere wall test: sub_main 0x330570 (1620 bytes) and its helpers

### 1.1 Answer to "does G have it under another name"

**No. [V] for MH2's side, [G] for "nowhere in G".**
- It is built like G's `GetWallHitBit2` (src/main/hit/f_sphr.c): same HSWEEP on the stack, same walk over the wall grid
  cells around a point, same "seen" list and `hit_wall` list, same table of four cell offsets (0x41D1F0; the data map's
  `lit_180_002E85D0`, i.e. the `ofs[8]` initialiser of f_sphr.c). **[V]**
- But the per-polygon test is a new function (0x3301F0) that finds **where the sphere first touches** the polygon and
  **stops there**, and there is no `PushAdjust3` at the end. G's GetWallHitBit2 collects the polygons the sphere overlaps at
  the end point and pushes the sphere out; G's GetWallHitLine has no radius. Neither does what this one does. **[V]**
- MH2 still has GetWallHitBit2 itself (0x329CC0) and GetWallHitLine (0x32E9D0) beside it. **[D]** (mh2_map.csv)
- docs/survey/mh2_map.csv marks 0x330570, 0x3301F0, 0x32A790, 0x32A2F0, 0x32A340, 0x32B080, 0x32B2C0 all "mh2-only".
  I checked the function list of our f_sphr.c: nothing there has this shape. I did not search G's asm. **[G]**

### 1.2 What it does, exactly

`s32 sub_main_func_00330570(f32 r, f32 *from, f32 *to, f32 *out, s32 mask)` **[V]**

- Arguments: a0 = `from`, a1 = `to`, a2 = `out`, a3 = `mask`, f12 = `r`.
- Returns 0 when `from` is outside the wall field (x or z under 8, or over the field size minus 8).
- `to` is clipped to that same box along the line from `from` (helper 0x32A790).
- If the byte at **0x6ADEBA** is not 0, bit 0x4000 is added to the mask. **[G]** that byte is game_w's gate_open: G's
  k_HitWallCamera and HitWallPlayer add the same bit under `game_w.gate_open`. Polygons whose `h2 & mask` is not 0 are skipped.
- hit_poly_num (0x5B1FE8) = 0. HSWEEP: p0 = clipped `to`, p1 = `from`, r, len = 3-D distance, w20 = w22 = 0.
- Grid: n = (int)((XZ distance + 2 r) / smaller cell size) + 2 cells each way, centred on `from` (for n == 2 the four cells
  around `from`, chosen by BlockPlaceCgeck(from)). Same as G's GetWallHitBit2 except that G uses the 3-D distance.
- For each polygon not masked, not in the last 10 seen (a ring, G keeps 20), not already in `hit_wall`:
  if 0x3301F0 finds a first touch, **`out` is the sphere centre at that touch, and p0 becomes that point** (so later
  polygons are tested against the shortened sweep), and the polygon goes into hit_wall (0x5B23D0).
- Returns `hit_poly_num != 0`. `out` is untouched when it returns 0.
- So after a hit, `out` is the centre of the sphere at the nearest touch found, **as far as the cell order allows**: a
  later polygon can only pull the point nearer, never push it back. **[V]**

The ten call sites of cam_sub_std pass (28.0, wanted target, wanted eye, out, 0x8009), once 33.0 **[D]**. Slot 1 passes
(28.0, hunter target, eye, out, 0x8009) **[V]** (3.).

### 1.3 Draft C (goes into f_sphr.c's MH2 part, or a new src/main/hit/f_sweep_mh2_nm.c)

Uses HSWEEP, HPOLY, DIORAMA, hit_poly_num, hit_wall of include/hit3.h. `GetWallTblAdrs` is 0x32AAB0 on MH2 **[V]** (same
formula: cell list at wtbl[iz + ix * wnz]).

```c
#ifdef VERSION_MH2
extern f32 lit_180_002E85D0[8];     /* 0x41D1F0: -1,-1, 0,-1, -1,0, 0,0 (the values are [D] from f_sphr.c's ofs[8]) */
extern u8 D_006ADEBA;               /* [G] game_w.gate_open */

/* 0x32A790: clip `p` to the wall field along the line from `q`. -1: q is outside. 0: p copied. 1: p was clipped. */
s32 sub_main_func_0032A790(f32 *out, f32 *p, f32 *q) {
    f32 t[3], v[3];
    f32 maxx, maxz;
    s32 r = 0;

    if (q[0] < 8.0f || q[2] < 8.0f) return -1;
    maxx = (f32)(u32)(diorama_w.wnx * diorama_w.wcsx) - 8.0f;      /* 0x5DA004 * 0x5D9FF8 */
    if (!(q[0] <= maxx)) return -1;
    maxz = (f32)(u32)(diorama_w.wnz * diorama_w.wcsz) - 8.0f;      /* 0x5DA000 * 0x5D9FFC */
    if (!(q[2] <= maxz)) return -1;
    flvecCopy(t, p);
    if (t[0] < 8.0f) {
        SubVector(v, t, q);
        ScaleVector(v, v, (8.0f - q[0]) / v[0]);
        AddVector(t, v, q);
        t[0] = 8.0f;
        r = 1;
    }
    if (!(t[0] <= maxx)) {
        SubVector(v, t, q);
        ScaleVector(v, v, (maxx - q[0]) / v[0]);
        AddVector(t, v, q);
        t[0] = maxx;
        r = 1;
    }
    if (t[2] < 8.0f) {
        SubVector(v, t, q);
        ScaleVector(v, v, (8.0f - q[2]) / v[2]);
        AddVector(t, v, q);
        t[2] = 8.0f;
        r = 1;
    }
    if (!(t[2] <= maxz)) {
        SubVector(v, t, q);
        ScaleVector(v, v, (maxz - q[2]) / v[2]);
        AddVector(t, v, q);
        t[2] = maxz;
        r = 1;
    }
    flvecCopy(out, t);
    return r;
}

/* 0x32A2F0 / 0x32A340: is pl in the list */
s32 sub_main_func_0032A2F0(HPOLY *pl, HPOLY **list, u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        if (pl == list[i]) return 1;
    }
    return 0;
}
s32 sub_main_func_0032A340(HPOLY *pl, u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        if (pl == hit_wall[i]) return 1;
    }
    return 0;
}

/* 0x32B080: sphere moving p1 -> p0 against the edge e[0]..e[1]. 1 and the centre at the touch in out. */
s32 sub_main_func_0032B080(HSWEEP *sw, f32 *e, f32 *out) {
    f32 dir[3], a[3], b[3], mp[3], wp[3];
    f32 A, B, C, D, inv, s, t, t1, d;

    SubVector(dir, e + 3, e);
    flvecNormalize(dir);
    SubVector(a, sw->p0, sw->p1);                   /* the move */
    ScaleVector(b, dir, flvecInnerProduct(a, dir));
    SubVector(mp, b, a);                            /* its part across the edge (sign turned) */
    A = flvecInnerProduct(mp, mp);
    SubVector(a, sw->p1, e);
    ScaleVector(b, dir, flvecInnerProduct(a, dir));
    SubVector(wp, b, a);
    C = flvecInnerProduct(wp, wp);
    B = flvecInnerProduct(mp, wp);
    if (A == 0.0f) return 0;
    D = B * B - A * (C - sw->r * sw->r);
    if (D < 0.0f) return 0;
    inv = 1.0f / A;
    s = flSqrt(D);
    t1 = inv * (-B + s);
    t = inv * (-B - s);
    if (!(t <= t1)) t = t1;
    if (!(t < 1.0f)) return 0;
    ScaleVector(a, sw->p0, t);
    ScaleVector(b, sw->p1, 1.0f - t);
    AddVector(out, a, b);
    SubVector(a, out, e);
    d = flvecInnerProduct(a, dir);
    if (d < 0.0f) return 0;
    SubVector(b, e + 3, e);
    if (d <= flvecCalcLength(b)) return 1;
    return 0;
}

/* 0x32B2C0: the same against the three corners v[0..2]; the earliest touch wins */
s32 sub_main_func_0032B2C0(HSWEEP *sw, f32 *v, f32 *out) {
    f32 m[3], w[3], a[3], b[3];
    f32 best = 10.0f;
    f32 A, B, C, D, inv, s, t, t1;
    u32 i;

    for (i = 0; i < 3; i++, v += 3) {
        SubVector(m, sw->p0, sw->p1);
        A = flvecInnerProduct(m, m);
        SubVector(w, sw->p1, v);
        C = flvecInnerProduct(w, w);
        B = flvecInnerProduct(m, w);
        D = B * B - A * (C - sw->r * sw->r);
        if (D < 0.0f) continue;
        inv = 1.0f / A;
        s = flSqrt(D);
        t1 = inv * (-B + s);
        t = inv * (-B - s);
        if (!(t <= t1)) t = t1;
        if (!(best <= t)) best = t;
    }
    if (!(best < 1.0f)) return 0;
    ScaleVector(a, sw->p0, best);
    ScaleVector(b, sw->p1, 1.0f - best);
    AddVector(out, a, b);
    return 1;
}

/* 0x3301F0: first touch of the sphere with one polygon: face, then the three edges, then the three corners */
s32 sub_main_func_003301F0(HSWEEP *sw, HPOLY *pl, f32 *out) {
    HSWEEP s;                   /* only p0, p1, r are filled */
    f32 c[3], q[3], e[6], hit[3], m[3];
    f32 k, t;

    SubVector(c, sw->p1, pl->v[0]);
    if (flvecInnerProduct(c, pl->n) < 0.0f) return 0;       /* the start is behind the face */
    flvecCopy(s.p0, sw->p0);
    flvecCopy(s.p1, sw->p1);
    s.r = sw->r;
    SubVector(m, s.p0, s.p1);
    if (m[0] == 0.0f && m[1] == 0.0f && m[2] == 0.0f) {
        AddVector(s.p1, s.p0, pl->n);                       /* no move: pretend it came down the normal */
        SubVector(m, s.p0, s.p1);
        k = -1.0f;
    } else {
        k = flvecInnerProduct(m, pl->n);
        if (!(k <= 0.0f)) return 0;                         /* moving away */
    }
    if (k == 0.0f) return 0;
    SubVector(c, pl->v[0], s.p1);
    t = (flvecInnerProduct(c, pl->n) + s.r) / k;
    if (!(t < 1.0f)) return 0;
    if (t < 0.0f) return 0;
    cpInterVector(c, s.p0, s.p1, t);                        /* centre when the sphere touches the plane */
    ScaleVector(q, pl->n, s.r);
    SubVector(q, c, q);                                     /* the touch point on the plane */
    if (NormalClipFace(q, pl->v[0], pl->n)) {
        flvecCopy(out, c);
        hit_poly_num++;
        return 1;
    }
    if (sub_main_func_0032B080(&s, pl->v[0], hit) == 1) {   /* edge v0 v1 */
        flvecCopy(out, hit);
        hit_poly_num++;
        return 1;
    }
    if (sub_main_func_0032B080(&s, pl->v[1], hit) == 1) {   /* edge v1 v2 */
        flvecCopy(out, hit);
        hit_poly_num++;
        return 1;
    }
    flvecCopy(e, pl->v[2]);
    flvecCopy(e + 3, pl->v[0]);
    if (sub_main_func_0032B080(&s, e, hit) == 1) {          /* edge v2 v0 */
        flvecCopy(out, hit);
        hit_poly_num++;
        return 1;
    }
    if (sub_main_func_0032B2C0(&s, pl->v[0], c) == 1) {
        flvecCopy(out, c);
        hit_poly_num++;
        return 1;
    }
    return 0;
}

/* 0x330570 */
s32 sub_main_func_00330570(f32 r, f32 *from, f32 *to, f32 *out, s32 mask) {
    HSWEEP sw;
    HPOLY *seen[10];
    HPOLY **cell, **hw;
    HPOLY *pl;
    f32 c[3];
    f32 dxz;
    s32 n, i, j, quad, nseen, nwall;

    if (sub_main_func_0032A790(c, to, from) < 0) return 0;
    if (D_006ADEBA != 0) mask = (mask | 0x4000) & 0xFFFF;
    hit_poly_num = 0;
    flvecCopy(sw.p0, c);                /* the asm copies 8 + 4 bytes by hand */
    flvecCopy(sw.p1, from);
    nseen = 0;
    nwall = 0;
    sw.r = r;
    sw.w20 = 0;
    sw.w22 = 0;
    sw.len = flvecCalcDistance(sw.p0, sw.p1);
    dxz = CalcDistanceXZ(sw.p0, sw.p1);
    if (diorama_w.wcsz < diorama_w.wcsx) {
        n = (s32)((dxz + 2.0f * r) / (f32)(u32)diorama_w.wcsz) + 2;
    } else {
        n = (s32)((dxz + 2.0f * r) / (f32)(u32)diorama_w.wcsx) + 2;
    }
    if (n == 2) quad = BlockPlaceCgeck(from);
    hw = hit_wall;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            c[0] = from[0];
            c[1] = from[1];
            c[2] = from[2];
            if (n == 2) {
                c[0] += (f32)(u32)diorama_w.wcsx * lit_180_002E85D0[quad * 2];
                c[2] += (f32)(u32)diorama_w.wcsz * lit_180_002E85D0[quad * 2 + 1];
            } else {
                c[0] -= (f32)(n / 2) * (f32)(u32)diorama_w.wcsx;
                c[2] -= (f32)(n / 2) * (f32)(u32)diorama_w.wcsz;
            }
            c[0] += (f32)(u32)(diorama_w.wcsx * i);
            c[2] += (f32)(u32)(diorama_w.wcsz * j);
            if (WallFieldInCheck(c) != 1) continue;
            for (cell = (HPOLY **)GetWallTblAdrs(c); (s32)*cell != -1; cell++) {
                pl = *cell;
                if (pl->h2 & (mask & 0xFFFF)) continue;
                if (nseen != 0 && sub_main_func_0032A2F0(pl, seen, nseen) == 1) continue;
                if (nwall != 0 && sub_main_func_0032A340(pl, nwall) == 1) continue;
                if (sub_main_func_003301F0(&sw, pl, out) != 0) {
                    flvecCopy(sw.p0, out);          /* the sweep now ends at the touch */
                    nwall++;
                    *hw++ = pl;
                }
                seen[nseen++] = pl;
                if (nseen >= 10) nseen = 0;
            }
        }
    }
    return hit_poly_num != 0;
}
#endif
```

Marks for 1.3:
- **[V]** every branch, every call and its pointer arguments, all constants (8, 10, 2, -1, 1), the ring of 10, that sw.len is
  not updated after a touch, that the grid uses the XZ distance.
- **[V]** `n / 2` is a signed divide (the asm has the round-toward-zero form). `quad` is not set when n is not 2, as in G.
- **[G]** `SubVector(out, a, b)` = a - b, `ScaleVector(out, in, k)`, `AddVector(out, a, b)`: argument roles are by our G C's
  use of the same names. `cpInterVector(out, a, b, t)` = a t + b (1 - t) is our cp02.c. **[D]**
- **[G]** The (u32) casts stand for the unsigned-to-float sequences in the asm.
- **[G]** hit_wall has room for the touches: nothing in the function limits nwall (G limits through hit_poly_num >= 19 in
  the per-polygon test; this one does not). hit_poly_num is a signed byte.
- Not a problem for the port but worth knowing: in 0x32B2C0, `A` is 0 when the sphere does not move; the asm divides
  anyway. 0x3301F0 never gets there with a zero move (it fakes one).

## 2. The stage camera: cam_sub_stg 0x31C800 (1848 bytes), whole

Against G's cam_sub_stg (src/main/cam/cam_nm.c), all **[V]**:
- Runs only when cam_no == 2. Otherwise act = 0 and the mode is cleared as a halfword (0x78, 0x79), then return.
- Area type 0: mode cleared the same way, cam_no = 0, return (G clears the mode word).
- Its work is the fixed block CameraWork + 0x470 (CAMD_STG); eye_f, tar_f, roll_f, fov_f, cnt, rate, step are the slot head's.
- **Mode 0 (first frame) now also sets the roll and the base fov**, and falls into the fov line at the end. G's mode 0
  left both alone. For a rail area mode 0 calls GetRailTarget and GetRailCamPos **twice** (once before the zoom / roll
  calls, once after); the result is the same, it only costs time.
- **The angle follow lost its ease-back.** G: when the wanted angle is inside the window, a left-over speed (vx, vy) is
  still added and decays. MH2: inside the window nothing happens. Outside it, the angle is put on the window's edge and vx /
  vy are written exactly as G writes them, but no code in this function reads them afterwards.
- The area-change blend start is the shared helper 0x320A10 and the weight is 0x320AB0 (ease in / ease out). G: inline,
  linear.
- Constants as G: 52.15189 and 521.5189 (times fov) for the pitch window, 651.8986 x 1.4285715 (times fov) for the yaw
  window, 0.000095873799 (angle unit to radians).
- A mode other than 0 or 1 would run the tail with the base fov not set. The mode is only ever 0 or 1.

```c
extern CAMSPL SplineRvalue[];       /* 0x5AF120, 0x30 bytes each ([V] address and stride; the name is G's by role [G]) */

void cam_sub_stg(CAMW *cw, CAMS *cs) {
    CAMSPL *spl = SplineRvalue;
    CAMAREA *area;
    CAMD_STG *d;
    PLW *pl;
    f32 v[3];
    f32 base, t;
    s16 tx, ty, lim, spd, df;

    cs->act = 0;
    if (cw->cam_no != 2) {
        cs->mode.h = 0;
        return;
    }
    area = cw->area;
    if (area->type == 0) {
        cs->mode.h = 0;
        cw->cam_no = 0;
        return;
    }
    pl = cw->pl;
    d = &cw->stg;
    switch (cs->mode.b) {
    case 0:
        cs->mode.b++;
        cs->act = 1;
        cs->step.b = 0;
        switch (area->type) {
        case 1:
            flvecCopy(d->eye, area->u.fix.pos);
            GetPanTarget(cw, d->tar, area);
            base = area->u.fix.fov;
            d->roll = area->u.fix.roll;
            break;
        case 3:
            AddVector(d->eye, pl->pos, area->u.fix.pos);
            GetPanTarget(cw, d->tar, area);
            base = area->u.fix.fov;
            d->roll = area->u.fix.roll;
            break;
        case 2:
            CamRailMove(cw, spl, pl->pos, 0);
            CamRailPoint(v, (f32 *)&spl[cw->rail_no], cw->rail_t);
            GetRailTarget(cw, d->tar, area, v);
            GetRailCamPos(d->eye, cw, area, spl);
            base = ZoomBaseAngleRail(cw->rail_u, &area->u, cw->rail_no);
            d->roll = RollAngleRail(cw->rail_u, &area->u, cw->rail_no);
            GetRailTarget(cw, d->tar, area, v);
            GetRailCamPos(d->eye, cw, area, spl);
            break;
        }
        SubVector(cs->vec, d->tar, d->eye);
        d->ay = AarcTan2(cs->vec[0], cs->vec[2]);
        d->ax = AarcTan2(-cs->vec[1], CalcDistanceXZ(d->tar, d->eye));
        d->vy = 0;
        d->vx = 0;
        break;
    case 1:
        cs->act = 1;
        switch (area->type) {
        case 1:
            flvecCopy(d->eye, area->u.fix.pos);
            GetPanTarget(cw, d->tar, area);
            base = area->u.fix.fov;
            d->roll = area->u.fix.roll;
            break;
        case 3:
            AddVector(d->eye, pl->pos, area->u.fix.pos);
            GetPanTarget(cw, d->tar, area);
            base = area->u.fix.fov;
            d->roll = area->u.fix.roll;
            break;
        case 2:
            if (cw->area_chg == 0) {
                CamRailMove(cw, spl, pl->pos, 1);
            } else {
                CamRailMove(cw, spl, pl->pos, 0);
            }
            CamRailPoint(v, (f32 *)&spl[cw->rail_no], cw->rail_t);
            base = ZoomBaseAngleRail(cw->rail_u, &area->u, cw->rail_no);
            d->roll = RollAngleRail(cw->rail_u, &area->u, cw->rail_no);
            GetRailTarget(cw, d->tar, area, v);
            GetRailCamPos(d->eye, cw, area, spl);
            break;
        }
        SubVector(cs->vec, d->tar, d->eye);
        if (cw->area_chg != 0) {
            d->ay = AarcTan2(cs->vec[0], cs->vec[2]);
            d->ax = AarcTan2(-cs->vec[1], CalcDistanceXZ(d->tar, d->eye));
            d->vy = 0;
            d->vx = 0;
        } else {
            ty = AarcTan2(cs->vec[0], cs->vec[2]);
            tx = AarcTan2(-cs->vec[1], CalcDistanceXZ(d->tar, d->eye));
            spd = 52.15189f * d->fov;
            lim = 521.5189f * d->fov;
            df = tx - d->ax;
            if (lim < df) {
                d->ax = tx - lim;
                d->vx = spd;
            } else if (df < -lim) {
                d->ax = tx + lim;
                d->vx = -spd / 2;
            }
            lim = 1.4285715f * (651.8986f * d->fov);
            df = ty - d->ay;
            if (lim < df) {
                d->vy = d->ay;
                d->ay = ty - lim;
                d->vy = d->ay - d->vy;
                d->vy = d->vy - (s16)(d->vy >> 2);
            } else if (df < -lim) {
                d->vy = d->ay;
                d->ay = ty + lim;
                d->vy = d->ay - d->vy;
                d->vy = d->vy - (s16)(d->vy >> 2);
            }
        }
        v[0] = 0;
        v[1] = 0;
        v[2] = flvecCalcLength(cs->vec);
        flvecRotX(v, 0.000095873799f * d->ax);
        flvecRotY(v, 0.000095873799f * d->ay);
        AddVector(d->tar, d->eye, v);
        break;
    }
    d->fov = base * ZoomRateCalc(flvecCalcDistance(d->tar, d->eye), area);
    sub_main_func_00320A10(cw, cs, area);
    switch (cs->step.b) {
    case 0:
        flvecCopy(cs->eye, d->eye);
        flvecCopy(cs->tar, d->tar);
        cs->roll = d->roll;
        cs->fov = d->fov;
        return;
    case 1:
        flvecCopy(cs->eye_f, cw->eye);
        flvecCopy(cs->tar_f, cw->tar);
        cs->roll_f = cw->roll;
        cs->fov_f = cw->fov;
        cs->step.b++;
        /* fall through */
    case 2:
        t = sub_main_func_00320AB0(cs);
        cpInterVector(cs->eye, cs->eye_f, d->eye, t);
        cpInterVector(cs->tar, cs->tar_f, d->tar, t);
        cs->roll = cs->roll_f * t + d->roll * (1.0f - t);
        cs->fov = cs->fov_f * t + d->fov * (1.0f - t);
        return;
    }
}
```

- **[V]** every branch and call; the offsets 0x470 + 0x00 eye, 0x0C tar, 0x18 roll, 0x1C fov, 0x20 vx, 0x22 vy, 0x28 ax,
  0x2A ay; the head's 0x24 vec, 0x30 eye_f, 0x3C tar_f, 0x60 roll, 0x64 fov, 0x68 roll_f, 0x6C fov_f, 0x7A step.
- **[V]** area + 0x50 is read as the base fov and area + 0x54 as the roll (G's `u.fix.fov`, `u.fix.roll`); the rail
  helpers get area + 0x20. That `&area->u` is that address holds if CAMAREA is unchanged, which the draft assumed. **[D]**
- **[G]** `cs->mode.h` needs the halfword member the draft's CAMS has (`union { s32 w; u16 h; u8 b; } mode`).
- **[G]** Argument order of the float in ZoomRateCalc, ZoomBaseAngleRail, RollAngleRail, CamRailPoint: written as G's C
  calls them; the asm only shows a0 / a1 and f12.
- **[G]** The s16 locals: the asm sign-extends tx, ty, lim, spd, df from 16 bits, as G's C does with s16.
- cam_init_sub_stg (0x31C7E0) was not re-read. **[D]** "same".

## 3. Slot 1: init 0x31C260, move 0x31C270 (1392 bytes)

No G twin. **[V]** unless marked.
- The init is empty (a bare return).
- The move runs only while slot 0 is acting (`sl[0].act`, CameraWork + 0xF1). It starts when std's request byte x78
  (std block + 0x78) is set and stops (act 0, mode halfword 0) as soon as that byte is clear.
- While it runs it sets **cam_no = 1** and clears x5FC (so the "camera close to the hunter" fade of section 6 does not
  run), every frame.
- Start: remembers slot 0's eye (aim + 0x18; nothing in this function reads it back), pitch = (signed byte at PLW 0x821
  + 100) x 34 - 0xB00, yaw offset 0, yaw goal +0x800, and a 9-frame blend (step 1, cnt 9, rate 1 / 9). Note cnt is 9 here,
  not frames - 1 as the shared start helper 0x320B70 would set.
- Each later frame: pitch eases 1/4 toward the same formula.
- Yaw offset: u = (hunter's facing + 0x8000) - (std's camera yaw + offset), as 16 bits. 0x101..0x77FF: goal -0x800.
  0x8801..0xFEFF: goal +0x800. Otherwise the goal stays. The offset then eases toward the goal by 6/64 of the gap a frame
  (and no more once it is at or past the goal).
- Offsets: eye offset 0x41CDD0 (three floats) and far-target offset 0x41CDE0 (three floats), height 170. During the blend
  they come from std's values: eye offset (0, 0, cnfe->z), far-target offset (0, 0, 0), height cnfe->tar_y. The weight is
  0x320AB0's.
- Eye = (hunter + height) + eye offset turned by (pitch, std yaw + offset). Then the swept-sphere test (28.0, mask
  0x8009) from the hunter point to the eye: on a hit the eye is the touch point. Then the eye is lifted to at least
  (ground under it, 0x31C0E0) + cnfe->gnd.
- Target: the far-target offset turned by (pitch, std yaw) **without** the yaw offset gives a far point q. The target is
  where the line from the eye through q crosses the upright plane through the hunter point whose normal is that offset's
  XZ direction. The asm divides without a zero test.
- roll and fov are std's (std block 0x4C and 0x44).
- **[G]** What it is for: the 4 Nov note guessed an aiming camera. PLW 0x821 is read as a signed byte here; what the
  player code puts there was not looked up. The values at 0x41CDD0 / 0x41CDE0 were not read in this pass (the 4 Nov
  note: 320 behind, 1000 ahead, **[D]**).

```c
extern f32 D_0041CDD0[3];       /* slot 1 eye offset */
extern f32 D_0041CDE0[3];       /* slot 1 far-target offset */

void sub_main_func_0031C260(CAMW *cw, CAMS *cs) {
}

void sub_main_func_0031C270(CAMW *cw, CAMS *cs) {
    CAMD_STD *d;
    CAMD_AIM *a;
    PLW *pl;
    FLMAT m;
    s32 ang[3];
    f32 eo[3], to[3], o[3], tp[3], hit[3], p[3], q[3];
    f32 h, t, g, k, tx, tz, ox, oz, dx, dy, dz;
    u32 u;

    if (cw->sl[0].act == 0) {
        cs->act = 0;
        cs->mode.h = 0;
        return;
    }
    pl = cw->pl;
    d = &cw->std;
    a = &cw->aim;
    switch (cs->mode.b) {
    case 0:
        if (d->x78 == 0) {
            cs->act = 0;
            cs->mode.h = 0;
            return;
        }
        flvecCopy(a->eye0, cw->sl[0].eye);
        a->pitch = ((s8)PLB(pl, 0x821) + 100) * 34 - 0xB00;
        a->yaw_d = 0x800;
        a->yaw = 0;
        cs->mode.b++;
        cs->step.b = 1;
        cs->cnt = 9;
        cs->rate = 1.0f / (f32)cs->cnt;
        break;
    case 1:
        a->pitch += (s16)((s16)(((s8)PLB(pl, 0x821) + 100) * 34 - 0xB00 - a->pitch) >> 2);
        if (d->x78 == 0) {
            cs->act = 0;
            cs->mode.h = 0;
            return;
        }
        break;
    }
    cs->act = 1;
    cw->cam_no = 1;
    cw->x5FC = 0;
    u = ((pl->ang[1] ^ 0x8000) - (d->ang2 + a->yaw)) & 0xFFFF;
    if (u > 0x100 && u < 0x7800) {
        a->yaw_d = -0x800;
    } else if (u > 0x8800 && u < 0xFF00) {
        a->yaw_d = 0x800;
    }
    if (a->yaw_d < 0) {
        if (a->yaw >= -0x7FF) {
            a->yaw += (s16)(((s16)(-0x800 - a->yaw) * 6) >> 6);
        }
    } else {
        if (a->yaw < 0x800) {
            a->yaw += (s16)(((s16)(0x800 - a->yaw) * 6) >> 6);
        }
    }
    switch (cs->step.b) {
    case 0:
        flvecCopy(eo, D_0041CDD0);
        flvecCopy(to, D_0041CDE0);
        h = 170.0f;
        break;
    case 1:
        cs->step.b++;
        /* fall through */
    case 2:
        t = sub_main_func_00320AB0(cs);
        eo[0] = 0;
        eo[1] = 0;
        eo[2] = d->cnfe->z;
        cpInterVector(eo, eo, D_0041CDD0, t);
        to[0] = 0;
        to[1] = 0;
        to[2] = 0;
        cpInterVector(to, to, D_0041CDE0, t);
        h = d->cnfe->tar_y * t + 170.0f * (1.0f - t);
        break;
    }
    tp[0] = a->tar[0] = pl->pos[0];
    tp[1] = a->tar[1] = pl->pos[1] + h;
    tp[2] = a->tar[2] = pl->pos[2];
    ang[0] = a->pitch;
    ang[1] = d->ang2 + a->yaw;
    ang[2] = 0;
    cpRotMatrix(ang, (f32 *)&m);
    flvecApplyMat33(o, eo, (f32 *)&m);
    AddVector(a->eye, a->tar, o);
    if (sub_main_func_00330570(28.0f, tp, a->eye, hit, 0x8009) != 0) {
        flvecCopy(a->eye, hit);
    }
    g = sub_main_func_0031C0E0(a->eye, pl) + d->cnfe->gnd;
    if (!(g <= a->eye[1])) {
        a->eye[1] = g;
    }
    ang[1] = d->ang2;
    cpRotMatrix(ang, (f32 *)&m);
    flvecApplyMat33(o, to, (f32 *)&m);
    tx = a->tar[0];
    tz = a->tar[2];
    ox = o[0];
    oz = o[2];
    flvecCopy(p, a->eye);
    AddVector(q, a->tar, o);
    dx = q[0] - p[0];
    dy = q[1] - p[1];
    dz = q[2] - p[2];
    k = (1.0f / (dx * ox + dy * 0.0f + dz * oz)) * (ox * (tx - q[0]) + 0.0f * (0.0f - q[1]) + oz * (tz - q[2]));
    q[0] += dx * k;
    q[1] += dy * k;
    q[2] += dz * k;
    flvecCopy(a->tar, q);
    cs->roll = d->roll;
    cs->fov = d->fov;
    flvecCopy(cs->eye, a->eye);
    flvecCopy(cs->tar, a->tar);
}
```

- **[V]** offsets in the aim block: 0x00 eye, 0x0C tar, 0x18 eye0, 0x24 pitch, 0x26 yaw, 0x28 yaw_d (the draft's CAMD_AIM
  is right; its `[D]` marks can become `[V]` for these six). Nothing else of the block is touched here.
- **[V]** The `0.0f` terms are in the asm (a plane normal with y = 0 written out in full).
- **[G]** `PLB(pl, 0x821)` has no name in include/mh2_plw.h (not checked). cpRotMatrix's argument is three words (x, y, z
  angles), as the draft's cam_init_sub_std uses it. **[D]**
- **[G]** With step other than 0, 1, 2 the offsets are not set (as the asm). step is only ever 0..2.
- While slot 1 runs, cam2view shows slot 1 (cam_no 1) and std keeps running each frame. Why that works: see 8.

## 4. k_HitEmCamera 0x323160 (whole) and quake_sub 0x3201E0

### 4.1 k_HitEmCamera

Against G's k_HitEmCamera (the VERSION_MHG branch in src/main/cam/camr5_nm.c), all **[V]**:
- Returns at once when bit 0 of CameraMove's argument is set (through 0x31AA30).
- Only the first argument (the camera position) is used. The draft says the call passes two; the second is never read.
- 20 monsters, EMW stride 0x9D0. Same four tests: be_flag (0x00), byte 0x10, byte 0x01, and game_w.stage (16 bits, 0x6ADCC4)
  == the halfword at EMW 0x680.
- Body table: game_w + 0x41 (the draft's x1DC) == 0 -> pointer table at **0x8B9C40** (data map: `em_body_tbl`, in the
  game overlay), else **0x7F1950** (`em_body_tbl_lb`, in the lobby overlay), indexed by the monster's kind byte (0x02).
- One sphere only: the first entry of push01 (0x41CE40: offset x, y, z, radius), as G.
- Body entries are 0x28 bytes, ended by type -1 (a halfword). An entry is **skipped** when any of these is set:
  byte 8 bit 4 (G's only test), **byte 9 bit 2, byte 0xA bit 8, byte 0xA bit 2, byte 0xB bit 2**. Then type 0x7D goes to
  body_ptr_ck2; else hit_data_expand, and 0 = sphere (hit_sphr_sphr3), 1 = capsule (hit_cap_pk, hit_cap_sphr_m).
- The order of the tests is G's (skip flags first, then type 0x7D). Only the four extra flag bits are new.
- The push is folded with the same rule as G's PUSH_ACC macro (the asm tests the signs against 0 and against -0; for
  the result that is the same thing). Then cam += push, and cam y is kept at least 10 above the ground.

```c
extern HBODY *em_body_tbl[];        /* 0x8B9C40 (game overlay) */
extern HBODY *em_body_tbl_lb[];     /* 0x7F1950 (lobby overlay) */

void k_HitEmCamera(f32 *cam, f32 *unused) {
    HBODY *body;
    HCAP cap;
    HSPH sph;
    HPK pk;
    f32 pos[3], out[3];
    EMW *em;
    u8 *b;
    f32 px = 0.0f, py = 0.0f, pz = 0.0f;
    f32 g;
    s32 i, t;

    if (sub_main_func_0031AA30() & 1) {
        return;
    }
    em = em_work;
    for (i = 0; i < 20; i++, em++) {
        if (em->be_flag == 0 || em->x10 == 0 || em->x01 == 0 || game_w.stage != em->stg) {
            continue;
        }
        pos[0] = cam[0] + push01[0][0];
        pos[1] = cam[1] + push01[0][1];
        pos[2] = cam[2] + push01[0][2];
        if (game_w.x1DC == 0) {             /* game_w + 0x41 */
            body = em_body_tbl[em->kind];
        } else {
            body = em_body_tbl_lb[em->kind];
        }
        while (body->type != -1) {
            b = (u8 *)body;
            if ((b[8] & 4) || (b[9] & 2) || (b[0xA] & 8) || (b[0xA] & 2) || (b[0xB] & 2)) {
                body++;
                continue;
            }
            if (body->type == 0x7D) {
                body_ptr_ck2((HCHR *)em, &body);
                continue;
            }
            t = (s16)hit_data_expand(em, body, &cap, &sph);
            if (t == 0) {
                if (hit_sphr_sphr3(sph.c, pos, out, sph.r, push01[0][3]) != 0) {
                    PUSH_ACC(px, out[0]);
                    PUSH_ACC(py, out[1]);
                    PUSH_ACC(pz, out[2]);
                }
            } else if (t == 1) {
                hit_cap_pk(&cap, &pk);
                if (hit_cap_sphr_m(&pk, pos, out, push01[0][3]) != 0) {
                    PUSH_ACC(px, out[0]);
                    PUSH_ACC(py, out[1]);
                    PUSH_ACC(pz, out[2]);
                }
            }
            body++;
        }
    }
    if (px == 0.0f && py == 0.0f && pz == 0.0f) {
        return;
    }
    cam[0] += px;
    cam[1] += py;
    cam[2] += pz;
    g = 10.0f + GetGroundHit(cam);
    if (cam[1] < g) {
        cam[1] = g;
    }
}
```

- **[V]** all of the above, including the stack places (sphere at sp+0xF0 with its radius at +0xC, capsule at sp+0x100,
  packed capsule at sp+0xB0), that match G's HSPH / HCAP / HPK use.
- **[G]** `em->stg`, `em->x10`, `em->x01` as names for EMW 0x680, 0x10, 0x01 in the MH2 EMW view. PUSH_ACC is the macro
  already in camr5_nm.c. HBODY in include/hit.h has only `flag` at 8; bytes 9, 0xA, 0xB have no names (hence `b[]`).
- **[G]** What the four new flag bits mean (parts that are off, broken or hidden would fit; not looked up).
- So the draft's stand-in ("G's C with the argument dropped") was nearly right: it misses the argument-bit test (already
  noted there), the two table addresses and the four flag bits.

### 4.2 quake_sub 0x3201E0

Against G's quake_sub (camg.c), all **[V]**:
- The same shake: 90 x (time / quake_time_tbl[type & 0x7F]) degrees into a sine, size 10 for types 0 and 1, else 12; the
  sign flips with bit 1 of the time; added to lpView[1] and lpView[4] (eye y and target y).
- Without type bit 0x80: the distance from the quake's pos to the eye is compared with **D_0041C820[q->range]** (four
  floats; 2000, 3000, 4000, 5000 **[D]**). Beyond it the shake is 0. Inside it the factor is still **1 - distance x 0.0005**
  (that is 1 / 2000), so for ranges over 2000 the factor goes negative past 2000: the shake keeps a growing size with
  the sign turned, up to -1.5 at 5000. That is what the code does. **[G]** whether any caller uses range 1..3 with a far
  camera was not looked up (0x320020 is the only setter with a range argument, **[D]**).
- The sine argument is computed as (6.2831855 x a) / 360. G's C writes 2 x (3.1415927 x (a / 360)): same value up to
  rounding.

```c
extern f32 D_0041C820[4];       /* quake ranges */

void quake_sub(CAMQUAKE *q) {
    s32 t;
    f32 a, d, k;

    if (q->on == 0) {
        return;
    }
    t = q->type & 0x7F;
    a = 90.0f * ((f32)q->time / (f32)quake_time_tbl[t]);
    if (t < 2) {
        d = 10.0f;
    } else {
        d = 12.0f;
    }
    d *= flSin((6.2831855f * a) / 360.0f);
    if (q->type & 0x80) {
        k = 1.0f;
    } else {
        a = flvecCalcDistance(q->pos, lpView);
        if (!(a <= D_0041C820[q->range])) {
            k = 0.0f;
        } else {
            k = 1.0f - 0.0005f * a;
        }
    }
    d *= k;
    if ((q->time >> 1) & 1) {
        d = -d;
    }
    lpView[1] += d;
    lpView[4] += d;
}
```

- **[V]** CAMQUAKE: pos 0x00, on 0x0C, type 0x0D, time 0x0E (s16), range 0x10 (byte). quake_time_tbl is read as s16 by
  its name in the asm.

## 5. The demo script runner in MH2 form

Read whole: cam_init_sub_demo 0x31DF70, cam_sub_demo 0x31DFA0, point_camera 0x31E190, get_em_local 0x31E340, cmd_set_pos
0x31E380, cmd_set_tar 0x31E4B0, cmd_copy 0x31E5D0, get_angle 0x31E6C0, cmd_cam_move 0x31E770 (2136 bytes), point_cam_sub
0x31EFD0, and main 0x194630 / 0x194480 / 0x194390 (the script loader's side). All **[V]** unless marked.

### 5.1 The demo block, corrected (replaces CAMD_DEMO of camera_draft.md 1.3)

```c
typedef struct CAMWAVE {        /* 8 bytes: a cosine wobble */
    s16 ph;             /* 0x00 phase, an angle (0x10000 = a full turn) */
    s16 spd;            /* 0x02 added to the phase each frame; 0 = off */
    s16 amp;            /* 0x04 size at the start of the move */
    s16 amp_o;          /* 0x06 size at the end of the move */
} CAMWAVE;

typedef struct CAMD_DEMO {       /* CameraWork + 0x580, 0x90 */
    f32 eye[3];         /* 0x00 [V] */
    f32 eye_o[3];       /* 0x0C [V] */
    f32 tar[3];         /* 0x18 [V] */
    f32 tar_o[3];       /* 0x24 [V] */
    s8 *cmd;            /* 0x30 [V] */
    s8 *loop;           /* 0x34 [V] where the wait command jumps back to (G 0x44) */
    u8 move;            /* 0x38 [V] */
    u8 pos_mode;        /* 0x39 [V] */
    u8 tar_mode;        /* 0x3A [V] */
    u8 pos_part;        /* 0x3B [V] */
    u8 tar_part;        /* 0x3C [V] */
    u8 x4D;             /* 0x3D [V] */
    u8 no;              /* 0x3E [V] */
    s8 state;           /* 0x3F [V] */
    s32 arg;            /* 0x40 [V] the monster for get_em_local */
    f32 x54;            /* 0x44 [V] eye distance at the start of the move */
    f32 x58;            /* 0x48 [V] eye distance at the end */
    s16 ax;             /* 0x4C [V] */
    s16 ay;             /* 0x4E [V] */
    s16 ax0;            /* 0x50 [V] */
    s16 ay0;            /* 0x52 [V] */
    s16 roll;           /* 0x54 [V] angle units (x 0.000095873799 = radians) */
    s16 roll_o;         /* 0x56 [V] */
    s16 fov;            /* 0x58 [V] */
    s16 fov_o;          /* 0x5A [V] */
    CAMWAVE wv[4];      /* 0x5C [V] 0 sideways shake, 1 up / down shake, 2 roll wobble, 3 fov wobble */
    u8 rnd[4];          /* 0x7C [V] per wave: 0 = none, else the size of a random part (used by waves 2 and 3 only) */
    s8 *mark;           /* 0x80 [V] the script start, or where command 43 put it; command 42 jumps there */
    f32 ease_pow;       /* 0x84 [V] exponent of the ease curve */
    u8 ease;            /* 0x88 [V] 0 linear, 1 ease in, 2 ease out, 3 both */
    u8 _pad89[7];
} CAMD_DEMO;
```

Slot 5's head byte 0x73 (`cs->x73`): bit 0 = the followed monster is gone (set by get_em_local, cleared at the start of
each point_cam_sub call), bit 1 = the player may skip with pad 0x4000, **bit 2 = keep the eye out of walls** (set by
script command 41; G's `d->x66`). **[V]**

### 5.2 Where a script comes from

- `Demo_cam_tbl` (0x41C5E0) has **140 words** (camera numbers 0..0x8B). **[V]** (counted in the data file)
- Numbers **0..0x43** hold a pointer to a script inside the executable. Numbers **0x44..0x8B** hold a small number
  (0..0x46; 0x44..0x46 and 0x47..0x49 share 0, 1, 2; 0x8B holds 0) instead of a pointer. **[V]**
- point_camera: if the table word is below 0x80, the script pointer is `func_00194630(camera number)` (main 0x194630).
  That function takes the low byte of the table word as an id, looks it up in 16 id bytes at main 0x26F3E0, and returns
  the matching word of 16 at 0x26F430, or **0 when the id is not loaded**. point_camera does not test for 0. **[V]**
- The slots are filled by main 0x194480(camera number, where): nothing to do for a pointer entry; else, if not yet
  loaded and fewer than 16 are, it reads the file whose number is the id from the archive that main 0x194390 opened
  (through the ADX file calls, partition 6) into a buffer (0x5FE840, or 0x8B4D00 when `where` is 1; each next file after
  the last, sizes rounded up to 64), and records id, size (0x26F3F0) and pointer. Count at 0x26F3D0. main 0x194390 clears
  the slots (ids 0xFF). The callers of 0x194480 are in the game overlay's file game_70AED0 (many calls in a row). **[V]**
  for the mechanics; **[G]** that this is "the quest's set of demo cameras, loaded at quest load".
- So the quest-clear cameras: **7 is built in; 0x86, 0x87 and 0x8A are loaded files** (ids 0x42, 0x43, 0x46). The
  species table's values were not read.
- **For the host:** a PC `func_00194630` and loader are needed before any camera number of 0x44 or more can run, and
  point_camera (or the request) needs a guard for a 0 return, or a missing file is a NULL read. Which archive file numbers
  the ids are (the second argument 0x19F5 of the open call in 0x194390 looks like a first file number: **[G]**) was not
  worked out. Until then: let the request through only for numbers below 0x44.

### 5.3 Script commands, MH2 numbering

A command is `s8 op, s8 len (in words), then data`; the next command is len x 4 bytes on. `b2`, `b3` = the bytes at
+2, +3; `h` = the s16 at +2; `w1..w3` = the words at +4, +8, +12. All **[V]** (mapped through the jump table at 0x46CCA0).

| op | MH2 does | G op |
|---|---|---|
| 0 | move = b2 | 0 |
| 1 | pos_mode = b2, pos_part = b3 | 1 |
| 2 | cmd_set_pos into eye (b2 = 0) or eye_o (b2 = 1): the vector at d + b2 x 12 | 2, 3 |
| 3 | tar_mode = b2, tar_part = b3 | 4 |
| 4 | cmd_set_tar into tar (b2 = 0) or tar_o (b2 = 1) | 5, 6 |
| 5 | x4D = b2 | 7 |
| 6, 7, 8, 9 | ax, ax0, ay, ay0 = h | 8..11 |
| 10, 11 | x54, x58 = w1 x 0.0625 | 12, 13 |
| 12, 13, 14, 15 | roll, roll_o, fov, fov_o = h (kept as s16) | 14..17 (floats from w1) |
| 16 | cnt = cnt_max = h | 18 (from w1) |
| 17..32 | the 16 halfwords of wv[0..3] in order (ph, spd, amp, amp_o of each) = h | none |
| 33 | rnd[b2] = b3 | none |
| 34 | cmd_copy(d, b2): b2 is now a **bit mask** | 19 (an index) |
| 35 | ease = (h >> 14) & 3, ease_pow = (h & 0x3FFF) / 1024 | none |
| 36 | cnt = cnt_max = h, and loop = the next command | 18 + 20 |
| 37 | if b2: cmd_cam_move. Then count down; while frames are left: jump to loop and end this frame (return 0). When they run out: the "to" values become the "from" values (see the draft) and the script goes on | 21 (+22) |
| 38 | cmd_cam_move; if b2: jump to loop and end this frame | 22 |
| 39 | end of the script (return 1) | 23 |
| 40 | end this frame with -1 (cam_sub_demo then sets state -1 and keeps the view) | 24 |
| 41 | cs->x73 bit 2 on: eye kept out of walls from here | 25 (G form) |
| 42 | if mark is set: jump to mark | none |
| 43 | mark = the next command | none |
| 44 and up | end of the script (return 1) | default |

After every command: if x73 bit 0 is set (monster gone) return 1.

### 5.4 Draft C

Changes against G's C (camd.c, cam_nm.c), all **[V]**:
- cam_init_sub_demo also clears x73. cam_sub_demo, on a new request, sets **move = 1, pos_mode = 4, tar_mode = 4** and
  clears the four bytes at slot + 0x7A (step, the pad byte and the low half of `rate`: one unaligned word store); at the
  end of a script it clears x73.
- get_em_local, cmd_set_pos, cmd_set_tar take the slot as an extra argument (for x73). get_angle takes CameraWork.
- **cmd_set_pos modes 4 and 5 are swapped against G**: MH2's 4 = as given (no change), 5 = added to d->tar. (G: 4 adds
  d->tar, 5 as given.) cmd_set_tar is as G (4 = as given).
- cmd_cam_move: the ease curve; roll and fov from s16; the four waves; the wall rule uses mask 0x8009 (G 9) and also lifts
  the eye to 30 above the ground.

```c
extern s8 *Demo_cam_tbl[140];       /* 0x41C5E0 */
s8 *func_00194630(s32 no);          /* main: loaded script by camera number, or 0 */
f32 sub_main_func_00337B50(s32 a);  /* flCos(3.1415927f * a / 32768.0f) [V] */
void func_0013E750(f32 *v, f32 *m); /* our flvu05_g: 4-vector times 4x4, in place (MH2 0x2EE2A0) */

void cam_init_sub_demo(CAMW *cw, CAMS *cs) {
    cs->roll = 0.0f;
    cs->fov = 0.9599311f;
    cw->demo.no = 0;
    cw->demo.state = 0;
    cw->demo.arg = 0;
    cs->x73 = 0;
}

void cam_sub_demo(CAMW *cw, CAMS *cs) {
    CAMD_DEMO *d = &cw->demo;
    s32 r;

    cs->act = 0;
    switch (cs->mode.b) {
    case 0:
        if (cw->demo_req == 0) {
            return;
        }
        d->no = cw->demo_req;
        d->arg = cw->demo_arg;
        cs->mode.b++;
        flMemset((u8 *)cs + 0x7A, 0, 4);        /* one unaligned word store in the asm */
        d->move = 1;
        d->pos_mode = 4;
        d->tar_mode = 4;
        /* fall through */
    case 1:
        cw->demo_req = 0;
        r = point_camera(cw, cs);
        if (r <= 0) {
            cs->act = 1;
            if (r == 0) {
                d->state = 1;
            } else {
                d->state = -1;
            }
            return;
        }
        cs->mode.b = 0;
        d->no = 0;
        d->state = 0;
        d->arg = 0;
        cs->x73 = 0;
        break;
    }
}

s32 point_camera(CAMW *cw, CAMS *cs) {
    CAMD_DEMO *d = &cw->demo;
    s32 r;

    if ((cs->x73 & 2) && (cw->sw_trg & 0x4000)) {
        return 1;
    }
    switch (cs->step.b) {
    case 0:
        cs->step.b++;
        d->cmd = Demo_cam_tbl[d->no];
        if ((u32)d->cmd < 0x80) {
            d->cmd = func_00194630(d->no);      /* 0 when not loaded: the asm goes on regardless */
        }
        d->mark = d->cmd;
        flvecCopy(cs->eye, cw->eye);
        flvecCopy(cs->tar, cw->tar);
        cs->roll = cw->roll;
        cs->fov = cw->fov;
        flvecCopy(d->eye, cs->eye);
        flvecCopy(d->tar, cs->tar);
        d->roll = (s32)(10430.378f * cs->roll);
        d->fov = (s32)(10430.378f * cs->fov);
        d->wv[3].spd = 0;
        d->wv[2].spd = 0;
        d->wv[1].spd = 0;
        d->wv[0].spd = 0;
        *(s32 *)d->rnd = 0;
        d->ease = 0;
        d->ease_pow = 0;
        cs->cnt_max = -1;
        cs->cnt = -1;
        /* fall through */
    case 1:
        if ((r = point_cam_sub(cw, cs, d)) <= 0) {
            break;
        }
        cs->step.b++;
        /* fall through */
    case 2:
        return 1;
    }
    return r;       /* not set on other steps, as in the asm (and in G) */
}

f32 *get_em_local(CAMS *cs, CAMD_DEMO *d) {
    u8 *em = (u8 *)d->arg;

    if (em != NULL && *em != 0) {
        return (f32 *)(em + 0x60);
    }
    cs->x73 |= 1;
    return NULL;
}

void cmd_set_pos(f32 *out, CAMS *cs, CAMD_DEMO *d, s32 *cmd) {
    PLW *pl = &player_work[game_w.master];
    f32 *r;

    out[0] = 0.000244140625f * cmd[1];
    out[1] = 0.000244140625f * cmd[2];
    out[2] = 0.000244140625f * cmd[3];
    switch (d->pos_mode) {
    case 0:
        nlCalcPoint(out, out, (f32 *)((u8 *)pl + 0x60));
        break;
    case 1:
        AddVector(out, out, pl->pos);                   /* PLW 0xAC */
        break;
    case 2:
        nlCalcPoint(out, out, (f32 *)(*(u8 **)((u8 *)pl + 0xD0 + d->pos_part * 4) + 0x40));
        break;
    case 3:
        r = get_em_local(cs, d);
        if (r != NULL) {
            nlCalcPoint(out, out, r);
        }
        break;
    case 4:
        break;
    case 5:
        AddVector(out, out, d->tar);
        break;
    }
}

void cmd_set_tar(f32 *out, CAMS *cs, CAMD_DEMO *d, s32 *cmd) {
    PLW *pl = &player_work[game_w.master];
    f32 *r;

    out[0] = 0.000244140625f * cmd[1];
    out[1] = 0.000244140625f * cmd[2];
    out[2] = 0.000244140625f * cmd[3];
    switch (d->tar_mode) {
    case 0:
        nlCalcPoint(out, out, (f32 *)((u8 *)pl + 0x60));
        break;
    case 1:
        AddVector(out, out, pl->pos);
        break;
    case 2:
        nlCalcPoint(out, out, (f32 *)(*(u8 **)((u8 *)pl + 0xD0 + d->tar_part * 4) + 0x40));
        break;
    case 3:
        r = get_em_local(cs, d);
        if (r != NULL) {
            nlCalcPoint(out, out, r);
        }
        break;
    case 4:
        break;
    }
}

void cmd_copy(CAMD_DEMO *d, s32 bits) {
    if (bits & 1) flvecCopy(d->eye_o, d->eye);
    if (bits & 2) flvecCopy(d->tar_o, d->tar);
    if (bits & 4) d->roll_o = d->roll;
    if (bits & 8) d->fov_o = d->fov;
    if (bits & 0x10) d->wv[0].amp_o = d->wv[0].amp;
    if (bits & 0x20) d->wv[1].amp_o = d->wv[1].amp;
    if (bits & 0x40) d->wv[2].amp_o = d->wv[2].amp;
    if (bits & 0x80) d->wv[3].amp_o = d->wv[3].amp;
}

void get_angle(s16 *a, CAMW *cw) {
    CAMS *cs = &cw->sl[5];
    CAMD_DEMO *d = &cw->demo;

    if (cs->cnt_max > 0) {
        a[0] = d->ax - d->ax0;
        a[0] = d->ax0 + a[0] * cs->cnt / cs->cnt_max;
        a[1] = d->ay - d->ay0;
        a[1] = d->ay0 + a[1] * cs->cnt / cs->cnt_max;
    } else {
        a[0] = d->ax;
        a[1] = d->ay;
    }
}

/* one wave's value this frame, and step its phase */
#define CAM_WAVE(w, t, u, out)                                              \
    {                                                                       \
        f32 a_ = (f32)(w)->amp * (t) + (f32)(w)->amp_o * (u);               \
        (out) = a_ * sub_main_func_00337B50((w)->ph);                       \
        (w)->ph += (w)->spd;                                                \
    }

void cmd_cam_move(CAMW *cw, CAMS *cs, CAMD_DEMO *d) {
    s16 ang[2];
    FLMAT m, rot;
    f32 v[3], out[3], dir[3], up[3], side[3], sh[3], o[3], q[4];
    f32 t, u, a, sx, sy;
    PLW *pl;
    f32 *r;
    s32 on;

    if (cs->cnt_max > 0) {
        t = (f32)cs->cnt / (f32)cs->cnt_max;
        switch (d->ease) {
        case 1:
            t = flPow(t, d->ease_pow);
            break;
        case 2:
            t = 1.0f - flPow(1.0f - t, d->ease_pow);
            break;
        case 3:
            if (t < 0.5f) {
                t = 0.5f * flPow(2.0f * t, d->ease_pow);
            } else {
                t = 1.0f - 0.5f * flPow(2.0f * (1.0f - t), d->ease_pow);
            }
            break;
        }
    } else {
        t = 1.0f;
    }
    u = 1.0f - t;
    switch (d->move) {
    case 0:
        get_angle(ang, cw);
        flmatInit(&m);
        flmatRotXYZ33(&m, 0.000095873799f * ang[0], 0.000095873799f * ang[1], 0.0f);
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 500.0f;
        pl = &player_work[game_w.master];
        if (d->x4D == 1) {
            cpInterVector(cs->eye, d->eye, d->eye_o, t);
            flvecApplyMat33_2(v, (f32 *)&m);
            switch (d->pos_mode) {
            case 2:
                flvecApplyMat33_2(v, (f32 *)(*(u8 **)((u8 *)pl + 0xD0 + d->tar_part * 4) + 0x40));
                break;
            case 0:
                flvecApplyMat33_2(v, (f32 *)((u8 *)pl + 0x60));
                break;
            case 3:
                r = get_em_local(cs, d);
                if (r != NULL) {
                    flvecApplyMat33_2(v, r);
                }
                break;
            }
            AddVector(cs->tar, cs->eye, v);
        } else {
            cpInterVector(cs->tar, d->tar, d->tar_o, t);
            v[2] = d->x54 * t + d->x58 * u;
            flvecApplyMat33_2(v, (f32 *)&m);
            switch (d->tar_mode) {
            case 2:
                flvecApplyMat33_2(v, (f32 *)(*(u8 **)((u8 *)pl + 0xD0 + d->pos_part * 4) + 0x40));
                break;
            case 0:
                flvecApplyMat33_2(v, (f32 *)((u8 *)pl + 0x60));
                break;
            case 3:
                r = get_em_local(cs, d);
                if (r != NULL) {
                    flvecApplyMat33_2(v, r);
                }
                break;
            }
            AddVector(cs->eye, cs->tar, v);
        }
        break;
    case 1:
        cpInterVector(cs->tar, d->tar, d->tar_o, t);
        cpInterVector(cs->eye, d->eye, d->eye_o, t);
        break;
    }
    if (cs->x73 & 4) {
        if (GetWallHitLine(cs->tar, cs->eye, out, 0x8009) == 1) {
            flvecCopy(cs->eye, out);
        }
        a = 30.0f + GetGroundHit(cs->eye);
        if (!(a <= cs->eye[1])) {
            cs->eye[1] = a;
        }
    }
    cs->roll = 0.000095873799f * d->roll * t + 0.000095873799f * d->roll_o * u;
    cs->fov = 0.000095873799f * d->fov * t + 0.000095873799f * d->fov_o * u;
    if (d->wv[2].spd != 0) {
        CAM_WAVE(&d->wv[2], t, u, a);
        if (d->rnd[2] != 0) {
            a += (1.0f / 32640.0f) * (a * (f32)d->rnd[2] * (f32)(s32)((ran_suu(1) & 0xFF) - 0x80));
        }
        cs->roll += 0.000095873799f * a;
    }
    if (d->wv[3].spd != 0) {
        CAM_WAVE(&d->wv[3], t, u, a);
        if (d->rnd[3] != 0) {
            a += (1.0f / 32640.0f) * (a * (f32)d->rnd[3] * (f32)(s32)((ran_suu(1) & 0xFF) - 0x80));
        }
        cs->fov += 0.000095873799f * a;
    }
    sx = 0;
    sy = 0;
    on = 0;
    if (d->wv[0].spd != 0) {
        CAM_WAVE(&d->wv[0], t, u, sx);
        on = 1;
        if (d->rnd[0] != 0) {
            ran_suu(1);         /* the result is not used */
        }
    }
    if (d->wv[1].spd != 0) {
        CAM_WAVE(&d->wv[1], t, u, sy);
        on = 1;
        if (d->rnd[1] != 0) {
            ran_suu(1);
        }
    }
    if (on) {
        SubVector(dir, cs->tar, cs->eye);
        up[0] = 0;
        up[1] = 1.0f;
        up[2] = 0;
        flvecOuterProduct(side, up, dir);
        flvecNormalize(side);
        flvecOuterProduct(up, dir, side);
        flvecNormalize(up);
        ScaleVector(side, side, sx);
        ScaleVector(up, up, sy);
        AddVector(sh, side, up);
        flQuatSetRot2(dir, q, cs->roll);
        flQuatCnv(q, (f32 *)&rot);
        flvecApplyMat33(o, sh, (f32 *)&rot);
        AddVector(cs->eye, cs->eye, o);
        AddVector(cs->tar, cs->tar, o);
    }
}

s32 point_cam_sub(CAMW *cw, CAMS *cs, CAMD_DEMO *d) {
    s8 *cmd, *c;
    s32 *w;
    s32 go = 1;
    s32 r;
    s32 h;

    cs->x73 &= 0xFE;
    cmd = d->cmd;
    do {
        c = cmd;
        w = (s32 *)cmd;
        cmd += c[1] * 4;
        h = *(s16 *)(c + 2);
        switch (c[0]) {
        case 0: d->move = c[2]; break;
        case 1: d->pos_mode = c[2]; d->pos_part = c[3]; break;
        case 2: cmd_set_pos(d->eye + c[2] * 3, cs, d, w); break;       /* eye or eye_o */
        case 3: d->tar_mode = c[2]; d->tar_part = c[3]; break;
        case 4: cmd_set_tar(d->tar + c[2] * 3, cs, d, w); break;       /* tar or tar_o */
        case 5: d->x4D = c[2]; break;
        case 6: d->ax = h; break;
        case 7: d->ax0 = h; break;
        case 8: d->ay = h; break;
        case 9: d->ay0 = h; break;
        case 10: d->x54 = 0.0625f * w[1]; break;
        case 11: d->x58 = 0.0625f * w[1]; break;
        case 12: d->roll = h; break;
        case 13: d->roll_o = h; break;
        case 14: d->fov = h; break;
        case 15: d->fov_o = h; break;
        case 16: cs->cnt_max = h; cs->cnt = h; break;
        case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24:
        case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32:
            ((s16 *)d->wv)[c[0] - 17] = h;
            break;
        case 33: d->rnd[c[2]] = c[3]; break;
        case 34: cmd_copy(d, c[2]); break;
        case 35:
            d->ease = (h >> 14) & 3;
            d->ease_pow = 0.0009765625f * (f32)(h & 0x3FFF);
            break;
        case 36:
            cs->cnt_max = h;
            cs->cnt = h;
            d->loop = cmd;
            break;
        case 37:
            if (c[2] != 0) {
                cmd_cam_move(cw, cs, d);
            }
            cs->cnt--;
            if (cs->cnt_max <= 0 || cs->cnt >= 0) {
                cmd = d->loop;
                go = 0;
                r = 0;
            } else {
                flvecCopy(d->eye, cs->eye);
                flvecCopy(d->tar, cs->tar);
                d->ax = d->ax0;
                d->ay = d->ay0;
                d->roll = d->roll_o;
                d->fov = d->fov_o;
                d->wv[0].spd = 0;
                d->wv[1].spd = 0;
                d->wv[2].spd = 0;
                d->wv[3].spd = 0;
                d->wv[0].amp = d->wv[0].amp_o;
                d->wv[1].amp = d->wv[1].amp_o;
                d->wv[2].amp = d->wv[2].amp_o;
                d->wv[3].amp = d->wv[3].amp_o;
                d->ease = 0;
                d->ease_pow = 0;
                cs->cnt = -1;
                cs->cnt_max = -1;
            }
            break;
        case 38:
            cmd_cam_move(cw, cs, d);
            if (c[2] != 0) {
                cmd = d->loop;
                go = 0;
                r = 0;
            }
            break;
        case 40:
            go = 0;
            r = -1;
            break;
        case 41: cs->x73 |= 4; break;
        case 42:
            if (d->mark != NULL) {
                cmd = d->mark;
            }
            break;
        case 43: d->mark = cmd; break;
        case 39:
        default:
            return 1;
        }
        if (cs->x73 & 1) {
            return 1;
        }
        d->cmd = cmd;
    } while (go != 0);
    return r;
}
#undef CAM_WAVE
```

Marks for 5.4:
- **[V]** every command's target offset and source field, the order of the tests, all constants (0.0625, 1 / 1024,
  10430.378, 0.000244140625, 500, 30, 1 / 32640 written in the asm as its float, 0.000095873799), the jump tables of
  cmd_set_pos (0x46CC60), cmd_cam_move (0x46CC80) and point_cam_sub (0x46CCA0).
- **[V]** Which value is the start and which the end: the weight t is cnt / cnt_max and cnt counts down, so t runs
  from 1 to 0 over a move. Every blend is `plain x t + "_o" x (1 - t)` (for the angles: ax0 + (ax - ax0) x t). So the
  plain field (eye, tar, ax, roll, fov, x54, amp) is the **start** and the `_o` / `0` field (eye_o, ax0, roll_o, x58,
  amp_o) is the **end**. The names are G's and kept. When a move runs out (case 37) the start values are set to the end
  values: eye and tar from the slot's current view, the others from their `_o` / `0` fields (G copied the slot's current
  roll and fov floats instead).
- **[V]** The op 2 / op 4 vector index is a signed byte times 12 bytes; nothing limits it to 0 or 1.
- **[V]** `((s16 *)d->wv)[op - 17]`: the asm has 16 separate stores to 0x5C, 0x5E .. 0x7A in op order.
- **[G]** In the part lookups I wrote the raw `PLW + 0xD0 + part x 4` (as the asm); G's C calls it `pl->part[]`. The PLW
  matrix at 0x60 is by number too. Both offsets are the same numbers G's C uses, so the names should carry. Not checked in
  include/mh2_plw.h.
- **[G]** `ran_suu(1) & 0xFF`: the asm masks the result to a byte and subtracts 0x80. The argument's meaning was not looked up.
- **[G]** The roll / fov line: the asm multiplies each halfword by the unit first and then blends; written the same way.
- **[G]** flmatRotXYZ33, flvecApplyMat33_2, nlCalcPoint, flQuatCnv argument roles are by G's C and our prototypes.
- The CAM_WAVE macro is mine; the asm repeats the code four times. For waves 0 and 1 the phase steps after the value is
  stored, for 2 and 3 before the random part: the same order as written.
- **Not read:** the request wrappers 0x323CB0..0x324070 (the other demo requests; "renumbered" **[D]**), cam_plEX_zoom,
  NPCZoomInCameraRequest, cam_sub_pchngr and its three helpers. They were not in this task's list.

## 6. The 0x31F750 family: "the hunter is close in front of the camera"

Functions: 0x31F750 (the test), 0x31F7F0 (the hunter's line), 0x31F880 (the camera's pyramid), 0x31F9F0 (line against
pyramid). Readers of the result: 0x31F710 (draft: hunter fade value) and x5FD. All **[V]** unless marked.

- It runs from CameraMove after View_move, only when x5FC is set: that is, only on frames where the std camera had the
  view (std sets x5FC, slot 1 and a special slot clear it).
- 0x31F7F0: a = world position of hunter joint 10, b = of joint 2 (translation row of get_joint_wmat). Then a is pushed
  out to 2a - b (the line made twice as long past joint 10). b stays. **[G]** joint 10 is the head or neck (the draft's
  0x31FD70 uses joints 20 and 2; which is which was not looked up).
- 0x31F880 builds, from the camera matrix `rview_mat` (0x6A9D70; the data map calls it rview_matY), the view angle (lpView
  + 0x38) and a distance: an apex point at **1.25 x distance x cot(half the view angle)** along the camera's -z axis, and
  four plane normals (camera space (k, 0, -320), (-k, 0, -320), (0, k, -240), (0, -k, -240) with k = 320 x cot(half
  angle), turned into world space and normalized).
- 0x31F9F0 clips the hunter's line against the four planes through the apex. A point counts as inside a plane when
  normal . (apex - point) >= 0. If for any plane both ends are outside it returns 0. An end that is outside is moved onto
  the plane (the two points are changed in place). After four planes it returns 1.
- 0x31F750: distance is **45** normally and **50** when x5FD is already set (so the state does not flicker). If the test
  returns 1: x5F8 = 0.3 and x5FD = 1. Else x5FD = 0 (x5F8 keeps the 1.0 that std wrote this frame).
- **Against G:** G's twin is func_001DD5E0, which our PC build has as an empty stub (camm.c). I did not read G's body, so
  "the same as G's" is **[G]**. The helper it calls for the apex, sub_main 0x2EE2A0, is already in our tree as G's
  func_0013E750 (src/mhg/main/fl/flvu05_g.c: 4-vector times 4x4 matrix), which says G has the same family. **[V]** for
  that one pairing (config/mh2/c_files.txt carries it).
- **[G]** What the shape means: the pyramid is the part of the view where something this near would fill the screen, so
  the hunter is drawn at 0.3 (through 0x31F710) instead of blocking the view.

```c
typedef struct CAMFR {          /* 0x31F880's result: names are mine */
    f32 apex[3];
    f32 n[4][3];
} CAMFR;
extern f32 rview_mat[];         /* 0x6A9D70 */

/* 0x31F7F0 */
void sub_main_func_0031F7F0(f32 *seg, PLW *pl) {
    flvecCopy(seg, &(*get_joint_wmat(pl, 10))[3][0]);
    flvecCopy(seg + 3, &(*get_joint_wmat(pl, 2))[3][0]);
    cpInterVector(seg, seg, seg + 3, 2.0f);         /* a = 2a - b */
    cpInterVector(seg + 3, seg + 3, seg, 1.0f);     /* b = b */
}

/* 0x31F880 */
void sub_main_func_0031F880(CAMFR *fr, f32 *mat, f32 fov, f32 dist) {
    f32 s, c, cot, k;
    f32 p[4];

    flSinCos(&s, &c, 0.5f * fov);
    cot = c / s;
    p[0] = 0;
    p[1] = 0;
    p[2] = -(1.25f * dist * cot);
    p[3] = 1.0f;
    k = 320.0f * cot;
    func_0013E750(p, mat);
    fr->apex[0] = p[0];
    fr->apex[1] = p[1];
    fr->apex[2] = p[2];
    fr->n[0][0] = k;    fr->n[0][1] = 0;    fr->n[0][2] = -320.0f;
    fr->n[1][0] = -k;   fr->n[1][1] = 0;    fr->n[1][2] = -320.0f;
    fr->n[2][0] = 0;    fr->n[2][1] = k;    fr->n[2][2] = -240.0f;
    fr->n[3][0] = 0;    fr->n[3][1] = -k;   fr->n[3][2] = -240.0f;
    flvecApplyMat33_2(fr->n[0], mat);
    flvecApplyMat33_2(fr->n[1], mat);
    flvecApplyMat33_2(fr->n[2], mat);
    flvecApplyMat33_2(fr->n[3], mat);
    flvecNormalize(fr->n[0]);
    flvecNormalize(fr->n[1]);
    flvecNormalize(fr->n[2]);
    flvecNormalize(fr->n[3]);
}

/* 0x31F9F0 */
s32 sub_main_func_0031F9F0(CAMFR *fr, f32 *seg) {
    f32 *n = fr->n[0];
    f32 *a = seg, *b = seg + 3;
    f32 da, db, dx, dy, dz, k;
    s32 i, code;

    for (i = 4; i != 0; i--, n += 3) {
        da = n[0] * (fr->apex[0] - a[0]) + n[1] * (fr->apex[1] - a[1]) + n[2] * (fr->apex[2] - a[2]);
        db = n[0] * (fr->apex[0] - b[0]) + n[1] * (fr->apex[1] - b[1]) + n[2] * (fr->apex[2] - b[2]);
        code = 0;
        if (!(da < 0.0f)) code |= 1;
        if (!(db < 0.0f)) code |= 2;
        switch (code) {
        case 0:
            return 0;
        case 1:                 /* a inside, b outside: b onto the plane */
            dx = b[0] - a[0];
            dy = b[1] - a[1];
            dz = b[2] - a[2];
            k = 1.0f / (dx * n[0] + dy * n[1] + dz * n[2]);
            b[0] += k * (dx * db);
            b[1] += k * (dy * db);
            b[2] += k * (dz * db);
            break;
        case 2:                 /* b inside, a outside: a onto the plane */
            dx = a[0] - b[0];
            dy = a[1] - b[1];
            dz = a[2] - b[2];
            k = 1.0f / (dx * n[0] + dy * n[1] + dz * n[2]);
            a[0] += k * (dx * da);
            a[1] += k * (dy * da);
            a[2] += k * (dz * da);
            break;
        }
    }
    return 1;
}

/* 0x31F750 */
void sub_main_func_0031F750(void) {
    CAMW *cw = &CameraWork;
    CAMFR fr;
    f32 seg[6];
    f32 dist;

    if (cw->x5FD == 0) {
        dist = 45.0f;
    } else {
        dist = 50.0f;
    }
    sub_main_func_0031F880(&fr, rview_mat, lpView[14], dist);       /* lpView + 0x38: the view angle */
    sub_main_func_0031F7F0(seg, cw->pl);
    if (sub_main_func_0031F9F0(&fr, seg) == 1) {
        cw->x5F8 = 0.3f;
        cw->x5FD = 1;
    } else {
        cw->x5FD = 0;
    }
}
```

- **[V]** all constants (45, 50, 1.25, 320, 240, 0.3 as its float 0x3E99999A, 2.0, 1.0), the joint numbers 10 and 2,
  the plane order, the in-place clip.
- **[G]** Which of flSinCos's two outputs is the sine: our prototypes name the first pointer `s`. The ratio used is
  (second output) / (first output).
- **[G]** That the host's `rview_mat` is filled the way the PS2's is (camera-to-world, -z forward) before this runs: it
  is written by View_move, which is host code. If the host's matrix differs, this test is wrong while everything else
  works; the visible effect would be the hunter turning see-through at the wrong times.
- **[G]** `lpView[14]`: the draft found SetAngleOfView writes lpView + 0x38 on MH2. On the PC, lpView is the host's, and
  G's layout has the angle at + 0x2C. Read the angle through whatever the host's SetAngleOfView stores.
- The draft's 0x31F710 and 0x31F6A0 were re-read and are right. **[V]**

## 7. `CameraWork_mh2_005D7FE4` (function 0x3A6A10): a wrong pairing

**[V]** (objdump of build/mh2/sub_main.elf; the function is carried, so it is not in the asm files any more.)

- 0x3A6A10 is three instructions: store a zero **halfword** at **0x5D8424**, return.
- 0x5D8424 is not in CameraWork (0x5AF420..0x5AFA9F). It is inside **quest_w** (0x5D8260, 0x560 bytes): quest_w + 0x1C4.
- The pairing came from MH1, where NPCZoomInCameraCancel has the same three-instruction shape (MH1's zoom.req is a u16 at
  CameraWork + 0x440 **[G]** for the 0x440; include/cam.h does show `u16 req` for MH1). The carry tool then solved "which
  CameraWork base makes 0x440 land on 0x5D8424" and got 0x5D7FE4. **So 0x5D7FE4 is not an object at all.** It is
  0x5D8424 - 0x440: an address made up to fit the wrong name. What really lies at 0x5D7FE4 is whatever sits 0x27C bytes
  before quest_w; nothing was looked up there because nothing points at it.
- What 0x5D8424 is: the "in use" halfword of a small record at **quest_w + 0x1C0**. Read from its three users:
  - 0x3A6A40 (next to it; called from sub_main file 39BF30): only for the master (Pl_master_ck); returns 0 if the
    halfword at +4 is not 0; else stores the entity's position (entity 0xAC..0xB7) at +0xC, registers a pick point there
    (Ext_pick_point_set, radius 200) and keeps its handle in the byte at +7, clears the word at +8, stores the entity's
    halfword 0x680 (its stage) at +0 and the entity's halfword 0x7E2 at +4, then calls game 0x86BBC0 with (+0xC, 10).
  - 0x3A6A20: returns "the halfword at +4 is 0" (callers in game_70FB28 and sub_main 355438).
  - 0x3A6A10 itself: clears it. Its one caller is the quest set-up, 0x3A11A0, right after quest_em_init.
  - Its neighbours in the code (0x3A6920, 0x3A69E0) are the monster carve-point functions (Em_hagi_point_*), which use
    the same Ext_pick_point calls.
- **[G]** So the record is "the one extra pick-up point of the quest" (something a monster leaves that the master can
  pick up), and 0x3A6A10 is its reset at quest start. The real NPCZoomInCameraCancel is 0x31D980 (carried as mhg camd_p1,
  it clears the byte 0x5AF97E = CameraWork + 0x55E), as the draft said.
- **What to change:** in config/mh2: drop the `NPCZoomInCameraCancel 0x003A6A10` alias and the camd_151 part (c_files.txt
  line for 0x3A6A10, c_symfix.txt, c_renames.txt, the `CameraWork_mh2_005D7FE4` alias), and give 0x3A6A10 its own C
  (`quest_w` halfword at 0x1C4 = 0) once quest_w's layout has the record. layouts.txt has no line at 0x1C0 yet. The
  three-instruction match itself stays valid, so the matched-bytes count does not change. Also the caller in 0x3A11A0
  currently disassembles as "jal NPCZoomInCameraCancel": misleading for whoever reads the quest set-up.

## 8. Notes that cut across

- **Slot order and cam_no.** CameraMove sets cam_no from the area type (0 or 2) every frame before the slot loop, then
  the slots run in order. So std (slot 0) always sees cam_no 0 in a follow area, runs, and slot 1 then sets cam_no = 1 for
  cam2view. cam_old keeps last frame's 1, which is how std knows it is "coming back from slot 1". **[V]** (CameraMove is
  the draft's reading, re-checked against slot 1's stores.)
- **x5FC.** Set by std each frame, cleared by slot 1 (same frame, later in the loop) and by cam2view when a special
  slot wins. So section 6's test only runs with the plain std view.
- **Draft prototype to fix:** `sub_main_func_00330570` returns s32 0 / 1 (the draft has u8; harmless). k_HitEmCamera's
  second argument is unused.
- **hit_wall / hit_poly_num are shared** with GetWallHitBit2 and the player and monster wall passes. The sweep test
  resets hit_poly_num and overwrites hit_wall from entry 0. Nothing in the camera reads them afterwards. On the PC the
  camera runs after the entities' wall passes (**[G]**, by CameraMove's place in the frame), so this should not matter.

## 9. What is verified, what is guessed, what is left

- **Verified from the asm in this pass:** 0x330570 and its six helpers (1.); cam_sub_stg whole (2.); slot 1 whole (3.);
  k_HitEmCamera whole and quake_sub (4.); the demo runner: ten functions, the block layout, the command numbers, where
  scripts come from (5.); the 0x31F750 family (6.); what 0x3A6A10 and "0x5D7FE4" are (7.).
- **Guessed (marked [G] where they stand):** float argument positions; the roles of library call arguments where our G C
  was the guide; meanings (aim camera, gate_open byte, the body flag bits, joint 10, the pick-up record); that nothing in
  G matches 0x330570 (map + our C list, G's asm not searched); that G's func_001DD5E0 is the same as 0x31F750.
- **Not done:**
  - The archive side of the loaded demo cameras (which files ids 0..0x46 are; a host loader). Needed before the quest-clear
    cameras 0x86 / 0x87 / 0x8A can play. Camera 7 and everything below 0x44 can run with section 5 alone.
  - The values in the data tables (0x41CDD0, 0x41CDE0, 0x41C820, 0x41CE60, push01) were not re-read.
  - The other demo request wrappers (0x323CB0..0x324070), cam_plEX_zoom, cam_sub_pchngr: not in this task.
  - PLW 0x821 and game_w 0x6ADEBA: no names looked up.
- **Nothing here was compiled, built, run or byte-checked.**
