# MH Dos (MH2): village Part 1, second draft: the walking gaps (2 Dec 2026)

- **Scope:** closes the "not read line by line" list of docs/mh2/village_draft.md (section 11) and its build-order step 6
  (walking). Nothing was built or run. No tracked file was changed. Only this file was added.
- **Source:** our own split asm of the owner's disc (asm/mh2), build/mh2 images and maps, our own C and headers, and the tools
  named below. One read of the owner's DATA.BIN index (12 sizes and load addresses, section 12). The community mh2-decomp repo
  was not opened.
- **Proof marks:** **[V]** read instruction by instruction in this session. **[S]** skimmed (calls, constants). **[D]** taken
  from village_draft.md / village.md, not re-read. **[G]** guess.
- Addresses are MH2 JP 1.04. `master` = `game_w+0x3C` (0x6ADCEC), `stage` = u16 `game_w+0x14` (0x6ADCC4).
- "Header maps it" means: include/mh2_plw.h / mh2_emw.h has a named field at that MH2 offset, **or** `MH2_OFS(p, mh1)` in
  include/mh2_ofs.h gives that MH2 offset from the MH1 number our G / MH1 C uses. Checked with a small script (arithmetic on
  the macro, field comments of the header). C that uses **field names** moves to MH2 by itself; C that uses **raw numbers**
  (`F(T, pl, 0x90B)`, `PLU8`) does not, unless the number is wrapped in `MH2_OFS(pl, ...)`.

## 1. What changes in village_draft.md

| village_draft.md says | what the asm says |
|---|---|
| "only actions 1 (mv001) and 31 (mv031) matter" | **MH2 renumbered every lobby action** [V] (section 3). Stand is action **1** (new handler 0x7977A0), walk is **3** (`lb_pl_mv001(pl, 1)`), run is **4** (`lb_pl_mv031`), turn-around is **0x11** (`lb_pl_mv063`). Action 0 has no handler |
| `Lb_pl_to_normal` ends in "stand" | `lb_to_normal` 0x795170 stores `flag14 = 0`, `flag15 = 1` [V]. A trace should show PLW+0x15 going 1 -> 3 (or 4) -> 1 |
| the walk starts in "the walk handler behind" lb_pl_normal | It starts in the stand handler's tail: 0x7977A0 -> `lb_basic_com_ck` 0x79DB00 -> **0x79C540** (4472 bytes). Only the first 0x170 bytes decide walk / run [V]; the rest is the master's talk and menu logic [S] (section 4) |
| `light_init(int)` | `light_init(void)` [V]. Host C already exists: src/pc/rt/rt_mh2.c line 283 (section 9) |
| `Set_userdata` "0.93 to G's: check it first" | G's form (src/main/ud/udmisc_nm.c) writes two wrong PLW places on MH2 and reads G's User_data offsets. It needs its own MH2 form (section 8) |
| `Lbc_set_prim(0, 0, 0, 0)` unknown fit | MH2 takes **four** arguments and fills pNet+0..+0xC. src/lobby/gonl/gen/gn_Lbc_set_prim.c already has that exact form; f/lb_cli.c's has three (section 7) |
| "Lbc_init_network_work: eight prim pointers ... (not drafted)" | Drafted in section 7 [V] |
| NPC "state byte at NPC work +4" | `Lb_npc_mv` switches on **EMW+4** (0 set-up, 1 move, 2 free) [V] |
| `ud_progress(n)` stand-in (0x3BCBD0) | n = 1..3: `User_data[0x25DC + n]`; n = 4: the same byte capped at 2; n = 5: `0x3BC5F0(User_data) - 1` [V] |
| the +0xC entry of table 0x44A190 "not looked up" | 0x44A190 = `pl01_adr_tbl`; +0xC = `pl01_effect_move` 0x395D00 (section 10) |
| overlay 10 = lbguild.bin "strong guess" | Confirmed (section 12) |
| pc_data / pc_names lines "not checked" | Checked against the tools; corrected lines in section 13 |

## 2. lb_pl_move_sub, lobby 0x797180, 0x230 bytes [V]

Same skeleton as our G C (src/lobby/f/lb_i02.c), with these differences:

1. `work8F0` (PLW+0x848) is cleared after `work3F4`, and again inside the "run the action a second time" block. G has
   `PLU8(pl, 0x601) = 0` in the first place and nothing in the second.
2. After `lb_pl_horm_sub`: 0x7956D0 (the position push, same job as G's `Lb_Pl_pos_adj`), then **for hunters other than the
   master** the new 0x795720 (turns `ang[1]` a quarter of the way to `ang_y`; counts `work87C` down unless `flag15 == 2`).
3. `HitWallPlayer(pl, 0)` runs for the **master only** (G: for whoever passes the stage check).
4. The ground check is skipped while `flag15` is 0x19 or 0x1A, unless the stage is 0x57. When it runs it is as G.
5. `work908` is cleared, then `GetPlayerMaterialData(pl)` if the stage check 0x795F50 passes (new).
6. Master: 0x7958B0 (MH2's `Lb_St_unique_adr_set`: the "spot" list of the area, PLW+0x7D0 and PLW+0x3B4).
7. Stage check again, then `pl->prog->init2(pl)` (PLW+0x3D0, entry +0xC = `pl01_effect_move`).
8. New tail: `work8C5` (PLW+0x81D) = 1 or 0 from 0x7973B0. G's tail (`Pl_master_ck`, `pl_flag_ck`, `calc_vec_ang2`) is gone.

### Offsets

| MH2 PLW | type | use here | G-form C writes | header maps it? |
|---|---|---|---|---|
| +0x863 | s8 | cleared first | raw 0x90B | yes: `work90B`; `MH2_OFS(0x90B)` = 0x863 |
| +0xAC.. -> +0x568.. | 3 x f32 | position copy | field `work5A0` | yes |
| +0x58C, +0x58E | s16 | = -1 | raw 0x608, 0x60A | yes: `work608`, `work60A` |
| +0x3F8 | s8 | cleared | raw 0x3F4 | yes: `work3F4` |
| +0x848 | s8 | cleared (twice) | raw 0x601 | **no for 0x601** (`MH2_OFS(0x601)` = 0x585). The field at 0x848 is `work8F0` (MH1 0x8F0): use the name |
| +0x14, +0x15 | u8 | action class and number | fields | yes |
| +0x653 | u8 | "run the action again" flag | field `work6FF` | yes |
| +0x81C | u8 | cleared before the turn | raw 0x8C4 | yes: `work8C4` |
| +0xC | u16 | id against `master` | field | yes |
| +0x660 | | ground-hit work, passed by address | raw 0x70C | yes by number (`MH2_OFS(0x70C)` = 0x660); the header's name there is `x714` |
| +0x730 | | ground-hit output, passed by address | raw 0x7E4 | by number only (`MH2_OFS(0x7E4)` = 0x730); no named field |
| +0x574 | f32 | ground height kept | raw 0x5AC | yes: `x5AC` |
| +0xB0 | f32 | y = that height | field | yes |
| +0x860 | u8 | cleared | raw 0x908 | yes: `work908` |
| +0x3D0 | pointer | program table, +0xC called | raw 0x3CC | yes: `prog` |
| +0x81D | s8 | result of 0x7973B0 | (not in G) | yes: `work8C5` |

Callees' own offsets: 0x7956D0 uses +0x76C (s16 `work818`), +0x760 / +0x764 / +0x768 (`work80C`..) [V]. 0x795720 uses +0xE,
+0xA4 (`ang[1]`), +0x7D4 (`work87C`) [V]. 0x7958B0 uses +0x7D0 (no named field; `MH2_OFS(0x878)` = 0x7D0, G's `fish878`),
+0x3B4 (`x3B0`), +0x680 (`stg`), lb_sys+0 and +8 [V]. 0x7973B0 uses lb_sys+0 (x68: 0x32, 0x3C, 0x30) [V].

**Risk named in the draft, settled:** every raw number in lb_i02.c's `lb_pl_move_sub` has an MH2 place through `MH2_OFS`,
**except 0x601**. The simplest safe form is the one below, with field names.

### Draft C (VERSION_MH2; written from the asm, not compiled)

```c
#ifdef VERSION_MH2
/* lobby 0x7956D0 [V] */
void Lb_Pl_pos_adj(PLW *pl) {
    s16 n = pl->work818;
    if (n != 0) {
        pl->work818 = n - 1;
        if (n > 0) {
            pl->pos[0] += F(f32, pl, 0x760);
            pl->pos[1] += F(f32, pl, 0x764);
            pl->pos[2] += F(f32, pl, 0x768);
        }
    }
}

/* lobby 0x795720 [V]: other hunters only */
void lb_pl_ang_follow(PLW *pl) {
    s16 d;
    if (pl->id == game_w.master)
        return;
    if (pl->flag15 != 2)
        pl->work87C--;
    d = pl->ang_y - pl->ang[1];
    pl->ang[1] += d / 4;
}

/* lobby 0x7973B0 [V]; the arguments of the two calls at the end were not traced */
int lb_pl_move_tail_ck(PLW *pl) {
    if (pl->flag14 == 0) {
        switch (pl->flag15) {
        case 0xE:
            if (frame_check2(144.0f, pl, 0) != 0)   /* include/plf.h's order; the PS2 has a0 = pl, a1 = 0, f12 = 144.0 */
                return 0;
            break;
        case 0x70: case 0x71: case 0x6F: case 0x75: case 0x74: case 0xF: case 0x10: case 0x17: case 0x1A:
            return 0;
        }
    }
    switch (lb_sys.x68) {
    case 0x30:
        if (pl->id == game_w.master)
            return lobby_func_006F79E0();
        break;
    case 0x3C:
        return lobby_func_006F2860();
    case 0x32:
        return 0;
    }
    return 1;
}

/* lobby 0x797180 [V] */
void lb_pl_move_sub(PLW *pl) {
    f32 y;
    pl->work90B = 0;
    Lb_pl_timer_calc(pl);
    *(LBV3 *)&pl->work5A0 = *(LBV3 *)pl->pos;
    pl->work608 = -1;
    pl->work60A = -1;
    pl->work3F4 = 0;
    pl->work8F0 = 0;
    switch (pl->flag14) {
    case 0: lb_pl_normal(pl); break;
    case 1: lb_pl_chat(pl); break;
    }
    if (pl->work6FF != 0) {
        pl->work8F0 = 0;
        switch (pl->flag14) {
        case 0: lb_pl_normal(pl); break;
        case 1: lb_pl_chat(pl); break;
        }
        pl->work6FF = 0;
    }
    pl->work8C4 = 0;
    lb_pl_turn_sub(pl);
    lb_pl_horm_sub(pl);
    Lb_Pl_pos_adj(pl);
    if (pl->id != game_w.master)
        lb_pl_ang_follow(pl);
    Lb_pl_chr_sub(pl);
    if (pl->id == game_w.master)
        HitWallPlayer(pl, 0);
    if ((pl->flag15 != 0x1A && pl->flag15 != 0x19) || game_w.stage == 0x57) {
        if (GetGroundHitStatusAreaPl(pl, pl->pos, (u8 *)pl + 0x660, &y, (u8 *)pl + 0x730) == 1)
            pl->x5AC = y;
        pl->pos[1] = pl->x5AC;
    }
    pl->work908 = 0;
    if (Lb_Pl_stg_ck(pl) & 0xFF)                    /* 0x795F50 */
        GetPlayerMaterialData(pl);
    if (pl->id == game_w.master)
        Lb_St_unique_adr_set(pl);                   /* 0x7958B0 */
    if (Lb_Pl_stg_ck(pl) & 0xFF)
        pl->prog->init2(pl);
    if (lb_pl_move_tail_ck(pl) != 0)
        pl->work8C5 = 1;
    else
        pl->work8C5 = 0;
}
#endif
```

0x7958B0 [V], in words (draft it with step 7; for Part 1 a stand-in that only clears PLW+0x7D0 is enough): master only, and
not while lb_sys+8 == 1. `first` = (PLW+0x7D0 == 0 and x68 == 0). PLW+0x7D0 = 0. List = 0x795870(PLW+0x680), 0x18-byte
entries {?, f32 x (-1.0 ends), f32 y, f32 z, f32 radius, ?}. First entry with `y - 50 <= pl.y < y + 300` and flat distance
<= radius: if 0x795AA0(pl, entry) == 1 then PLW+0x7D0 = entry and, when `first`, PLW+0x3B4 = pl. Return either way. No entry
in range: PLW+0x7D0 = 0 and PLW+0x3B4 is cleared if it pointed at the hunter itself. (G's window is +-50; MH2's is -50 / +300.)

**Byte-match candidate: yes.** G's function matches from the same kind of C, and every difference above is a plain statement.
The three small callees (0x7956D0, 0x795720, 0x7973B0) are candidates too.

## 3. lb_pl_normal, lobby 0x79BC90, 0x660 bytes [V]

A switch on `flag15` with 60 cases, then one new line: hunters other than the master also run 0x79D6C0 (992 bytes, not read).
The compare chain tests 0xA0 first and 1 last, so the source order is the reverse, as listed. In case 5 the second argument
register still holds 6 when the call is made (the chain keeps 6 alive in that register on purpose): `lb_pl_mv001(pl, 6)` [V]
for the register, [G] that the C says 6.

| MH2 act | handler | G act with that handler |
|---|---|---|
| 1 | 0x7977A0 (new stand handler, below) | 0 (`lb_pl_mv000`) |
| 3 | `lb_pl_mv001(pl, 1)` | 2 |
| 4 | `lb_pl_mv031` | 0x1F |
| 5 | `lb_pl_mv001(pl, 6)` | 0x24 |
| 7 | `lb_pl_mv041` | 0x29 |
| 8 | 0x79A250 | (new, [G]) |
| 9 | `lb_pl_mv043` | 0x2B |
| 6 | `lb_pl_mv044` | 0x2C |
| 0xA, 0xB, 0xC | `lb_pl_mv045`, `046`, `047` | 0x2D, 0x2E, 0x2F |
| 0xD | 0x7984B0 | 0x30 `mv048` [G] |
| 0xE | the function our MH2 symbols call `pl_mv051` | 0x33 |
| 0xF | 0x798720(pl, 0) | 0x34 `mv052(pl, 0)` [G] |
| 0x10 | `lb_pl_mv053(pl, 0)` | 0x35 |
| 0x11, 0x12 | `lb_pl_mv063`, `lb_pl_mv064` | 0x3F, 0x40 |
| 0x13 | `lb_pl_mv077` | 0x4D |
| 0x14 | `lb_pl_mv076(pl, 0)` | 0x4C |
| 0x15 | 0x799100 | 0x41 `mv065` [G] |
| 0x16, 0x17 | `lb_pl_mv078`, `lb_pl_mv079` | 0x4E, 0x4F |
| 0x19, 0x1A | 0x799270(pl, 1), (pl, 0) | 0x51, 0x52 `mv082` [G] |
| 0x1B | 0x7996E0 | 0x53 `mv083` [G] |
| 0x1C, 0x1D | `lb_pl_mv084`, `lb_pl_mv085` | 0x54, 0x55 |
| 0x1E | `lb_pl_mv042` | 0x2A |
| 0x1F, 0x20 | 0x799A70, 0x799BC0 | two of 0x56..0x58 [G] |
| 0x21, 0x22 | `lb_pl_mv089`, `lb_pl_mv090` | 0x59, 0x5A |
| 0x23 | `lb_pl_mv001(pl, 9)` | 0x5B |
| 0x24 | `lb_pl_mv092` | 0x5C |
| 0x25 | `lb_pl_mv076(pl, 1)` | 0x5D |
| 0x26 | `lb_pl_mv094` | 0x5E |
| 0x27, 0x18 | `lb_pl_mv095(pl, 0)`, `(pl, 1)` | 0x5F, 0x50 |
| 0x28, 0x29 | 0x79A190, 0x79A2F0 | 0x60, 0x61 `mv096`, `mv097` [G] |
| 0x2A, 0x2B | `lb_pl_mv098`, `lb_pl_mv099` | 0x62, 0x63 |
| 0x61, 0x62, 0x63 | 0x79AB50(pl, 0), 0x79AC20(pl, 0), 0x79AD20(pl, 0) | new |
| 0x64, 0x65 | 0x79AEC0(pl, 0), (pl, 1) | new |
| 0x6F | 0x79B220 | new |
| 0x70, 0x71 | 0x79B070(pl, 0), (pl, 1) | new |
| 0x74, 0x75, 0x79 | 0x79B430, 0x79B2B0, 0x79B000 | new |
| 0x80, 0x8D, 0x90, 0x91 | 0x79B5A0, 0x79B7F0, 0x79B890, 0x79B960 | new |
| 0x9A, 0x9C, 0xA0 | 0x798C40, 0x79BA20, 0x79BB90 | new |

**What this means for carried C:** the 26 `lb_pl_mv*` files in config/mh2/c_files.txt already build to MH2's bytes, so the
action numbers they pass to `Lb_act_set` are MH2's already. Any **G-form** lobby C that is *not* in c_files.txt and names an
action by number (`Lb_act_set(pl, 0, 0x55)`, `flag15 == 0x4D`, ...) uses G's numbers and is wrong on MH2. Offsets: +0x15, +0xC
only; both mapped.

Draft C: the table above as `switch (pl->flag15) { case 1: lb_pl_mv000(pl); break; case 3: lb_pl_mv001(pl, 1); break; ... }`
in the order listed, each case ending in `break`, then
`if (pl->id != game_w.master) lobby_func_0079D6C0(pl);`. For Part 1 the host form should log and fall back to stand for any
handler that is not linked.

**Byte-match candidate: yes** (G's matched from the same switch; keep the case order of the table).

### The stand handler, lobby 0x7977A0, 0xF0 bytes [V] (G: `lb_pl_mv000`, src/lobby/f/lb_i03.c)

Offsets: +0x844 (G raw 0x8EC; `MH2_OFS(0x8EC)` = 0x844; no named field), +0x3A4 (`work39C`), +0x11 (`work011`), +0x29C
(`char0`).

```c
#ifdef VERSION_MH2
void lb_pl_mv000(PLW *pl) {                     /* MH2 action 1 */
    if (F(u8, pl, 0x844) != 0) {
        Lb_act_set(pl, 0, 0x1D);                /* lb_pl_mv085 */
        return;
    }
    if (pl->work39C >= 0xF0 && pl->work011 == 1 && pl->char0 != 0x3F) {
        pl_chr_set2(pl, 0x3F, 2, 0);            /* the symbol our MH2 map has at that call */
    } else if (pl->char0 != 1 && pl->char0 != 0x3F) {
        if (pl->char0 == 0xCF || pl->char0 == 0x26E)
            Lb_pl_to_normal(pl, 0, 0xC, 0);
        else
            Lb_pl_to_normal(pl, 0, 4, 0);
    }
    lb_basic_com_ck(pl);                        /* 0x79DB00 */
}
#endif
```

Byte-match candidate: yes.

## 4. Where walking starts: lb_basic_com_ck 0x79DB00 and 0x79C540 [V head, S rest]

`lb_basic_com_ck` (0x79DB00, 0x54 bytes) [V]: master only. x68 == 0x1D: 0x79DAA0(pl). Else 0x79C540(pl).

0x79C540, first 0x170 bytes [V]:

```c
/* head of lobby 0x79C540; the host form for Part 1 can stop where marked */
static void mv_basic_master(PLW *pl)
{
    u16 pad = lobby_func_007A44D0(0);           /* 16 bytes, not read: a pad getter */
    int a, d;
    switch (Lb_stick_pow_get(pl)) {
    case 1: case 2: case 3:                     /* walk */
        a = pl->flag15;
        if (a < 3 || a > 5) {
            if (pl->id == game_w.master)
                pl->ang_y = Lb_stick_dir_set(pl, 0);
            Lb_Pl_act_set(pl, 0, 3, 0);
        }
        break;
    case 5:                                     /* run (the 0x10 pad bit held) */
        a = pl->flag15;
        if (a != 0x11 && a != 0x13 && a != 4 && a != 5) {
            if (pl->id == game_w.master)
                pl->ang_y = Lb_stick_dir_set(pl, 0);
            d = ((u16)pl->ang_y + 0x10000 - pl->ang[1]) & 0xFFFF;
            if (d >= 0x6000 && d < 0xA001)
                Lb_Pl_act_set(pl, 0, 0x11, 0);  /* turn round first */
            else
                Lb_Pl_act_set(pl, 0, 4, 0);
        }
        break;
    }
    if (pl->id != game_w.master)
        return;
    /* ---- Part 1 stops here. The PS2 goes on: PLW+0x81C set -> 0x796DA0(pl) and out; Lbs_InRoomCheck() == 1 -> out;
     * pad bit 0x20 of PLW+0x370 with x68 == 0 -> 0x797EF0(pl); then the talk target (PLW+0x3B4), dialogs, the box, events.
     * 4472 bytes in all, [S]: SetDialogData x10, Lb_put_set01 x5, SetDialogYesNo x4, Event_flag_set x3 ... */
    (void)pad;
}
```

`Lb_stick_pow_get` 0x7952C0 [V] differs from G's (lb_tu_act.c) in three places: the hold test reads lb_sys+8 (`LBM(0x6C)`, ok);
there is **no** `PLU8(pl, 0x8C8) = 0`; for other hunters the action numbers are MH2's (1 or 0x1D -> 0, 3 or 0x23 -> 1, else 5).
The last test keeps the literal 0x24 in `Lb_act_ck(pl, 0, 0x24)` [V]. Offsets: +0x38C (stick power; no named field, it is
`sw` + 0x20; `MH2_OFS(0x384)` = 0x38C), +0x390 (`st`), +0x12 (`flag12`), +0x36C (`sw.now`), +0x6AC (`work760`): all mapped.

`Lb_Pl_act_set` 0x794DE0 [V] is G's C (field names, all mapped) with one more test: for other hunters, after
`Lb_act_ck(pl, 0, 0) != 0`, `Lb_pl_to_normal(pl, 0, 4, 0)` is only called when `char0 != 1`; the send is 0x79F7B0, which is
`Lb_send_pl_status(pl, 0)` (0x79F7D0).

## 5. Lb_act_set, Lb_pl_to_normal, lb_to_normal, and two helpers [V]

| function | MH2 | size | against G / MH1 C (lb_tu_act.c) |
|---|---|---|---|
| `Lb_act_set` | 0x7960D0 | 0x168 | adds `chr_spd0 = chr_spd1 = 2.0f`; other-hunter branch gets the `char0 != 1` test; no chair-mask line; send = 0x79F7B0 |
| `Lb_pl_to_normal` | 0x795010 | 0x74 | G's without `pl->work4E0 = 0` |
| `lb_to_normal` | 0x795170 | 0x78 | `flag15 = 1` (G: 0); send = 0x79F7B0 |
| `lb_action_timer_calc` | 0x7951F0 | 0x88 | as G (offsets below) |
| `Lb_act_ck` | 0x795280 | 0x38 | as G |

Offsets, all through **named fields** in G's C, all present in mh2_plw.h: +0x10 `x10`, +0x14 / +0x15, +0x16 / +0x17
(`work016`, `work017`), +5 / +6 / +7, +0x3A2 `cnt39A`, +0x66C `work720[4]`, +0x670 `work724[4]`, +0x678 `work72C[4]`, +0x417
`work615`, +0x398 `act_flag`, +0x39C `work394`, +0x160 / +0x1B0 `chr_spd0` / `chr_spd1`, +0x1E `work01E`, +0xC, +0x29C / +0x29E
`char0` / `char1`, +0x2A4 / +0x2A6 `act_tm0` / `act_tm1`, +0x2AC / +0x2AE `blend0` / `blend1`, +0x390 `st`, +0x3A4 `work39C`,
+0x3D4 `work3D0`. **No raw MH1 offset is left in these five** except `PLU8(pl, 0x388)` in `Lb_pl_to_normal` (0x388 -> 0x390,
`MH2_OFS` agrees; use `pl->st`).

```c
#ifdef VERSION_MH2
void Lb_pl_to_normal(PLW *pl, int st, int blend, int tm) {
    lb_pl_to_normal_clr();
    lb_pl_to_normal_clr2(pl);
    pl->st = 0;
    switch (pl->st) {
    default: lb_to_normal(pl, blend, tm); break;
    case 0xF: break;
    }
    lb_action_timer_calc(pl, 0);
}

void lb_to_normal(PLW *pl, int blend, int tm) {
    pl->act_tm0 = tm;
    pl->act_tm1 = tm;
    pl->char0 = 1;
    pl->char1 = 0x65;
    pl->blend0 = blend / 2;
    pl->blend1 = blend / 2;
    pl->flag14 = 0;
    pl->flag15 = 1;
    if (ck_pl_send(pl) != 0)
        check_sender0(pl);                      /* 0x79F7B0 = Lb_send_pl_status(pl, 0) */
}

void Lb_act_set(pl, a, b)
PLW *pl;
u8 a;
u8 b;
{
    int i;
    if (pl->x10 == 0) {
        pl->work016 = pl->flag14;
        pl->work017 = pl->flag15;
    }
    pl->flag14 = a;
    pl->flag15 = b;
    pl->x05 = 0;
    pl->x06 = 0;
    pl->x07 = 0;
    if (pl->x10 == 0)
        pl->cnt39A = ran_suu(1);
    if (pl->x10 != 0) {
        for (i = 0; i < 4; i++) {               /* the PS2 has the twelve stores written out, [0] to [3] */
            pl->work720[i] = 0;
            pl->work724[i] = 0;
            pl->work72C[i] = 0;
        }
    }
    if (pl->x10 == 0 && pl->flag14 == 2)
        pl->work615 = 0;
    lb_action_timer_calc(pl, 0);
    pl->act_flag = pl->act_flag & 0x100100;
    pl->work394 = 0;
    pl->chr_spd0 = 2.0f;
    pl->chr_spd1 = 2.0f;
    if (pl->work01E == 0 && pl->id != game_w.master) {
        if ((s16)Lb_act_ck(pl, 0, 0) == 0)
            return;
        if (pl->char0 != 1)
            Lb_pl_to_normal(pl, 0, 4, 0);
    }
    if (ck_pl_send(pl) != 0)
        check_sender0(pl);
}
#endif
```

**Byte-match candidates: all five yes** (write the twelve clears out as G's C does; the loop above is for reading).
`ck_pl_send` 0x794F20 (0.78) was not read: offline it only decides whether the empty-handed send wrapper runs.

## 6. Lb_npc_mv 0x77E020 (0x118 bytes) and Lb_npc_mk 0x77E1F0 (0x314 bytes) [V]

Against src/lobby/f/lb_village_nm.c (G / MH1 form, raw offsets):

- `Lb_npc_mv`: step 1 can now return 1 (the move 0x77DEB0 returned 0: skip the draw). Step 2 frees the work
  (`push_em_work`) and returns 1. There is no step 3. The prim is queued when the NPC is active and (on this stage **or
  offline**).
- `Lb_npc_mk`: same matrix and head-turn maths. The "do not turn the head" test is much longer. The head angle is kept at
  NPC work +0x2C (G: +4). The joint choice is by 0x77FB10 (G: `em[2] != 0`).

| MH2 EMW | use | G-form raw | header maps it? |
|---|---|---|---|
| +4 | step | 4 | yes (`x04`) |
| +1 | active | 1 | yes |
| +0x680 | stage, u16 | 0x736 (u8 compare) | yes: `stg`. **The compare must be 16-bit** |
| +0x52C | prim pointer | 0x564 | **no**: `MH2_OFS_EMW(0x564)` = 0x566. Use 0x52C |
| +0xAC, +0xA0, +0xB8, +0x60 | position, angles, scale, matrix | same | yes |
| +0x438 | NPC work | 0x444 | yes (`ex`; `MH2_OFS_EMW(0x444)` = 0x438) |
| +0x438 + 0 | NPC id | +0xE "kind 5" test | changed test, see C |
| +0x464 (work +0x2C) | head angle, f32 | work +4 | no named field |
| +0x482, +0x483 (work +0x4A, +0x4B) | model slot, type | - | no named field |
| +0x1B | type | - | yes (`type`) |
| +0x4EC | model work (its +0x24 = skeleton) | 0x50C | **no**: `MH2_OFS_EMW(0x50C)` = 0x4EC is right by number, no named field |
| +0x29C | motion number | 0x2DC | yes (`char0`) |
| +0x3D0 | program table, +0xC = effect move | 0x3CC | yes |
| move 0x77DEB0: +0x410 (s16 = 10), +0x568.. (position copy), +0x20 (matrix), +0x884 (speed), +0x160 / +0x1B0 / +0x200 / +0x250 (= 2 x speed), +0x15 | | | +0x410 `x40E`, +0x568 `x5A0`, +0x884 `act_spd`, +0x160 `chr_spd0` yes; +0x1B0, +0x200, +0x250 no named field |

```c
#ifdef VERSION_MH2
/* draft, raw MH2 offsets on a u8 *em (host style, as lb_village_nm.c) */
#define E8(o)  (*(u8 *)(em + (o)))
#define E16(o) (*(u16 *)(em + (o)))
#define EF(o)  (*(f32 *)(em + (o)))

/* lobby 0x77DEB0 [V]: one tick of a placed NPC. 0 = hidden this tick */
static int lb_npc_move(u8 *em) {
    if (E8(0x1B) == 0x4E && lobby_func_007D9080() != 0)     /* [S] 0x7D9080: in the clock's code range */
        return 0;
    *(s16 *)(em + 0x410) = 10;
    Lb_pl_timer_calc(em);
    lobby_func_00796090(em);                                /* not read */
    memcpy(em + 0x568, em + 0xAC, 12);
    Lb_Em_pos_adj(em);
    lobby_func_00780100(em);                                /* not read: the NPC's own routine */
    *(s32 *)(em + 0xA0) &= 0xFFFF;
    *(s32 *)(em + 0xA4) &= 0xFFFF;
    *(s32 *)(em + 0xA8) &= 0xFFFF;
    cpRotMatrixYXZ2(em + 0xA0, em + 0x20);
    EF(0x160) = 2.0f * EF(0x884);
    EF(0x1B0) = 2.0f * EF(0x884);
    EF(0x200) = 2.0f * EF(0x884);
    EF(0x250) = 2.0f * EF(0x884);
    lobby_func_0077E140(em);                                /* not read */
    lobby_func_0077DD80(em);                                /* not read */
    if (E8(0x15) == 0x60)
        E8(4)++;
    return 1;
}

s32 Lb_npc_mv(u8 *em) {
    switch (E8(4)) {
    case 0:
        lobby_func_0077BE00(em);                            /* set-up, 1500 bytes, not read */
        (*(void (**)(u8 *))(*(u8 **)(em + 0x3D0) + 0xC))(em);   /* 0x77E510 */
        Lb_World_calc(em);
        return 0;
    case 1:
        if (lb_npc_move(em) == 0)
            return 1;
        break;
    case 2:
        push_em_work(em);                                   /* 0x77DFD0 */
        return 1;
    }
    (*(void (**)(u8 *))(*(u8 **)(em + 0x3D0) + 0xC))(em);
    if (E8(1) != 0 && (E16(0x680) == game_w.stage || Online_ck() == 0)) {
        u8 *prim = *(u8 **)(em + 0x52C);
        memcpy(prim + 8, em + 0xAC, 12);
        add_prim(ot1, prim, 0x20, 0);
    }
    Lb_World_calc(em);
    return 0;
}

/* lobby 0x77FB10 [V]: 1 = small creature (head joint 0xC, 10 degrees) */
static int lb_npc_small(u8 *em) {
    if (E8(0x482) != 1)
        return 0;
    switch (E8(0x483)) {
    case 0x4B: case 0x4F: case 0x50: case 0x3C: case 0x3D: case 0x4C: case 0x4E: case 0x4D:
        return 0;
    }
    return 1;
}

void Lb_npc_mk(u8 *em) {
    f32 scl[16], m[16], lim, a, cur, n;
    u8 *w = em + 0x438, *mdl = *(u8 **)(em + 0x4EC);
    void *jm;
    int skip = 0, t = E8(0x1B), k = E8(0x483);
    u16 c = E16(0x29C);

    flmatMakeScale(scl, EF(0xB8), EF(0xBC), EF(0xC0));
    cpRotMatrixYXZ2(em + 0xA0, m);
    flmatSetTrans(m, EF(0xAC), EF(0xB0), EF(0xB4));
    flmatMul33_2(m, scl);
    flmatCopy(em + 0x60, m);                                /* MH2's copy at sub_main 0x2EDFF0 */
    switch (w[0]) {                                         /* NPC id */
    case 1: case 5: case 0x21: case 0x55: case 0x59: case 0x5A: case 0x5B:
        skip = 1;
    }
    if (t == 0x4D || t == 0x3C || t == 0x3D || t == 0x3E || t == 0x4E)
        skip = 1;
    if (c == 0x286 || c == 0x284)
        skip = 1;
    if ((k >= 0x51 && k <= 0x55) || k == 0x4F || k == 0x50)
        skip = 1;
    if (!skip) {
        if (lb_npc_small(em)) {
            jm = get_joint_mat(em, 0xC);                    /* through sub_main 0x3E0EB0 */
            lim = 10.0f;
        } else {
            jm = get_joint_mat(em, 0x13);
            lim = 20.0f;
        }
        a = (180.0f * flConvertStoR(Lb_get_angle(em, player_work + game_w.master * 0x970 + 0xAC) & 0xFFFF)) / 3.1415927f;
        if (!(a <= 180.0f))
            a = -(a - 180.0f);
        if (!(a <= -90.0f) || a < 90.0f) {
            if (a < -lim)
                a = -lim;
            else if (!(a <= lim))
                a = lim;
            cur = *(f32 *)(w + 0x2C);
            n = cur + 0.2f * (a - cur);
            flmatRotY33(jm, (3.1415927f * n) / 180.0f);
            *(f32 *)(w + 0x2C) = n;
        }
    }
    flCalcTransSI(*(s32 *)(mdl + 0x24), m);
}
#endif
```

Host notes: keep G's two PC guards (`mdl == NULL` return; `jm != NULL`). **Byte-match candidates:** `Lb_npc_mv` yes;
`Lb_npc_mk` unlikely soon (float code, and G's own is still a near-match file); the seven small tests (0x77FB10, 0x77FD20,
0x77FD80, 0x77FDB0, 0x77FDC0, 0x77FE80, 0x77E510) yes.

## 7. Lbc_set_prim 0x7BCA00 (0x94 bytes) and Lbc_init_network_work 0x7BC420 (0x1D8 bytes) [V]

`Lbc_set_prim(a, b, c, d)`: `pNet[0..3]` (words at +0, +4, +8, +0xC) = prims 0x6A38D0, 0x6A38F0, 0x6A3910, 0x6A3930; each
prim's +0x14 (draw function) = a, b, c, d. That is word for word src/lobby/gonl/gen/gn_Lbc_set_prim.c. f/lb_cli.c's G form
reaches the same three places through `PNET_OFS(0x14)` = 0 but has no fourth prim.

`Lbc_init_network_work`: memset(pNet, 0, 0x44); `pNet` words +0..+0x1C = the eight prims 0x6A38D0 + 0x20 * i; then:

| prim | draw function (+0x14) | font stack (+0x18) |
|---|---|---|
| 0 | (left) | 0 |
| 1 | (left) | 1 |
| 2 | (left) | 2 |
| 3 | (left) | 3 |
| 4 | the function our MH2 symbols call `kbd_reibun_input_sub` | 5 |
| 5 | lobby 0x78F250 | 6 |
| 6 | lobby 0x7746D0 | 0 |
| 7 | lobby 0x6F70F0 | 0 |

It ends with a call of 0x7BCB50 and, if that returned 0, `Online_ck()` (results unused). lb_sys / PLW: none. pNet offsets:
+0..+0x1C only. `lb_prim` is 0x6A38D0 in build/mh2/pc/symbols/main.txt with size **0x80**; MH2 uses **0x100** (eight prims, up
to `demo_prim` 0x6A39D0): size it (section 13).

```c
#ifdef VERSION_MH2
extern u8 lb_prim[];                            /* sub_main 0x6A38D0, 8 x 0x20 */
void Lbc_set_prim(void *a, void *b, void *c, void *d) {
    void *fn[4];
    int i;
    fn[0] = a; fn[1] = b; fn[2] = c; fn[3] = d;
    for (i = 0; i < 4; i++) {                   /* the PS2 has the four pairs written out */
        F(u8 *, pNet, 4 * i) = lb_prim + 0x20 * i;
        F(void *, F(u8 *, pNet, 4 * i), 0x14) = fn[i];
    }
}

void Lbc_init_network_work(void) {
    static const s32 stack[8] = { 0, 1, 2, 3, 5, 6, 0, 0 };
    int i;
    memset(pNet, 0, 0x44);
    for (i = 0; i < 8; i++) {
        F(u8 *, pNet, 4 * i) = lb_prim + 0x20 * i;
        F(s32, lb_prim + 0x20 * i, 0x18) = stack[i];
    }
    F(void *, lb_prim + 0x80, 0x14) = kbd_reibun_input_sub;
    F(void *, lb_prim + 0xA0, 0x14) = lobby_func_0078F250;
    F(void *, lb_prim + 0xC0, 0x14) = lobby_func_007746D0;
    F(void *, lb_prim + 0xE0, 0x14) = lobby_func_006F70F0;
    if (lobby_func_007BCB50() == 0)
        Online_ck();
}
#endif
```

**Byte-match candidates:** `Lbc_set_prim` yes (take gn_Lbc_set_prim.c's statements). `Lbc_init_network_work` yes but fiddly
(the PS2 reloads `pNet` before every store, and the order of the stores must be kept: pointers 0..3, pointer 4, its function,
pointer 5, its function, 6, 7, then stacks 0, 5, 6, 7, 1, 2, 3, 4).

## 8. Set_userdata, sub_main 0x3B61D0 (0x1C8 bytes) and its helper 0x3B5FF0 (0x1D4 bytes) [V]

MH2's `User_data` is 0x5D4A60. Shape as G's (src/main/ud/udmisc_nm.c: `Set_userdata` + `Set_equip_data`), other places:

| MH2 PLW | type | from User_data | G-form C writes | header maps it? |
|---|---|---|---|---|
| +0x82C | char[0x12] | +8 | field `name` | yes |
| +0x77C + 4 * j | {u16 id, s16 num} x 20 | +0x2040 + 4 * j | field `item[j]` | yes |
| +0x82B | u8 | +0x20D8 | `PLB(pl, 0x8D3)` | yes by number (`MH2_OFS(0x8D3)` = 0x82B) |
| +0x30C | **u16** | `Get_weapon_id(+0x2090)` | `PLB(pl, 0x34C)`, one byte | **no: `MH2_OFS(0x34C)` = 2**. The G form writes the weapon id's low byte over PLW+2 |
| +0x35A | 12 bytes | +0x2090 (worn weapon record) | `PLH(pl, 0x35E / 0x360 / 0x362)` | **no: `MH2_OFS(0x35E)` = 0x31E** (one of the armour records) |
| +0x11 | u8 | +1 | `x11` (local struct EQPL) | EQPL is a local struct with MH1 offsets: not translated |
| +0x320 | s16 | +2, plus 1 | EQPL `x353` (u8) | no |
| +0x30E | u8 | +3 | EQPL `x34E` | by number only |
| +0x580 | s32 | +4 | EQPL `x5FC` | yes (`work5FC`) |
| +0x8BC | u8 | +0x2994 | - | no |
| +2 | u8 | `Battle_type[PLW+0x30C]` | `kind` | yes |
| +3 | u8 | `tuto_message_num(PLW+2)` | - | no |
| +0x774 | u8 | 0x3B4F60(PLW+2) | - | no |
| +0x8C7 | u8 | 0x3B4E40(PLW+0x35A) | - | no |
| +0x312, +0x32A, +0x336, +0x342, +0x34E | 12 bytes each | +0x209C, +0x20A8, +0x20B4, +0x20C0, +0x20CC | EQPL bytes `x352`, `x354`..`x357` | no (MH2 keeps 12-byte records where MH1 kept one byte) |

Also: for the master (`Pl_master_ck(pl) == 1`) each pouch slot is copied to the 0x50 bytes at sub_main **0x5D4A00** as well
(config/mh2/data_map.txt calls that address `Friend_data`; G's host name for the same copy is `ud_pouch_backup`). The helper
first calls 0x3BA940(User_data) (868 bytes, [S]; G: `Set_equip_idx`) and calls 0x3BCC80(pl, `User_data[0x27B6]`) without the
`User_data[0x2C97]` test that the mini-data path makes. PLW+0x31E (the second of the six records in the mini data) is **not**
written here.

So the answer to "check it first": **the G form must not run on MH2.** It is linked today (tools/build_pc.sh line 159, weak).

```c
#ifdef VERSION_MH2
extern u8 Friend_data[];                        /* sub_main 0x5D4A00, 0x50 bytes: the master's pouch copy */
static void rec12(u8 *d, const u8 *s) { memcpy(d, s, 12); }     /* the PS2 copies three {s16, s16} pairs */

void Set_equip_data(u8 *pl, u8 *u) {            /* sub_main 0x3B5FF0 */
    sub_main_func_003BA940(u);
    pl[0x11] = u[1];
    *(s16 *)(pl + 0x320) = u[2] + 1;
    pl[0x30E] = u[3];
    *(s32 *)(pl + 0x580) = *(s32 *)(u + 4);
    sub_main_func_003BCC80(pl, u[0x27B6]);
    pl[0x82B] = u[0x20D8];
    pl[0x8BC] = u[0x2994];
    *(u16 *)(pl + 0x30C) = Get_weapon_id(u + 0x2090);
    rec12(pl + 0x35A, u + 0x2090);
    pl[2] = Battle_type[*(u16 *)(pl + 0x30C)];
    pl[3] = tuto_message_num(pl[2]);
    pl[0x774] = tuto_message_num_mh2_003B4F60(pl[2]);
    pl[0x8C7] = sub_main_func_003B4E40(pl + 0x35A);
    rec12(pl + 0x312, u + 0x209C);
    rec12(pl + 0x32A, u + 0x20A8);
    rec12(pl + 0x336, u + 0x20B4);
    rec12(pl + 0x342, u + 0x20C0);
    rec12(pl + 0x34E, u + 0x20CC);
}

void Set_userdata(PLW *pl) {                    /* sub_main 0x3B61D0 */
    u8 *u = (u8 *)User_data, *p = (u8 *)pl;
    s16 i, j;
    for (i = 0; i < 0x12; i++)
        p[0x82C + i] = u[8 + i];
    for (j = 0; j < 20; j++) {
        *(u16 *)(p + 0x77C + 4 * j) = *(u16 *)(u + 0x2040 + 4 * j);
        *(s16 *)(p + 0x77E + 4 * j) = *(s16 *)(u + 0x2042 + 4 * j);
        if (Pl_master_ck(pl) == 1)
            memcpy(Friend_data + 4 * j, u + 0x2040 + 4 * j, 4);
    }
    p[0x82B] = u[0x20D8];
    *(u16 *)(p + 0x30C) = Get_weapon_id(u + 0x2090);
    rec12(p + 0x35A, u + 0x2090);
    Set_equip_data(p, u);
}
#endif
```

**Byte-match candidate:** medium. G's own is still a near-match file; the name loop is unrolled by six on the PS2.

## 9. light_init, sub_main 0x332F80, 0x19C bytes [V]

No argument. Already written for the host: src/pc/rt/rt_mh2.c line 283, with its helper `light_rows` (0x332C70). Re-read
against the asm here: memset(light_work, 0, 0x290); set 0 (blocks at light_work+0x10, 0x68 apart, three of them) from the five
pointers at sub_main 0x41EBE0..0x41EBF0 (+0x48 and +0x3C at 12 bytes a light, +0x0C x 10.0, +0x2C and +0x1C at 16 bytes a
light), block +8 = 0; set 1 (light_work+0x150): +0x48..+0x50 = 0, 0x332C70(block + 8, stage, i, 0), +0x1C..+0x24 = 1.0,
+8 = 0. The host C does exactly that. **Nothing to draft.** It reads `game_w.stage`, so in the village it must be called after
`game_w+0x14` is set (the draft's Lb_stage_load order does that). No PLW / EMW / lb_sys offsets.

**Byte-match candidate: no** for now: the PS2 code keeps its loop counter and a pointer in caller-saved registers across the
call of 0x332C70, which plain C with an ordinary call does not give.

## 10. The table at sub_main 0x44A190 (PLW+0x3D0) [V]

0x44A190 is `pl01_adr_tbl` (config/mh2/data_map.txt, high; already in src/pc/rt/tables.txt). Four words, read from
build/mh2/sub_main.bin: three times 0x395CF0 (an empty function: `pl_local_init`, config/mh2/pc_fn_names.txt) and
**0x395D00 = `pl01_effect_move`** (same file). So `Lb_set_player`'s call of entry +0xC is `pl01_effect_move(pl)`, as in G.

`pl01_effect_move` 0x395D00 (0x74 bytes) [V]: the effect work is at **PLW+0x438** (G / MH1: 0x444). Step byte PLW+0x439:
0 -> step = 1 and the u16 at PLW+0x44A = 0; 1 -> 0x395F00(pl, work), then 0x3885D0(pl, work) (the per-motion sound and effect
list, G's `ef_move_sub`; not read). `MH2_OFS(0x444)` = 0x438 and `MH2_OFS(0x445)` = 0x439: mapped by number; no named field.

For the village draft: replace the stand-in in `mv_set_player` with
`*(void **)(pl + 0x3D0) = pl01_adr_tbl; ((void (*)(void *))((void **)pl01_adr_tbl)[3])(pl);` and check, with the quest path,
that the host's imported `pl01_adr_tbl` has host function pointers in its four words (the quest hunter uses the same table
through `pl_prog_tbl` 0x44AE90).

## 11. NPC presence, lobby 0x77C500, 0x7F4 bytes [V]

`0x77C490(i, stage)` [V] = `0x77C500(id of record i of the stage's list, stage, 0)`. `0x77C500(id, stage, mode)`:

1. id 0xFF -> 0.
2. It adds up `0x3BCBD0(1) + (2) + (3)` (the three village levels, `User_data+0x25DD..0x25DF`) into `lv`.
3. `rec` = 0x77C3E0(id, stage): the record with that id in the stage's list (0x7FE230 / 0x7FE270, 0x48 a record), or 0 -> 0.
4. A switch on the id. "pass" goes to step 5; anything else returns at once.

| id | rule |
|---|---|
| 1 | flag 0x186 set and flag 0x187 clear -> **1 at once**. Else pass, unless progress(0x1A) == 1 and `h(5)` == 0 -> 0 |
| 0x1B | flag 0x186 set and flag 0x187 clear -> 0. Else pass only if progress(0x1A) != 0 and `h(5)` == 0 |
| 4, 8, 0x19 | pass if progress(3) |
| 0x10 | pass if progress(0xD) (the 0xD is the value left in the argument register by the compare chain) |
| 0x30, 0x31, 0x32, 0x3E | pass if `cw[0x396F]` != 1 |
| 0x34, 0x35, 0x36, 0x3F, 0x58 | pass if `cw[0x396F]` == 1 |
| 6, 0xB | pass if level(3) != 0 |
| 0xA | pass if level(3) >= 2 |
| 0xC, 0x1A | pass if level(2) != 0 |
| 0xD | pass if level(2) >= 2 |
| 0xF | pass if `h(4)` != 0 |
| 0x12 | flag 0x49 clear -> 0. Flag 0x4A clear -> **1**. `Omake_flag_ck(0xB)` -> **1**. Else pass if `h(2)` != 0 |
| 0x13, 0x15 | pass if flag 0x13F and flag 0x12A are both set |
| 0x14 | offline: `User_data+0x2C98` (s8) == 0 -> on stage 0x89 the answer of id 0x12, else 0. Non-zero -> 0 if the stage is not 0xAD..0xAF and lb_sys+0xF4C == 0; 0 if byte 0x5D4780 == 1 or byte 0x8BD6B2 == 1; else pass. (The online branch was read but is not needed here) |
| 0x16, 0x17 | pass if `lv` >= 4 |
| 0x18 | pass if 0x3BCB80() > 0 (the same sum) |
| 0x22 | pass if 0x6D43C0() != 0 and byte 0x8BD6B3 != 1 |
| 0x6B | pass if progress(0x53) |
| 0x6D | pass if byte 0x8BD6B4 != 1 |
| 0x6F | offline and `h(1)` == 1 |
| 0x70 | offline and `h(1)` == 2 |
| any other | pass |

   `progress(n)` = 0x75E360(n): n == 0 -> 1; n < 0x59 -> 0x75D850(n); else 0x75DFD0(n) (the two tables were not read).
   `level(n)` = 0x3BCBD0(n). `h(n)` = the s16 at `User_data + 0x36F2 + 8 * n` (0x6D4E00). flag = `Event_flag_ck`.
5. pass: mode == 1 -> returns the last call's value as it stands (callers pass 0; treat as "true"). Else by the record's kind
   byte (+0x15): 1 -> present only while `day` (0x7BCBA0: the clock word 0x8BF0D8 < 0xA8C0). 2 -> present only at night;
   id 9 is also present by day when level(3) == 0. 4 -> present only if 0x780970(id) == id. Other kinds -> 1.

Offsets: none in PLW / EMW. lb_sys+0xF4C (0x8BEB5C). New `cw` byte: **+0x396F**. New lobby bytes 0x8BD6B2..0x8BD6B4. Record
+0, +0x15. `User_data`: +0x25DD..0x25DF, +0x2C98, +0x36F2 + 8n. Byte 0x5D4780 sits right after `net_common_w` (0x5D46A0 +
0xE0).

Host form for step 7: write it as the table above with `progress()` answering 1 (as the first draft's stand-in), `day` = true,
and log each stand-in. With those answers an NPC of kind 2 is hidden and kinds 1 and "other" are shown.

**Byte-match candidate:** medium-low (a 31-way compare chain with shared exits; the order is known from the asm).

## 12. Overlay 10 is lbguild.bin [V]

`Load_overlay` (main 0x18D070) [V]: region = byte at main 0x1BB130[n - 1]; address = word at main 0x1C8580[region]; the load is
0x18CFB0(n - 1, buffer, address) -> 0x1947E0 -> 0x1941D0(n - 1, 4, address), which is `ADXF_OpenAfs(4, n - 1)`, a read of the
whole file to the address, and a close. So **overlay n is file n - 1 of ADX partition 4**. Then 0x18CF00 checks the "MWo"
magic and moves the image by its header. For n == 10 it also sets `system_w+0xC8` = address + 0x30000 and `system_w+0xCC` =
`system_w+0xD8` minus that, and clears `system_w+0x53`.

The 12-file archive is entry 1 of the owner's DATA.BIN (docs/mh2_port.md). Its index, read here (sizes and header words only):

| file | overlay | size | loads at | our build/mh2 file |
|---|---|---|---|---|
| 0 | 1 | 0x1CE000 | 0x2E3900 | sub_main.bin |
| 1 | 2 | 0x22F80 | 0x6AF200 | select.bin |
| 2 | 3 | 0x246000 | 0x6AF200 | game.bin |
| 3 | 4 | 0x19AD80 | 0x6AF200 | lobby.bin |
| 4 | 5 | 0x5FC00 | 0x8FAE00 | nethttp.bin |
| 5 | 6 | 0x38580 | 0x8FAE00 | gm_sub.bin |
| 6 | 7 | 0x90B00 | 0xAC8000 | dnas_net.bin |
| 7 | 8 | 0x31D80 | 0xAC8000 | dnas_ins.bin |
| 8 | 9 | 0xBA80 | 0xAC8000 | yn.bin |
| **9** | **10** | **0x29480** | **0x8FAE00** | **lbguild.bin** (169,088 bytes; header: code 0xC0, data 0x29380, no bss) |
| 10 | 11 | 0x1BB80 | 0xD60200 | plsel.bin |
| 11 | 12 | 0x100 | 0x939600 | test.bin |

Each file was matched to disc/mh2/overlays/*.bin by size and first 0x20 bytes. The load addresses agree with the region table
for all eleven numbered overlays (regions 1, 2, 2, 2, 3, 3, 4, 4, 4, 5, 6 -> 0x2E3900, 0x6AF200 x 3, 0x8FAE00 x 2, 0xAC8000 x 3,
0x8FAE00, 0xD60200), which is the check that partition 4 is this archive. That partition 4 is bound to DATA.BIN entry 1 by a
call was **not** read ([D] from mh2_port.md); the table agreement makes it safe.

Side fact: overlays 5 (nethttp), 6 (gm_sub) and 10 (lbguild) share 0x8FAE00, and village task step 0 loads 10. So in the
village lbguild replaces gm_sub, as village.md item 8 expected.

## 13. The pc_data.txt and pc_names.txt lines

### How the tools read them [V] (tools read: gen_rt_tables.py, mh2_pcmeta.py, gen_rt_auto.py, gen_rt_meta.py)

- **config/mh2/pc_data.txt is read by tools/gen_rt_tables.py only** (with VERSION=mh2, after config/mhg/pc_data.txt). A line
  must match `NAME = 0xADDR; // size:0xN` after its `#` comment is cut. Extra words after the size are allowed. A name that is
  not in src/pc/rt/tables.txt is **added by itself**: no tables.txt line is needed. The result is a host array `NAME[size]`
  filled from the image at that address.
- **`noptr` and `allptr` do nothing on MH2.** Only tools/mhg_pcmeta.py (G) acts on them. MH2's pointer words come from
  tools/mh2_pcmeta.py's scan (build/mh2/pc/ptrs.txt), which does not read pc_data.txt. They are harmless notes.
- **config/mh2/pc_names.txt is read by tools/mh2_pcmeta.py**: `module name 0xADDR [0xSIZE]  # how`. The module must be one of
  main, sub_main, game, gm_sub, lobby, nethttp, lbguild, select, yn. A later line with the same name in the same module
  replaces the earlier one. A given size is kept as it is (overlaps are allowed).
- A lobby name becomes usable by C through tools/gen_rt_auto.py: an undefined symbol found in build/mh2/pc/symbols/lobby.txt
  is linked as an alias into `rt_lb_mem` by address. The size plays no part there.

### pc_data lines: accepted as written, but only one is worth adding as proposed

| proposed line | verdict |
|---|---|
| `common_motion_data = 0x0041ED80; // size:0x10 noptr` | Accepted by the tool, **not needed: leave it out.** The host's `com_motion_load` (src/pc/rt/rt_village.c) reads `RTVA(0x2EBC70)`, and build/mh2/pc/addr.txt maps 0x2EBC70 -> 0x41ED80 [V]. What it needs instead is in the C: allow n = 3 (`n > 2` refuses it today) and make `com_keep` four long |
| `npc_model_file_mh2 = 0x00422460; // size:0x50 noptr` | Accepted. Data [V]: 18 file numbers (0x136C..0x137D), then two zero words. Size 0x50 is right (the next object, `effect_model_data`, is at 0x4224C0) |
| `npc_model_mot_mh2 = 0x00422410; // size:0x50 allptr` | Accepted. 20 words, 13 of them pointers (into sub_main 0x4223E0..0x422408), and all 13 are in ptrs.txt [V], so they import as host pointers. Models 18 and 19 are 0 |
| `npc_model_tex_mh2 = 0x0042F1E0; // size:0x50 noptr` | Accepted. Data [V]: 18 file numbers (0x137E..0x138F); word 18 is 0x19F9 and word 19 is 0. **Use size 0x48** unless model 18 is known to be real: `size:0x48` |

So the count guess of 20 in the first draft is **18 models** (0..17) [V from the data].

Corrected block:

    # village (docs/mh2/village_draft2.md section 13): NPC model slots, sub_main 0x33C8C0(model, motion, slot). 18 models.
    npc_model_file_mh2 = 0x00422460; // size:0x48    # model file number by model (0x334DF0)
    npc_model_mot_mh2 = 0x00422410; // size:0x48    # motion list pointer by model (0 = none); the 13 pointer words are in ptrs.txt
    npc_model_tex_mh2 = 0x0042F1E0; // size:0x48    # second file number by model (a guess: the texture)

One more size is wrong today and matters for section 7: `lb_prim` is 0x80 in the MH2 symbol view and MH2 has eight prims.
Add `sub_main lb_prim 0x006A38D0 0x100  # village_draft2: Lbc_init_network_work fills eight prims` to pc_names.txt.

### pc_names lines

| proposed line | verdict |
|---|---|
| `lobby cw 0x008EA908 0x4` | **Accepted and needed.** Today `cw` is only in the game module's view (data_map.txt), so lobby C gets a zeroed 4-byte stand-in from gen_rt_auto.py (a null pointer). With this line it becomes an alias into `rt_lb_mem`. The game view keeps its own `cw`; gen_rt_auto.py looks in main, then lobby, so there is no clash [V by reading the tool; not built] |
| `lobby cw_body_mh2 0x008EA910 0x102F0` | Accepted. The size overlaps about 60 names the view has from 0x8F8A98 on (`reset_NG_flag` ...) and `RoomInfo` (0x8EA200, 0xAE0) overlaps `cw` itself. Harmless for aliases, but those names are plainly misplaced in MH2's view. **Give no size** (`lobby cw_body_mh2 0x008EA910`): the draft C reaches the work through `LB()` anyway |
| `lobby lb_sys 0x008BDC10 0xF68` | Accepted. **Edit the existing line 7** (`lobby lb_sys 0x008BDC10  # STRUCTS ...`) instead of adding a second one |
| `lobby lbCommer 0x008C0140 0xB18` | Accepted |
| `lobby network_work 0x008BFAC0 0x44` | Accepted (the view has 0x2C today) |
| `lobby lb_pad_mh2 0x008BDBBC 0x2` | Accepted by the tool, **leave it out.** 0x8BDBBC lies inside the view's `lbShop` (0x8BDB30, 0x90) and would cut it. Nothing links the name; the draft uses `LB(0x8BDBBC)` |

## 14. What section 6 of the first draft becomes

| function | MH2 | status now |
|---|---|---|
| `lb_pl_move_sub` | 0x797180 | read; MH2 form in section 2; byte-match candidate |
| `lb_pl_normal` | 0x79BC90 | read; table in section 3; candidate |
| stand handler | 0x7977A0 | read; section 3; candidate |
| `lb_basic_com_ck`, head of 0x79C540 | 0x79DB00, 0x79C540 | read; host form in section 4. The rest of 0x79C540 is for the talk round |
| `Lb_stick_pow_get`, `Lb_Pl_act_set` | 0x7952C0, 0x794DE0 | read; differences in section 4; candidates |
| `Lb_act_set`, `Lb_pl_to_normal`, `lb_to_normal`, timer calc, `Lb_act_ck` | section 5 | read; candidates |
| `Lb_npc_mv`, `Lb_npc_mk` | 0x77E020, 0x77E1F0 | read; section 6 |
| `Lbc_set_prim`, `Lbc_init_network_work` | 0x7BCA00, 0x7BC420 | read; section 7 |
| `Set_userdata` | 0x3B61D0 | read; own MH2 form needed; section 8 |
| `light_init` | 0x332F80 | already host C; re-checked |
| NPC presence | 0x77C500 | read; section 11 |
| table 0x44A190 | | `pl01_adr_tbl`; section 10 |

Step 6 of the build order then reads: link `mv_pl_move` (first draft) with section 2's `lb_pl_move_sub`, section 3's
dispatcher and stand handler, section 4's `mv_basic_master` behind `lb_basic_com_ck`, and section 5's five functions; the
matched `lb_pl_mv001` / `mv031` / `mv063` and `lb_pl_turn_sub`, `lb_pl_horm_sub`, `Lb_pl_chr_sub` do the rest. Expected trace
with `--input "idle*30,up*120"`: PLW+0x15 = 1, then 3 while the stick is held (4 with the run button), then 1.

## 15. Still not read, and guesses

- `Lb_pl_timer_calc` 0x794C90 (0.94), `lb_pl_turn_sub` 0x7974F0, `ck_pl_send` 0x794F20, `lb_pl_chat` 0x79E880 (shape 1.00),
  0x7A44D0 (pad getter, 16 bytes), 0x79D6C0 (other hunters, 992 bytes), 0x79DAA0: not read.
- 0x79C540 past its first 0x170 bytes: skimmed only.
- NPC side: 0x77BE00 (set-up, 1500 bytes), 0x780100, 0x77E140, 0x77DD80, 0x796090, 0x7D9080, 0x780970, 0x6D43C0: not read.
- The two progress tables behind 0x75E360 (0x75D850, 0x75DFD0): not read.
- 0x3BA940 (G: `Set_equip_idx`), 0x3BCC80, 0x3B4E40, 0x3BC5F0: not read.
- Which G handler each unnamed MH2 handler in section 3 is ("[G]" there): by position in the switch only.
- Arguments of the two calls at the end of 0x7973B0, and of 0x7D9080: not traced.
- That `lb_pl_mv001(pl, 6)` is what the C says in case 5 (the register holds 6; the source was not seen, of course).
- Whether the imported `pl01_adr_tbl` holds host function pointers on the PC MH2 build: not checked (no run).
- All draft C here is uncompiled. "Byte-match candidate" is a judgement from the shape, not a test.
