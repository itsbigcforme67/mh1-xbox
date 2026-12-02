# MH Dos (MH2, JP 1.04): the item layer and the demo camera files (ITEMS-DRAFT research, 2 Dec 2026)

- **Scope:** Part A, the item functions the result screen and quest play stand on. Part B, the demo camera script
  files (main 0x194390 / 0x194480 / 0x194630). Reading only: nothing was built, run or changed. This file is new and
  untracked.
- **Source:** our own split asm of the owner's disc (asm/mh2/sub_main/text/sub_main_3B1870.s, 3B22C4.s, 3B2388.s,
  3B6850.s, 3BB3B8.s, 39BF30.s, 325E9C.s; asm/mh2/main/text/main_193F44.s, main_18B7A8.s; asm/mh2/plsel/text/
  plsel_D67648.s, plsel_D6FEC8.s; asm/mh2/lobby/text/lobby_7196F0.s, lobby_75F464.s, lobby_7A2AB8.s; asm/mh2/game/text/
  game_70AED0.s), the built images in build/mh2 (read only: a few table words, four file-name strings, one function
  that is not in the asm tree), the directory of the owner's DATA.BIN (entry names and sizes only), our C in src/ and
  include/, and the PC build tree on disk (build/mh2/pctree/build/pc: which object defines which function). The
  community mh2-decomp repo was not opened.
- **Marks:** **[V]** read from the asm by me in this pass, instruction by instruction. **[S]** read from our own C,
  headers or build lists (not asm). **[D]** taken from another doc, not re-read. **[G]** a guess.
- Short names as in result_draft.md: PLW = one player_work entry (0x970), UD = User_data 0x5D4A60, QW = quest_w
  0x5D8260, GW = game_w 0x6ADCB0, rewd = plsel 0xD7BE60, RW = the result work.
- The draft C is mine, written from the asm. It was never compiled.

## 0. Answers first

1. **Does MH2's Pl_item_stack spill into the box when the pouch is full? No. [V]** The whole body (0x3B19D0, 1200
   bytes) touches only the pouch PLW+0x77C, the hunter's ammo fields, and one bit array in the save (UD+0x2734, "this
   item was held once"). With no free slot it returns 5 and changes nothing. The save-side twin Ud_item_stack
   (0x3B6B80, pouch copy UD+0x2040) does not spill either. So result_draft.md section 1 item 8 stands: untaken, unsold
   reward entries are dropped.
2. **Where is the contract fee charged? In the village, by the quest accept, lobby 0x71A240. [V]**
   `quest_price = fee argument; if (host flag) quest_price += record + 0x08; if (quest_price) Gold_add_mh2(-quest_price)`
   (the subtract is at 0x71A390, Gold_add_mh2 = sub_main 0x3B6500, money UD+0x60). `record` is the quest record that
   lobby 0x75F3B0(quest number) returns. Four of the seven call sites were read: three pass fee 0 and host 1, one passes
   a s16 fee from its caller's work and host 1. So where the fee argument is 0 the charge is exactly record + 0x08 (which of the sites is the offline counter was
   not settled), and a clear's refund of
   info + 0x08 (RW+0x6F4) plus the rest (RW+0x6F8 = quest_price - info + 0x08) gives back what was charged. **[G]** that
   the village's quest record and the mission file's info block (QW+0x7C) are the same header, so that record + 0x08 =
   info + 0x08 (both have a s32 at +0x08 used as the fee; the record has the quest number at +0x2A; not compared field
   by field).
   - lobby 0x75F7C0(quiet) is the "give the fee back" twin: Gold_add_mh2(quest_price), a sound unless quiet,
     quest_price = 0. Six call sites (quest cancelled in the village; not followed). **[V]**
   - **For the host:** a `--quest` run skips the accept, so quest_price is 0 and a clear pays info + 0x08 that was never
     charged. Before judging the payout, do what the accept does at quest start: `quest_price = info + 0x08;
     Gold_add_mh2(-quest_price);` (only when the run did not come from the village).

## Part A. The item layer

### A.1 Item_data (sub_main 0x45F110)

- **Row size 0x18, 921 rows (ids 0..0x398), 0x5658 bytes. [V]** The row size is in every reader (id x 24).
  Pl_item_stack, the "held once" bit functions (0x3BCD80, 0x3BCE70, 0x3BCEC0) all refuse ids of 0x399 and up. The table
  ends at 0x464768, 8 bytes before item_str 0x464770 (the next label), and item_str runs 0xE70 bytes to the next label
  = 921 pointers + padding. Three independent signs of 921.
- G's row is 0x14 (523 rows). MH2 keeps G's fields in place and adds 4 bytes at the end.

| + | type | what | mark | G |
|---|---|---|---|---|
| 0x00 | u8 | kind. **2 = ammo** (Pl_item_stack and Pl_item_erase run the loaded-ammo code for it), **3 = a second kind tied to the ammo slot** (Pl_item_erase only; **[G]** bow coatings) | V (tests); G (names) | G: 4 = ammo, 5 = shared stack. **The values differ** |
| 0x01 | u8 | use bits. **bit 0 = usable from the item bar** (Pl_item_idx_calc, Get_Use_itemnum, Pl_item_stack); **bit 1 = has a shot type at +0x08** (0x3BC0B0) | V | G tests the whole byte: == 1 usable, == 2 ammo |
| 0x02 | u8 | rarity / colour index (pause menu readers; not followed) | G | same place |
| 0x03 | u8 | stack limit; 0xFF = not counted (always held as 255, cannot be taken away by Pl_item_stack) | V | same |
| 0x04 | u8 | flags: mask 0x04 removed at quest end, mask 0x02 handed in and sold | D (result_draft.md) | |
| 0x05 | u8 | icon number, 0xFF = none (reward_itembox, shops) | V | same |
| 0x06 | u8 | icon colour (index into a colour table, reward_itembox) | V | same |
| 0x07 | u8 | not seen | | |
| 0x08 | s16 | shot type of an ammo item (0x3BC0B0: bit number in a "can load" mask) | V | same |
| 0x0A | u16 | pick-up sound kind, 0 / 2 / 3 tested (Pl_item_get_se 0x3B4BC0) | V | same |
| 0x0C | s32 | buy price (lobby 0x7A2B00; halved online when lobby 0x75D830() is 1) | V | same |
| 0x10 | s32 | sell price (lobby 0x7A2B70, plsel 0xD6A220, 0xD6A490, 0xD6FDB0) | V | same |
| 0x14 | u16 | no reader found | | new in MH2 |
| 0x16 | u16 | index into a table of 16-byte records at sub_main 0x403DF0, 0 = none (0x3BD6D0 returns the record, 0x3551A0) | V (reader); meaning unknown | new in MH2 |

- **config/mh2/pc_data.txt lines** (same form as the lines already there; **not run through tools/gen_rt_tables.py**):

      Item_data = 0x0045F110; // size:0x5658 noptr    # 921 items of 0x18 bytes (ids 0..0x398: Pl_item_stack 0x3B19D0 refuses 0x399 and up); ends 8 bytes before item_str
      item_str = 0x00464770; // size:0xE64            # 921 item name pointers (to 0x4655D4; the next label is 0x4655E0)

  **[S]** Today the MH2 host array is G's size: build/mh2/pctree/build/pc/rt_tables.c has `Item_data[0x28E0]` (436 MH2
  rows) and `item_str[0x830]` (524 names) imported from the right addresses. Any id of 436 and up reads past the host
  array. This is the first thing to fix: quest rewards and delivery items use high ids. (The build tree on disk may be
  older than the sources; pc_data.txt has no Item_data line today, which is the cause.)
- **Headers [S]:** include/version.h already sets ITEM_ROW 24 for MH2, so `u8 Item_data[][ITEM_ROW]` (plf.h) and
  plitem.h's ITEM_DATA are the right width. **include/lobby.h's LB_ITEMROW is 0x14 bytes under VERSION_MHG, and the MH2
  PC build defines VERSION_MHG too**: lobby C that indexes `LB_ITEMROW Item_data[]` steps 0x14 on MH2. It needs a
  4-byte tail under VERSION_MH2 (`u16 x14; u16 x16;`). src/pc/rt/rt_pl.c declares `Item_data[][0x10]` (MH1's): check it
  is not used on MH2. Which MH2-linked files use these two was not checked.

### A.2 Pouch and box layout

| what | where | layout | mark |
|---|---|---|---|
| pouch in a quest | PLW+0x77C | 20 x {u16 id, s16 n}; id 0 = empty | V |
| selected item-bar slot | PLW+0x7E0 u16 | Pl_item_idx_calc: first slot with n > 0 and use bit 0, else 0 | V |
| ammo slot | PLW+0x7E6 u16 | pouch slot of the loaded ammo, 0xFF = none | V |
| ammo count copies | PLW+0x814 s16, +0x826 s16, +0x829 u8, +0x82A u8, +0x1C u8, +0x1D u8 | as G's work8BC / 8CE / 8D1 / 8D2 / 01C / 01D | V |
| shared / delivered items | PLW+0x84C | 4 x {u16 id, s16 n} (mh2_plw.h `share`); not touched by Pl_item_stack | D / S |
| pouch in the save | UD+0x2040 | 20 x {u16 id, s16 n} | V (Ud_item_stack, 0x3BC0B0) |
| item box | UD+0x182C | 500 x {u16 id, s16 n}; in use: 100 x sub_main 0x3BC5F0(UD) (0x3BC650) | V (0x3BC650); D (0x182C, save.md) |
| "held once" bits | UD+0x2734 | u32 words, bit (id & 31) of word (id >> 5), ids below 0x399 (29 words, to 0x27A8) | V |
| titles | UD+0x27B4 u16 | bit n set by main 0x18E810(n); when the low 12 bits reach 0x7FF it sets bit 11 too | V |

**[S]** include/mh2_plw.h already has every PLW field above at the MH2 offset under the shared names (`item` 0x77C,
`work888` 0x7E0, `work88E` 0x7E6, `work8BC` 0x814, `work8CE` 0x826, `work8D1` 0x829, `work8D2` 0x82A, `kind` 2). So C
that uses the field names is header-mapped; C that uses numbers (0x828) is not.

### A.3 Function by function

| function | MH2 | our shared C (what the MH2 PC links today, [S]) | difference [V] | verdict |
|---|---|---|---|---|
| Pl_item_num_ck(pl, id) | 0x3B1F50 | src/main/pl/pl64.c | new first step: ids 0xA1..0xA9 are one **exclusive group** (0x3B1E90). For such an id the answer is 1 if the pouch holds **any** of the nine (0x3B1EE0), else 0. Other ids: as ours | VERSION_MH2 branch (3 lines) |
| Pl_item_num_ck2(pl, id) | 0x3B2000 | src/main/pl/pl_itemck.c | group id: 1 if none of the nine is held, else 0. Rest as ours | VERSION_MH2 branch |
| Pl_item_num_ck3(pl, id) | 0x3B2110 | pl_itemck.c (pl_nm.c copy is weak) | group id and one of the nine held: 0. Else as ours (limit - held; 0xFF for a not-counted item that is held; -1 when not held and no free slot; else the limit) | VERSION_MH2 branch |
| Pl_item_stack(pl, id, n, quiet) | 0x3B19D0 | src/main/pl/pl_nm.c (weak, 3 arguments) | see below | **VERSION_MH2 branch (own body)** |
| 3-argument form | 0x3B1E80 | (config name Pl_item_stack_mh2_003B1E80) | a jump to 0x3B19D0 with quiet = 0 | wrapper |
| Pl_item_erase(pl, slot) | 0x3B2390 | src/main/pl/pl66.c | kind test 2 (G 4); when no ammo is left the "no ammo" reset is skipped for hunter kinds 9 and 10; new kind 3 case: when the erased slot is the ammo slot, sub_main 0x3B3250(pl), then ammo slot = Pl_shell_set(pl, slot, 0), Shell_type_set(pl, 0) | VERSION_MH2 branch |
| Pl_item_idx_calc(pl) | 0x3B1950 | src/main/pl/pl63.c | tests use bit 0 (`& 1`), ours `== 1` | one-line branch (same result unless a row has use 3) |
| Get_Use_itemnum(pl) | 0x3B22D0 | pl_nm.c / plx02.c | same `& 1` | one-line branch |
| Pl_item_search_space(pl) | 0x3B2340 | pl66.c (byte-matched on MH2 as mh2/parts/main_pl_pl66_230) | none | works unchanged (header mapping) |
| Get_Active_itemnum | 0x3B22B0 | pl65.c (byte-matched on MH2) | none | works unchanged |
| Pl_item_supply(pl, flag, id, max) | 0x3B24F0 | pl66.c | calls the 4-argument stack with quiet = 1 in both places | branch (the call only) |
| ItemCopy_Pl2Ud / ItemCopy_Ud2Pl | 0x3B64C0 / 0x3B64E0 | **src/main/ud/udmisc_nm.c (weak)**: PLW+0x828 and UD+0xC24 as numbers | MH2: memcpy of 0x50 bytes between PLW+0x77C and UD+0x2040 (f_ud.c's MH2V form byte-matches MH2 at these addresses) | **wrong on the MH2 PC today, see A.4** |
| Ud_item_stack(id, n) | 0x3B6B80 | (not compared) | the pouch-in-save twin of Pl_item_stack: same results 0..5, same group rule, always sets the "held once" bit; starts with a special case (0x3B6B50(id) == 1) that was not followed | not needed for the result screen |

**Pl_item_stack, MH2 against our pl_nm.c [V]:**
1. A fourth argument (a byte). 0 = also set the item's "held once" bit (sub_main 0x3BC1D0 -> 0x3BCD80(UD, id)); non-zero
   = do not. The bit is set whenever a count was written (new slot, added, clamped, already full), not on a removal.
2. id of 0x399 and up: return 0. id 0x87: return 0. Nothing changes.
3. **No shared-stack case.** G's first test (`kind == 5` -> Share_item_stack) is gone.
4. The ammo test is kind == 2 (G 4). The "is the selected slot usable" test is use bit 0 (G `!= 1`).
5. When the item is already held (Pl_item_num_ck != 0) and n > 0 and the id is in the exclusive group: return 3 (full),
   nothing changes.
6. Everything else is G's logic at MH2's offsets. Results: 0 put in a new slot, 1 added, 2 added and clamped to the
   limit, 3 already full, 4 count reached 0 and the slot was erased, **5 no free slot**.
7. A quirk: an exclusive-group id asked with n <= 0 while a *different* member is held finds no slot and returns a
   register that was never set. **[G]** no caller does this. The draft returns 5 there.

0x3BCD80(UD, id) after setting the bit: if unlock 0x27 is not yet set (0x3BD560(0x27)), it counts how many ids of the
0xFFFF-ended u16 list at sub_main 0x44CB00 have their bit set; at 15 or more it calls main 0x18E700(0x27) (the unlock).
**[V]** The list's length was not counted (0x30 bytes to the next label).

### A.4 The ItemCopy problem on the PC [S]

build/mh2/pctree/build/pc/link_req.txt: `ItemCopy_Pl2Ud` and `ItemCopy_Ud2Pl` come from udmisc_nm.o. That file has
`UD_POUCH 0xC24` under VERSION_MHG and `pl + 0x828` as numbers, with no VERSION_MH2 case. src/main/ud/f_ud.c has the
right MH2V form but is not linked in the G-form builds (tools/pc_g_exclude.txt). src/pc/rt/rt_player.c calls one of the
two at every hunter set-up. On MH2 that copies 0x50 bytes between PLW+0x828 (the ammo count copies and what follows)
and UD+0xC24 (inside the warehouse, UD+0xBC..0x182B). **Read from the sources and the link list, not seen in a run.**
Fix: in udmisc_nm.c use `MH2V(0x828, 0x77C)` and `UD_POUCH 0x2040` under VERSION_MH2 (first, before VERSION_MHG), or
use `pl->item` and `User_data[0].item`. The result screen's step 3 exit depends on this.

### A.5 Draft C (VERSION_MH2)

Field names are mh2_plw.h's, so this is header-mapped. `Item_data` as plf.h declares it (`u8 [][ITEM_ROW]`).

```c
#ifdef VERSION_MH2
#define ITEM_N 0x399
u16 Pl_shell_set(PLW *pl, int slot, int dir);
void Shell_type_set(PLW *pl, int type);
u16 item_sel_sub(PLW *pl, u16 sel, int dir);
void sub_main_func_003B3250(PLW *pl);                   /* not read */
int unlock_ck(int id);                                  /* sub_main 0x3BD560 */
int unlock_new(int id);                                 /* main 0x18E700: 1 when the unlock is new */
extern u16 mh2_item_seen_list[];                        /* sub_main 0x44CB00, 0xFFFF ends; read with rt_addr on the host */

/* sub_main 0x3B1E90: the nine items that exclude each other */
int mh2_item_excl(u16 id)
{
    return id >= 0xA1 && id <= 0xA9;
}
/* sub_main 0x3B1EE0 */
int mh2_item_excl_have(PLW *pl)
{
    s16 i;
    for (i = 0; i < 20; i++)
        if (mh2_item_excl(pl->item[i].id))
            return 1;
    return 0;
}
/* sub_main 0x3BCE70 / 0x3BCEC0 */
int mh2_item_seen_ck(u8 *ud, u16 id)
{
    if (id == 0xFFFF || id >= ITEM_N)
        return 0xFFFF;
    return (*(u32 *)(ud + 0x2734 + 4 * (id >> 5)) >> (id & 31)) & 1;
}
/* sub_main 0x3BC1D0 -> 0x3BCD80 */
void mh2_item_seen_set(u8 *ud, u16 id)
{
    const u16 *l;
    s16 n = 0;
    if (id != 0xFFFF && id < ITEM_N)
        *(u32 *)(ud + 0x2734 + 4 * (id >> 5)) |= 1u << (id & 31);
    if (unlock_ck(0x27) == 1)
        return;
    for (l = mh2_item_seen_list; *l != 0xFFFF; l++)
        if (mh2_item_seen_ck(ud, *l) == 1)
            n++;
    if (n >= 15)
        unlock_new(0x27);
}

s16 Pl_item_num_ck(PLW *pl, int id)                     /* 0x3B1F50 */
{
    s16 i;
    if (mh2_item_excl((u16)id) == 1)
        return mh2_item_excl_have(pl) == 1;
    for (i = 0; i < 20; i++)
        if (pl->item[i].id == (u16)id)
            return pl->item[i].num;
    return 0;
}
long Pl_item_num_ck2(PLW *pl, u16 id)                   /* 0x3B2000 */
{
    s16 i;
    if (mh2_item_excl(id) == 1)
        return mh2_item_excl_have(pl) != 1;
    for (i = 0; i < 20; i++) {
        if (pl->item[i].id == id) {
            if (Item_data[id][3] == 0xFF)
                return 0xFF;
            return (s16)(Item_data[id][3] - pl->item[i].num);
        }
    }
    return Item_data[id][3];
}
long Pl_item_num_ck3(PLW *pl, u16 id)                   /* 0x3B2110 */
{
    s16 i, free = 0;
    if (mh2_item_excl(id) == 1 && mh2_item_excl_have(pl) == 1)
        return 0;
    for (i = 0; i < 20; i++) {
        if (pl->item[i].id == id) {
            if (Item_data[id][3] == 0xFF)
                return 0xFF;
            return (s16)(Item_data[id][3] - pl->item[i].num);
        }
        if (pl->item[i].id == 0)
            free++;
    }
    if (free == 0)
        return -1;
    return Item_data[id][3];
}

int Pl_item_erase(PLW *pl, s16 slot)                    /* 0x3B2390 */
{
    u16 id;
    if (slot >= 20)
        return 2;
    id = pl->item[slot].id;
    pl->item[slot].num = 0;
    if (pl->item[slot].id == 0)
        return 0;
    pl->item[slot].id = 0;
    if (Item_data[id][0] == 2) {
        if ((u8)Pl_shell_set(pl, pl->work88E, 1) == 0xFF) {
            if (pl->kind != 9 && pl->kind != 10) {
                pl->work88E = 0xFF;
                pl->work8BC = 0;
                pl->work01D = 0;
                pl->work01C = 0;
            }
        } else if (slot == pl->work88E) {
            pl->work8BC = 0;
            pl->work01D = 0;
            pl->work01C = 0;
        }
    } else if (Item_data[id][0] == 3 && slot == pl->work88E) {
        sub_main_func_003B3250(pl);
        pl->work88E = Pl_shell_set(pl, (u16)slot, 0);
        Shell_type_set(pl, 0);
    }
    return 1;
}

/* 0x3B19D0. quiet != 0: do not set the "held once" bit */
int Pl_item_stack4(PLW *pl, int id, int num, int quiet)
{
    u16 uid = (u16)id, sv;
    u8 *row, *mx;
    int ret;
    s16 i, j, cnt, m;

    if (uid >= ITEM_N || uid == 0x87)
        return 0;
    row = Item_data[uid];
    mx = &row[3];
    if (*mx == 0xFF)
        num = 0xFF;
    if (Pl_item_num_ck(pl, id) == 0) {
        ret = 5;                                        /* no free slot: nothing goes to the box */
        for (i = 0; i < 20; i++) {
            if (pl->item[i].id != 0 || (s16)num <= 0)
                continue;
            pl->item[i].id = uid;
            if ((s16)*mx < (s16)num)
                num = *mx;
            pl->item[i].num = (s16)num;
            if (!(quiet & 0xFF))
                mh2_item_seen_set((u8 *)User_data, uid);
            if (row[0] == 2) {
                sv = pl->work88E;
                if (i == sv) {
                    pl->work88E = Pl_shell_set(pl, (u16)i, 2);
                    Shell_type_set(pl, 1);
                    pl->work8CE = pl->work8BC;
                    pl->work8D2 = pl->work01D;
                    pl->work8D1 = 0;
                } else if (pl->kind == 1 || pl->kind == 5) {
                    if (sv == 0xFF) {
                        pl->work88E = Pl_shell_set(pl, 0, 2);
                        Shell_type_set(pl, 0);
                    } else if (Item_data[pl->item[sv].id][0] != 2) {
                        pl->work88E = Pl_shell_set(pl, sv, 0);
                        Shell_type_set(pl, 0);
                    }
                }
            }
            sv = pl->work888;
            ret = 0;
            if (!(Item_data[pl->item[sv].id][1] & 1))
                pl->work888 = item_sel_sub(pl, sv, 0);
            break;
        }
        return ret;
    }
    cnt = (s16)num;
    if (cnt > 0 && mh2_item_excl(uid) == 1)
        return 3;
    ret = 5;                                            /* the asm leaves this unset when no slot matches (A.3, 7) */
    for (j = 0; j < 20; j++) {
        if (pl->item[j].id != uid)
            continue;
        m = *mx;
        if (cnt > 0 && pl->item[j].num >= m) {
            pl->item[j].num = m;
            if (!(quiet & 0xFF))
                mh2_item_seen_set((u8 *)User_data, uid);
            ret = 3;
        } else if (cnt < 0 && *mx == 0xFF) {
            return 1;
        } else {
            pl->item[j].num += cnt;
            if (pl->item[j].num <= 0) {
                Pl_item_erase(pl, j);
                ret = 4;
                pl->item[j].id = 0;
                pl->item[j].num = 0;
            } else {
                if (m < pl->item[j].num) {
                    pl->item[j].num = m;
                    ret = 2;
                } else {
                    ret = 1;
                }
                if (!(quiet & 0xFF))
                    mh2_item_seen_set((u8 *)User_data, uid);
            }
        }
        if (row[0] == 2 && j == pl->work88E) {
            pl->work8BC = pl->item[pl->work88E].num;
            pl->work8CE = pl->work8BC;
            if (pl->work8BC < pl->work01C) {
                pl->work01C = (u8)pl->work8BC;
                pl->work8D1 = pl->work01C;
            }
        }
        break;
    }
    return ret;
}
int Pl_item_stack(PLW *pl, int id, int num)             /* 0x3B1E80: what every 3-argument caller in shared C gets */
{
    return Pl_item_stack4(pl, id, num, 0);
}
void Pl_item_idx_calc(PLW *pl)                          /* 0x3B1950 */
{
    s16 i;
    pl->work888 = 0;
    for (i = 0; i < 20; i++) {
        if (pl->item[i].id != 0 && pl->item[i].num > 0 && (Item_data[pl->item[i].id][1] & 1)) {
            pl->work888 = (u8)i;
            return;
        }
    }
}
void ItemCopy_Pl2Ud(PLW *pl) { memcpy((u8 *)User_data + 0x2040, pl->item, 0x50); }     /* 0x3B64C0 */
void ItemCopy_Ud2Pl(PLW *pl) { memcpy(pl->item, (u8 *)User_data + 0x2040, 0x50); }     /* 0x3B64E0 */
#endif
```

Notes for whoever builds it:
- Keep the name `Pl_item_stack` for the 3-argument form. Shared C calls it with three arguments; a 4-argument body under
  that name would read a stack word that is not there. MH2-only host code that needs quiet = 1 (Pl_item_supply) calls
  Pl_item_stack4.
- result_draft.md's `pl_take` (reward list) is the 3-argument form (0x3B1E80): rewards set the "held once" bit.
- The four functions in pl64.c / pl66.c / pl63.c / pl_itemck.c are strong on the PC. The MH2 bodies go in the same
  files under `#ifdef VERSION_MH2` (or the files are left out of the MH2 link and one new file holds A.5).

### A.6 reward_itembox, plsel 0xD6A4E0 (the reward list's draw) [V]

Logic only; the drawing calls are left out.
- Draws the 48 cells of GW+0x140. A cell with an id draws the item's icon: Item_data +5 (skipped when 0xFF) in colour
  +6.
- The cursor cell (a local; a negative value = no cursor) gets a name line from item_str: empty cell -> item_str[0];
  limit (+3) 0xFF -> one format with the name only; limit 1 -> the plain name; else name and count.
- Only when the quest does **not** have flag 0x200000 (0x36BA50() == 0) and rewd mode is 1 and line is 0 ("take"): it
  shows the price of the cursor cell, plsel 0xD6A490(cell) = sell price x count, -1 for an empty cell (not shown).
- Only when 0x36BA50() != 1 and rewd mode is 1 and line is 1 ("sell"): it calls plsel 0xD6A220 and prints rewd+0x10 and
  the yes / no text picked by rewd+0x0C.
- **plsel 0xD6A220:** rewd+0x10 = 0; for the 48 cells with an id: rewd+0x10 += sell price (Item_data +0x10) x count.
  This is the only writer of rewd+0x10, as result_draft.md said. Nothing else in reward_itembox changes state.

### A.7 sub_main 0x3A03A0 (called from the result screen's step 0) [V]

It keeps three s16 scores in the save and turns them into titles.
- Skipped part: when 0x39E400() != 0 (quest 25001 online), or 0x36BA50() != 0 (flag 0x200000), or 0x39F970() != 0
  (flag 0x4000000), nothing is added.
- Else, for each of the 74 kinds with a non-zero byte in the table at 0x8BEE60 (game overlay data; **[G]** "counts as
  a large monster"): UD+0x2C94 += 2 x kills (QW+0x20C[k]); UD+0x2C90 += 5 x captures (QW+0x2AC[k]). For targets 0..2:
  flags (QW+0x160 + 8 i) with all of 0x32 set -> UD+0x2C92 += 3. For targets 1 and 2: all of 0x31 set -> UD+0x2C94 += 1.
- Then, if the byte UD+0x2C97 is 0: if any of the three scores is 30000 or more, all three are halved. Return 0.
- If UD+0x2C97 is not 0: for i = 0..2, when score i is 100 or more: UD+0x2C96 = byte i of the table at sub_main
  0x44BDE8; r = main 0x18E810(that byte) (sets that title bit, 1 when new); all three scores = 0; UD+0x2C97 |= 1 << (i +
  1); score i -= 30 (so it ends at -30). Return the last r (0 when no score reached 100).
- result_draft.md 4.6 uses the return value 1 as "a title was just earned". Who sets UD+0x2C97 was not found here.

```c
static int title_scores(void)                           /* sub_main 0x3A03A0 */
{
    int k, i, r = 0;
    s16 *sc = (s16 *)(User_data + 0x2C90);
    if (!online_quest() && !qflag_200000() && !qflag_4000000()) {
        const u8 *big = rt_addr(0x8BEE60, 74);
        for (k = 0; k < 74; k++) {
            if (!big[k])
                continue;
            if (QU16(0x20C + 2 * k)) sc[2] += (s16)(QU16(0x20C + 2 * k) * 2);
            if (QU16(0x2AC + 2 * k)) sc[0] += (s16)(QU16(0x2AC + 2 * k) * 5);
        }
        for (i = 0; i < 3; i++)
            if ((QS32(0x160 + 8 * i) & 0x32) == 0x32) sc[1] += 3;
        for (i = 1; i < 3; i++)
            if ((QS32(0x160 + 8 * i) & 0x31) == 0x31) sc[2] += 1;
    }
    if (User_data[0x2C97] == 0) {
        for (i = 0; i < 3; i++)
            if (sc[i] >= 30000) {
                sc[0] /= 2; sc[1] /= 2; sc[2] /= 2;     /* rounds toward zero, as the asm */
                break;
            }
        return 0;
    }
    for (i = 0; i < 3; i++) {
        if (sc[i] < 100)
            continue;
        User_data[0x2C96] = *rt_addr(0x44BDE8 + i, 1);
        r = title_set(User_data[0x2C96]);               /* main 0x18E810 */
        sc[0] = sc[1] = sc[2] = 0;
        User_data[0x2C97] |= (u8)(1 << (i + 1));
        sc[i] -= 30;
    }
    return r;
}
```

### A.8 plsel 0xD70760 (called from the money page's unlock check 0xD702F0) [V]

Runs only when 0x39E400() == 1 (quest 25001, online). If the u16 UD+0x297C is 50 or more and unlock 0x8D is new (main
0x18E700): queue its message (0xD6FE90(0x8D)), set title bit 7 (main 0x18E810(7)) and, when that title is new, call
plsel 0xD73050 (not read). Then if the u16 UD+0x297E is 50 or more and unlock 0x8E is new: queue its message.
**Offline it does nothing**, so the first port can leave it out.

## Part B. The demo camera script files

### B.1 What the three functions do [V]

Work in main's bss: count s32 0x26F3D0; ids u8[16] 0x26F3E0; sizes s32[16] 0x26F3F0; pointers [16] 0x26F430.

- **main 0x194390(unused, keep):** opens the archive: main 0x194080(6, 0x19F5, the pointer at 0x6ADFE8) = "make
  partition 6 from file 0x19F5 of partition 3", and waits until it is ready. If `keep` is not 1 it then clears the
  table: count = 0, every id = 0xFF, sizes and pointers = 0. (The first argument is overwritten before use.)
- **main 0x194480(camera number, where):** w = Demo_cam_tbl[camera]. If w is 0x80 or more (a built-in script pointer)
  return 0. Else the id is w's low byte. If a slot already has this id, return its pointer. If count is 16, return 0.
  Else pick the destination: with count 0 it is 0x8B4D00 when `where` is 1, else 0x5FE840; with count above 0 it is
  the first free slot's previous slot's pointer + size (so `where` only matters for the first file after a reset, and
  the files sit back to back). Read file `id` of partition 6 there (main 0x194100: open, size in 2048-byte sectors,
  zero the destination, read, wait, close; returns the byte size). Store the pointer, the size rounded up to 64, the
  id; count + 1. Return the pointer. **No relocation is done: the file is used as it is read.**
- **main 0x194630(camera number):** id = low byte of Demo_cam_tbl[camera]; return the pointer of the slot with that
  id, or 0.

So **a slot holds: the id (file number), the size, and the address of one whole script file.** 16 scripts at most are
loaded at a time.

### B.2 The archive and the ids

- Partition 3 is the data archive (the first of the two archives in DATA.BIN, the one the port's `afs` has open).
  **[V]** by the twin calls in the same file: 0x1942F0 opens entry 0x19BB as partition 6, and the port already knows
  entry 6587 = 0x19BB is em_cmd.afs (src/pc/viewer.c mh2_em_cmd_read). 0x194290 opens 0x19BA (mib.afs) as partition 5,
  0x194360 opens 0x19F0 (br_data.afs) as partition 5.
- **Entry 0x19F5 = 6645 is `dmcam.bin`** (directory of the owner's DATA.BIN; the unused name argument of the open
  call is the string "dmcam"). It is itself an archive of **71 files, numbers 0..70**, 160 to 12608 bytes each, most
  under 2048. Its inner name table holds nothing usable: the files are found by number only. **[V]** (directory read,
  no file content looked at).
- **An id is the file number inside dmcam.bin.** The id table is Demo_cam_tbl itself (sub_main 0x41C5E0, 140 words):

| camera | table word | file |
|---|---|---|
| 0..0x43 | a pointer | built-in script |
| 0x44, 0x45, 0x46 | 0, 1, 2 | dmcam 0, 1, 2 |
| 0x47, 0x48, 0x49 | 0, 1, 2 | dmcam 0, 1, 2 again |
| 0x4A..0x8A | camera - 0x44 (6..70) | dmcam 6..70 |
| 0x8B | 0 | dmcam 0 |

  Files 3, 4, 5 are not reached through the table. **[V]** (table words read from the built image.)
- **config/mh2/pc_data.txt line** (not run through the tool):

      Demo_cam_tbl = 0x0041C5E0; // size:0x230        # 140 words: cameras 0..0x43 script pointers, 0x44..0x8B file numbers in dmcam.bin (main 0x194480)

  **[S]** Today the host array is G's 0x98 bytes (38 cameras; rt_tables.c in the build tree): camera 38 and up read past
  it. **[G]** that the import leaves the small words (0..70) alone and turns only the pointer words into host
  pointers; check rt_data.c before relying on it.

### B.3 When they are loaded [V]

1. **Quest load.** The game task step sub_main 0x3264B0 (the one before game12), after it copies the quest name and
   just before stage_load, calls **game 0x70BCE0** (the event demo set-up; work at game 0x8F5A80, called evw here).
   - 0x70BCE0 clears evw and calls **game 0x70C210(evw)**: clears event flags 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2,
     0xB5; **resets the 16 slots** (0x194390 with keep 0); asks sub_main 0x3A46B0 for the list of monster kinds in this
     quest; then for each kind in order:

     | kind | intro record (game data) | cameras loaded |
     |---|---|---|
     | 7 | 0x8C3520 | 0x7C, 0x86 |
     | 0x32 | 0x8C3540 | 0x7C, 0x86 |
     | 2 | 0x8C3560 | 0x83, 0x89, 0x8A |
     | 0x24 | 0x8C3580 | 0x83, 0x89, 0x8A |
     | 0x47 | 0x8C35A0 | 0x83, 0x89, 0x8A |
     | 0x37 | 0x8C35E0 | 0x7E, 0x87 |
     | 0x3A | 0x8C35C0 | 0x88 |
     | 0x36, 0x3B, 0x3C | none | 0x7F, and the loop goes on |
     | 0x40, 0x41 | none | 0x80, and the loop goes on |

     For a kind with an intro record it calls game 0x70C180(evw + 4, record), loads the cameras and **returns the kind
     at once**. 0x70C180: if the record's event flag (u16 at record + 2) is set, return -1 (the intro was seen; its
     camera is not loaded); else load the camera in the byte record + 4 and store {1, record + 0x10, record + 0x14,
     record} at the given place.
   - If 0x70C210 returned 0 (no such monster): 0x194390 with keep 1 (re-open only), then **game 0x70C4F0(evw)**:
     offline only, by the area type sub_main 0x3799A0(GW+0x30): types 2, 3, 4, 5, 6, 0xB and 0xD / 0xE / 0xF pick a
     record (0x8C39A0, 0x8C39C0, 0x8C39E0, 0x8C3A00, 0x8C3960, 0x8C3980, 0x8C3940) for 0x70C180(evw + 0x24, record).
     Then a switch on the quest number GW+0x2E (0x11, 5, 3, 1, 0x425, 0x426, 0x434, 0x436, 0x1390, 0x42C ...) picks
     more records for evw + 4. **The switch was not read past its head.**
   - Back in 0x3264B0: if 0x39E400() == 1 (quest 25001, online) it calls **main 0x194710**: reset, then cameras
     0x62..0x65 (first and count from the two bytes at main 0x1BCE18: 0x62, 4) with where 0.
2. **Village and character select.** **main 0x194690**: reset, then cameras 0x44..0x55 (bytes at main 0x1BCE10: 0x44,
   0x12) with where 1. Called from lobby 0x7C9188 and plsel 0xD751AC. 18 cameras, but 0x44..0x49 share three files, so
   15 slots are used.
3. **plsel 0xD74778** calls game 0x70CE90(record) after Quest_start / 0x3A11A0: clear evw's heads, reset the slots,
   load the camera in record + 4, store the record at evw + 4. (The caller was not followed.)

So the quest-clear cameras of camera_draft2.md: **0x86 is in memory only in quests with kind 7 or 0x32, 0x87 only with
kind 0x37, 0x8A only with kind 2, 0x24 or 0x47.** Any other request for them gets 0 from 0x194630. Which kind asks for
which camera at the kill was not read here.

### B.4 Draft host C

Follows the em_cmd.afs pattern the port already has (viewer.c owns DATA.BIN and registers a reader; rt_mh2.c keeps
the data). The PS2 packs the files back to back in one area; the draft does the same in one 64 KB host block (the 16
largest files, each rounded up to 2048, add up to 59392 bytes, so 16 slots always fit).

```c
/* ---- src/pc/viewer.c, beside mh2_em_cmd_read ---- */
#ifdef VERSION_MH2
/* file idx of dmcam.bin (DATA.BIN entry 6645 = 0x19F5, main 0x194390 opens it as partition 6): bytes into dst, 0 when missing */
static size_t mh2_dmcam_read(int idx, uint8_t *dst, size_t max)
{
    static fmt_afs dc;
    static int open = 0;
    uint8_t *p;
    size_t n = 0;
    if (!open) {
        char path[1024];
        int i = fmt_afs_find(&afs, "dmcam.bin");
        snprintf(path, sizeof path, "%s/DATA.BIN", mh2_disc);
        if (i < 0)
            i = 6645;
        open = fmt_afs_open_nested(&dc, &afs, path, i) == 0 ? 1 : -1;
        if (open > 0)
            rt_log("MH2: demo camera archive = DATA.BIN entry %d, %u files", i, (unsigned)dc.count);
    }
    if (open < 0 || idx < 0 || (uint32_t)idx >= dc.count || !(p = fmt_afs_read(&dc, idx, &n)))
        return 0;
    if (n > max)
        n = 0;
    else
        memcpy(dst, p, n);
    free(p);
    return n;
}
/* at start-up, with the other loaders:  rt_mh2_set_dmcam_loader(mh2_dmcam_read); */
#endif

/* ---- src/pc/rt/rt_mh2.c (or a new rt_mh2_cam.c) ---- */
#ifdef VERSION_MH2
extern s8 *Demo_cam_tbl[];                              /* 0x41C5E0, 140 words (needs the pc_data.txt line of B.2) */
#define DMCAM_SLOTS 16
#define DMCAM_AREA 0x10000
static size_t (*dmcam_fn)(int idx, u8 *dst, size_t max);
static u8 dmcam_id[DMCAM_SLOTS];                        /* main 0x26F3E0 */
static u32 dmcam_size[DMCAM_SLOTS];                     /* main 0x26F3F0 */
static s8 *dmcam_ptr[DMCAM_SLOTS];                      /* main 0x26F430 */
static s32 dmcam_n = -1;                                /* main 0x26F3D0; -1 = never reset */
static u8 *dmcam_area;

void rt_mh2_set_dmcam_loader(size_t (*fn)(int idx, u8 *dst, size_t max)) { dmcam_fn = fn; }

/* main 0x194390: (re)open the archive; clear the 16 slots unless keep is 1. The host has nothing to open. */
void func_00194390(void *unused, s32 keep)
{
    int i;
    (void)unused;
    if (keep == 1 && dmcam_n >= 0)
        return;
    dmcam_n = 0;
    for (i = 0; i < DMCAM_SLOTS; i++) {
        dmcam_id[i] = 0xFF;
        dmcam_size[i] = 0;
        dmcam_ptr[i] = NULL;
    }
}

/* main 0x194480: load camera no's script file if it is one; `where` picked the PS2 area, the host has one */
s8 *func_00194480(s32 no, s32 where)
{
    u32 w, id, sz;
    u8 *dst;
    int i;
    size_t n;
    (void)where;
    if (no < 0 || no >= 140)                            /* host guard: the asm does not check */
        return NULL;
    if (dmcam_n < 0)
        func_00194390(NULL, 0);
    w = (u32)(uintptr_t)Demo_cam_tbl[no];
    if (w >= 0x80)                                      /* a built-in script */
        return NULL;
    id = w & 0xFF;
    for (i = 0; i < DMCAM_SLOTS; i++)
        if (dmcam_id[i] == id)
            return dmcam_ptr[i];
    if (dmcam_n == DMCAM_SLOTS)
        return NULL;
    if (!dmcam_area && !(dmcam_area = calloc(1, DMCAM_AREA)))
        return NULL;
    for (i = 0; i < DMCAM_SLOTS && dmcam_id[i] != 0xFF; i++)
        ;
    dst = i == 0 ? dmcam_area : (u8 *)dmcam_ptr[i - 1] + dmcam_size[i - 1];
    n = dmcam_fn ? dmcam_fn((int)id, dst, (size_t)(dmcam_area + DMCAM_AREA - dst)) : 0;
    if (n == 0) {                                       /* host: missing file or no room; the PS2 waits for ever instead */
        rt_warn("MH2 demo camera %d: dmcam.bin file %u not read", (int)no, (unsigned)id);
        return NULL;
    }
    sz = ((u32)n + 0x7FF) & ~0x7FFu;                    /* the PS2 reads whole 2048-byte sectors and zeroes them first */
    memset(dst + n, 0, sz - n);
    dmcam_ptr[i] = (s8 *)dst;
    dmcam_size[i] = (sz + 0x3F) & ~0x3Fu;
    dmcam_id[i] = (u8)id;
    dmcam_n++;
    if (getenv("RT_QUEST_TRACE"))
        fprintf(stderr, "rt_mh2: demo camera 0x%X = dmcam.bin file %u, %u bytes, slot %d\n", (unsigned)no, (unsigned)id, (unsigned)n, i);
    return dmcam_ptr[i];
}

/* main 0x194630: the loaded script of camera no, or NULL */
s8 *func_00194630(s32 no)
{
    u32 id;
    int i;
    if (no < 0 || no >= 140 || dmcam_n < 0)
        return NULL;
    id = (u32)(uintptr_t)Demo_cam_tbl[no] & 0xFF;
    for (i = 0; i < DMCAM_SLOTS; i++)
        if (dmcam_id[i] == id)
            return dmcam_ptr[i];
    return NULL;
}

/* the quest's set, game 0x70C210's camera part only (the intro records and event flags are not ported here).
 * Call from the host's quest load, before the stage load, with the kinds sub_main 0x3A46B0 would list. */
void rt_mh2_dmcam_quest(const u8 *kinds, int n)
{
    int i;
    func_00194390(NULL, 0);
    for (i = 0; i < n; i++) {
        switch (kinds[i]) {
        case 7: case 0x32:
            func_00194480(0x7C, 0); func_00194480(0x86, 0); return;
        case 2: case 0x24: case 0x47:
            func_00194480(0x83, 0); func_00194480(0x89, 0); func_00194480(0x8A, 0); return;
        case 0x37:
            func_00194480(0x7E, 0); func_00194480(0x87, 0); return;
        case 0x3A:
            func_00194480(0x88, 0); return;
        case 0x36: case 0x3B: case 0x3C:
            func_00194480(0x7F, 0); break;
        case 0x40: case 0x41:
            func_00194480(0x80, 0); break;
        }
    }
}
#endif
```

Notes:
- `rt_mh2_dmcam_quest` leaves out the intro camera that 0x70C180 loads (the byte at record + 4 of the kind's intro
  record). Until the event demo (0x70BCE0 whole) is ported nothing asks for it.
- The 64 KB block is never freed and a reset does not clear it, as on the PS2: a script that is still running when the
  slots are reset keeps reading valid memory.
- The script format needs no fix-up **[V]** (the loader does none). **[G]** that scripts hold no absolute addresses;
  camera_draft2.md's jumps (commands 42 / 43, the wait's loop) use pointers kept in the demo block, which fits.

### B.5 The NULL-script guard in point_camera

In camera_draft2.md's draft of point_camera (5.4), step 0. A missing script is treated as a script that has already
ended, so cam_sub_demo closes the request the normal way (it clears x73 and the request as at any script end):

```c
    case 0:
        cs->step.b++;
        d->cmd = Demo_cam_tbl[d->no];
        if ((u32)d->cmd < 0x80) {
            d->cmd = func_00194630(d->no);
        }
#ifndef __MWERKS__
        if (d->cmd == NULL) {           /* host guard: the file is not loaded (the PS2 would read address 0) */
            rt_log_standin("MH2 demo camera whose script file is not loaded (skipped)");
            d->mark = NULL;
            cs->step.b = 2;
            return 1;
        }
#endif
        d->mark = d->cmd;
```

Also keep the range guard at the request (camera numbers of 140 and up never reach the table). With B.4 in place the
request no longer needs the "below 0x44 only" limit of camera_draft2.md 5.2.

## C. Verified, guessed, open

**Verified from asm in this pass:** sub_main 0x3B1950, 0x3B19D0 (whole), 0x3B1E80, 0x3B1E90 with its jump table,
0x3B1EE0, 0x3B1F50, 0x3B2000, 0x3B2110, 0x3B2260, 0x3B22D0, 0x3B2390, 0x3B24F0, 0x3B6B80 (once through), 0x3BC1D0,
0x3BCD80, 0x3BCE70, 0x3BCEC0, 0x3BC650, 0x3BC0B0, 0x3BD6D0, 0x3A03A0 (whole), 0x39E400; main 0x18E810, 0x194080,
0x194100, 0x194290, 0x1942F0, 0x194360, 0x194390, 0x194480, 0x194630, 0x194690, 0x194710; plsel 0xD6A220, 0xD6A490,
0xD70760, reward_itembox 0xD6A4E0 (its tests and calls; the drawing arithmetic skipped); lobby 0x71A240 (whole),
0x75F7C0, 0x75F3B0 / 0x75F3F0 (from the built image), 0x7A2B00, 0x7A2B70; game 0x70C180, 0x70C210, 0x70C4F0, 0x70CE90,
the head of 0x70BCE0; the call in sub_main 0x3264B0. The Item_data count, the Demo_cam_tbl words 0x44..0x8B, the two
byte pairs at main 0x1BCE10 / 0x1BCE18 and the dmcam.bin directory were read from the images and the disc directory.

**From our own C and build lists, not asm:** which objects the MH2 PC links for each item function; the ItemCopy
problem (A.4); the host table sizes; LB_ITEMROW.

**Guessed:** the names of kinds 2 / 3 ("ammo", "coating") and of hunter kinds 9 / 10; what the nine exclusive items
0xA1..0xA9 and item 0x87 are; the meaning of Item_data +0x02, +0x14, +0x16; that the village's quest record + 0x08 and
the mission info + 0x08 are the same field; the table 0x8BEE60 as "large monster"; that the import keeps small
Demo_cam_tbl words; that scripts hold no absolute addresses.

**Not read (open):** sub_main 0x3B3250, 0x3B6B50, 0x341AC0; Ud_u_item_stack 0x3B7760 and the other box functions
(0x3B6E80..0x3B7CB0): how the village moves items between pouch and box; the three other callers of lobby 0x71A240
(0x6C9924, 0x6CD318, 0x76E638) and the callers of 0x75F7C0; plsel 0xD73050; who sets UD+0x2C97, UD+0x297C, UD+0x297E;
game 0x70BCE0's quest-number switch and the intro records' layout beyond +2, +4, +0x10, +0x14; who requests cameras
0x7C..0x8A at run time; sub_main 0x3A46B0 (the kind list); the size of the PS2 areas 0x5FE840 / 0x8B4D00.

**What to do next, in order:**
1. The three pc_data.txt lines (Item_data, item_str, Demo_cam_tbl), then one MH2 PC build and a look at
   build/pc/rt_tables.c for the new sizes.
2. Fix ItemCopy on MH2 (A.4) and check it in a hidden run: with RT_QUEST_TRACE the pouch printed from PLW+0x77C must
   equal UD+0x2040 after hunter set-up, and UD+0xC24..0xC73 must stay as the save had it.
3. A.5 under VERSION_MH2. Checks in a hidden run with a test aid that calls the functions directly: stack an id of 500
   or more (fails today); fill 20 slots and stack a 21st kind -> 5, the box UD+0x182C unchanged; stack item 0xA1 then
   0xA2 -> 0 then 3, and Pl_item_num_ck(0xA2) = 1; after a stack with quiet 0 the bit UD+0x2734 for that id is set.
4. Charge the fee at quest start in `--quest` runs (section 0, 2) so the result screen's refund balances.
5. B.4 and B.5, then let camera numbers of 0x44 and up through the request. Check: a quest with kind 7 prints two
   "demo camera" trace lines (0x7C -> file 56, 0x86 -> file 66) and the clear camera plays; a quest without the
   listed kinds logs the stand-in line instead of crashing.
