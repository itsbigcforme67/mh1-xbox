# MH Dos: shell08 move, hit, draw and end (design for the build round after the init)

Research only (2 Dec 2026). Follows docs/mh2/shell_route.md section 1 (the init, the setters, SH08W's layout, the per-type
tables). Written from our own split of the owner's disc (asm/mh2/game/text/game_6CA9D4.s and the jump tables in
asm/mh2/game/data/data/game_data_8DCCD8.data.s, table shapes checked with a small stdlib script on build/mh2/game.bin) and our
own G C (src/game/shell/shell08*.c, names). Community mh2-decomp not opened. Nothing was built or run.

Marks: **[asm]** read from the disassembly for this note; **[data]** read from the table in game.bin (shape only);
**[guess]** not proved. "G" below means our C as the PC builds it (shell08.c, shell08b-d.c, shell08_nm.c with VERSION_MHG).

Field names are those of include/shell08.h and include/shell.h, with section 1.4 of shell_route.md for where they sit in MH2.
Two fields get a meaning here: **w->x02** and **w->x03** (the MH2-only bytes at SH08W+0x02 / +0x03).

---

## 0. Short answers

1. **The three table guesses are right [asm + data].** 0x89D7F0 = time (shell08_time_g), 0x89D870 = index (shell08_index),
   0x89D8B0 = step (shell08_step_g). shell08_m loads all five tables in its first instructions; the register that holds the
   0x89D7F0 value is the one the type 1 / 4 cases overwrite with their frame limits and the particle loop compares p->x02 with
   (time); the 0x89D870 value is the one used as the shell08_data[] subscript; the 0x89D8B0 value is the one added to it.
   The table contents agree: 0x89D870 holds small subscripts below 18 or -1, 0x89D7F0 holds the limits G's C had as constants
   for types 2 / 3 / 8 / 9 / 13.
2. **0x6CEF70 is shell08_e [asm].** It is a single tail jump to push_shell_work, the same as our C. Mode 6 runs it.
3. **shell08_type8_init takes (sh, w) [asm].** The function reads only its first two argument registers. The particle
   argument is gone because the two things G did with it moved out: "no strikes left" is now tested by the caller in
   shell08_m, and the first delay (p[0].x02 = -7) is set by the init.
4. Extra findings that change shell_route.md section 1:
   - **0x6CB010 is G's Shell08_set_shl** (em, arg, x07, src, pos) [asm: shell08_m calls it exactly where G calls Shell08_set_shl,
     for the type 10 ground flame]. **0x6CB0E0 is a new setter** with two more arguments, (em, arg, x07, src, pos, ax, ay):
     it sets both angles. Only shell08_impact_set calls it (type 15 breaks into three type 16 pieces). Both first test
     `src->stg == game_w.stage` and make no shell otherwise [asm].
   - **0x89D8F0 (the "new, read by trans only" table) is the clay number per type** [asm + data]: trans multiplies it by the
     clay size 0x8C. Its entries for types 1, 5 and 9 are the constants G's trans had in code.
   - **w->x02 is the state counter** that G kept in sh->x05 (types 1, 4, 18, 21). For type 8, w->x02 and w->x03 hold the two
     random picks G packed into sh->x06's upper bits. sh->x05 is no longer touched after the init.
   - **shell08_body_tbl (0x89CAE0) holds 12 pointers**, not plain numbers [data]: import it `allptr`.
   - **0x89D120 is shell08_type0_col_data and 0x89D700 is shell08_type11_col_data** [asm]; config/mh2/data_map.txt has both
     names on 0x89D700.

---

## 1. shell08_move (0x6CB1D0, 0xC4 bytes) [asm, all of it]

Jump table 0x8DD4B0, 10 entries, bound `mode < 10`.

| mode | MH2 | G |
|---|---|---|
| 0 | shell08_i (0x6CB310) | shell08_i |
| 1 | shell08_m | shell08_m |
| 2, 4, 5, 7 | shell08_d | shell08_d |
| 3 | shell08_h | shell08_h |
| 6 | 0x6CEF70 = shell08_e | shell08_e |
| **8** | nothing | (no case) |
| **9** | shell08_d | (no case) |

Who sets modes 7, 8 and 9 was not traced (not shell08's own code: it only writes 1, 2 and 6) [guess: the shared shell hit
code].

Draft:

```c
void shell08_move(SHLW *sh) {
    switch (sh->mode) {
    case 0: shell08_i(sh); break;
    case 1: shell08_m(sh); break;
    case 3: shell08_h(sh); break;
    case 2: case 4: case 5: case 7:
#ifdef VERSION_MH2
    case 9:
#endif
        shell08_d(sh);
        break;
    case 6: shell08_e(sh); break;
    }                               /* MH2 mode 8: nothing, as the default */
}
```

## 2. shell08_e (0x6CEF70, 8 bytes) and shell08_d (0x6CEF00, 0x64 bytes) [asm, all]

- shell08_e: `push_shell_work(sh)`. No change to our C.
- shell08_d: release sh->prim (by sh->prim_no) if set, release w->prim (by w->prim_no) if set, xB = 0, mode = 6,
  be_flag = 0. Same statements as our C; it reads w->prim at +0x08 and w->prim_no at +0x04, so it is right as soon as
  SH08W has MH2's layout. **No C change.**

## 3. shell08_h, the hit step (0x6CEE70, 0x8C bytes) [asm, all]

Jump table 0x8DD710, 25 entries, by sh->arg.

| what | MH2 types | G's C |
|---|---|---|
| copy pos2, x61 = 0, mode = 2, shell08_impact_set(sh, 1, copy) | 0, 5, 7, 11, **12, 19** | 0, 5, 7, 11 |
| x61 = 0, mode = 2 | 2, 3, 9, **13, 14, 16, 17, 20, 22, 23, 24** | 2, 3, 9 |
| shell08_m(sh) (the shot goes on) | 1, 4, 6, 8, 10, **15, 18, 21** | everything else |

(Whether G's own shell08_h already had 12 and 13 was not checked; the PC's G build uses the MH1 C, where they fall to
shell08_m.)

Draft:

```c
#ifdef VERSION_MH2
void shell08_h(SHLW *sh) {
    f32 v[3];

    switch (sh->arg) {
    case 0: case 5: case 7: case 11: case 12: case 19:
        v[0] = sh->pos2.x;
        v[1] = sh->pos2.y;
        v[2] = sh->pos2.z;
        sh->x61 = 0;
        sh->mode = 2;
        shell08_impact_set(sh, 1, v);
        break;
    case 2: case 3: case 9: case 13: case 14: case 16: case 17: case 20: case 22: case 23: case 24:
        sh->x61 = 0;
        sh->mode = 2;
        break;
    default:
        shell08_m(sh);
        break;
    }
}
#endif
```

## 4. shell08_impact_set, what a hit or a landing starts (0x6D1770, 0x80C bytes) [asm, all]

A compare chain on sh->arg, no jump table. `on stage` below means `sh->stg == game_w.stage`. Em_se_req2 is main 0x194F40.

| type | MH2 | against G's C |
|---|---|---|
| 0, 11, **12** | scale and blast number n: types 11 and 12: 2.25, n = 0x12; type 0: x07 == 0: 1.5, n = 1; else 2.15, n = 4. On stage: sound 0x25 (5th argument 0xF), **sub_86BAD0**(pos, 1, 0.15 x scale), Eft17_set_ex 4 (0.15 x scale) and 9 (scale). kind 0: on stage Eft17_set_ex 8 and 0xB, set_quake_sub(2, pos); then Shell09_set_em(owner, pos, n). kind 2: Shell09_set_em only | G: 12 not handled; 11 was "type 0's values x 1.5" with n from x07; sound argument 1; eft14_set where MH2 calls sub_86BAD0 (an eft14 setter of the same shape, see 4.1) |
| 1 | on stage: sound 0x25 when char0 & 2; Eft17_set_pos 0xD | same |
| 2 | sound 0x25; Eft17_set_ex 5; Eft17_set_pos_ang 0xF at 1.4; **Shell09_set_em n = 0x18 when x07 == 1, else 0xB** | n was always 0xB |
| 3 | as G (0x10, 1.2, n 0xC) | same |
| 5, 7 | as G | same |
| 9, **22** | on stage: Eft18_set2(pos, 9, 1) | 22 new |
| **13** | sound 0x25; on stage: set_quake_sub(2, pos), eft14_set(&sh->pos2, 0, 1.5), Eft17_set_pos_ang(pos, 0xF, kind, ang[1], 1.8); then Shell09_set_em(owner, pos, 0x19) | our C has no case 13 |
| **15** | on stage: set_quake_sub(2, pos), sub_88AA40(pos, 5, 1.0), sound 0x17 (5th argument 0xF). Then, on any stage, **three new shells of type 16** through 0x6CB0E0: (owner, 0x10, 0, sh, pos, 0xE000, a) with a = ang[1], ang[1] + 0x6000, ang[1] + 0xA000 (16 bits) | new |
| **18** | on stage: sub_88AB50(pos, ang[1], 0xE, 1.0); when kind == 0 also sound 0x3D | new |
| **19** | on stage: sound 0x1C, sub_88AB50(pos, ang[1], 0x1E, 2.0) | new |
| **23** | on stage: Eft18_set2(pos, 9, 7) | new |
| **24** | on stage: sub_878810(pos, 9, 1, shell08_t24[x07]) | new |
| 4, 6, 8, 10, 14, 16, 17, 20, 21 | nothing | 4, 6, 8, 10 nothing |

### 4.1 The unnamed effect setters it calls [asm: their bodies were read, they are short]

| MH2 | shape | what it is |
|---|---|---|
| game 0x86BAD0 | (f32 *pos, int arg, f32 scale) | eft14 setter (work type 0xE, move = eft14_move). docs/mh2/hits.md already lists it as needing a PC body |
| game 0x88AA40 | (f32 *pos, int arg, f32 scale) | setter of the **MH2-only effect type 0x1C** (move 0x8815F0) |
| game 0x88AB50 | (f32 *pos, int ang, int arg, f32 scale), returns the work | same effect, with a yaw (work +0x0A) |
| game 0x88ABF0 | (f32 *pos, int ax, int ay, int arg, f32 scale) | calls 0x88AB50(pos, ay, arg, scale), then stores ax at work +0x3E |
| game 0x878810 | (f32 *pos, int arg, int x07, f32 scale) | eft18 setter: eft18_set_com(arg), position, x07, scale at work +0x30. Eft18_set2 with a scale |
| game 0x6CB0E0 | (EMW *em, u8 arg, u8 x07, SHLW *src, f32 *pos, u16 ax, u16 ay) | the second shell08 "at a position" setter (section 0) |

Effect type 0x1C itself (0x8815F0 and its draw) was not read. The PC can start with empty stand-ins for the three 0x88Axxx
setters: the shots still fly, hit and end; only their dust / splash is missing.

### 4.2 Draft

```c
#ifdef VERSION_MH2
void sub_86BAD0(f32 *pos, int arg, f32 scale);              /* eft14 setter */
void sub_88AA40(f32 *pos, int arg, f32 scale);              /* effect type 0x1C */
void *sub_88AB50(f32 *pos, int ang, int arg, f32 scale);
void sub_88ABF0(f32 *pos, int ax, int ay, int arg, f32 scale);
void sub_878810(f32 *pos, int arg, int x07, f32 scale);     /* eft18 with a scale */
void Shell08_set_shl_ang(EMW *em, u8 arg, u8 x07, SHLW *src, f32 *pos, u16 ax, u16 ay);    /* 0x6CB0E0 */
extern f32 shell08_t24_mh2[];                               /* 0x89DE00 */

void shell08_impact_set(SHLW *sh, s16 kind, f32 *pos) {
    f32 scale;
    f32 s;
    int n;

    switch (sh->arg) {
    case 0:
    case 11:
    case 12:
        if (sh->arg == 11 || sh->arg == 12) {
            scale = 2.25f;
            n = 0x12;
        } else if (sh->x07 == 0) {
            scale = 1.5f;
            n = 1;
        } else {
            scale = 2.15f;
            n = 4;
        }
        if (sh->stg == game_w.stage) {
            Em_se_req2(sh->owner, 0x25, 0, pos, 0xF, 0);
            s = 0.15f * scale;
            sub_86BAD0(pos, 1, s);
            Eft17_set_ex(pos, sh->ang[1], 4, s);
            Eft17_set_ex(pos, sh->ang[1], 9, scale);
        }
        switch (kind) {
        case 0:
            if (sh->stg == game_w.stage) {      /* the original also tests arg != 24 here, which is always true */
                Eft17_set_ex(pos, sh->ang[1], 8, scale);
                Eft17_set_ex(pos, sh->ang[1], 0xB, scale);
                set_quake_sub(2, pos);
            }
            Shell09_set_em(sh->owner, pos, n);
            break;
        case 2:
            Shell09_set_em(sh->owner, pos, n);
            break;
        }
        break;
    case 1:
        if (sh->stg == game_w.stage) {
            if (sh->char0 & 2) {
                Em_se_req2(sh->owner, 0x25, 0, pos, 1, 0);
            }
            Eft17_set_pos(pos, 0xD, ((EMW *)sh->owner)->kind, 1.0f);
        }
        break;
    case 2:
        if (sh->stg == game_w.stage) {
            Em_se_req2(sh->owner, 0x25, 0, pos, 1, 0);
            Eft17_set_ex(pos, sh->ang[1], 5, 1.0f);
            Eft17_set_pos_ang(pos, 0xF, ((EMW *)sh->owner)->kind, sh->ang[1], 1.4f);
        }
        Shell09_set_em(sh->owner, pos, sh->x07 == 1 ? 0x18 : 0xB);
        break;
    case 3:
        if (sh->stg == game_w.stage) {
            Em_se_req2(sh->owner, 0x25, 0, pos, 1, 0);
            Eft17_set_ex(pos, sh->ang[1], 0x10, 1.0f);
            Eft17_set_pos_ang(pos, 0xF, ((EMW *)sh->owner)->kind, sh->ang[1], 1.2f);
        }
        Shell09_set_em(sh->owner, pos, 0xC);
        break;
    case 5:
        if (sh->stg == game_w.stage) {
            Em_se_req2(sh->owner, 0x1D, 0, pos, 1, 0);
            Eft04_set_pos(pos, 1, ((EMW *)sh->owner)->kind, 1.0f);
            Eft04_set_pos(pos, 2, ((EMW *)sh->owner)->kind, 1.0f);
        }
        break;
    case 7:
        switch (kind) {
        case 0:
            if (sh->stg == game_w.stage) {
                Eft17_set_pos(pos, 0x14, ((EMW *)sh->owner)->kind, 1.0f);
            }
            Shell09_set_em(sh->owner, pos, 0x11);
            break;
        case 1:
        case 2:
            if (sh->stg == game_w.stage) {
                Eft17_set_pos(pos, 0x13, ((EMW *)sh->owner)->kind, 1.0f);
            }
            break;
        }
        break;
    case 9:
    case 22:
        if (sh->stg == game_w.stage) {
            Eft18_set2(pos, 9, 1);
        }
        break;
    case 23:
        if (sh->stg == game_w.stage) {
            Eft18_set2(pos, 9, 7);
        }
        break;
    case 24:
        if (sh->stg == game_w.stage) {
            sub_878810(pos, 9, 1, shell08_t24_mh2[sh->x07]);
        }
        break;
    case 13:
        if (sh->stg == game_w.stage) {
            Em_se_req2(sh->owner, 0x25, 0, pos, 1, 0);
            set_quake_sub(2, pos);
            eft14_set(&sh->pos2.x, 0, 1.5f);
            Eft17_set_pos_ang(pos, 0xF, ((EMW *)sh->owner)->kind, sh->ang[1], 1.8f);
        }
        Shell09_set_em(sh->owner, pos, 0x19);
        break;
    case 15:
        if (sh->stg == game_w.stage) {
            set_quake_sub(2, pos);
            sub_88AA40(pos, 5, 1.0f);
            Em_se_req2(sh->owner, 0x17, 0, pos, 0xF, 0);
        }
        Shell08_set_shl_ang(sh->owner, 16, 0, sh, pos, 0xE000, (u16)sh->ang[1]);
        Shell08_set_shl_ang(sh->owner, 16, 0, sh, pos, 0xE000, (u16)(sh->ang[1] + 0x6000));
        Shell08_set_shl_ang(sh->owner, 16, 0, sh, pos, 0xE000, (u16)(sh->ang[1] + 0xA000));
        break;
    case 18:
        if (sh->stg == game_w.stage) {
            sub_88AB50(pos, (u16)sh->ang[1], 0xE, 1.0f);
            if (kind == 0) {
                Em_se_req2(sh->owner, 0x3D, 0, pos, 1, 0);
            }
        }
        break;
    case 19:
        if (sh->stg == game_w.stage) {
            Em_se_req2(sh->owner, 0x1C, 0, pos, 1, 0);
            sub_88AB50(pos, (u16)sh->ang[1], 0x1E, 2.0f);
        }
        break;
    }
}
#endif
```

Case 5 differs from G's C in one argument **[asm]**: G's C passes the constant 0xF as Eft04_set_pos's third argument; MH2
passes the owner's kind (it loads the byte at owner +2). The draft follows MH2.

The two position setters, from the asm (shell_route.md has the two "from a joint" ones):

```c
#ifdef VERSION_MH2
/* 0x6CADF0: what all four setters share */
static void shell08_set_com(SHLW *sh, EMW *em, u8 arg, u8 x07) {
    sh->type = 8;
    sh->arg = arg;
    sh->x07 = x07;
    sh->move = shell08_move;
    sh->owner = em;
    sh->x7A = em->x10;
    sh->em_no = em->id;
    sh->xD1 = ((u8 *)em)[0x409];
    sh->xC8 = em->ang[1];
}

void Shell08_set_shl(EMW *em, u8 arg, u8 x07, SHLW *src, f32 *pos) {       /* 0x6CB010 */
    SHLW *sh;

    if (src->stg != game_w.stage) {
        return;
    }
    if ((sh = pull_shell_work(1)) != 0) {
        shell08_set_com(sh, em, arg, x07);
        sh->xC8 = src->xC8;
        flvecCopy(&sh->pos2, pos);
        sh->x7E = src->x7E;
        sh->xD1 = src->xD1;
        sh->ang[0] = 0;
        sh->ang[1] = src->ang[1];
        sh->x05 = 1;
        sh->x06 = 0;
    }
}

void Shell08_set_shl_ang(EMW *em, u8 arg, u8 x07, SHLW *src, f32 *pos, u16 ax, u16 ay) {    /* 0x6CB0E0 */
    SHLW *sh;

    if (src->stg != game_w.stage) {
        return;
    }
    if ((sh = pull_shell_work(1)) != 0) {
        shell08_set_com(sh, em, arg, x07);
        flvecCopy(&sh->pos2, pos);
        sh->xC8 = ay;
        sh->x7E = src->x7E;
        sh->xD1 = src->xD1;
        sh->ang[0] = ax;
        sh->ang[1] = ay;
        sh->x05 = 1;
        sh->x06 = 0;
    }
}
#endif
```

(sh->xC8 is the name include/shell.h gives MH2's u16 at SHLW+0xCC.)

## 5. shell08_type8_init (0x6D27D0, 0x204 bytes) [asm, all]

Arguments (sh, w). Against G's C:

| G | MH2 |
|---|---|
| `if (w->x00 == 0) { p->x02 = -80; sh->xB = 0; return; }` | moved to the caller in shell08_m (section 6.4) |
| `if (w->x01 == 0) p->x02 = -7;` | gone (the init sets p[0].x02 = -7) |
| counts w->x00 down at the end, with an early leave when it is 1 | **counts w->x00 down first**; after the sound, leaves when it is now 0 |
| the random number is drawn only when w->x01 != 0, and packed into sh->x06 | **drawn on every call**: sh->x06 = bit 0; **w->x02 = (r >> 1) % 3; w->x03 = (r >> 3) % 3** |
| pl_atck_data_set_shl(sh, owner, x07 + atk_no[arg], shell08_tbl) | the helper 0x6CB2A0 (sh, owner): the same value for type 8 |
| strike table shell08_type8_thunder_pos | same table, at 0x89DCC0 (6 pointers to rows of two f32) |

The rest is the same: the strike's x / z from the table row w->x01, turned by ang[1], added to w->base; pos2.y from
GetGroundShellHit; Eft04_set_pos 6 at 1000 above and 7 at the ground when on stage; w->x01 goes up.

```c
#ifdef VERSION_MH2
void shell08_type8_init(SHLW *sh, SH08W *w) {
    f32 v[3];
    f32 top[3];
    f32 (*tp)[2];
    u8 r;

    w->x00--;
    r = ran_suu(1);
    sh->x06 = r & 1;
    w->x02 = (r >> 1) % 3;
    w->x03 = (r >> 3) % 3;
    if (w->x01 != 0) {
        shell08_type8_pos_set(sh, w);
        if (game_w.stage == sh->stg) {
            Em_se_req2(sh->owner, 0x18, 0, &sh->pos2.x, 1, 0);
        }
        if (w->x00 == 0) {
            return;
        }
    }
    shell08_atk_set_mh2(sh, sh->owner);         /* 0x6CB2A0, the helper of shell_route.md 1.1 */
    tp = shell08_type8_thunder_pos[sh->x07 % 6];
    v[0] = tp[w->x01][0];
    v[1] = 0.0f;
    v[2] = tp[w->x01][1];
    flvecRotY(v, DEG2RAD(ANG2DEG(sh->ang[1])));
    AddVector(&sh->pos2.x, &w->base.x, v);
    sh->pos2.y = GetGroundShellHit(&sh->pos2);
    top[0] = sh->pos2.x;
    top[1] = sh->pos2.y + 1000.0f;
    top[2] = sh->pos2.z;
    if (game_w.stage == sh->stg) {
        Eft04_set_pos(top, 6, ((EMW *)sh->owner)->kind, 1.0f);
        Eft04_set_pos(&sh->pos2.x, 7, ((EMW *)sh->owner)->kind, 1.0f);
    }
    w->x01++;
}
#endif
```

shell08_type8_pos_set (0x6D29E0) is unchanged: it copies pos2 to w->x14, which sits at **SH08W+0x18** [asm; this settles
the "+4 like base" guess in shell_route.md 1.4].

Other small helpers, checked only for what differs [asm]:
- shell08_type1_pos_set (0x6D1F80): same statements as G; reads w->joint at +0x30 and w->x37 at +0x3B. No C change.
- shell08_type6_init (0x6D2700): the sound's 5th argument is 5 (G: 7). Otherwise as G.
- shell08_type1_impact_pos, shell08_z_adj, shell08_rgba: bodies not compared [guess: unchanged; sizes are close to G's].

## 6. shell08_m, the move step (0x6CBFF0, 0x2E80 bytes) [asm, all of it]

Same skeleton as G's: a prologue, a first switch, the life counter, a second switch (per-type motion), the particle loop
(three stages), a fourth switch (ground tests) and the two add_prim blocks. Jump tables: 0x8DD6A0 (first switch),
0x8DD630 (second), 0x8DD5C0 (particle update), 0x8DD550 (ground tests); 25 entries each.

### 6.1 Prologue and first switch

| G's C | MH2 |
|---|---|
| num, all, idx from tables; t and step from tables under VERSION_MHG, then overwritten with constants by many cases | **all five from tables for every type** (0x89D7B0 num, 0x89D830 all, 0x89D870 idx, 0x89D8B0 step, 0x89D7F0 t). Only types 1, 4, 18, 21 (their states) and 0, 6, 11, 12 (per particle) still replace t / idx / step in code |
| `if (sh->arg != 8) sh->x61 = 0x63;` | **always** x61 = 0x63. (The original has a three-part test on arg 8 / 15 / 16 and xB == 1 that can never be false.) |
| sh->xC8 = sh->ang[1] after the first switch | **before** it (and again after the type 1 / 4 / 18 / 21 cases, which can turn the shot) |
| first switch: per-type constants, pos0 = pos2, and all of type 1's, 4's and 8's logic | first switch only: types 1, 18: all = sh->x06. Types 4, 21: all = w->x36 + 31. Type 8: nothing. **Every other type: pos0 = pos2.** The per-type logic moved to the second switch, after the life test |
| `if (++sh->char0 > all) { x61 = 0; mode++; return; }` | same, written as mode = 2 (so is every other "end the shot" in the function) |

### 6.2 Second switch (jump table 0x8DD630)

| type | MH2 | against G |
|---|---|---|
| 0, 11, 12 | slow-down threshold: 30 for types 0 and 11, `all` for 12 (so never). `if (char0 > thr) rate *= 1 / (char0 - thr)`. shell_rate_add_g. On stage: the Eft17_type3_set trail as G. **Type 12**: the 3000-height sound 0x42 with 5th argument 7 (G 8), and **sound 0x3B every 5th frame**. **Types 0 and 11: sound 0x3A every 5th frame** (5th argument 0x18) | the two repeating sounds are new |
| 1 | owner gone / dead / changed animation: end. shell08_type1_pos_set. States in **w->x02**: 0: t = 10; after 10 frames t = all - 30, next state. 1: t = all - 30; after that many frames t = 20, next. 2: t = 20; after 20 frames end | as G with w->x02 for sh->x05 |
| 2, 3, 13 | shell_rate_add_g; on stage, from frame 3, odd frames: Eft17_set_pos_ang 0x12 at 1.0 (2, 3) or 2.0 (13) | as G |
| 4 | **Detach rule (new):** unless sh->x06 is already 0xFF, when the owner is gone, dead, or its animation is neither w->char0 nor **0x45A**, sh->x06 = 0xFF. While sh->x06 != 0xFF, **shell08_type1_pos_set(sh, w) each frame** (the beam follows the mouth joint). States in w->x02 as G's (limits 12 / 8 / w->x36 / 14), but: entering state 1 calls **Eft17_set(em, w->joint, 7, 0)** (G: Eft17_set_pos_ang(pos0, 7, kind, ang[1], 0.3)) and only when still attached; entering state 3 also sets **sh->x06 = 0xFF**; a state above 3 ends with xB = 0 too. step / idx per state and the every-4th-frame Eft17_set_pos_ang 0 in states 1 and 2 as G | follow-the-joint is new |
| 5, 7, 9, 10, **14, 16, 17, 20, 22, 23, 24** | shell_rate_add_g | as G for the old ones |
| 6 | as G (flag at all - 2, return after it) | same |
| 8 | owner gone / dead: end. Owner mode 4 or 5: end. pos0 = pos2 | as G (was in the first switch) |
| **15** | shell_rate_add_g; **falling speed capped: rate[1] not below -300** | new |
| **18** | type 1's logic with other limits: state 0: t = 10; after 10 frames t = 2, next. State 1: t = 2; after all - 30 frames t = 20, next. State 2: t = 20; after 20 frames end | new |
| **19** | shell_rate_add_g; on stage, even frames: sub_88AA40(pos2, 0x16, 2.0) | new |
| **21** | type 4's logic with: animation exception **0x439** (not 0x45A); no Eft17_set on entering state 1; no Eft17_set_pos_ang 6 on entering state 3. In states 1-3, on stage, even frames: f = 0.7 when x07 == 1 else 1.0; in state 3 f *= 1 - x2E / t; when f > 0: **sub_88ABF0(pos0, ang[0], ang[1], 0x24, f)** | new |

### 6.3 Particle loop, stage 1 and 2 (limit, wrap)

Per particle, before the count: types 0 and 11: first three particles t = 36 (idx = 1 when p->no != 0), the rest t = 5;
type 12 the same with 1000; type 6: t = shell08_type6_time[p->no] (0x89D5B8); type 8: see 6.4. All as G.

Then `++p->x02 <= 0`: idx += step, next particle. When p->x02 > t:

| type | MH2 | G |
|---|---|---|
| 2, 3, 13, **18** | p->x02 = 1, go on | 2, 3, 13 |
| 7 | go on | same |
| 12 | first three: p->x02 = 0, go on; others skip | same |
| 6 | shell08_type6_init, skip if still <= 0 | same |
| 8 | p->x02 = 0, skip | same |
| all others (so 9, 14-17, 19-24) | idx += step, skip | same |

Types 15, 16, 17, 19, 20 have a limit of 1000 in the time table, so they are updated for their whole life; type 14 has 0,
so its one particle is never updated (it keeps the scale 1.0 the init gave it) [data].

### 6.4 Type 8's part of the loop

```c
        case 8:
            if (p->x02 == 0) {
                if (w->x00 == 0) {
                    p->x02 = -80;
                    sh->xB = 0;
                } else {
                    shell08_type8_init(sh, w);
                }
            }
            break;
```

### 6.5 Particle update (jump table 0x8DD5C0)

| type | MH2 | against G |
|---|---|---|
| 0, 11, 12 | as G (key list idx++, sh->x06 frame counter, spin, x 0.9 for p->no 1, x 1.5 for type 11) | same |
| 1 | as G, state from w->x02 | |
| 2, 3, 9, 13, **22, 23, 24** | x14 += x1A; eft_vec_linear(p->x02, shell08_data[idx], scl); x 2 for 13 | 22-24 new |
| 4, **21** | as G's type 4 by state (w->x02), with three differences: state 1, p->no 2: **x1F = 0** (G left it 1); state 2, p->no 1: no fall into the p->no 2 lines (the random x scale stays); **type 21 with x07 == 1: p->no 2 is never drawn** (x1F = 0 in states 1, 2, 3) | |
| 5, 10, 14, 17 | nothing | |
| 6, 7, 8 | as G | |
| **15, 16, 19, 20** | spin: x10 += x16; x12 += x18; x14 += x1A | new |
| **18** | state 0: scl[2] = 0.7 x p->x02 / t. State 1: eft_vec_linear(idx++), then scl[2] *= 0.7. State 2: scl[0] = 1 - p->x02 / t. Then x14 += x1A | new |

### 6.6 Ground tests (jump table 0x8DD550)

"The usual test (limit L)" = `y = GetGroundShellHit(pos2); if (pos2.y <= y) { if (y - pos2.y > L) impact(2, pos2); else
impact(0, {pos2.x, y, pos2.z}); x61 = 0; xB = 0; mode = 2; }`.

| type | MH2 | against G |
|---|---|---|
| 0, 11, 12 | as G (frames up to 33, or 36 for type 12; type 12 never takes the "inside a wall" branch; the camera quake) | same |
| 1 | as G with w->x02, and one change: the height kept in w->x30 and used for the first impact is y when y < pos0.y, **else pos2.y** (G: always y) | |
| 2, 3, 9, 13, **16, 17, 19, 20, 22, 23, 24** | the usual test, L = 100 | the new ones |
| 4, **21** | pos2 = pos0 + 6400 along the two angles | 21 new |
| 5 | the usual test, L = 200 | same |
| 6, 7, 10 | as G | same |
| 8 | nothing | same |
| **14** | every 3rd frame: y = GetGroundHit(pos2), v = {pos2.x, y, pos2.z}; sub_88AB50(v, ang[1], 5, 1.0); from frame 4 also sub_88AB50(v, ang[1], 7 or 8 at random, 1.0); from frame 8 also sub_88AA40(v, 6, 1.0). No hit test: type 14 is a ground runner that only leaves effects (its damage is the shell's own hit body) | new |
| **15** | y = GetGroundShellHit(pos2); when y is more than 500 below the last ground height (w->x30), test again from {pos2.x, w->x30, pos2.z} (this keeps a ledge under the shot from being skipped). When pos2.y <= y: impact(0, {x, y, z}), end. Then w->x30 = y | new |
| **18** | pos2 = pos0 + 1300 x top->scl[2] along the two angles (type 1 uses 20 x). Every 5th frame: y = GetGroundShellHit(pos2). When pos2.y is within 50 of y: w->x30 = y, impact(0, {x, y, z}). Else when pos2.y < y < pos0.y: the point where the line from pos0 to pos2 crosses height y, its y set to the ground height there, impact(0, that point). The shot does not end on these | new |

### 6.7 The add_prim blocks

- Main prim: types 1, 4, **18, 21**: at pos0, add_prim(ot0, prim, 0x40, 1). Type 8: at w->x14, flag 1. Type 10: return.
  Others: at pos2, flag 0.
- Second prim (w->prim): types 0, 11, 12, **15**: at {pos2.x, y + 10, pos2.z} (y = the ground height from 6.6). Types
  2, 3, 9, 13, **22, 23, 24**: pos2 + (0, 0, -20) turned by rview_mat. Type 6: pos2. **Any other type: no add_prim**
  (G's C adds it for any type; no other type has a second prim, so the result is the same).

### 6.8 Draft

Written to stand beside G's function in shell08_nm.c (or a new shell08_mh2.c that the MH2 build takes instead).
`SH08_CLR()` is the particle-counter reset the original unrolled.

```c
#ifdef VERSION_MH2
extern s16 shell08_time_g[];        /* 0x89D7F0 */
extern s16 shell08_step_g[];        /* 0x89D8B0 */
void Eft17_set(EMW *, s16, int, int);

#define SH08_CLR() do { for (i = 0; i < num; i++) { top[i].x02 = 0; } } while (0)

void shell08_m(SHLW *sh) {
    f32 d3[3];
    f32 v2[3];
    f32 v[3];
    SH08W *w;
    EMW *ow;
    EMW *em;
    SH08P *top;
    SH08P *p;
    void *dat;
    f32 y;
    f32 d;
    f32 f;
    s16 num, all, idx, step, t, thr, i;
    int flag;

    em = &em_work[sh->em_no];
    w = SH08_W(sh);
    top = w->p;
    p = top;
    num = shell08_num[sh->arg];
    all = shell08_all_time[sh->arg];
    idx = shell08_index[sh->arg];
    step = shell08_step_g[sh->arg];
    t = shell08_time_g[sh->arg];
    flag = 0;
    y = sh->pos2.y - 10.0f;         /* as in G's C: the original leaves this register stale on late frames */
    sh->x61 = 0x63;
    sh->xC8 = sh->ang[1];
    switch (sh->arg) {
    case 1:
    case 18:
        all = sh->x06;
        break;
    case 4:
    case 21:
        all = w->x36 + 31;
        break;
    case 8:
        break;
    default:
        sh->pos0.x = sh->pos2.x;
        sh->pos0.y = sh->pos2.y;
        sh->pos0.z = sh->pos2.z;
        break;
    }
    if (++sh->char0 > all) {
        sh->x61 = 0;
        sh->mode = 2;
        return;
    }
    switch (sh->arg) {
    case 0:
    case 11:
    case 12:
        thr = (sh->arg == 0 || sh->arg == 11) ? 30 : all;
        if (sh->char0 > thr) {
            d = 1.0f / (f32)(sh->char0 - thr);
            sh->rate[0] *= d;
            sh->rate[1] *= d;
            sh->rate[2] *= d;
        }
        shell_rate_add_g(sh);
        if (sh->stg == game_w.stage) {
            if (sh->char0 < all - 5) {
                if (sh->char0 != 1 && sh->char0 % 3 == 1) {
                    Eft17_type3_set(&sh->pos2.x, sh->ang[0], sh->ang[1], 2, ((EMW *)sh->owner)->kind);
                } else {
                    Eft17_type3_set(&sh->pos2.x, sh->ang[0], sh->ang[1], 0, ((EMW *)sh->owner)->kind);
                }
            }
            if (sh->arg == 12) {
                if (!(sh->pos0.y < 3000.0f) && sh->pos2.y < 3000.0f) {
                    Em_se_req2(sh->owner, 0x42, 0, &sh->pos2.x, 7, 0);
                }
                if (sh->char0 % 5 == 0) {
                    Em_se_req2(sh->owner, 0x3B, 0, &sh->pos2.x, 0x18, 0);
                }
            } else if (sh->char0 % 5 == 0) {
                Em_se_req2(sh->owner, 0x3A, 0, &sh->pos2.x, 0x18, 0);
            }
        }
        break;
    case 1:
    case 18:
        ow = sh->owner;
        if (ow->be_flag == 0 || ow->x04 == 3 || w->char0 != ow->char0) {
            sh->xB = 0;
            sh->x61 = 0;
            sh->mode = 2;
            return;
        }
        shell08_type1_pos_set(sh, w);
        switch (w->x02) {
        case 0:
            t = 10;
            if (++w->x2E > 10) {
                t = (sh->arg == 1) ? all - 30 : 2;
                w->x02++;
                w->x2E = 0;
                SH08_CLR();
            }
            break;
        case 1:
            t = (sh->arg == 1) ? all - 30 : 2;
            if (++w->x2E > all - 30) {
                w->x02++;
                t = 20;
                w->x2E = 0;
                SH08_CLR();
            }
            break;
        default:
            t = 20;
            if (++w->x2E > 20) {
                sh->xB = 0;
                sh->x61 = 0;
                sh->mode = 2;
                return;
            }
            break;
        }
        sh->xC8 = sh->ang[1];
        break;
    case 2:
    case 3:
    case 13:
        shell_rate_add_g(sh);
        if (sh->stg == game_w.stage && sh->char0 >= 3 && (sh->char0 & 1)) {
            Eft17_set_pos_ang(&sh->pos2.x, 0x12, ((EMW *)sh->owner)->kind, sh->ang[1], sh->arg == 13 ? 2.0f : 1.0f);
        }
        break;
    case 4:
    case 21:
        if (sh->x06 != 0xFF) {
            ow = sh->owner;
            if (ow->be_flag == 0 || ow->x04 == 3
                || (ow->char0 != w->char0 && ow->char0 != (sh->arg == 4 ? 0x45A : 0x439))) {
                sh->x06 = 0xFF;
            }
        }
        if (sh->x06 != 0xFF) {
            shell08_type1_pos_set(sh, w);
        }
        switch (w->x02) {
        case 0:
            t = 11;
            if (++w->x2E >= 12) {
                w->x02++;
                if (sh->arg == 4 && sh->x06 != 0xFF && sh->stg == game_w.stage) {
                    Eft17_set(em, w->joint, 7, 0);
                }
                w->x2E = 0;
                t = 7;
                for (i = 0; i < num; i++) {
                    top[i].x02 = 0;
                    switch (top[i].no) {
                    case 0:
                        top[i].x14 = 0;
                        top[i].x1A = 0;
                        break;
                    case 1:
                    case 2:
                        top[i].x14 = 0;
                        top[i].x1A = 0x1000;
                        break;
                    }
                }
            }
            break;
        case 1:
            t = 7;
            if (++w->x2E >= 8) {
                w->x02++;
                w->x2E = 0;
                t = w->x36;
                SH08_CLR();
            }
            break;
        case 2:
            t = w->x36;
            if (t < ++w->x2E) {
                t = 13;
                w->x02++;
                w->x2E = 0;
                SH08_CLR();
                sh->x06 = 0xFF;
                sh->xB = 0;
                if (sh->arg == 4 && sh->stg == game_w.stage) {
                    Eft17_set_pos_ang(&sh->pos0.x, 6, ((EMW *)sh->owner)->kind, sh->ang[1], 1.0f);
                }
            }
            break;
        case 3:
            t = 13;
            if (++w->x2E >= 14) {
                sh->x61 = 0;
                sh->mode = 2;
                return;
            }
            break;
        default:
            sh->x61 = 0;
            sh->xB = 0;
            sh->mode = 2;
            return;
        }
        switch (w->x02) {
        case 0: step = 2; idx = 5; break;
        case 1: step = 1; idx = 6; break;
        case 2: step = 0; idx = -1; break;
        case 3: step = 1; idx = 8; break;
        }
        if (sh->arg == 4) {
            if ((w->x02 == 1 || w->x02 == 2) && sh->stg == game_w.stage && !(sh->char0 & 3)) {
                Eft17_set_pos_ang(&sh->pos0.x, 0, ((EMW *)sh->owner)->kind, sh->ang[1], 1.0f);
            }
        } else if (w->x02 >= 1 && w->x02 <= 3 && sh->stg == game_w.stage && !(sh->char0 & 1)) {
            f = (sh->x07 == 1) ? 0.7f : 1.0f;
            if (w->x02 == 3) {
                f *= 1.0f - (f32)w->x2E / (f32)t;
            }
            if (f > 0.0f) {
                sub_88ABF0(&sh->pos0.x, (u16)sh->ang[0], (u16)sh->ang[1], 0x24, f);
            }
        }
        sh->xC8 = sh->ang[1];
        break;
    case 6:
        if (sh->char0 >= all - 2) {
            if (sh->char0 == all - 2) {
                sh->xB = 0;
                flag = 1;
            } else {
                return;
            }
        }
        shell_rate_add_g(sh);
        break;
    case 8:
        ow = sh->owner;
        if (ow->be_flag == 0 || ow->x04 == 3 || ow->mode == 4 || ow->mode == 5) {
            sh->xB = 0;
            sh->x61 = 0;
            sh->mode = 2;
            return;
        }
        sh->pos0.x = sh->pos2.x;
        sh->pos0.y = sh->pos2.y;
        sh->pos0.z = sh->pos2.z;
        break;
    case 15:
        shell_rate_add_g(sh);
        if (sh->rate[1] <= -300.0f) {
            sh->rate[1] = -300.0f;
        }
        break;
    case 19:
        shell_rate_add_g(sh);
        if (sh->stg == game_w.stage && !(sh->char0 & 1)) {
            sub_88AA40(&sh->pos2.x, 0x16, 2.0f);
        }
        break;
    default:            /* 5, 7, 9, 10, 14, 16, 17, 20, 22, 23, 24 */
        shell_rate_add_g(sh);
        break;
    }
    for (i = 0; i < num; i++, p++) {
        switch (sh->arg) {
        case 0:
        case 11:
        case 12:
            if (i < 3) {
                t = (sh->arg == 12) ? 1000 : 36;
                if (p->no != 0) {
                    idx = 1;
                }
            } else {
                t = 5;
            }
            break;
        case 6:
            t = shell08_type6_time[p->no];
            break;
        case 8:
            if (p->x02 == 0) {
                if (w->x00 == 0) {
                    p->x02 = -80;
                    sh->xB = 0;
                } else {
                    shell08_type8_init(sh, w);
                }
            }
            break;
        }
        if (++p->x02 <= 0) {
            idx += step;
            continue;
        }
        if (p->x02 > t) {
            switch (sh->arg) {
            case 2:
            case 3:
            case 13:
            case 18:
                p->x02 = 1;
                break;
            case 7:
                break;
            case 12:
                if (i < 3) {
                    p->x02 = 0;
                    break;
                }
                idx += step;
                continue;
            case 6:
                shell08_type6_init(sh, p);
                if (p->x02 <= 0) {
                    idx += step;
                    continue;
                }
                break;
            case 8:
                p->x02 = 0;
                idx += step;
                continue;
            default:
                idx += step;
                continue;
            }
        }
        switch (sh->arg) {
        case 0:
        case 11:
        case 12:
            dat = shell08_data[idx++];
            eft_vec_linear(p->x02, dat, p->scl);
            if (p->no == 0) {
                if (!(sh->char0 & 1)) {
                    sh->x06++;
                    sh->x06 &= 7;
                }
            } else {
                p->x10 += p->x16;
                p->x12 += p->x18;
                if (p->no == 1) {
                    p->scl[0] *= 0.9f;
                    p->scl[1] *= 0.9f;
                    p->scl[2] *= 0.9f;
                }
            }
            if (sh->arg == 11) {
                p->scl[0] *= 1.5f;
                p->scl[1] *= 1.5f;
                p->scl[2] *= 1.5f;
            }
            break;
        case 1:
            switch (w->x02) {
            case 0:
                dat = shell08_data[idx++];
                eft_vec_linear(p->x02, dat, p->scl);
                break;
            case 2:
                p->scl[0] = 1.0f - (f32)p->x02 / (f32)t;
                break;
            }
            p->x14 += p->x1A;
            break;
        case 18:
            switch (w->x02) {
            case 0:
                p->scl[2] = 0.7f * ((f32)p->x02 / (f32)t);
                break;
            case 1:
                dat = shell08_data[idx++];
                eft_vec_linear(p->x02, dat, p->scl);
                p->scl[2] *= 0.7f;
                break;
            case 2:
                p->scl[0] = 1.0f - (f32)p->x02 / (f32)t;
                break;
            }
            p->x14 += p->x1A;
            break;
        case 2:
        case 3:
        case 9:
        case 13:
        case 22:
        case 23:
        case 24:
            p->x14 += p->x1A;
            eft_vec_linear(p->x02, shell08_data[idx], p->scl);
            if (sh->arg == 13) {
                p->scl[0] *= 2.0f;
                p->scl[1] *= 2.0f;
                p->scl[2] *= 2.0f;
            }
            break;
        case 4:
        case 21:
            switch (w->x02) {
            case 0:
                if (p->no != 0) {
                    p->x1F = 0;
                    continue;
                }
                p->x1F = 1;
                dat = shell08_data[idx++];
                eft_vec_linear(p->x02, dat, p->scl);
                break;
            case 1:
                p->x1F = 1;
                p->x01 = 0xFF;
                switch (p->no) {
                case 0:
                case 1:
                    dat = shell08_data[idx++];
                    eft_vec_linear(p->x02, dat, p->scl);
                    break;
                case 2:
                    p->x1F = 0;
                    p->scl[0] = 1.0f;
                    p->scl[1] = 1.0f;
                    p->scl[2] = 1.0f;
                    break;
                }
                break;
            case 2:
                p->x01 = 0xFF;
                switch (p->no) {
                case 0:
                    p->x1F = 0;
                    break;
                case 1:
                    p->x1F = 1;
                    p->scl[0] = 0.8f + 0.4f / 1000.0f * (ran_suu(1) & 0x3FF);
                    p->scl[1] = 1.0f;
                    p->scl[2] = 1.0f;
                    break;
                case 2:
                    p->x1F = 1;
                    p->scl[0] = 1.0f;
                    p->scl[1] = 1.0f;
                    p->scl[2] = 1.0f;
                    if (sh->arg == 21 && sh->x07 == 1) {
                        p->x1F = 0;
                    }
                    break;
                }
                break;
            case 3:
                p->x01 = 0xFF;
                switch (p->no) {
                case 0:
                    p->x1F = 0;
                    break;
                case 1:
                    p->x1F = 1;
                    dat = shell08_data[idx++];
                    eft_vec_linear(p->x02, dat, p->scl);
                    break;
                case 2:
                    p->x1F = 1;
                    dat = shell08_data[idx++];
                    eft_vec_linear(p->x02, dat, p->scl);
                    if (sh->arg == 21 && sh->x07 == 1) {
                        p->x1F = 0;
                    }
                    break;
                }
                break;
            }
            p->x14 += p->x1A;
            break;
        case 6:
            dat = shell08_data[idx++];
            eft_vec_linear(p->x02, dat, p->scl);
            p->scl[0] *= 1.5f;
            p->scl[1] *= 1.5f;
            p->scl[2] *= 1.5f;
            break;
        case 7:
            if (p->no == 0) {
                p->scl[0] = 0.8f + 0.2f / 1000.0f * (ran_suu(1) & 0x3FF);
            } else {
                p->scl[0] = p->scl[1] = 0.8f + 0.2f / 1000.0f * (ran_suu(1) & 0x3FF);
            }
            break;
        case 8:
            eft_vec_linear(p->x02, shell08_data[idx], p->scl);
            break;
        case 15:
        case 16:
        case 19:
        case 20:
            p->x10 += p->x16;
            p->x12 += p->x18;
            p->x14 += p->x1A;
            break;
        }
    }
    switch (sh->arg) {
    case 0:
    case 11:
    case 12:
        /* G's block, unchanged: copy it (frames <= 33, or 36 for type 12; quake) with mode = 2 for mode++ */
        break;
    case 1:
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 20.0f * top->scl[2];
        flvecRotX(v, DEG2RAD(ANG2DEG(sh->ang[0])));
        flvecRotY(v, DEG2RAD(ANG2DEG(sh->ang[1])));
        sh->pos2.x = sh->pos0.x + v[0];
        sh->pos2.y = sh->pos0.y + v[1];
        sh->pos2.z = sh->pos0.z + v[2];
        switch (w->x00) {
        case 0:
            y = GetGroundShellHit(&sh->pos2);
            if (sh->pos2.y <= y) {
                w->x00++;
                v2[0] = sh->pos2.x;
                v2[1] = (y < sh->pos0.y) ? y : sh->pos2.y;
                v2[2] = sh->pos2.z;
                w->x30 = v2[1];
                if (sh->x07 == 1) {
                    shell08_type1_impact_pos(sh, w, v2);
                    Shell08_set_shl(em, 10, 0, sh, v2);
                }
            }
            break;
        case 1:
            if (sh->x07 != 1 && !(sh->char0 & 1)) {
                shell08_type1_impact_pos(sh, w, v2);
                shell08_impact_set(sh, 0, v2);
            }
            if (w->x02 > 2) {
                w->x00++;
            }
            break;
        }
        break;
    case 2:
    case 3:
    case 9:
    case 13:
    case 16:
    case 17:
    case 19:
    case 20:
    case 22:
    case 23:
    case 24:
    case 7:
        y = GetGroundShellHit(&sh->pos2);
        if (sh->pos2.y <= y) {
            if (y - sh->pos2.y > 100.0f) {
                shell08_impact_set(sh, 2, &sh->pos2.x);
            } else {
                v2[0] = sh->pos2.x;
                v2[1] = y;
                v2[2] = sh->pos2.z;
                shell08_impact_set(sh, 0, v2);
            }
            sh->x61 = 0;
            sh->xB = 0;
            sh->mode = 2;
        }
        break;
    case 4:
    case 21:
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 6400.0f;
        flvecRotX(v, DEG2RAD(ANG2DEG(sh->ang[0])));
        flvecRotY(v, DEG2RAD(ANG2DEG(sh->ang[1])));
        sh->pos2.x = sh->pos0.x + v[0];
        sh->pos2.y = sh->pos0.y + v[1];
        sh->pos2.z = sh->pos0.z + v[2];
        break;
    case 5:
        /* G's block, unchanged (limit 200), mode = 2 */
        break;
    case 6:
    case 10:
        /* G's blocks, unchanged, mode = 2 */
        break;
    case 14:
        if (sh->char0 % 3 == 0) {
            y = GetGroundHit(&sh->pos2);
            v2[0] = sh->pos2.x;
            v2[1] = y;
            v2[2] = sh->pos2.z;
            sub_88AB50(v2, (u16)sh->ang[1], 5, 1.0f);
            if (sh->char0 >= 4) {
                sub_88AB50(v2, (u16)sh->ang[1], (ran_suu(1) & 1) + 7, 1.0f);
            }
            if (sh->char0 >= 8) {
                sub_88AA40(v2, 6, 1.0f);
            }
        }
        break;
    case 15:
        y = GetGroundShellHit(&sh->pos2);
        if (y <= w->x30 - 500.0f) {
            v[0] = sh->pos2.x;
            v[1] = w->x30;
            v[2] = sh->pos2.z;
            y = GetGroundShellHit((VEC3 *)v);
        }
        if (sh->pos2.y <= y) {
            v2[0] = sh->pos2.x;
            v2[1] = y;
            v2[2] = sh->pos2.z;
            shell08_impact_set(sh, 0, v2);
            sh->x61 = 0;
            sh->xB = 0;
            sh->mode = 2;
        }
        w->x30 = y;
        break;
    case 18:
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 1300.0f * top->scl[2];
        flvecRotX(v, DEG2RAD(ANG2DEG(sh->ang[0])));
        flvecRotY(v, DEG2RAD(ANG2DEG(sh->ang[1])));
        sh->pos2.x = sh->pos0.x + v[0];
        sh->pos2.y = sh->pos0.y + v[1];
        sh->pos2.z = sh->pos0.z + v[2];
        if (sh->char0 % 5 == 0) {
            y = GetGroundShellHit(&sh->pos2);
            if (sh->pos2.y > y - 50.0f && sh->pos2.y < y + 50.0f) {
                v2[0] = sh->pos2.x;
                v2[1] = y;
                v2[2] = sh->pos2.z;
                w->x30 = y;
                shell08_impact_set(sh, 0, v2);
            } else if (sh->pos2.y < y && sh->pos0.y > y) {
                d = (y - sh->pos0.y) / (sh->pos2.y - sh->pos0.y);
                v2[0] = sh->pos0.x + d * (sh->pos2.x - sh->pos0.x);
                v2[1] = y;
                v2[2] = sh->pos0.z + d * (sh->pos2.z - sh->pos0.z);
                v2[1] = GetGroundShellHit((VEC3 *)v2);  /* the original's two-sided test here always takes the new height */
                y = v2[1];
                shell08_impact_set(sh, 0, v2);
            }
        }
        break;
    }
    if (sh->prim != 0) {
        switch (sh->arg) {
        case 1:
        case 4:
        case 18:
        case 21:
            flvecCopy(sh->prim->pos, &sh->pos0);
            add_prim(ot0, sh->prim, 0x40, 1);
            break;
        case 8:
            flvecCopy(sh->prim->pos, &w->x14);
            add_prim(ot0, sh->prim, 0x40, 1);
            break;
        case 10:
            return;
        default:
            flvecCopy(sh->prim->pos, &sh->pos2);
            add_prim(ot0, sh->prim, 0x40, 0);
            break;
        }
    }
    if (w->prim != 0) {
        switch (sh->arg) {
        case 0:
        case 11:
        case 12:
        case 15:
            w->prim->pos[0] = sh->pos2.x;
            w->prim->pos[1] = y + 10.0f;
            w->prim->pos[2] = sh->pos2.z;
            break;
        case 2:
        case 3:
        case 9:
        case 13:
        case 22:
        case 23:
        case 24:
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = -20.0f;
            flvecApplyMat33_2(v, &rview_mat);
            w->prim->pos[0] = sh->pos2.x + v[0];
            w->prim->pos[1] = sh->pos2.y + v[1];
            w->prim->pos[2] = sh->pos2.z + v[2];
            break;
        case 6:
            flvecCopy(w->prim->pos, &sh->pos2);
            break;
        default:
            return;
        }
        add_prim(ot0, w->prim, 0x40, 0);
    }
}
#endif
```

Notes on the draft:
- The four "G's block, unchanged" comments stand for the text of shell08_nm.c's cases 0/11/12, 5, 6 and 10 in the last
  switch. They were compared instruction block by block and differ only in `mode = 2` [asm]. Case 7 was folded into the
  L = 100 group (it is the same code).
- In type 18's second branch the original's local `y` (the register the second prim uses) ends as the second ground
  height; type 18 has no second prim, so it does not matter.
- Type 12 never reaches the "y - pos2.y > 100" branch (as in G's C with VERSION_MHG).

## 7. shell08_trans, the draw step (0x6CF020, 0x2748 bytes) [asm, all of it]

shell08_trans_sub (0x6CEF80, 0x9C bytes) is unchanged [asm, all]: no C change.

### 7.1 What changed in the common part

| G's C | MH2 |
|---|---|
| the area model (am) is looked up unless arg == 9 | unless arg is **9, 16, 20, 22, 23 or 24**: those draw only from the shared effect model eft_mdlw[0] |
| clay numbers are constants in each case | **`ci = shell08_mdl_no[sh->arg]`** (0x89D8F0) is read before the switch. Used by types 1, 2, 3, 5, 9, 13-20, 22-24. Types 0 / 11 / 12, 4, 6, 7, 8, 21 still pick their clays in code |
| switch with 12 cases | jump table 0x8DD780, 25 entries. Type 10: nothing (as G) |

### 7.2 Per type

| type | MH2 | against G |
|---|---|---|
| 0, 11, 12 | as G, with: fade length 6 frames from frame 30 for types 0 and 11, never for 12 (threshold and divisor 1000); colour key lists: type 0 from 0x89D120, types 11 **and 12** from 0x89D700; ring colour: **the alpha of each ring is replaced by the fade alpha** (`col = (alpha << 24) \| (col & 0xFFFFFF)`) | the alpha replace is new |
| 1 | as G; clay ci of the area model | |
| 2, 3, 9, 13, **22, 23, 24** | as G's group. Types 9, 22, 23, 24: effect-model clay ci at half scale. **Type 24: scale first multiplied by shell08_t24[x07]** (0x89DE00). Fade keys: type 2: 0x89D1C0; types 3, 13: 0x89D1E0; **type 23: 0x89D680 (new)**; others (9, 22, 24): 0x89D660 | |
| 4 | as G, state from w->x02 | |
| 5 | as G (billboard through rview_matY, 0x6A9D70); clay ci | |
| 6, 7 | as G | |
| 8 | as G, with: clay = **the s16 table 0x89DCD8[w->x03]** (three entries, G's 5 / 9 / 10 switch); the texture column is **w->x02** (G: (x06 >> 1) % 3); mirror on sh->x06 & 1 | |
| **14** | additive (render state 0x6C = 0); scale p->scl; turned by ang[0], ang[1]; texture scroll u = (char0 & 15) / 16, v = 1.0; area-model clay ci; colour white; render operation 2 | new |
| **15, 17** | prim 0: scale p->scl, turned by the particle's x10 / x12 / x14, area-model clay ci, white, operation 0. **Prim 1 (type 15 only): a ground shadow.** Scale p[0].scl at the prim's position; clay 50 of the effect model (byte offset 0x1B58). For each of that clay's materials, the float at +0x10 of its entry (0x4C bytes each) in the effect model's material table is set to: 0 when the shot is not falling (rate[1] >= 0) or is 3500 or more above the prim; 1 when 2000 or less above; a straight ramp between. Then flSetRenderState(0x3A + k, entry), then the clay is drawn. What state 0x3A + k means is **[guess: "material k changed"]** | new |
| **16, 20** | scale p->scl, turned by x10 / x12 / x14, effect-model clay ci; **type 20 with p->no != 0: effect-model clay 73** (byte offset 0x27EC); white, operation 0 | new |
| **18** | scale p->scl; flmatRotZXY33(ang[0], ang[1], p->x14); additive; texture scroll v = 0.1 x (char0 % 10); area-model clay ci; white; operation 2 | new (type 1's look without the z_adj) |
| **19** | scale p->scl, turned by x10 / x12 / x14; area-model clay ci; colour 0xFF808080; operation 0 | new |
| **21** | type 4's code with: state 0 fade keys **0x89D740 (new)**; the state 1 billboard is clay **4** (type 4: 7); **when x07 == 1 the x and y scales are halved** (billboard and beam) | new |

### 7.3 Draft

Stands beside G's shell08_trans in shell08_nm.c. `A2R`, `SCALE_ROWS` and EFT_MDLW are that file's.

```c
#ifdef VERSION_MH2
extern s16 shell08_mdl_no_mh2[];            /* 0x89D8F0 */
extern s16 shell08_type8_mdl_mh2[];         /* 0x89DCD8 */
extern RGBA_KEY shell08_type23_fade_mh2[];  /* 0x89D680 */
extern RGBA_KEY shell08_type21_fade_mh2[];  /* 0x89D740 */
extern f32 shell08_t24_mh2[];               /* 0x89DE00 */

void shell08_trans(PRIM *pr) {
    SHLW *sh = (SHLW *)pr->owner;
    SH08W *w = SH08_W(sh);
    SH08P *p = w->p;
    EFT_MDLW *em = eft_mdlw[0];
    EFT_MDLW *am = 0;
    void *mats;
    FLMAT m;
    FLMAT uv;
    u32 col;
    u8 alpha, cr, cg, cb;
    s16 cnt0, thr, div;
    RGBA_KEY **kp;
    RGBA_KEY *key;
    CLAY *cl;
    f32 s[3];
    f32 fa = 0.0f;
    f32 dy, a;
    s16 ci, i, n, area;
    u16 ope = 0;
    int bill, fade2;

    if (sh->stg != game_w.stage) return;
    switch (sh->arg) {
    case 9: case 16: case 20: case 22: case 23: case 24:
        break;
    default:
        area = Em_area_ck(sh->x7E);
        if (area == -1) return;
        am = game_w.area_mdlw[area];
        if (am == 0 || am->flag == 0) return;
        break;
    }
    if (em == 0 || em->flag == 0) return;
    flSetRenderState(0x60, 0);
    mats = em->mat;
    ci = (sh->arg < 25) ? shell08_mdl_no_mh2[sh->arg] : 0;
    switch (sh->arg) {
    case 0:
    case 11:
    case 12:
        cnt0 = 3;
        cb = 0xFF;
        if (sh->arg == 0) {
            kp = shell08_type0_col_data;
            thr = 30; div = 6; cg = 0xCB; cr = 0x79;
        } else {
            kp = shell08_type11_col_data;
            cg = 0xF3; cr = 0xDF;
            if (sh->arg == 11) { thr = 30; div = 6; } else { thr = 1000; div = 1000; }
        }
        if (sh->char0 < thr) {
            alpha = 0xFF;
        } else {
            fa = (1.0f / (f32)div) * (f32)(shell08_all_time[sh->arg] - sh->char0);
            alpha = (u8)(s32)(255.0f * fa);
        }
        if (pr->no == 0) {
            flSetRenderState(0x6C, 0);
            fa = 3.5f - 2.5f * fa;
            for (i = 0; i < cnt0; i++, p++, kp++) {
                s[0] = p->scl[0]; s[1] = p->scl[1]; s[2] = p->scl[2];
                if (!(sh->char0 < thr)) { s[0] *= fa; s[1] *= fa; s[2] *= fa; }
                key = *kp;
                flmatMakeScale(&m, s[0], s[1], s[2]);
                flmatRotXYZ33(&m, A2R(p->x10), A2R(p->x12), A2R(p->x14));
                flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
                if (p->no == 0) {
                    flmatMakeTrans(&uv, 0.125f * (f32)sh->x06, 0.0f, 0.0f);
                    flSetRenderState(0x19, (u32)&uv);
                    flmatMul33_2(&m, &rview_mat);
                    ope |= 2;
                    n = 0;
                    shell08_rgba(key, sh->x06, &col);
                } else {
                    n = 1;
                    if (p->no == 2) ope |= 2;
                    shell08_rgba(key, sh->char0 % 9, &col);
                }
                col = ((u32)alpha << 24) | (col & 0xFFFFFF);            /* MH2 */
                shell08_trans_sub(&am->clay[n], &m, col, ope, am->mat);
                ope = 0;
            }
        } else if (pr->no == 1) {
            p += cnt0;
            flSetRenderState(0x6C, 0);
            flmatMakeScale(&m, 4.0f * p->scl[0], 4.0f * p->scl[1], 4.0f * p->scl[2]);
            flmatRotX33(&m, A2R(p->x10));
            flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
            col = ((u32)(u8)(s32)(0.3f * (f32)alpha) << 24) | (cb << 16) | (cg << 8) | cr;
            shell08_trans_sub((CLAY *)((u8 *)em->clay + 0x2044), &m, col, 0, mats);
            flSetRenderState(0x6C, 1);
        }
        break;
    case 1:
        flmatInit(&m);
        flmatRotXYZ33(&m, A2R(sh->ang[0]), A2R(sh->ang[1]), 0.0f);
        shell08_z_adj(&m, &sh->pos0.x);
        SCALE_ROWS(m, p->scl[0], p->scl[1], p->scl[2]);
        flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
        flSetRenderState(0x6C, 0);
        flmatMakeTrans(&uv, 0.0f, 0.1f * (f32)(sh->char0 % 10), 0.0f);
        flSetRenderState(0x19, (u32)&uv);
        shell08_trans_sub(&am->clay[ci], &m, -1, 2, am->mat);
        break;
    case 2:
    case 3:
    case 9:
    case 13:
    case 22:
    case 23:
    case 24:
        if (pr->no == 1) p++;
        if (p->x02 > 0 && p->x02 < 0xB) {
            s[0] = p->scl[0]; s[1] = p->scl[1]; s[2] = p->scl[2];
            switch (sh->arg) {
            case 24:
                s[0] *= shell08_t24_mh2[sh->x07];
                s[1] *= shell08_t24_mh2[sh->x07];
                s[2] *= shell08_t24_mh2[sh->x07];
                /* fall through */
            case 9:
            case 22:
            case 23:
                cl = &em->clay[ci];
                s[0] *= 0.5f; s[1] *= 0.5f; s[2] *= 0.5f;
                break;
            default:
                mats = am->mat;
                cl = &am->clay[ci];
                break;
            }
            if (sh->arg == 2) key = shell08_type2_fade;
            else if (sh->arg == 3 || sh->arg == 13) key = shell08_type3_fade;
            else if (sh->arg == 23) key = shell08_type23_fade_mh2;
            else key = shell08_type9_fade;
            shell08_rgba(key, p->x02, &col);
            flmatMakeScale(&m, s[0], s[1], s[2]);
            flmatRotZ33(&m, A2R(p->x14));
            flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
            flmatMul33_2(&m, &rview_mat);
            shell08_trans_sub(cl, &m, col, 0, mats);
        }
        break;
    case 4:
    case 21:
        flSetRenderState(0x6C, 0);
        for (i = 0; i < 3; i++, p++) {
            if (p->x1F == 0) continue;
            bill = 0;
            fade2 = 0;
            switch (w->x02) {
            case 0:
                if (p->no != 0) continue;
                n = 0;
                flmatMakeTrans(&uv, 0.0f, 1.0f - 0.125f * (f32)(sh->char0 & 7), 0.0f);
                flSetRenderState(0x19, (u32)&uv);
                shell08_rgba(sh->arg == 4 ? fade_type4_em00_0 : shell08_type21_fade_mh2, p->x02, &col);
                break;
            case 1:
                switch (p->no) {
                case 0:
                    bill = 1;
                    n = (sh->arg == 4) ? 7 : 4;
                    break;
                case 1:
                    n = 0;
                    flmatMakeTrans(&uv, 0.0f, 1.0f - 0.125f * (f32)(sh->char0 & 7), 0.0f);
                    flSetRenderState(0x19, (u32)&uv);
                    break;
                case 2:
                    n = 1;
                    flmatMakeTrans(&uv, 0.0f, 0.1f * (f32)(sh->char0 % 10), 0.0f);
                    flSetRenderState(0x19, (u32)&uv);
                    break;
                default:
                    continue;
                }
                col = ((u32)p->x01 << 24) | 0xFFFFFF;
                break;
            case 2:
            case 3:
                switch (p->no) {
                case 1:
                    n = 0;
                    flmatMakeTrans(&uv, 0.0f, 1.0f - 0.125f * (f32)(sh->char0 & 7), 0.0f);
                    if (w->x02 == 3) fade2 = 1;
                    break;
                case 2:
                    n = 1;
                    flmatMakeTrans(&uv, 0.0f, 0.1f * (f32)(sh->char0 % 5), 0.0f);
                    break;
                default:
                    continue;
                }
                flSetRenderState(0x19, (u32)&uv);
                if (fade2) {
                    shell08_rgba(fade_type4_em00_2, p->x02, &col);
                } else {
                    col = ((u32)p->x01 << 24) | 0xFFFFFF;
                }
                break;
            default:
                continue;
            }
            s[0] = p->scl[0];
            s[1] = p->scl[1];
            if (sh->arg == 21 && sh->x07 == 1) { s[0] *= 0.5f; s[1] *= 0.5f; }
            if (bill) {
                flmatMakeScale(&m, s[0], s[1], p->scl[2]);
                flmatMul33_2(&m, &rview_mat);
            } else {
                flmatMakeScale(&m, s[0], s[1], 4.0f);
                flmatRotZXY33(&m, A2R(sh->ang[0]), A2R(sh->ang[1]), A2R(p->x14));
            }
            flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
            shell08_trans_sub(&am->clay[n], &m, col, 2, am->mat);
        }
        break;
    case 5:
        flmatInit(&m);
        flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
        flmatMul33_2(&m, &rview_matY);
        shell08_trans_sub(&am->clay[ci], &m, -1, 0, am->mat);
        break;
    case 6:
    case 7:
        /* G's cases, unchanged */
        break;
    case 8:
        if (p->x02 > 0 && p->x02 < 9) {
            flSetRenderState(0x6C, 0);
            cl = &am->clay[shell08_type8_mdl_mh2[w->x03]];
            flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
            if (sh->x06 & 1) flmatRotY33(&m, 3.1415927f);
            flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
            shell08_rgba(fade_type8_em05_0, p->x02, &col);
            flmatMakeTrans(&uv, 0.25f * (f32)w->x02, 0.125f - (1.0f / 64.0f) * (f32)p->x02, 0.0f);
            flSetRenderState(0x19, (u32)&uv);
            flmatMul33_2(&m, &rview_mat);
            shell08_trans_sub(cl, &m, col, 2, am->mat);
        }
        break;
    case 14:
        flSetRenderState(0x6C, 0);
        flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
        flmatRotXYZ33(&m, A2R(sh->ang[0]), A2R(sh->ang[1]), 0.0f);
        flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
        flmatMakeTrans(&uv, (f32)(sh->char0 & 0xF) / 16.0f, 1.0f, 0.0f);
        flSetRenderState(0x19, (u32)&uv);
        shell08_trans_sub(&am->clay[ci], &m, -1, 2, am->mat);
        break;
    case 15:
    case 17:
        if (pr->no == 0) {
            flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
            flmatRotXYZ33(&m, A2R(p->x10), A2R(p->x12), A2R(p->x14));
            flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
            shell08_trans_sub(&am->clay[ci], &m, -1, 0, am->mat);
        } else if (pr->no == 1) {
            flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
            flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
            cl = (CLAY *)((u8 *)em->clay + 0x1B58);
            dy = sh->pos2.y - pr->pos[1];
            for (i = 0; i < cl->mat_num; i++) {
                u8 *me = (u8 *)em->mat + cl->mat_no[i] * 0x4C;
                if (!(sh->rate[1] < 0.0f) || !(dy < 3500.0f)) {
                    a = 0.0f;
                } else if (dy <= 2000.0f) {
                    a = 1.0f;
                } else {
                    a = 1.0f - (dy - 2000.0f) / 1500.0f;
                }
                *(f32 *)(me + 0x10) = a;
                flSetRenderState((0x3A + i) & 0xFF, (u32)me);
            }
            shell08_trans_sub(cl, &m, -1, 0, em->mat);
        }
        break;
    case 16:
    case 20:
        flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
        flmatRotXYZ33(&m, A2R(p->x10), A2R(p->x12), A2R(p->x14));
        flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
        if (sh->arg == 20 && p->no != 0) {
            cl = (CLAY *)((u8 *)em->clay + 0x27EC);
        } else {
            cl = &em->clay[ci];
        }
        shell08_trans_sub(cl, &m, -1, 0, em->mat);
        break;
    case 18:
        flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
        flmatRotZXY33(&m, A2R(sh->ang[0]), A2R(sh->ang[1]), A2R(p->x14));
        flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
        flSetRenderState(0x6C, 0);
        flmatMakeTrans(&uv, 0.0f, 0.1f * (f32)(sh->char0 % 10), 0.0f);
        flSetRenderState(0x19, (u32)&uv);
        shell08_trans_sub(&am->clay[ci], &m, -1, 2, am->mat);
        break;
    case 19:
        flmatMakeScale(&m, p->scl[0], p->scl[1], p->scl[2]);
        flmatRotXYZ33(&m, A2R(p->x10), A2R(p->x12), A2R(p->x14));
        flmatSetTrans(&m, pr->pos[0], pr->pos[1], pr->pos[2]);
        shell08_trans_sub(&am->clay[ci], &m, 0xFF808080, 0, am->mat);
        break;
    }
    clay_attr_reset();
    SetTrnslMode(4, 5);
    flSetRenderState(0x6C, 1);
}
#endif
```

Notes on the draft:
- The type 15 shadow writes into the shared effect model's material table. On the PC that table is host memory behind
  `em->mat`; the 0x4C entry size and the +0x10 float are the PS2 layout [asm] and must be checked against how the PC's
  Material_set_sub reads materials before this block is enabled. Safe first step: draw the shadow clay without the loop.
- In type 4 / 21 state 2-3 the original sets render state 0x19 after both p->no cases (the draft does the same).
- G's `cnt1` loop for the glow ran once; the draft drops the loop.

## 8. Tables

All in game data. "pc_data line" is the exact text to add to config/mh2/pc_data.txt (same form as its two shell08 lines).
Lines already proposed in shell_route.md 1.6 are repeated only when this note changes them.

| MH2 | entry | count | read by | pc_data line |
|---|---|---|---|---|
| 0x89D7F0 | s16 | 25 | m | `shell08_time_g = 0x0089D7F0; // size:0x32 noptr` (confirmed) |
| 0x89D830 | s16 | 25 | m, trans | `shell08_all_time = 0x0089D830; // size:0x32 noptr` |
| 0x89D870 | s16 | 25 | m | `shell08_index = 0x0089D870; // size:0x32 noptr` (confirmed) |
| 0x89D8B0 | s16 | 25 | m | `shell08_step_g = 0x0089D8B0; // size:0x32 noptr` (confirmed) |
| 0x89D8F0 | s16 | 25 | trans | `shell08_mdl_no_mh2 = 0x0089D8F0; // size:0x32 noptr` (shell_route.md called it shell08_trans_mh2) |
| 0x89CAE0 | pointer | 12 | init | `shell08_body_tbl = 0x0089CAE0; // size:0x30 allptr` (**allptr**, not noptr: the words point at 0x89C6F0-0x89CA90) |
| 0x89D760 | pointer | 18 | m | `shell08_data = 0x0089D760; // size:0x48 allptr` (index 17 is type 18's key list) |
| 0x89D120 | pointer | 3 | trans | `shell08_type0_col_data = 0x0089D120; // size:0xC allptr` |
| 0x89D700 | pointer | 3 | trans | `shell08_type11_col_data = 0x0089D700; // size:0xC allptr` |
| 0x89D1C0, 0x89D1E0, 0x89D660 | RGBA_KEY | 3 each (with the end key) | trans | `shell08_type2_fade = 0x0089D1C0; // size:0x18 noptr`, `shell08_type3_fade = 0x0089D1E0; // size:0x18 noptr`, `shell08_type9_fade = 0x0089D660; // size:0x18 noptr` |
| 0x89D680 | RGBA_KEY | 3 | trans (type 23) | `shell08_type23_fade_mh2 = 0x0089D680; // size:0x18 noptr` |
| 0x89D740 | RGBA_KEY | 4 | trans (type 21) | `shell08_type21_fade_mh2 = 0x0089D740; // size:0x20 noptr` |
| 0x89D240, 0x89D350 | RGBA_KEY | 4, 3 | trans (4, 21) | `fade_type4_em00_0 = 0x0089D240; // size:0x20 noptr`, `fade_type4_em00_2 = 0x0089D350; // size:0x18 noptr` |
| 0x89D630 | RGBA_KEY | 5 | trans (8) | `fade_type8_em05_0 = 0x0089D630; // size:0x28 noptr` |
| 0x89D5A0 | pointer | 5 | trans (6) | `shell08_type6_fade_data = 0x0089D5A0; // size:0x14 allptr` |
| 0x89D5B8 | s16 | 5 | m, trans (6) | `shell08_type6_time = 0x0089D5B8; // size:0xA noptr` |
| 0x89D5C8 | s16 | 5 | trans (6) | `shell08_type6_mdl_no = 0x0089D5C8; // size:0xA noptr` |
| 0x89DCC0 | pointer | 6 | type8_init | `shell08_type8_thunder_pos = 0x0089DCC0; // size:0x18 allptr` (rows of two f32 at 0x89DB90-0x89DCBF) |
| 0x89DCD8 | s16 | 3 | trans (8) | `shell08_type8_mdl_mh2 = 0x0089DCD8; // size:0x6 noptr` |
| 0x89DE00 | f32 | 4 (two used values, then zeros) | init, impact_set, trans (24) | `shell08_t24_mh2 = 0x0089DE00; // size:0x10 noptr` |
| sub_main 0x6A9DD0, 0x6A9D70 | | | m (quake test), trans (5) | MH2's places of G's D_3F2080 and rview_matY (sub_main bss; data_map.txt has rview_matY at 0x6A9D70) |

The pointer tables' targets (key lists 0x89CFD0-0x89D75F, colour keys 0x89D0C0-0x89D11F and 0x89D6A0-0x89D6FF, type 6
fades 0x89D500-0x89D59F, strike rows) must come along with them: check how tools/gen_rt_tables.py follows `allptr` for G's
same tables before trusting the import. Sizes of the RGBA_KEY lists were counted to their -1 end key [data].

Jump tables (not imported; for reference): 0x8DD4B0 move, 0x8DD4E0 init, 0x8DD550 / 0x8DD5C0 / 0x8DD630 / 0x8DD6A0 m,
0x8DD710 h, 0x8DD780 trans.

## 9. SH08W and SHLW fields these functions use (MH2 offsets) [asm]

| field | MH2 | used by |
|---|---|---|
| w->x00 | 0x00 | type 8 strikes left (m, type8_init); type 1 ground state (m) |
| w->x01 | 0x01 | type 8 strike number; type 1 / 4 / 18 / 21 pitch byte (type1_pos_set) |
| **w->x02** | 0x02 | **state of types 1, 4, 18, 21** (m, trans); type 8 texture column 0-2 (type8_init, trans) |
| **w->x03** | 0x03 | type 8 clay pick 0-2 (type8_init, trans) |
| w->prim_no, w->prim | 0x04, 0x08 | m (add_prim), d |
| w->base | 0x0C | type8_init |
| w->x14 | **0x18** | type8_pos_set, m (type 8 prim position) |
| w->joint | 0x30 | type1_pos_set, m (Eft17_set for type 4) |
| w->x2E | 0x32 | state timer (m) |
| w->x30 | 0x34 | ground height: types 1, 15, 18 (m), type1_impact_pos |
| w->char0 | 0x38 | owner animation at spawn (m: 1, 4, 18, 21) |
| w->x36 | 0x3A | types 4, 21: frames at full length (m) |
| w->x37 | 0x3B | yaw byte (type1_pos_set) |
| w->p[] | 0x3C | m, trans |
| sh->x05 | 0x05 | only the setters and the init now |
| sh->x06 | 0x06 | types 1, 18: life (m). Types 4, 21: **0xFF = detached from the owner** (m). Type 8: bit 0 = mirror. Types 0, 11, 12: ring frame 0-7 |
| sh->xC8 (u16) | 0xCC | set to ang[1] by m each frame |
| sh->stg (u16) | 0xCE | every "on stage" test |
| owner | | be_flag +0x00, kind +0x02, x04 +0x04, mode +0x14, char0 +0x29C (through EMW's names) |

## 10. Build order

Each step builds and can be checked on its own. Steps 1-3 of shell_route.md 1.6 (SH08W layout, tables, the init and the
setters) come first; without them none of this can run.

1. **Layout and tables.** SH08W under VERSION_MH2 (x02, x03 named; x14 at 0x18). The pc_data lines of section 8.
   Check: the PC starts quest 1014 and the Rathian fireball behaves as it does today (G's m on MH2 tables, types 0-13).
2. **move, d, e, h.** Section 1 and 3 (d and e need nothing). Check: no change in 1014; a shot that hits a hunter ends.
3. **type8_init and the setters** (sections 4.2 second block, 5). Shell08_set_shl gets its stage gate; add
   Shell08_set_shl_ang. Check: builds; nothing in 1014 uses them.
4. **shell08_m** (section 6.8), with empty stand-ins for sub_88AA40 / 88AB50 / 88ABF0 / 878810 and sub_86BAD0 mapped to
   eft14_set if hits.md's body does not exist yet. Check: 1014 again (type 0: the trail, the two repeating sounds, ground
   hit, blast).
5. **shell08_impact_set** (section 4.2). Check: fireball impact in 1014 (sound, ring effects, quake, Shell09 blast).
6. **shell08_trans** (section 7.3), the type 15 shadow loop left out at first. Check: screenshots of the fireball in flight
   and fading.
7. Later: the real effect type 0x1C (0x8815F0), then the type 15 shadow materials.

## 11. What a hidden test run should show

Which monster fires which type, from every call of the four setters in game (constants read at the call sites) [asm for
the type numbers and the code addresses; the species come from docs/mh2/monsters.md's address ranges, so they are only as
sure as that table]:

| type (x07) | fired from | monster family | nearest village quest |
|---|---|---|---|
| 0 (0, 1, 2) | 0x7E7C20-0x7F0AE0 (em01 code); also 0x749478-0x74BDC0 | Rathian / Rathalos; Yian Garuga (kind 40) | **1014, 1015, 1016** |
| 1 (0, 1), with a time | 0x786C20-0x7907B0 | Plesioth (water beam; x07 1 leaves the type 10 ground line) | 1013 |
| 2 (0, 1), 3 | 0x774CD4-0x784490 | Yian Kut-Ku / Gypceros | 1006-1008, 1010 |
| 4 (0, 1), 13 | 0x768890-0x76A770 | Gravios / Basarios | - |
| 5, 6 | 0x7B3254-0x7B6CE0 | Khezu | - |
| 7 | 0x7D7ED8 file | Cephadrome | - |
| 8 (0-11) | 0x73FD04 file | Kirin | - |
| 9 (1, 3) | 0x737B2C file | Velocidrome family (Gendrome / Iodrome spit) | 1002 / 1003 only if Velocidrome's script uses it |
| 9 (0, 2), **23** (0, 1) | 0x7BBC44, 0x7BCFA0 | the small raptors (em16 family); 23 is the new one [guess: Giaprey's ice] | - |
| 10 | shell08_m, from type 1 | | 1013 |
| 11, 12 | 0x7F8240 file, 0x7FC1D0 | [guess: Fatalis, as in G] | - |
| **15** (then three **16**), **17**, **19**, **21** (0, 1; time 0x28) | 0x813040, 0x813300, 0x813850, 0x813F40 | the Blangonga / Congalala / Rajang family (which species uses which was not read) | 1011 / 1012 (Congalala) |
| **18** (0, 1), with a time | 0x837700 | the Kushala / Teostra / Lunastra family | - |
| **22** | 0x75C220 | the crab family (Daimyo Hermitaur, Shogun Ceanataur) | **1009** |
| **24** | 0x854E50, 0x856050, 0x856230 | kind 63's code [guess: Remobra] | - |
| **14, 20** | **no call found** with these numbers in game or gm_sub | unknown (not reached through the four setters with a constant type) | - |

What to look for, by quest (all hidden runs, sound muted, as the project's rules say):

- **1014 (Rathian), type 0.** After step 4: on a fireball the shell lives at most the all-time entry for type 0; it
  slows after frame 30; the trail effect runs every frame until 5 frames before the end; sound 0x3A is asked every 5th
  frame; it ends on the ground with impact kind 0 (rings 4, 9, 8, 0xB, quake 2, Shell09 number 1 or 4 by x07). A log line
  at the top of shell08_m printing arg, x07, char0 and mode is enough to see all of this. After step 6: three rings and a
  glow, the rings fading over the last 6 frames.
- **1009 (Daimyo Hermitaur), type 22.** A two-particle puff shot (drawn like type 9, from the shared effect model, so it
  needs no area model). Ends on the ground with Eft18_set2(pos, 9, 1).
- **1011 / 1012 (Congalala), types 15-21 if its script fires them.** Type 15 arcs, falls no faster than 300 per frame,
  has a ground shadow prim, and on landing starts three type 16 pieces at yaw +0, +0x6000, +0xA000 with pitch 0xE000.
  With the stand-ins of step 4, no dust shows. Trace Shell08_set_* first to see which of the family's four functions
  Congalala really runs.
- **1013 (Green Plesioth), type 1.** The beam follows the mouth joint through three states kept in w->x02; with x07 == 1
  it starts a type 10 shell where it first meets the ground.

Types 14 and 20 cannot be exercised until a caller is found; their code can still be built.

## 12. Not done / still guessed

- Who sets shell modes 7, 8, 9 (section 1).
- Effect type 0x1C (0x8815F0) and the eft14 setter 0x86BAD0's later part; the meaning of render state 0x3A + k.
- shell08_type1_impact_pos, shell08_z_adj and shell08_rgba in MH2 were not compared line by line.
- The 5th argument of Em_se_req2 changed at several call sites (1 to 0xF, 8 to 7, 7 to 5); what it selects was not read.
- The species column of section 11 (from address ranges), and whether any em_cmd script fires types 14 or 20 through a
  path that is not one of the four setters.
- The drafts were not compiled.
