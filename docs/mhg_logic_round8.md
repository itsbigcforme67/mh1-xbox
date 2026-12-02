# G on the PC: MH1 logic still running in quest play, round 8 (research, 2 Dec 2026)

Reading only: nothing was built, compiled or run, no config or tracked file was edited. Everything below is from G's
own code (our split of the owner's disc: build/mhg/split/*.bin read with objdump through two small scripts in the
scratch folder; tools/mhg_fdiff.py as a reading aid), from the PC's C under src/, and from config/mhg. No listings
are pasted: addresses, offsets and plain descriptions only. The draft C is my own, written from reading the asm, and
**has never been compiled**. Field names follow our headers; where the header has no name the draft uses a raw offset
with a comment.

Tags: **[asm]** = verified by reading G's instructions at the address given. **[code]** = read in the PC source or
config. **[inferred]** = follows from what was read, not seen. **[guess]** = plausible only. **[not read]** = left
open on purpose.

Guard for every hunk: `#if defined(VERSION_MHG) && !defined(VERSION_MH2)` (written `G_ONLY` below to keep the hunks
short; spell it out when applying, MH2 carries these files).

Not touched: anything in em_cmd_nm.c (another change is in flight there).

## 0. Order by what a player notices, and corrections to earlier notes

| # | Item | Who meets it | Section |
|---|---|---|---|
| 1 | Field combining: G gives a variable number of items per combine, has a skill that gives the most, rolls success differently, and combines known recipes without the wait | every combine | 3 |
| 2 | Supply box still hands out items before the supplies "arrive" (quest_w+0x165) | quests with delayed supplies | 2 |
| 3 | pl_chr_sub forces animation speed 2.0 over the gather / carve speed-up that round 6 ported | every gather with G's speed skill | 4.1 |
| 4 | Dual Swords: follow-up after the side step and after pl_at050 goes to the wrong action or nowhere | Dual Swords users | 4.2 |
| 5 | Knock-down pl_dm015: G's is longer, has a get-up motion and a second version (damage type 26) | that damage reaction | 4.3 |
| 6 | Sharpness icon glow: one colour per level in G | every blade hunt | 5.1 |
| 7 | Monsters: thief that comes back instead of leaving for good, new em09 throw attack, kind-5 revival on stages 34-39, em03 story wait, variant sound ids | those monsters | 6 |
| 8 | Pit_mv: chat and chief-window paths, chat wait countdown | mostly online | 1 |
| 9 | Record bits for 52 special items (User_data+0xDE8) never set | online card / PS2 save swap | 5.2 |
| 10 | Two zero tables left (lit_2128, lit_826_003581F8) | quest page fallback, an online line | 7 |

Corrections to docs/mhg_mh1_logic.md and docs/mhg_zero_tables.md, each read in the asm:

- **Row 30 (Pit_mv)**: the PitMenu+0x20 store is a chat wait counter, not a pause-menu condition. Nothing offline.
- **Row 29 / the trans_box comment in menu_disp_nm.c ("why: not read")**: the byte at quest_w+0x165 is "supplies not
  delivered yet". It is mission header byte 0x45; f_quest.c's quest_kill_count_ck (already G) clears it when the kill
  count is reached and shows the message. The drawing is gated (round 7); the taking is not (section 2).
- **Row 32 ("item seen" bit)**: it is not one bit per item. Only 52 chosen item ids have a bit (section 5.2).
- **Row 19 (em inits)**: game 0x549FE0 is em_char_set with the frame set up at once; the stay / run-away timers are
  already handled by config (pc_data `list:` lines, rt_data.c g_stage_lists). Nothing to port.
- **Row 33 (Pl_item_charge)**: offline G reads the same table as the PC (pl_supp_tbl[kind * 6 + n], pc_data line
  263). The other branch needs system_w+0x43 set and system_w+0x10 clear [asm, main 0x12D170]; what mode that is:
  [guess] the power-on demo. Nothing to port.
- **Row 22 (em10_msg_set)**: done in round 7 (em10_lock_set in em10_nm.c) [code].
- **"11 player-visible zero tables still zero"**: today 9 of the 11 have G addresses in build/mhg/pc/symbols
  (2 Dec 03:26). Two are still zero (section 7). The file build/mhg/pctree/build/pc/mhg_tables_missing.txt is from
  4 Nov and still lists map4_trade_*; it is stale, not the symbols.

## 1. Pit_mv, the rest (G main 0x119590; PC: src/main/menu/menu_nm.c)

Round 7 did the Select mask (lpPit+0x95). Three things are left. All [asm].

### 1a. The chat wait counter, PitMenu+0x20 (G 0x11993C)

- Inside the existing `if (Online_ck() == 1)` block, after PitMenu+0x29 is cleared: an s32 at PitMenu+0x20 is counted
  down by one per tick and held at 0. The same lines are in G's Pit_mv_lb (0x119C9C).
- Writer: G Chat_move (main 0x2210A0) stores 60 there after every non-empty chat line, whatever happens to the line
  (sent, refused by the word check, turned into a gesture) [asm, 0x221268].
- Reader: G Chat_init (main 0x220F90) passes it to main 0x20B990, which stores it in the soft keyboard's work at
  lpSKey+0x44 [asm]. What the keyboard does with it: [not read]; [guess] it ignores input for that many ticks, a
  one-second gap between chat lines.
- The PC's Chat_init / Chat_move (src/main/chat/chat_nm.c) are MH1's and never touch it. So the countdown alone
  changes nothing; it only matters with the two chat functions and the keyboard side. Online only.

### 1b. Chat and chief-window paths zero the keys and go on (G 0x119990-0x119A48)

`PitMenu.open == 0`:
- Chat opens (same test as MH1, with G's chat-key check at main 0x12D080 in place of kb_chat_in_chk): G calls
  Chat_init, then sets both key words to 0 and **falls through** to item_stock_mv and the rest of the frame. MH1
  calls map_move(sw, hold) and leaves the case.
- Chief window (game_w.x1E7 != 0): when SonchoMove (our func_63B0C0) returns non-zero, G zeroes both key words, adds
  one to PitMenu.open and again falls through. MH1 leaves the case.
- So on that frame G still runs item_stock_mv(0), the menu / box / map step with no keys, and Pit_effect_move.

`PitMenu.open == 1` (G 0x119B10-0x119B98):
- Chat: Chat_move(sw), then map_move with Select (0x4000) masked out of both arguments.
- Chief window: unchanged (open = 0 when SonchoMove returns 0).
- Then, for both: `item_stock_mv(0)`, and if that returns 0 and lpPit->x05 == 1, `menu_move(0)`. MH1 runs neither
  while a window is open. No Pit_effect_move in this case (as MH1).

What the player gets on the PC today: while the chat line or the chief's window is open the item-stock window and
an open pause menu stand still, and item_pick_declaration_timer does not count; in G they keep running with no keys.
On the opening frame the HUD effects skip one step. With Select held while chatting the map reacts; in G it does not.
Size of the effect: small [inferred]. The chief window is offline (training quests [guess]); chat is online.

G's chat-key check (main 0x12D080, replaces kb_chat_in_chk) [asm]: with a modifier bit of 0x22 down and a key code
58-69 (the function keys of a USB keyboard) it calls Pl_chat_act_req(code - 57) and main 0x1193E0 and returns 0
(a gesture shortcut); with a modifier bit of 0x55 it returns 1; else as MH1 (a key other than code 0x29). No draft:
the PC host owns the keyboard (src/pc), and lpSKey's G offsets (0x666 / 0x667) are not in our headers.

### 1c. Draft (menu_nm.c, Pit_mv; replaces the inner `switch (PitMenu.open)`)

```c
#if G_ONLY
/* G's PitMenu+0x20: ticks before the next chat line (Chat_move 0x221268 stores 60; Pit_mv 0x11993C counts down).
 * It sits inside the header's _padG[7] (0x1C..0x22). */
#define PIT_CHAT_WAIT (*(s32 *)((u8 *)&PitMenu + 0x20))
#endif
```

```c
        if (Online_ck() == 1) {
            Join_pl_chk();
            FLDS8(PitMenu, PMO(0x22)) = 0;
#if G_ONLY
            if (PIT_CHAT_WAIT > 0) {            /* G 0x11993C */
                PIT_CHAT_WAIT--;
            } else {
                PIT_CHAT_WAIT = 0;
            }
#endif
        }
#if G_ONLY
        switch (PitMenu.open) {
        case 0:
            if (game_w.x1E7 == 0) {
                if (pl->work88C == 0 && pl->x8C6 == 0 && Online_ck() == 1 && softkey_ck() == 1 &&
                    ((r = kb_chat_in_chk(), ((u16)sw & 0x100) != 0) || r == 1)) {
                    Chat_init();
                    hold = 0;                   /* G 0x119A08: no keys for the rest of this frame, and no break */
                    sw = 0;
                }
            } else if (func_63B0C0(sw) & 0xFF) {
                hold = 0;                       /* G 0x119A2C */
                PitMenu.open++;
                sw = 0;
            }
            if (item_stock_mv(sw) == 0) {
                switch (lpPit->x05) {
                case 0:
                    if (pl->x8C6 == 0 && ((u16)sw & 0x8000)) {
                        menu_init();
                        se_req(7, 0x11, 0);
                    } else {
                        if (lpPit->x06 != 0) {
                            Pl_box_select(pl);
                        } else {
                            map_move(sw, hold);
                        }
                        lpPit->x06 = pl->work8C2;
                    }
                    break;
                case 1:
                    menu_move(sw);
                    break;
                }
            }
            Pit_effect_move();
            break;
        case 1:
            if (game_w.x1E7 == 0) {
                Chat_move(sw);
                map_move(sw & 0xBFFF, hold & 0xBFFF);       /* G 0x119B28 */
            } else if (!(func_63B0C0(sw) & 0xFF)) {
                PitMenu.open = 0;
            }
            if (item_stock_mv(0) == 0 && lpPit->x05 == 1) { /* G 0x119B68 */
                menu_move(0);
            }
            break;
        }
#else
        /* MH1's switch, as it is today */
#endif
```

Notes:
- G's clear path zeroes PitMenu+0x1A where MH1 zeroes +0x18, and G's Chat_move treats +0x1A as "show message 20
  once". So G probably moved MH1's 0x18..0x1B by two bytes [guess]; the PC uses MH1's names on both sides, so
  nothing to change.
- Pit_mv_lb (G 0x119C20, the village): same countdown; keys come from lobby 0x58E300 (Get_sw2(0), or lbmw+6 when
  lbmw+5 is set) instead of pit_key_repeat; after Chat_init the keys are zeroed and the frame goes on to
  lb_item_stock_mv / the lobby menu core / Pit_effect_move; while chatting it runs lb_item_stock_mv(0) and the menu
  core with 0 [asm]. Village, online chat only: not drafted.

### 1d. Hidden-run check

- Offline: a quest where the chief's window shows (find one by logging game_w.x1E7 != 0 at quest start over
  tools/test_all_quests_g.sh). Open the pause menu, let the window open, take `--shot` pictures two frames apart:
  with the draft the menu cursor animation keeps moving under the window.
- Online (tools/test_online_g.sh, own server): open chat with the pause menu's item window up; log
  item_pick_declaration_timer per tick: it must keep falling while the chat line is open.
- The counter: log PIT_CHAT_WAIT; it stays 0 until G's Chat_move is ported.

## 2. Supply box: taking items while quest_w+0x165 is set (G sub_main 0x4CD960; PC: src/main/pl/pl_nm.c)

**Answer: yes, the PC still hands them out.** [asm + code]

- G Pl_box_select: after the four cursor moves (so the cursor still moves), at 0x4CDB48 it reads the signed byte at
  quest_w+0x165 and, when it is not 0, jumps to the function's end. No taken-flag test, no item test, no box_get.
  [asm]
- The PC's Pl_box_select has no such test [code]. With round 7's trans_box change the box is drawn empty, but circle
  on a slot still gives the hidden item.
- What the byte is [asm + code]: Quest_start copies mission header bytes 0x45-0x47 to quest_w+0x165..0x167.
  quest_kill_count_ck (f_quest.c, G sub_main 0x4B55F0) handles kind 2: count kills of monster kind [1], and at count
  [2] clear [0], show quest_kill_msg and play sound 0x77. So kind 2 = "supplies arrive after N kills" [inferred from
  the two gates; the message text was not read]. Other non-zero kinds would keep the box shut for the whole quest;
  whether any quest uses them: [not read].
- Readers found by address in main: trans_box (0x124F1C) only. Pl_box_select is in sub_main and was read directly.
  Code that reaches the byte through a pointer was not searched for. The online host's side of box_get
  (net_send_host(1, ...)) was [not read]: the client-side gate below is enough when every client has it.

Draft (pl_nm.c, Pl_box_select, right after the last cursor block `if (a & 0x1000) { ... }`):

```c
#if G_ONLY
        if (quest_w.x165[0] != 0) {     /* G 0x4CDB48: supplies not delivered yet (mission header 0x45) */
            return;
        }
#endif
```

(pl_nm.c must see the QUEST_W struct: `#include "quest.h"`. menu_disp_nm.c reads the same byte as
`(s8)quest_w[0x165]` through a byte view; use whichever view the file already has.)

Check: log quest_w.x165[0..2] at quest start over the 98 offline quests to find one with [0] == 2 (which quests:
[not read]). In that quest, at the camp: `--input` up to the box, circle on slot 0, then log the pouch
(pl->item[0..19]). Before the kills nothing may arrive; after RT-killing the counted monsters the message shows, the
box draws its items and circle takes one.

## 3. Field combining (PC: menu_nm.c, src/main/item/item_nm.c)

G: main 0x11B8B0 Menu_mix_mv, 0x10D3C0 Item_preparation, 0x11CD30 ItemStockRequest, 0x11CF10 item_stock_mv.

Round 6 changed the failure item (122). The rest of the cluster is still MH1's. All [asm] unless marked.

### 3a. What G does

**Item_preparation** takes five arguments: (u8 *count, pl, a, b, mode).
- Success test: `ran_suu(1) % 100 < rate`. The rate is asked for first, then the random number. The PC has
  `rate >= ran_suu(1) % 101` (MH1) in one expression, so the order of the two calls is the compiler's choice [code].
- On success the number of items made goes to *count:
  - with skill 138: `max_tbl[recipe byte 5]` (7 bytes at main 0x2EABC0);
  - else: a list picked by recipe byte 5 (7 pointers at main 0x254B70, the lists are the 0x28 bytes at main
    0x2EAB98): first byte = base count, then percent steps. One more `ran_suu(1) % 100`; while it is not below the
    step, count++, subtract the step, next step.
- On failure *count = 0 and the result is -1.
- mode 0: both ingredients leave the pouch (as MH1). mode != 0 (the village box): for each ingredient, when the box
  holds none of it G calls sub_main 0x4C5DE0(id, 1), else Ud_item_stack(id, -1). 0x4C5DE0 was [not read]; the draft
  keeps MH1's two Ud_item_stack calls there.

**Menu_mix_mv**, state 2 (confirm):
- A new flag at lpPit+0x91, cleared each tick. It is set to 1 whenever Item_preparation_list_chk says the recipe is
  already known (in all three sub-cases). Call it "known recipe".
- When mix_item_chk fails for a picked slot, G first looks the item id up again in the pouch (sub_main 0x4CC100:
  the first of the 20 slots holding that id, 0xFF if none) and only flags the error (x7C |= 4) when it is gone. MH1
  flags at once. So in G a slot that moved (sorting, an item picked up) does not cancel the combine.
- On circle with no error: known recipe -> wait 1 tick and no start effect; else wait 30 ticks and the start effect
  (main 0x1270D0(0) = mix_effect_set(0) at the pause menu's place). Then state++, the result from Item_preparation
  with &lpPit+0x92 as the count, and the "busy" flag.
- With an error G plays sound 21 on circle (as MH1).

State 3: as MH1, but on failure the count byte is set to 1 next to item 122. The result sounds (14 / 13) are inside
G's mix_effect_set; the PC's separate se_req calls give the same sounds [asm for kinds 1 / 2; kind 0 uses
adx_se_set(.., 16) in G where MH1 has se_req(7, 15): the first argument was not read].

State 4: `ItemStockRequest(pl, item, code, 0, count)`: flags 0 (MH1 1) and the count as a fifth argument.
- result 0 / 1: the item sound only when not a known recipe; next wait is 1 tick for a known recipe, else 30.
- result 2 / 3: `set01_set(1, 3, item)` called here (flags 0 no longer makes ItemStockRequest show it); same wait.
- result 5: as MH1.

**ItemStockRequest**: `Pl_item_stack(pl, id, count)` instead of 1; when the pouch is full (result 5, not a held
item) the count is kept in the window's work (G lpPit+0x56). **item_stock_mv**: after the swap is confirmed,
`Pl_item_stack(pl, x52, count)` instead of 1; the up / down sound in the window is 23 (MH1 22).

Only one direct call of ItemStockRequest was found in G's main / sub_main / game / lobby asm (Menu_mix_mv). How G's
gather and carve paths hand out items now was [not read]; the PC's other callers keep the four-argument form below
with count 1.

What the player gets on the PC today: one item per combine where G can give more; skill 138 does nothing; the
success odds are MH1's (about one point kinder); known recipes still take the 30-tick wait and the effect twice.

### 3b. Data (config/mhg/pc_data.txt, add under `[main]`)

```
item_pre_num_ptr_g = 0x00254B70; // size:0x1C    # G Item_preparation (main 0x10D3C0): 7 pointers by recipe byte 5 to the count lists below
item_pre_num_g = 0x002EAB98; // size:0x28 noptr  # the count lists: base count, then percent steps (G 0x10D4A4)
item_pre_nummax_g = 0x002EABC0; // size:0x8 noptr # count with skill 138, by recipe byte 5 (7 used; G 0x10D47C, gp-0x7FB0)
```

Checked [code]: Item_preparation_tbl2 (0x2549A0, 0x1B8) ends at 0x254B58 and pre_manual_rate_tbl (0x2EAB90, size 6
in build/mhg/pc/symbols) ends at 0x2EAB96, so neither overlaps. The seven pointer words must be in
config/mhg/pc_ptrs.txt after the next full tools/mhg_pcmeta.py run (its scan picks up words that point into a sized
object): check that 254B70..254B88 appear there. [inferred: not run]

### 3c. Draft C

item_nm.c (G's function; MH1's four-argument one stays for the other callers):

```c
#if G_ONLY
extern u8 *item_pre_num_ptr_g[7];
extern u8 item_pre_nummax_g[8];
int Pl_Skill_ck(PLW *, int);

/* G main 0x10D3C0: *num = how many of the result are made (0 on failure) */
s16 Item_preparation_g(u8 *num, PLW *pl, int a, int b, int mode) {
    IPREP *e;
    s16 rate;
    s16 res;

    e = Item_preparation_adrs(a, b);
    if (e == 0) {
        return -1;
    }
    rate = (s16)(s8)Item_preparation_rate(a, b, mode);      /* before the random number, as G */
    if ((int)((u16)ran_suu(1) % 100) < rate) {
        res = e->res;
        if (Pl_Skill_ck(pl, 138) == 1) {
            *num = item_pre_nummax_g[(u8)e->x05];
        } else {
            u8 *p = item_pre_num_ptr_g[(u8)e->x05];
            int r;

            *num = *p++;
            r = (u16)ran_suu(1) % 100;
            while (r >= *p) {
                (*num)++;
                r -= *p++;
            }
        }
    } else {
        *num = 0;
        res = -1;
    }
    if (mode == 0) {
        Pl_item_stack(pl, a & 0xFFFF, -1);
        Pl_item_stack(pl, b & 0xFFFF, -1);
    } else {                                    /* G: sub_main 0x4C5DE0 when the box holds none [not read] */
        Ud_item_stack(a & 0xFFFF, -1);
        Ud_item_stack(b & 0xFFFF, -1);
    }
    return res;
}
#endif
```

menu_nm.c, next to MIX_FAIL_ITEM:

```c
#if G_ONLY
#define MIX_KNOWN (((u8 *)lpPit)[0x91])     /* G: 1 = the recipe is in the known list: no wait, no start effect */
#define MIX_NUM   (((u8 *)lpPit)[0x92])     /* G: items made by this combine (Item_preparation_g) */
/* G keeps the stock window's count at lpPit+0x56 and moved MH1's x56 to +0x8F. The PC header still has x56 at
 * 0x56, so the count takes the free byte at 0x8F (the header's _pad8F) until the header is put right. */
#define PIT_STOCK_NUM (((s8 *)lpPit)[0x8F])
s16 Item_preparation_g(u8 *, PLW *, int, int, int);

/* G sub_main 0x4CC100: the first pouch slot holding the item, 0xFF if none */
static u8 mix_item_slot_g(PLW *pl, u16 id) {
    s16 i;

    for (i = 0; i < 20; i++) {
        if (pl->item[i].id == id) {
            return i;
        }
    }
    return 0xFF;
}
#endif
```

ItemStockRequest: give it the count.

```c
#if G_ONLY
int ItemStockRequestN(PLW *pl, int id, int code, int flags, int num);
int ItemStockRequest(PLW *pl, int id, int code, int flags) {
    return ItemStockRequestN(pl, id, code, flags, 1);
}
int ItemStockRequestN(PLW *pl, int id, int code, int flags, int num) {
#else
int ItemStockRequest(PLW *pl, int id, int code, int flags) {
#define num 1
#endif
    ...
    r = Pl_item_stack(pl, id, num) & 0xFFFF;                /* G 0x11CDA4 */
    ...
        lpPit->x50 = id;
#if G_ONLY
        PIT_STOCK_NUM = num;                                /* G 0x11CEBC */
#endif
```

(menu10.c holds a second copy of ItemStockRequest; give the linked one the change. `#undef num` after the function.)

item_stock_mv, state 5:

```c
                Pl_item_erase(pl, lpPit->x49);
#if G_ONLY
                Pl_item_stack(pl, (u16)lpPit->x52, PIT_STOCK_NUM);  /* G 0x11D2F4 */
#else
                Pl_item_stack(pl, (u16)lpPit->x52, 1);
#endif
```

and the first `se_req(7, 0x16, 0)` of that function (the up / down move of the window, G 0x11D0C0) becomes
`se_req(7, 0x17, 0)` under G.

Menu_mix_mv, state 2, the two slot checks and the known flag:

```c
        lpPit->x7C = 0;
#if G_ONLY
        MIX_KNOWN = 0;
        if (mix_item_chk(MIX70, lpPit->x6C) == 0) {         /* G 0x11BB50: look the item up again first */
            MIX70 = mix_item_slot_g(pl, lpPit->x6C);
            if (MIX70 == 0xFF) {
                lpPit->x7C |= 4;
            }
        }
        if (mix_item_chk(MIX71, lpPit->x6E) == 0) {
            MIX71 = mix_item_slot_g(pl, lpPit->x6E);
            if (MIX71 == 0xFF) {
                lpPit->x7C |= 4;
            }
        }
#else
        /* MH1's two checks */
#endif
        if (lpPit->x7C == 0) {
            if (Item_preparation_list_chk(lpPit->x6C, lpPit->x6E)) {
                /* ... unchanged ... */
#if G_ONLY
                MIX_KNOWN = 1;                              /* G 0x11BCA8: on every path of this block */
#endif
            }
        } else {
            PitMenu.x12 = 11;
        }
```

State 2, circle with x7B == 0 and no error:

```c
#if G_ONLY
                    if (MIX_KNOWN) {                        /* G 0x11BD54 */
                        lpPit->x72 = 1;
                    } else {
                        lpPit->x72 = 30;
                        se_req(7, 0xF, 0);
                        mix_effect_set(0);
                    }
                    lpPit->x7A++;
                    lpPit->x78 = Item_preparation_g(&MIX_NUM, pl, pl->item[MIX70].id, pl->item[MIX71].id, 0);
                    lpPit->x8D = 1;
#else
                    /* MH1's lines */
#endif
```

State 3, the failure branch: add `MIX_NUM = 1;` under G next to `lpPit->x78 = MIX_FAIL_ITEM;` (G 0x11BF20).

State 4:

```c
#if G_ONLY
        switch ((s16)ItemStockRequestN(pl, (u16)lpPit->x78, lpPit->x76, 0, MIX_NUM)) {
        case 0:
        case 1:
            if (!MIX_KNOWN) {                               /* G 0x11BFEC */
                if (lpPit->x78 == MIX_FAIL_ITEM) {
                    adx_se_set(pl, 8);
                } else {
                    Pl_item_get_se(pl, (u16)lpPit->x78);
                }
            }
            lpPit->x72 = MIX_KNOWN ? 1 : 30;
            lpPit->x7A++;
            lpPit->x8D = 0;
            break;
        case 2:
        case 3:
            set01_set(1, 3, lpPit->x78);                    /* G 0x11C068 */
            lpPit->x72 = MIX_KNOWN ? 1 : 30;
            lpPit->x7A++;
            lpPit->x8D = 0;
            break;
        case 5:
            lpPit->x49 = 0;
            lpPit->x7A = 6;
            lpPit->x8D = 0;
            break;
        }
        break;
#else
        /* MH1's switch */
#endif
```

Open points: the village box combine also calls Item_preparation (mode 1) and G passes a count there too; that
caller was [not read], so it keeps MH1's function and one item. G's Pit_disp_item_mix (main 0x11EF00) prints counts
next to the result (docs/mhg_zero_tables.md section 3); with this port the count exists, the printing is still
MH1's.

### 3d. Hidden-run check

- A quest with two combinable items in the pouch (RT_PL_POKE cannot set items; use a save from tools/test_save_g.sh
  with herbs and blue mushrooms, or the supply box). Script: pause, combine, confirm. Log lpPit->x78, MIX_NUM and
  the pouch count of the result. Run 30 seeds: the counts must vary inside the list's range and never be 0 on success.
- Poke skill 138 into the hunter's skill list (the way round 6 poked skills 33-35): the count is always the table's
  maximum.
- A known recipe (combine the same pair twice): the second time state 3 follows state 2 after one tick and no start
  effect is drawn (`--shot` one frame after circle).
- The referee (tools/referee.py) on a combine scenario checks the random-number order against the real G.

## 4. The hunter

### 4.1 pl_chr_sub: animation speed (G sub_main 0x4F2570; PC: src/main/pl/pl49.c) [asm]

- MH1 sets both speeds (PLW+0x1A0, +0x1F0) to 2.0 every tick, except motion 0x57C on gunners (floor 1.5).
- G adds seven motions: 405, 411, 412, 413, 419, 422, 423. For those the speed is only raised to 2.0 when it is
  2.0 or lower; a higher speed is kept.
- Round 6 ported the 2.6 speed of pl_mv071 / pl_mv093 (skill 170). pl_chr_sub runs after and puts 2.0 back, so
  that speed-up is lost on the PC unless the two run in the other order. [inferred: the order within a tick was not
  traced; which actions use the seven motions was not read; [guess] gathering and carving.]

```c
            c = pl->char0;
            if (c != 3) {
                k = pl->kind;
#if G_ONLY
                if ((k == 1 || k == 5) && c == 0x57C) {
                    if (pl->chr_spd0 <= 1.5f) {
                        pl->chr_spd0 = 1.5f;
                        pl->chr_spd1 = 1.5f;
                    }
                } else if (c == 405 || c == 411 || c == 412 || c == 413 || c == 419 || c == 422 || c == 423) {
                    if (pl->chr_spd0 <= 2.0f) {             /* G 0x4F2668: a floor, not a set */
                        pl->chr_spd0 = 2.0f;
                        pl->chr_spd1 = 2.0f;
                    }
                } else {
                    pl->chr_spd0 = 2.0f;
                    pl->chr_spd1 = 2.0f;
                }
#else
                /* MH1's lines */
#endif
            }
```

Check: quest at a gathering point with skill 170 poked; log pl->chr_spd0 each tick during the gather: 2.6 with the
draft, 2.0 without. Count the ticks from circle to the item message, with and without the skill.

### 4.2 Dual Swords follow-ups (G game 0x551500 pl_mv028, 0x55B650 pl_at050; PC: src/main/pl/f_pl.c) [asm]

- pl_mv028 (the step with a follow-up attack): G lets weapon kind 6 (Dual Swords) take kind 4's branch (0x5516A4).
  At the end kind 4 goes to action 73 (0x49) as before and kind 6 to action 95 (0x5517B0-0x5517E4). The PC's switch
  has cases 4 and 2 only, so Dual Swords get no follow-up.
- pl_at050: at frame 32 with the follow-up armed, kind 4 goes to action 80 (0x50), any other kind to action 97
  (0x55B6E0). The PC always uses 80.

```c
            switch (pl->kind) {
#if G_ONLY
            case 6:                                         /* G 0x5516A4: the Dual Swords share this branch */
#endif
            case 4:
                /* ... unchanged ... */
#if G_ONLY
                        Pl_act_set2(pl, 1, pl->kind == 4 ? 0x49 : 95, 0xC);    /* G 0x5517B0 */
#else
                        Pl_act_set2(pl, 1, 0x49, 0xC);
#endif
```

```c
            if (frame_check2(32.0f, pl, 0) != 0) {
#if G_ONLY
                Pl_act_set2(pl, 1, pl->kind == 4 ? 0x50 : 97, 0xC);            /* G 0x55B6E0 */
#else
                Pl_act_set2(pl, 1, 0x50, 0xC);
#endif
            }
```

Actions 95 and 97 must exist in the PC's pl_attack table for G (f_pl.c has pl_at083-pl_at102 for the Dual Swords;
which of them 95 / 97 are was not looked up). Check: a Dual Swords hunter (RT equipment aid, kind 6 weapon), the
step then circle inside frames 10-44: log pl->flag15 after frame 44: 95. Same for pl_at050: 97.

### 4.3 pl_dm015 and damage type 26 (G game 0x55F010, pl_damage 0x55FCC0; PC: f_pl.c) [asm]

- G's pl_damage table has 27 entries (MH1 26). Entry 26 calls pl_dm015(pl, 1); entry 15 calls pl_dm015(pl, 0).
  On the PC type 26 falls to the default (back to normal at once).
- G's pl_dm015 has four states where MH1 has two:
  - 0: as MH1 plus x06 = 0.
  - 1: version 1 only: at frame 28 go to state 3 with motion 226 (blend 6, start frame 20). Else: slide as MH1 while
    frame 40 is not reached; at frame 40 go to state 2.
  - 2: each time frame 44 comes, x06++. Version 1: go on at once. Version 0: go on at the second time. Going on =
    state 3 and motion 226 (blend 2).
  - 3: when the motion ends, pl_to_normal(pl, 0, 12, 0).
- MH1 goes back to normal when motion 218 ends. So G's knock-down is longer and ends with a get-up motion.
- Who sets damage type 26: [not read].

```c
#if G_ONLY
static void pl_dm015(PLW *pl, s32 arg1) {               /* G game 0x55F010 */
    f32 sp30[3];
    f32 sp20[3];

    switch (pl->x05) {
    case 0:
        pl->x05++;
        pl_chr_set2(pl, 0xDA, 4, 0);
        pl->x06 = 0;
        action_timer_calc(pl, 0);
        Pl_basic_flagset(pl, 0, 0, 1);
        break;
    case 1:
        if (frame_check2(28.0f, pl, 0) != 0 && arg1 == 1) {
            pl->x05 = 3;
            pl_chr_set2(pl, 226, 6, 20);
            break;
        }
        if (frame_check2(40.0f, pl, 0) != 0) {
            pl->x05++;
            break;
        }
        sp30[0] = 0.0f;
        sp30[1] = 0.0f;
        sp30[2] = -18.0f * flCos(2.0f * (3.1415927f * ((90.0f * (pl->work19C / 42.0f)) / 360.0f)));
        flvecApplyMat33(sp20, sp30, (f32 *)((u8 *)pl + 0x20));
        pl->pos[0] = pl->pos[0] + sp20[0];
        pl->pos[2] = pl->pos[2] + sp20[2];
        if ((pl->work39C % 7) == 0) {
            eft13_set(pl, 5, 9);
            eft13_set(pl, 8, 9);
        }
        break;
    case 2:
        if (frame_check2(44.0f, pl, 0) != 0) {
            pl->x06++;
            if (arg1 == 1 || (arg1 == 0 && pl->x06 >= 2)) {
                pl->x05++;
                pl_chr_set2(pl, 226, 2, 0);
            }
        }
        break;
    case 3:
        if (pl->work194 == 0) {
            pl_to_normal(pl, 0, 0xC, 0);
        }
        break;
    }
}
#else
/* MH1's pl_dm015 */
#endif
```

and in pl_damage's switch, under G: `case 26: pl_dm015(pl, 1); break;`.

Check: the referee with a hit that gives type 15 (find the type by logging pl->flag15 when mode is damage); compare
the tick the hunter is free again with the real G. Motion 226 must be in G's hunter motion set [not read].

### 4.4 fish_com_ck (G game 0x554B50) [asm]

G's jump table (game 0x6D6B40, six entries for actions 78-83) sends action 78 (0x4E) to the function's end: the
circle (cast, action 79) and cross (cancel) reactions of MH1's `case 0x4E` are gone. Cases 0x50 and 0x51 / 0x52 are
unchanged. How G leaves action 78 now was [not read] (pl_mv078 itself is byte-identical), so a fence is only safe
after that is read:

```c
#if !G_ONLY     /* G 0x554B50: no reaction in action 78 (jump table game 0x6D6B40) */
        case 0x4E:
            ...
            break;
#endif
```

Check before applying: a fishing run in a hidden quest; log pl->flag15 through one cast with and without the fence.

### 4.5 Read at diff level only, not drafted

- pl_shell_sel (G game 0x54B1C0): new early exit for gunners (kinds 1 / 5 only), a test of flag14 == 1, kinds 10 and
  8 in a compare list, x05 < 2. The PC body already has one G marker [code]; compare the rest.
- pl_light_change (G main 0x10E6D0, 97 lines differ): [not read].
- cam_plEX_zoom: draft exists (docs/mhg_shop_em20.md section 4).

## 5. HUD and save data

### 5.1 disp_slash_level: glow colour per sharpness level (G main 0x123E10; PC: src/main/menu/menu_slash.c) [asm]

- MH1: level 0 glows with a colour mask of 0xFFFF0000, levels 1-2 do not glow, levels 3 and up glow white.
- G: a table of six u32 masks at main 0x25D7B0, one per level. Mask 0 = no glow; else the glow colour is
  `(alpha << 24 | 0xFFFFFF) & mask`. Levels 0-2 give MH1's result; levels 3, 4 and 5 each have their own colour.
  (The PC's comment calls this the long sword's spirit gauge; it is the sharpness level icon, Pl_slash_lv_ck.)
- The texture slot 282 -> 321 difference stays as it is (the PC keeps MH1 slots).

config/mhg/pc_data.txt, `[main]`:

```
slash_lv_col_g = 0x0025D7B0; // size:0x18 noptr   # G disp_slash_level (main 0x123EE0): glow colour mask per sharpness level 0-5, 0 = no glow
```

(needle_data is 0x25D760 size 0x48 and ends at 0x25D7A8; item_col_tbl starts at 0x25D7D0: no overlap [code].)

```c
#if G_ONLY
extern u32 slash_lv_col_g[6];
#endif
...
    flps0008(&q);
#if G_ONLY
    if (slash_lv_col_g[lv] != 0) {
        SetFilterMode(1);
        SetTrnslMode(4, 1);
        v = ((System_timer & 0x7F) << 9) & 0xFFFF;
        q.col = ((((s8)(127.0f * flSin(0.0000958738f * (f32)v)) + 0x7F) << 24) | 0xFFFFFF) & slash_lv_col_g[lv];
        q.uv[1] = 0x31;
        q.uv[3] = 0x4B;
        flps0008(&q);
        SetTrnslMode(4, 5);
    }
#else
    /* MH1's block */
#endif
```

Check: RT_PL_POKE the sharpness (87E) to values in each band of a 6-band weapon; `--shot` the HUD icon; count the
glow's hue per level; compare with tools/g_ref_shot.sh pictures.

### 5.2 Record bits for special items (G sub_main 0x4C8EF0, 0x4C8B10) [asm]

- Ud_item_stack, Pl_item_stack, Ud_u_item_stack and Ud_item_num_ck3 call sub_main 0x4C8EF0(&User_data, id) when an
  item is gained. It maps the id through a compare chain (0x4C8B10) to a bit number, or to "none", and sets that bit
  in the two words at User_data+0xDE8.
- 52 ids have a bit (bits 0-24, 26-51, 62, 63). The pairs below were pulled out of the compare chain by script.
- Reader on our side: the generated online function gn_sub_main_func_004C8F90.c reads User_data+0xDE8 (UDMO) [code].
  What it shows: [not read]; [guess] part of the hunter's online record. Offline nothing reads it [inferred].
- Where each of the four functions calls it (after which test) was read only for Ud_item_stack (0x4C56E4, on the
  "new item put in the box" path); the other three: [not read]. The draft calls it wherever an item is added.

```c
#if G_ONLY
/* G sub_main 0x4C8B10: {item id, bit}; 0x4C8EF0 sets the bit in User_data+0xDE8 (two words) */
static const u16 ud_item_bit_g[][2] = {
    {167,0}, {159,1}, {189,2}, {226,3}, {252,4}, {257,5}, {304,6}, {281,7}, {314,8}, {315,9}, {288,10}, {289,11},
    {324,12}, {325,13}, {295,14}, {296,15}, {336,16}, {268,17}, {341,18}, {345,19}, {349,20}, {356,21}, {351,22},
    {366,23}, {364,24}, {407,26}, {408,27}, {403,28}, {409,29}, {414,30}, {410,31}, {412,32}, {416,33}, {425,34},
    {431,35}, {417,36}, {423,37}, {426,38}, {429,39}, {432,40}, {434,41}, {436,42}, {437,43}, {433,44}, {395,45},
    {394,46}, {160,47}, {458,48}, {456,49}, {447,50}, {246,51}, {388,62}, {163,63},
};

void ud_item_bit_set_g(u16 id) {
    u32 i;

    for (i = 0; i < sizeof(ud_item_bit_g) / sizeof(ud_item_bit_g[0]); i++) {
        if (ud_item_bit_g[i][0] == id) {
            *(u32 *)((u8 *)&User_data + UDMO(0xDE8) + (ud_item_bit_g[i][1] >> 5) * 4) |=
                1u << (ud_item_bit_g[i][1] & 0x1F);
            return;
        }
    }
}
#endif
```

Check: give one of the ids (the supply box or a reward), save, read the two words in the card file
(tools/test_save_g.sh); then an online login on our own server and look at what 0x4C8F90 sends.

### 5.3 Get_hunter_status (G sub_main 0x4C5160) [asm]

G returns early when the byte at User_data+0xC23 is 0 (it copies the word at +0x1C and stores 0 to the last output).
Nothing for a normal save, as RELEASE_G section 6 says. Not drafted.

### 5.4 Read at diff level only

disp_item (47 lines), disp_item_list_present (102), player_info_sub (115), menu_move (67; G's is 44 instructions
shorter): [not read] beyond the texture-slot lines the table already names.

## 6. Monsters (not em_cmd_nm.c)

### 6.1 em09 act 14: the thief comes back (G game 0x5D4100; PC: src/game/em/em09c.c / em09_nm.c) [asm]

State 2, when the motion ends: MH1 calls Quest_enemy_escape, x04++, x01 = 0, then the pull_em_yobi / Item_stolen
steps. G keeps those two steps and then calls em_status_init, em09_init and Quest_enemy_revival_set: the monster is
set up again as a revived one instead of leaving the quest.

```c
        if (em->x194 == 0) {
#if G_ONLY
            if (w->x4B == 1) {                          /* G 0x5D41A0 */
                pull_em_yobi(w->x28);
            }
            if (w->item != -1) {
                Item_stolen((s32)w->pl, (u16)w->item, w->item_num);
            }
            em_status_init(em);
            em09_init(em);
            Quest_enemy_revival_set(em);
#else
            /* MH1's lines */
#endif
        }
```

The linked copy: em09c.c is in the EM list and em09_nm is weak (tools/build_pc.sh lines 120 / 136); change the one
the binary takes. Check: a quest with the stealing monster of this file; let it steal and leave; log the EMW slot
(mode, x04) for the next 600 ticks: with the draft the slot comes back alive.

### 6.2 em09 move 3: a new attack for x15 = 4 and 5 (G game 0x5D5A10, new function game 0x5D58B0) [asm]

G's table has six entries: 0-3 as MH1, 4 and 5 call a new function:

```c
#if G_ONLY
void shell14_set(EMW *, int);

static void em_atk04_g(EMW *em) {                       /* G game 0x5D58B0 */
    EM09W *w = (EM09W *)em->ex;

    switch (em->x05) {
    case 0:
        em->x05++;
        em->work08 = 20;
        em_char_set(em, 36, 0, 0);
        break;
    case 1:
        if (--em->work08 > 0) {
            break;
        }
        em->x05++;
        em->work08 = 60;
        *(s16 *)((u8 *)w + 0xE) = 1;
        shell14_set(em, em->x15 == 4 ? 2 : 3);
        break;
    case 2:
        if (--em->work08 > 0) {
            break;
        }
        em->x05++;
        em_char_set(em, 74, 0, 0);
        break;
    case 3:
        if (em_frame_check(em, 48.0f, 0) != 0) {
            em->x05++;
            *(s16 *)((u8 *)w + 0xE) = 0;
        }
        /* fall through */
    case 4:
        if (em->x194 == 0) {
            em09_next_act_set(em);
        }
        break;
    }
}
#endif
```

and in em_move03_005AA670 under G: `case 4: case 5: em_atk04_g(em); break;`. `work08` is the s32 at EMW+8 (use the
header's name). Open: which part of G's em09 AI picks x15 4 / 5, and whether the PC's shell14 has G's types 2 and 3:
[not read]. Without the AI side this code is never reached, so it is safe but inert.

### 6.3 em04 revival, kind 5 (G game 0x5BA550; PC: src/game/em/em04_nm.c) [asm]

After the revival set-up, kind 5: stages 22, 42, 44, 46, 69 escape as MH1; **new: on stages 34, 35, 36, 38, 39
nothing more is done**; all other stages call em04_act_set(em, 1, 4, 0) as MH1. The other kinds' list is unchanged
(1, 22, 23, 32, 33, 35, 42, 44, 46, 69).

```c
            switch (em->stg) {
            case 0x16: case 0x2A: case 0x2C: case 0x2E: case 0x45:
                /* escape, unchanged */
                break;
#if G_ONLY
            case 34: case 35: case 36: case 38: case 39:    /* G 0x5BA614: no act set */
                break;
#endif
            default:
                em04_act_set_k(em, 1, 4, 0);
                break;
            }
```

Check: a kind-5 monster on one of those stages (which quests: [not read]); kill it, wait for the revival, log its
mode / act for 60 ticks.

### 6.4 em03 move 6: the story wait (G game 0x5B69A0; PC: src/game/em/em03.c) [asm]

MH1: x15 == 0 runs em_demo00 (a countdown at EMW+0x798, then escape). G: sets the byte at EMW+0x9D9 and the s16 at
EMW+0x40C to 5 every tick; state 0 (x05): x05++, 1.0f to EMW+0x930, em_char_set(em, 1, 0, 0); state 1: when
Event_flag_ck(21) == 1, em03_to_normal(em).

```c
static void em_move06_0058A310(EMW *em) {
#if G_ONLY
    FLD8(*em, 0x9D9) = 5;                               /* G 0x5B69B4 */
    em->x40C = 5;
    switch (em->x05) {
    case 0:
        em->x05++;
        *(f32 *)((u8 *)em + 0x930) = 1.0f;
        em_char_set(em, 1, 0, 0);
        break;
    case 1:
        if (Event_flag_ck(21) == 1) {
            em03_to_normal(em);
        }
        break;
    }
#else
    /* MH1's switch */
#endif
}
```

The PC's EMW is G's 0xC40 layout for these offsets [inferred from the asm being G's; check 0x9D9 / 0x930 against
include/em.h before use]. Which scene sets mode 6: [not read]; [guess] a village-intro or training scene.

### 6.5 Variant sound ids (G game 0x5F7800, 0x5F7900 in em15's file; 0x5CECB0 in em08's) [asm]

All three sound helpers start with the same new lines: when the monster's type byte (EMW+0x1B) is 1 and the sound id
is 66-97, add 30 to the id. So the type-1 variant of those monsters has its own voice set.

```c
#if G_ONLY
    if (em->type == 1 && se >= 66 && se < 98) {         /* G 0x5F7818 */
        se += 30;
    }
#endif
```

at the top of sound_call_sub_005CBA30 and sound_call_parts_005CBB00 (the linked copies: em15_r12.c or em15_nm.c)
and of sound_call_005A3D10 (em08_aij.c; its PC body is MH1's C). Check: a type-1 monster of those files (which
quests: [not read]); log the ids passed to Em_se_req2.

### 6.6 Read at diff level only, not drafted

- **em09 animation script** (ef_move_sub_005AB750, G game 0x5D6C90, 94 more instructions): a tagAct_191 call and
  motion ids 1070-1075, as the table says. Per-animation reading as in docs/mhg_shop_em20.md section 5 is still to do.
- **em_dmg08_005C9630** (G game 0x5F4F90): a new case for argument 3 with motion 71 and a wait for the motion's end.
- **em14_act_set** (G game 0x5ED510): act 7 also adds one to the byte at the monster's work +0x1A. (The diff tool's
  "CallBack_Event_LobbyCommer" there is a symbol mix-up, not a call.)
- **em04_init** (G game 0x5B7FB0): types 1 **and 3** take the 2.7 scale (three axes and EMW+0x600); hit points go by
  type row 0-3, which em_hp_vital_no_g already does [code]. The PC's em04_init scales type 1 only and does not set
  +0x600. Small draft: `em->type == 1 || em->type == 3` and the fourth store; not written out because the linked
  em04_init copy and em.h's name for +0x600 were not checked.
- **em08 em_act10 / 11 / 13, em14 em_atk31, em17 kyusyu_char_set2** (rows 17 / 18): still "missing" in
  docs/survey/mhg_map.csv. Not paired: needs G's em08 / em14 / em17 dispatch tables read.
- **Effects** (rows 57 / 58): eft06_set_com (G sub_main 0x4D18F0) gains a test of three owner bytes (+0x10, +0x1E
  and kind 3 at +2) before the spawn; eft13_se_req (0x4D43B0) only plays its sound when the effect's owner is the
  local hunter (owner's +0xC against game_w.master, or the effect's +0x1E); eft06_m / eft06_i / eft01 / eft21 /
  eft22 / eft26: [not read].
- **pl01_effect_move**: the map pairs it with a G function that calls demo_bgm_set; that is a pairing mistake, not
  a change to port.

## 7. The zero tables of docs/mhg_zero_tables.md: state today

Checked against config/mhg/pc_names.txt, pc_data.txt and build/mhg/pc/symbols (2 Dec) [code].

| Table | State | What is still open behind it |
|---|---|---|
| frame_mixed_item | mapped (pc_names 271) | - |
| lit_2540 | mapped right (pc_data 729) | - |
| lit_2542 | mapped (pc_names 272) | - |
| lit_2546 | mapped (pc_data 730) | G prints item counts next to it (Pit_disp_item_mix 0x11EF00): code not ported |
| lit_3659 | mapped (pc_names 273) | - |
| lit_2242 | mapped (pc_names 274) | - |
| lit_4948 | mapped (pc_data 731) | G's second page-header form for alchemy recipes (cell 0x527C2C): code not ported |
| map2 / map4 / map6_trade_sp, _nm | mapped (pc_data 705-707, 733-735; round 7, with the em10 trade step) | needs the full mhg_pcmeta.py run and a build |
| **lit_2128** | **still zero** | Pit_disp_quest prints D_00528A80[j] for G since round 6; lit_2128 is only the fallback branch (menu_ftime.c line 182) |
| **lit_826_003581F8** | **still zero** | game4 mode 5 (f_gameb.c line 62): the one-second "quest has ended" line. Online path [inferred]; G online exists now, so it can be reached |

Lines for the two (config/mhg/pc_names.txt), unchanged from docs/mhg_zero_tables.md section 4 [asm there, not
re-read today]:

```
sub_main lit_2128 0x53FCF8       # entry 0 of G's join-requirement texts D_00528A80 ("none"); fallback of Pit_disp_quest (menu_ftime.c)
main lit_826_003581F8 0x2B14E0   # G game4 (main 0x1035C0): its "%s" format (a0 = 0x2B14E0, the text from the cell 0x528618)
```

Also check that lit_827_00358200 (the text game4 prints with it) has a G address: G takes the text from the cell
0x528618 (it is in config/mhg/pc_ptrs.txt, so the cell is imported) [code]; if the MH1 name is unmapped the line
prints an empty string even with the format. [not checked]

Hidden-run check: after the lines and a full pcmeta run, `grep -c` the two names in
build/mhg/pctree/build/pc/mhg_tables_missing.txt (must be gone); an online hunt on our own server to the quest end
for the game4 line.

## 8. Open rows of docs/mhg_mh1_logic.md with no draft, outside quest play (not done here)

Left for a village / title round, unchanged from the table: 38-49 (forge lists are done; armour shop has drafts in
docs/mhg_shop_em20.md section 3; Lb_PlayerStatus, Lb_check_receipt, lb_pl_mv076 / 094, Lb_shop entry, Lb_stage_load
have none), 50-56 (boot, title loop, creation help, soft keyboard, text codes, message frame, loading text), 59
(armour model ids), 60 (set04_trans / set10_m). Rows with drafts elsewhere and not yet applied, as far as the code
shows: 13 (cam_plEX_zoom), 14 (em20 script), 16 (joint overrides), 25 (game3 banner).

## 9. docs/RELEASE_G.md: stale lines, exact replacements

**Row G4 (line 23), last cell.** Replace

> 16/16 OK [verified today]. Equipment detail / skill pages not ported (REVIEW "G village round 2") [docs]

with

> 16/16 OK [verified 15 Oct]. Equipment detail windows and skill pages are ported (GN7 and section 6: src/main/menu/equip_g.c, status_g.c, agent C, 15 Oct) [docs]. Open: the armour shop's skill refresh and detail pages (docs/mhg_shop_em20.md section 3) [docs]

**Row G10 (line 29), last cell.** Replace

> **nothing exists for G** [verified: no VERSION_MHG in src/pc/net or rt_online.c; build_pc_mhg.sh never passes ONLINE]. G's online code is lobby (128 KB edited plaza code) + nethttp.bin (0.4% matched) [docs]. Owner decision pending (own server only vs PS2 servers)

with

> **G online works on our own server** [docs: docs/mhg_online_plan.md section 0, docs/network.md 3.12, docs/xbox.md]: login, G's info file, plaza menu, town and guild hall, chat, rooms, matching, a relay hunt with carve, clear and save, on PC + PC, PS2 + PC and with the Xbox (xemu and the real console, 30 Oct); builds `ONLINE=1 tools/build_pc_mhg.sh` and `tools/build_xbox.py --version mhg --online`. Owner rule: our own / local server only. Left: the rest of G's online features and a player set-up (docs/mhg_online_plan.md)

**Row G6 (line 25), last cell** (not asked for, same kind of staleness). Replace

> 43 distinct stand-ins reached (most harmless, section 3); 945 entered functions run MH1 logic where G's code differs; 37 zero-filled G tables still read

with

> 43 distinct stand-ins reached (most harmless, section 3). Of the 945 functions of 15 Oct, 225 still differed in a real way on 4 Nov (docs/mhg_mh1_logic.md; rounds 6-7 ported part of them, round 8's list is docs/mhg_logic_round8.md). Zero tables read by linked code: 2 visible ones left, lit_2128 and lit_826_003581F8 (docs/mhg_logic_round8.md section 7) [docs]

**Row GB7 (line 45)** says "two G PCs together, the PS2 G disc with a PC, a G hunt and the Xbox are not done". Per
docs/mhg_online_plan.md section 0 all four are done. The cell is long; the simplest fix is to add at its start:
"**Superseded: see row G10 and docs/mhg_online_plan.md (all of the 'not done' list below is done, 24-30 Oct).**"

## 10. What is verified, what is guessed, what to do next

Verified from G's asm (addresses in each section): the Pit_mv paths and the counter's writer and reader; the supply
box gate; Item_preparation's count logic, the success test, Menu_mix_mv's states 2-4, ItemStockRequest's fifth
argument and item_stock_mv's count; pl_chr_sub's seven motions; the Dual Swords action numbers; pl_dm015's four
states and the 27th damage type; fish_com_ck's jump table; the six glow masks; the 52 item bits; em09's act 14 and
new attack; em04's kind-5 stage list; em03's move 6; the +30 sound rule.

Guessed or inferred, said so in place: what the soft keyboard does with the chat wait; that header kind 2 means
"supplies after N kills" in the game's own words; which quests set it; that pl_chr_sub undoes round 6's speed-up
(order within a tick not traced); what the seven motions are; who sets damage type 26; where three of the four item
functions call the bit setter; which scenes and quests reach the monster changes; every "what the player sees" (no
run was made).

Not read: G's mode-1 (village box) ingredient step (sub_main 0x4C5DE0); the kind-0 combine sound's first argument;
G's gather hand-out path; em09's AI for the new attack; the effects eft06_m / eft06_i / eft01 / eft21 / eft22 /
eft26; pl_light_change; the HUD functions of 5.4; the em08 / em14 / em17 pairing.

Suggested order: section 2 (three lines), 4.2 and 4.1 (small, every-hunt), 3 (one cluster, with its config lines and
a full mhg_pcmeta.py run), 5.1, 6.1 and 6.5, then 4.3 with the referee, then 1 and 5.2 with the online build, 7's two
lines any time. Each needs the builds, tools/check.py and the hidden runs named in its section; none of that was done
here.
