# MH Dos: the monster command opcodes that are still stand-ins (em_cmd, part 2)

Research only (2 Dec 2026). Follows docs/mh2/em_cmd.md (read that first: stream format, lengths, stage maps). Written from our
own disassembly of the owner's disc (build/mh2/game.elf, sub_main.elf, gm_sub.elf, read with objdump one function at a time)
and our C (src/game/em/em_cmd_nm.c, src/game/em/em_core_nm.c, include/mh2_emw.h). Community mh2-decomp not opened. Nothing
was built or run. No original bytes or listings are in this file; the C below is ours, written from reading the code, and
**not compiled**.

Marks: **[asm]** = read instruction by instruction for this doc (whole handler unless it says "part"). **[guess]** = a reasoned
guess. Offsets are MH2's EMW (0x9D0 bytes); the name after it is the field in include/mh2_emw.h (xNNN = MH1 offset NNN).
Not covered here: 0x3F's route part and 0xFF cases 4 / 5 (docs/mh2/shell_route.md).

## 0. Findings that change the picture (read first)

1. **Two EMW fields look misplaced in include/mh2_emw.h.** [asm]
   - **x754 (the f32[3] every "angle to a point" call starts from) is at 0x6A0, not 0x6A8.** The handlers of 0x14, 0x20, 0x78
     and em01_horm_init (game 0x70B070, which is our em01_horm.c line for line) all pass EMW+0x6A0 to Em_Calc_angY where our C
     passes em->x754. The header has it in an overlay at 0x6A8 ("no votes, as the field before"). At 0x6A8 its third float
     lies over x762 (0x6AE), x765 (0x6B1) and dmg[0] (0x6B2), so on the PC a write of x754 can damage those. Fix:
     `EMW 754 6A0` in config/mh2/struct_map.txt, then `mh2_structs.py gen`. (The same overlay puts home[3] at 0x690, which lies
     over x74C at 0x698: one of those two is wrong as well; not traced.)
   - **x88B (command flag 1) is at 0x7DF, not 0x437.** Flag 1 of 0x0C / 0x0D / 0x2B reads and writes EMW+0x7DF; it sits between
     x88A (0x7DE) and x88C (0x7E0), and 308 instructions in game touch it. The header's 0x437 came from 2 votes; em29_init
     (game, around 0x73D18C) stores to 0x7DF and to 0x437 in the same run, so the vote paired the wrong store. On the PC this is
     harmless (all code is ours and 0x437 is a spare byte) but it blocks byte matches. Fix: `EMW 88B 7DF u8`.
2. **0x05 needs no change.** MH2's 0x702EE0 is the first half of our em_type_act_set (refresh the target, by x8C3) and
   0x702CD0 is the second half (the per-kind switch). Our C already does both. Only the per-kind switch differs (section 5).
3. **0x48 is a different mechanism**, not just a width: MH2 pauses the *script* for N ticks; G set the action timer work08.
4. **0x72 is "quest 25001 and online"**, and 0x74 never clears x949 (em_cmd.md said it did). Offline both are always false.
5. **0x73 and 0x79 are not "no entry runs" offline:** the value they select on is 0 offline / for the Rathian, so an entry
   with value 0 runs. The stand-ins take the else branch instead.
6. **0x54 has no extra test** (same as G). **0x45** has two new tests. **0x52** has one that matters offline (0x734260) and
   lost G's random fallback. **0x41** is the same three kinds as G; two of them heal 10% now.
7. The "extra player test" sub_main 0x3B5A40 is a **team test** that only does anything in quest 25001 online: the byte at
   +0x409 of both PLW and EMW is a team number, written only when 0x39E400() is 1 (sub_main 0x39F400, 0x3B81F0). Offline it is
   0 everywhere and the test never removes a player. [asm for the function and the two writers; "no other writer" is from a
   search for that displacement in game, sub_main, gm_sub: guess]

## 1. Shared helpers for the drafts

```c
/* raw MH2-only fields (no MH1 name) */
#define MH2_EM_CMD_TM(em)  (*(s16 *)((u8 *)(em) + 0x994))   /* script pause, ticks (0x48) */
#define MH2_EM_TEAM(em)    (((u8 *)(em))[0x409])            /* team number, 0 offline */
#define MH2_PL_TEAM(pl)    (((u8 *)(pl))[0x409])

/* sub_main 0x39E400: the online-only quest 25001 in an online session (rt_mh2_quest.c already names it) */
static int mh2_team_quest(void) { return quest_w.x08 == 25001 && Online_ck() == 1; }   /* u16 at 0x5D8268 */

/* sub_main 0x3B5A40(a, b, c): both teams set -> 1 when they have the same low bit; else 1 when c == 0 */
static int sub_main_func_003B5A40(u8 a, u8 b, u8 c)
{
    if (a != 0 && b != 0)
        return ((a ^ b) & 1) == 0;
    return c == 0;
}

/* an ordered select, as MH2's 0x73 / 0x75 / 0x79 (and 0x76 / 0x7A) are compiled: entries are sorted upwards; an entry
   equal to cur runs; a smaller one is stepped over; a larger one ends the search at the else / end.
   hdr = bytes from the count to the first value (3; 0x79: 4). *hit says whether an entry matched. */
static u8 *mh2_sel_ord(EMW *em, u8 *p, int code, int hdr, u8 cur, int *hit)
{
    u8 *r;
    u8 n, v;
    s32 i;
    u16 more;

    *hit = 0;
    switch (*p++) {
    case 0:
        n = *p;
        p += hdr;
        for (i = 0; i < n; i++) {
            v = *p++;
            if (v == cur) {
                *hit = 1;
                break;
            }
            if (v < cur) {
                r = cmd_end_search(em, p, code, 3);
                p = r + 2;
                if (r[1] == 2 || r[1] == 3)
                    break;
            } else {
                more = 1;
                do {
                    p = cmd_end_search(em, p, code, 3);
                    if (p[0] == code && (p[1] == 2 || p[1] == 3))
                        more = 0;
                    p = next_cmd_search(em, p);
                } while (more);
                break;
            }
        }
        break;
    case 1:
        p += 1;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, code, 3);
            if (p[0] == code && p[1] == 3)
                more = 0;
            p = next_cmd_search(em, p);
        } while (more);
        break;
    case 3:
        break;
    }
    return p;
}
```

The existing mh2_sel (equality only, walks every entry) gives the same result while a script's entries are sorted, which the
original code assumes. mh2_sel_ord is the original's order of tests. [asm: 0x73, 0x75, 0x79 all have this shape]

## 2. The selects

### 0x73, em_cmd_op73, game 0x7318F0 [asm]

- Layout: `73 00 n x x v0 body 73 01 v1 body ... [73 02 else-body] 73 03`. c0 = 6 bytes, c1 = 3, c2 / c3 = 2.
- Reads EMW+0x89D (x949) & 0x7F. On a match it writes x949 &= 0x80 (keeps bit 7, clears the value).
- What the value is: gm_sub em_move (0x904CF0, near 0x905550) writes x949 once per tick, **only when the monster's team byte
  (+0x409) is not 0**: 0x88 when byte EMW+0x9A1 is set, else the number sub_main 0x3B5880 returns with bit 7 added (0 clears
  it). 0x3B5880 looks through the four hunters for one on the monster's team doing one particular action with items
  688-694 and returns 1, 2, 3... [asm for em_move's stores; 0x3B5880 read in part]. Guess: an order a team-mate gives the
  monster in quest 25001. em_init (gm_sub 0x904848) clears x949.
- **Offline the value is always 0**, so the entry with value 0 runs if there is one; otherwise the else.
- G: no such opcode. Today: no entry runs (wrong when a script has a 0 entry).

```c
u8 *em_cmd_op73(EMW *em, u8 *p)
{
    int hit;
    p = mh2_sel_ord(em, p, 0x73, 3, em->x949 & 0x7F, &hit);
    if (hit)
        em->x949 &= 0x80;
    return p;
}
```

### 0x75, game 0x72A370 [asm]

- Layout as 0x73 (c0 6, c1 3).
- Reads EMW+0x8AF (x95B), nothing written. x95B is the **quest's monster entry byte +6** (Em_direct_set, sub_main near
  0x3A3F68, copies it; our f_quest_nm.c and rt_em.c already do: `x95B = q->x06`). Several kinds use it as a variant number
  (em16, em03, em09, em19 inits read it). So 0x75 is "select on the spawn entry's variant byte".
- G: no such opcode. Today: no entry runs.

```c
u8 *game_func_0072A370(EMW *em, u8 *p)
{
    int hit;
    return mh2_sel_ord(em, p, 0x75, 3, em->x95B, &hit);
}
```

### 0x79, game 0x72A970 [asm]

- Layout: `79 00 n arg x x v0 body 79 01 v1 body ... 79 03`. c0 = 7 bytes, c1 = 3. Header is 4 bytes: count, **an argument
  byte**, two unused.
- Reads EMW+0x3D0 (x3CC, the kind's entry in em_prog_tbl), calls its slot +0x10 as `u8 f(EMW *, u8 arg)`; a null slot gives 0.
  Selects on the result (low byte), ordered. Writes nothing itself.
- Slot +0x10 per kind (em_prog_tbl, gm_sub 0x90DE10, read for all 74 kinds) [asm / table]:

| slot +0x10 | kinds |
|---|---|
| gm_sub 0x90A9C0, returns 0 | 0-3, 6-11, 14, 17-24, 26-29, 31, 33, 34, 36-44, 46, 47, 49, 50, 54, 56, 60, 63-65, 68, 69, 71 |
| game 0x7C8030 | 4, 5, 32 |
| game 0x79EFE0 | 12, 25, 70 |
| game 0x7C0AF0 | 13, 16, 30, 35 |
| game 0x7B8710 | 15, 45 |
| game 0x761B70 | 48, 66, 67, 73 |
| game 0x81AA90 | 51, 52, 53, 61, 62 |
| game 0x8281F0 / 0x840270 / 0x853610 | 55 / 57 / 59 |
| game 0x849C60 | 58, 72 |

- **The Rathian (kinds 1, 11, 37, 41, 42, 49) has the default: the value is 0**, so an entry with value 0 runs.
- 0x79EFE0 (kind 12) was read in part: arg 0 gives 0 / 1 / 2 by the monster's stage group (a long list of stages), arg 1
  another branch using x95B. The other eight were not read. [asm part]
- G: no such opcode. Today: no entry runs.

```c
/* per kind: slot +0x10 of em_prog_tbl. Only the default (0) is written; add the others as their kinds are ported. */
static u8 mh2_kind_value(EMW *em, u8 arg)
{
    (void)arg;
    switch (em->kind) {
    /* case 12: case 25: case 70: return game_func_0079EFE0(em, arg);  ... */
    default:
        return 0;
    }
}
u8 *game_func_0072A970(EMW *em, u8 *p)
{
    int hit;
    u8 cur = (p[0] == 0) ? mh2_kind_value(em, p[2]) : 0;   /* p[0] sub-byte, p[1] count, p[2] arg */
    return mh2_sel_ord(em, p, 0x79, 4, cur, &hit);
}
```

## 3. The online-only tests

### 0x72, game 0x7317C0 [asm]

- Layout: `72 00 body [72 01 else] 72 02`, no operand, c0 = 2.
- Passes when sub_main 0x39E400() == 1: **the quest number (u16 at 0x5D8268) is 25001 and Online_ck() is 1**. Reads nothing
  of the monster. Offline, and on every other quest: false.
- Today: constant false. That is right for the PC; the draft only makes it exact.

```c
MH2_COND(game_func_007317C0, 0x72, 0, mh2_team_quest())
```

### 0x74, game 0x731AF0 [asm]

- Layout: `74 00 n body [74 01 else] 74 02`, one operand byte, c0 = 3.
- Passes when 0x39E400() == 1 **and** n < (x949 & 0x7F). On that path it first calls sub_main 0x39F150(em, x949 & 0x7F).
  That function always returns 1, so the handler's "if it did not return 1, clear x949's value" is dead code: **x949 is never
  cleared here** (correction to em_cmd.md).
- 0x39F150(em, v) [asm]: does nothing when x8C3 (0x817) is set, when byte EMW+0x9A0 is 255, or when v >= 8. Else it adds
  10 / 15 / 20 / 25 / 30 to byte EMW+0x9A0 (capped at 90) by the level byte 0..4 of the monster's team (a 16-byte record per
  team at 0x5D83F2, team index = sub_main 0x39E450(EMW+0x409)). Guess: a team-battle gauge of the monster.
- Offline: false, nothing written. Today: constant false (right offline).

```c
/* sub_main 0x39F150: quest 25001 only; raises the byte at EMW+0x9A0 (not written here: needs the team records at 0x5D83F2) */
int sub_main_func_0039F150(EMW *em, u8 v);
u8 *game_func_00731AF0(EMW *em, u8 *p)
{
    u8 *q = p;
    switch (*q++) {
    case 0: {
        u8 n = *q++;
        u8 cur = em->x949 & 0x7F;
        if (mh2_team_quest() && n < cur) {
            sub_main_func_0039F150(em, cur);    /* always 1: the body runs */
        } else {
            CMD_SKIP(em, q, 0x74);
        }
        break;
    }
    case 1:
        q = else_ck(em, q, 0x74);
        break;
    }
    return q;
}
```

## 4. The angle tests (all need x754 at 0x6A0, section 0)

Common to 0x14, 0x20, 0x78 [asm]: they need a player target, i.e. x827 (0x779) == 1, x828 (0x77A, u16) == 0 and x829
(0x77C, u16) != 0xFFFF. Then: em_pl_pos_set(em, low byte of x829, a); World_calc2(player_work[x829].stg, a, b);
ang = Em_Calc_angY(EMW+0x6A0, b); d = (ang - em->ang[1]) & 0xFFFF. Nothing is written (0x42 / 0x69 write through
cmd_target_kind_set).

### 0x78, game 0x72FC20 [asm]

- Layout: `78 00 lo hi body [78 01 else] 78 02`, c0 = 4.
- Passes when there is a player target and lo x 256 <= d <= hi x 256 (d unsigned, **not** folded to +-180: a sector measured
  one way round from the monster's facing, in 1/256 turns). No target: false.
- Shape is 0x14's (including the inlined "empty body, jump over the else" that our 0x14 C has; MH2_COND gives the same
  result because the next command is then the `78 01` marker, whose handler does the same skip).
- G: none. Today: constant false.

```c
static int mh2_pl_ang(EMW *em, u16 *d)      /* 0: no player target */
{
    f32 a[3], b[3];
    u16 t = em->x829;

    if (em->x827 != 1 || em->x828 != 0 || t == 0xFFFF)
        return 0;
    em_pl_pos_set(em, (u8)t, a);
    World_calc2(player_work[t].stg, a, b);
    *d = (u16)(Em_Calc_angY(em->x754, b) - em->ang[1]);
    return 1;
}
static int op78_pass(EMW *em, u8 *q)
{
    u16 d;
    return mh2_pl_ang(em, &d) && d >= (u16)(q[0] << 8) && d <= (u16)(q[1] << 8);
}
MH2_COND(game_func_0072FC20, 0x78, 2, op78_pass(em, q))
```

### 0x14, em_cmd_angle_ck, game 0x7287E0 [asm]

- Layout unchanged: `14 00 deg ...`, c0 = 3.
- Two differences from G's C: the degree byte is **unsigned** (G: signed), and the target test is on the u16 x829
  (`!= 0xFFFF`; our C copies x829 into a u8 and compares with -1U, which is always true, and on MH2 would also cut a
  monster index). The rest is the same: fold d to 0..0x8000, convert the byte with (int)(0.5 + 65536 x deg / 360), and
  **skip the body when d < that** (the body runs when the player is *outside* the cone; same sense as G).
- Draft: in em_cmd_angle_ck under VERSION_MH2 replace the cast `*(s8 *)var_s2` with `*(u8 *)var_s2`, and the condition
  with `mh2_pl_ang(em, &d)` followed by G's fold and compare.

### 0x20, em_cmd_pl_ang_sel, game 0x7297A0 [asm]

- Layout unchanged: `20 00 n x x v0 body 20 01 v1 body ... [20 02 else] 20 03`, c0 = 6, c1 = 3.
- G: looked only at the first entry, against the stored x904[x844] and a degree value. **MH2 is a real select**: no player
  target -> go to the else / end. Else d as above (unsigned, not folded); the first entry with **d <= v x 256** runs; when no
  entry does, it ends after the last marker it stepped over (as the other selects).

```c
#ifdef VERSION_MH2
u8 *em_cmd_pl_ang_sel(EMW *em, u8 *p)
{
    u8 *r;
    u8 n;
    u16 d, more;
    s32 i;

    switch (*p++) {
    case 0:
        n = *p;
        p += 3;
        if (!mh2_pl_ang(em, &d)) {
            more = 1;
            do {
                p = cmd_end_search(em, p, 0x20, 3);
                if (p[0] == 0x20 && (p[1] == 2 || p[1] == 3))
                    more = 0;
                p = next_cmd_search(em, p);
            } while (more);
            break;
        }
        for (i = 0; i < n; i++) {
            u16 lim = (u16)(*p++ << 8);
            if (d <= lim)
                break;
            r = cmd_end_search(em, p, 0x20, 3);
            p = r + 2;
            if (r[1] == 2 || r[1] == 3)
                break;
        }
        break;
    case 1:
        p += 1;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, 0x20, 3);
            if (p[0] == 0x20 && p[1] == 3)
                more = 0;
            p = next_cmd_search(em, p);
        } while (more);
        break;
    case 3:
        break;
    }
    return p;
}
#endif
```

### 0x42, em_cmd_horm_pos_ang_ck, game 0x72CCA0, and 0x69, game 0x72CF20 [asm, test part; the skip tail by shape]

- Layout unchanged: one degree byte, c0 = 3.
- Differences from G: **first** `cmd_target_kind_set(em, em->tgt_pos)` (tgt_pos is 0x888), so the angle is to the target as
  it is now; the degree byte is unsigned. Then as G: Em_Calc_angY(em->pos, em->tgt_pos) against ang[1], folded; 0x42 skips
  the body when d < limit; 0x69 skips when d < limit and limit < 0x4000.
- Draft: under VERSION_MH2 add the call as the first line of case 0 in em_cmd_horm_pos_ang_ck and game_func_0058A020, and
  read the byte as u8. Note cmd_target_kind_set rewrites x881 / x882 / x883 and, for a player target, x617 / x3B0.

## 5. 0x05 (inline in em_cmd_ck; game 0x702EE0 -> 0x702CD0) [asm]

- Layout unchanged: `05 a b c`, 4 bytes: x82B (0x77F) = c; when x8C3 (0x817) == 0 call 0x702EE0(em, a, b, 1); then ret_cmd.
- 0x702EE0: `x8C3 == 0 ? cmd_target_kind_set(em, tgt_pos) : target_kind_set(em, tgt_pos)`, then 0x702CD0(em, a, b, 1).
  0x702CD0: a switch on the kind (jump table game 0x8EC3B0, 74 entries) to the kind's act_set. **That is our em_type_act_set**
  (src/game/em/em_core_nm.c), which already does the refresh. Nothing to do in the opcode.
- What does differ is the kind table. Groups that share one act_set in MH2 (names from the symbol file are not reliable
  here, so groups only): {0, 10, 18, 29: plain em_act_set} {1, 11, 37, 41, 42, 49} {2, 36, 71} {3, 69} {4, 5, 32}
  {6, 20, 38, 39} {7, 50} {8, 34} {9, 23} {12, 25, 70} {13, 16, 30, 35} {14, 26, 43, 44} {15, 45} {17, 22, 47} {19, 24}
  {21, 46} {27, 28, 31} {33} {40} {48, 66, 67, 73} {51, 52, 53, 61, 62} {54, 60, 64, 65} {55} {56} {57} {58, 72} {59} {63}
  {68}. Against G's switch: **kind 29 goes to plain em_act_set** (G: em29_act_set), **kind 48 has its own family** (G: with
  17), kinds 51-73 are new. The Rathian's group is G's.

## 6. Flags 8-10 of 0x0C / 0x0D / 0x2B [asm, all three handlers and their jump tables]

- 0x0C em_cmd_flag_set game 0x727E30 (`0C flag value`, 3 bytes), 0x0D em_cmd_flag_clear 0x727FF0 (`0D flag`, 2 bytes),
  0x2B em_cmd_flag_ck 0x72AF60 (`2B 00 flag value`, c0 = 4 bytes). Lengths are G's.
- Flag numbers, MH2 place, and the rule:

| flag | field (MH2) | condition | G |
|---|---|---|---|
| 1 | EMW+0x7DF (x88B, see section 0) | - | same field |
| 2 | 0x814 x8C0 | - | same |
| 3 | 0x965 x9E1 (set stores it signed; ck reads it signed against the unsigned byte) | - | same |
| 4 | 0x78E x83A | - | same |
| 5 | **EMW+0x438 = ex[0]** | kind 7 or 50; set / clear also need x8C3 == 0 | G: ex[0x18] (MH1 0x45C) |
| 6 | 0x47C = ex[0x44] | kind 15 or 45; set / clear need x8C3 == 0 | same |
| 7 | 0x47D = ex[0x45] | same as 6 | same |
| **8** | **EMW+0x438 = ex[0]** | **kind 55**; set / clear need x8C3 == 0 | new |
| **9** | **EMW+0x438 = ex[0]** | **kind 58 or 72**; set / clear need x8C3 == 0 | new |
| **10** | 0x882 x92E = 0xFFFF | **0x0D only** | new |

- Flag 0 means "all": set runs 1..10 (10 does nothing in set), **clear runs 1..10, so `0D 00` also forgets the previous
  stage (x92E)**. G ran 1..7.
- 0x2B: flags 8 / 9 compare ex[0] with the value for those kinds (pass when equal); for another kind the result is left as
  it was (uninitialised in the original, as G's flags 5-7; keep `ok` as our C has it, but give it a start value of 1 on the
  PC so the test is false). 0x2B does not test x8C3.
- Flag 5 on the PC: kind 7 runs G's em07 C, which keeps this flag at ex[0x18]. Leave flag 5 as it is until MH2's em07 is
  ported; only add 8, 9, 10. [the ex[0] place is asm; "leave it" is advice]

```c
/* em_cmd_flag_set: n = MH2V(7, 10) for flag 0, and in the switch: */
#ifdef VERSION_MH2
            case 8:
                if (em->kind == 55 && em->x8C3 == 0) ex[0] = val;
                break;
            case 9:
                if ((em->kind == 58 || em->kind == 72) && em->x8C3 == 0) ex[0] = val;
                break;
#endif
/* em_cmd_flag_clear: the same two with 0, and */
#ifdef VERSION_MH2
            case 10:
                em->x92E = EM_STG_NONE;
                break;
#endif
/* em_cmd_flag_ck: */
#ifdef VERSION_MH2
        case 8:
            if (em->kind == 55) ok = ex0 == val ? 0 : 1;      /* ex0 = em->ex[0] */
            break;
        case 9:
            if (em->kind == 58 || em->kind == 72) ok = ex0 == val ? 0 : 1;
            break;
#endif
```

## 7. 0x41, em_cmd_em_hp_vital_add, game 0x72CB70 [asm]

- Layout unchanged: `41 v`, 2 bytes. Acts only when v == 0.
- Kind 27: em_hp_add(em, (int)(0.15 x x792)) as G. **Kinds 28 and 31: 0.10 x x792** (G: 0.15 for all three). x792 (max HP)
  is 0x6DE, s16. No other kinds (em_cmd.md's "more kinds" was wrong).

```c
    case 0x1B:
        if (v == 0) em_hp_add(em, (s32)(0.15f * (f32)em->x792));
        break;
    case 0x1C:
    case 0x1F:
        if (v == 0) em_hp_add(em, (s32)(MH2V(0.15f, 0.1f) * (f32)em->x792));
        break;
```

## 8. The player tests 0x45, 0x52, 0x53, 0x54

### 0x45, em_cmd_pl_fishing_ck, game 0x72D2E0 [asm]

- Layout unchanged, no operand. Writes x844 (0x798) on a pass.
- G: every live hunter on the monster's stage with flag 0x80000 (pl_flag_ck) is a candidate; pick list[x39A % n].
- MH2 adds two things: (1) it counts the live hunters on the monster's stage, and **as soon as the count reaches 2 the test
  fails** (it only works with exactly one hunter there, whoever the second one is); (2) a candidate must also have
  **Kaeru_ck(pl) == 1** (sub_main 0x325270: one of the 128 64-byte objects at 0x5AFD70 is live, type 22, state 1 and owned
  by this hunter; the frog bait, as in our em21 C).

```c
    case 0:
        n = 0; here = 0;
        for (i = 0, pl = player_work; i < 4; i++, pl++) {
            if (pl->be_flag == 0 || Pl_stg_ck_tw(em, pl) == 0)
                continue;
            if (++here >= 2) {          /* MH2: two hunters on the stage: never */
                n = 0;
                break;
            }
            if (pl_flag_ck(pl, 0x80000) != 0 && Kaeru_ck((s32)pl) == 1)
                list[n++] = i;
        }
        if (n != 0) {
            em->x844 = list[em->x39A % n];
        } else {
            CMD_SKIP(em, q, 0x45);
        }
        break;
```

### 0x52, em_cmd_all_pl_target_sel, game 0x72DBF0 [asm]

- Layout unchanged: 1 byte, no sub-byte. Reads x88F (0x7E3, the bit per hunter), x918[] (0x86C, hate), x8C4[] (0x818),
  pl_num (0x6ADCEE). Writes x844 (0x798).
- The three passes are G's (hate >= 50000, then >= 30000, then anyone in x88F; ties by x8C4, last pass by highest hate and
  "none" when the best hate is 0). Differences:
  1. In **each** pass a hunter is a candidate only if `sub_main_func_003B5A40(em team, hunter team, 1) != 1` (not a
     team-mate; always true offline) **and `game_func_00734260(em, hunter's stage)`** (the monster may go to the stage the
     hunter is on; its own stage always counts).
  2. **G's last resort is gone**: when nothing was chosen G took a random hunter from x88F; MH2 stores x844 = -1.
- This one was seen in the Rathian's trace, and (1) matters offline: a hunter who has left for a stage the Rathian may not
  enter is no longer chosen.

```c
#ifdef VERSION_MH2
#define MH2_SEL52_OK(i) (sub_main_func_003B5A40(MH2_EM_TEAM(em), MH2_PL_TEAM(&player_work[i]), 1) != 1 && \
                         game_func_00734260(em, player_work[i].stg))
#else
#define MH2_SEL52_OK(i) 1
#endif
/* add `&& MH2_SEL52_OK(i)` to the three list-building tests, and replace the `if (v == 0xFF) { ...random... }` block
   with nothing under VERSION_MH2 (em->x844 = v stores 0xFF = -1). */
```

### 0x53, em_cmd_samestage_pl_target_sel, game 0x72E010 [asm]

- Same as G but for one thing: when it builds the mask of hunters (in x88F, on the monster's stage, alive) it also needs
  `sub_main_func_003B5A40(em team, hunter team, 1) != 1`. Offline that never changes anything. The passes, the random pick
  from the mask when the best hate is 0, and "x844 = -1 when the mask is empty" are G's.
- Draft: add the team test to the mask loop; low value.

### 0x54, em_cmd_target_pl_samestage_ck, game 0x72E450 [asm]

- **No change from G**: x844 != -1, Pl_stg_ck_tw(em, that hunter) and the hunter alive. em_cmd.md listed it with the others
  because of its shape score; that was the player stride (0x970) only. Nothing to do.

## 9. 0x83 (and 0x2D), em_cmd_range_ck, game 0x7307D0 [asm]

- Layout unchanged: `83 00 n ...`, entries ended by `83 FF`.
- G: f = x8C4[x844 & 15] (the stored distance to hunter x844), or -1 when x844 is -1.
- MH2: when x844 != -1 **and byte EMW+0x997 (x881, the target kind in force, copied from x827 by cmd_target_kind_set) is
  13**, f = flvecCalcDistance(em->pos, em_work[x844].pos): the 3D distance to **another monster** (em_work is 0x5EC580,
  stride 0x9D0). Otherwise as G. The rest (store f in x3AC at 0x3B0, walk the n limits at x810.. (0x764), store the band in
  x82A at 0x77E, step over that many entries) is G's.
- So the 3D path is only the monster-targets-monster mode (0x06 mode 13). It needs two things outside this opcode that our
  C does not have yet [asm, read in part]:
  - cmd_target_kind_set (game 0x704120) has 14 modes; **mode 13**: only when x882 == 0; x883 == 0xFFFF -> x617 = -1,
    x3B0 = 0; else (when x888 == 1 and x844 != -1: x829 = x883 = x844 % 20) x617 = x829, x3B0 = &em_work[x617],
    em_pl_pos_set(em, x617, pos).
  - em_pl_pos_set (game 0x706050) starts with: when x881 == 13, copy em_work[index].pos (index 0xFF: return 0).
- A Rathian on 1014 does not use mode 13 unless its script has `06 0D`; low value.

```c
        if (t == -1) {
            f = -1.0f;
#ifdef VERSION_MH2
        } else if (em->x881 == 13) {
            f = flvecCalcDistance(em->pos, em_work[t].pos);
#endif
        } else {
            f = em->x8C4[t & 0xF];
        }
```

## 10. 0x48, em_cmd_timer_set, game 0x72D780, and everything that reads its timer [asm]

- Layout unchanged: `48 n`, 2 bytes. MH2: the u16 at **EMW+0x994** = n (no x 30). G: work08 = n x 30.
- EMW+0x994 has no field in include/mh2_emw.h (it is inside _pad98E). **All its users in game, sub_main, gm_sub and main**
  (searched by displacement; four instructions):
  1. 0x48 writes it.
  2. reset_flag_ck (game 0x734100) clears it, next to x839 / x84E / x83B, when x84E is set.
  3. **game 0x709A90(em)**, a new 0x50-byte function, reads it signed and counts it down:

```c
/* game 0x709A90: the only caller of em_cmd_ck in MH2; every monster main calls this where G had the three lines inline */
void game_func_00709A90(EMW *em)
{
    if (MH2_EM_CMD_TM(em) > 0) {
        MH2_EM_CMD_TM(em)--;
    } else if (em->x839 != 0) {
        em_cmd_ck(em);
        em->x839 = 0;
    }
}
u8 *em_cmd_timer_set(EMW *em, u8 *p)
{
#ifdef VERSION_MH2
    MH2_EM_CMD_TM(em) = *p;
#else
    em->work08 = *p * 30;
#endif
    return p + 1;
}
/* reset_flag_ck, inside the if: */
#ifdef VERSION_MH2
        MH2_EM_CMD_TM(em) = 0;
#endif
```

- What it means: in G the script set the *action* timer (work08, which the next action counts down). In MH2 the script
  **pauses itself**: for n calls of 0x709A90 no command runs, and a pending "run the script" request (x839) is kept, not
  lost. The count goes down on every call, also when x839 is 0. n is at most 255 ticks (about 8.5 s at 30 per second if the
  main calls it every tick; em01_main calls it only in one branch of its state switch, so guess).
- 0x709A90 has 30 callers, one per code family: em01, em02, em03, em04, em07, em08, em09, em12, em14-em21, em27, em29, em33
  mains and 11 unnamed MH2 mains (0x74DFC0, 0x7588C0, 0x817CD0, 0x825B80, 0x836470, 0x83AE60, 0x83F680, 0x8489D0, 0x851C90,
  0x856DF0, 0x85BA20). em_cmd_ck itself has exactly one caller (0x709A90).
- **What a build agent must change besides the opcode:** every place in the monster mains our MH2 PC build compiles that
  reads `if (em->x839 != 0) { em_cmd_ck(em); em->x839 = 0; }` (em01_aif.c, em27a.c, em03.c, em04b.c, em09c.c, em16a.c,
  em18b.c, em19b.c, em29.c, em33.c, em40_g.c and the _nm / _rNN twins: 34 files name em_cmd_ck) becomes
  `game_func_00709A90(em)` under VERSION_MH2. A macro in include/em_cmd.h keeps it to one line per site:
  `#define EM_CMD_TICK(em)` = the call on MH2, the three lines otherwise. Without this the pause cannot work: gating inside
  em_cmd_ck loses the pending x839, which the caller clears.
- Also: under VERSION_MH2 the opcode must **stop writing work08**. With G's `n x 30` in work08 the following action waits
  n seconds *and* (once the gate exists) the script would pause too.
- Not checked: whether any MH2 action still expects work08 to have been set by a script (G scripts used 0x48 before a wait
  action). MH2's scripts are MH2's own data, so they should not; guess.

## 11. Suggested order for a Rathian / ground hunt on quest 1014

Opcodes the Rathian's program was seen to run (em_cmd.md section 5) are marked *seen*.

1. **x754 at 0x6A0** (section 0). Not an opcode, but it is under 0x14 / 0x20 / 0x78 and under em01's own turning code, and
   at 0x6A8 it can overwrite dmg[0]. Check and fix first.
2. **0x52** (*seen*): the 0x734260 test and no random fallback. Decides who the Rathian chases and when it gives up.
3. **0x48 with the 0x709A90 gate**: pacing of every script that waits. Touches every monster main, so do it as one change.
4. **0x20 and 0x14**: live angle to the hunter; 0x20 is the usual "which side is the hunter on" select before an attack.
5. **0x42 / 0x69**: refresh the target before the angle (one line each).
6. **0x79 and 0x73** as real selects (value 0 for the Rathian / offline), then **0x75** (the spawn entry's variant byte).
   Cheap, and wrong today whenever a script has a 0 entry.
7. **0x78**: sector test; write it with 0x20 (same helper).
8. **0x0D flag 10** (and flag 0 = all now forgetting the previous stage); flags 8 / 9 only for kinds 55, 58, 72.
9. **0x45** (frog bait; kind 21's family), **0x41** (kinds 27, 28, 31), **0x53** team test: not the Rathian.
10. **0x83's 3D path** with cmd_target_kind_set / em_pl_pos_set mode 13: only for monster-targets-monster scripts.
11. **0x72 / 0x74**: quest 25001 online only; the stand-ins are already right offline. **0x05, 0x54**: nothing to do.
12. x88B at 0x7DF: only for byte matching.

## What is verified and what is not

- [asm], whole handler: 0x73, 0x75, 0x79, 0x72, 0x74 (+ 0x39E400, 0x39F150, 0x39E450, 0x3B5A40), 0x78, 0x20, 0x14's test
  part, 0x0C, 0x0D, 0x2B (with their jump tables), 0x41, 0x45 (+ Kaeru_ck), 0x52, 0x53, 0x54, 0x83, 0x48, 0x709A90,
  reset_flag_ck, 0x702EE0, 0x702CD0 (with its jump table), em_prog_tbl slot +0x10 for all kinds.
- [asm], part: 0x42 / 0x69 (the new call and the test; the skip tail by shape), cmd_target_kind_set mode 13 and
  em_pl_pos_set's first branch, 0x79EFE0, em_move's x949 stores, 0x3B5880.
- Guess: what x949's value and the byte at 0x9A0 mean; that +0x409 has no other writer; that no MH2 action needs work08
  from 0x48; the tick rate of 0x709A90; which of home (0x690) / x74C (0x698) is misplaced.
- Field names quest_w.x08, em_work, player_work[].stg, Kaeru_ck's argument type are as our C uses them elsewhere; the
  drafts were not compiled.
