# MH Dos (MH2, JP 1.04): result screen port draft (RESULT-DRAFT research, 2 Dec 2026)

- **Scope:** a build-ready draft for porting MH2's quest result screen (plsel 0xD683C0, 26 steps) so that a cleared quest
  pays the hunter. Reading only: nothing was built, run or changed. This file is new and untracked.
- **Source:** our own disassembly of the owner's disc (asm/mh2/plsel/text/plsel_D67648.s, plsel_D6F8C4.s, plsel_D6FEC8.s,
  plsel_D732C8.s; asm/mh2/sub_main/text/sub_main_39BF30.s, 3A7FB4.s, 3B64F4.s, 3B8388.s, 3BB3B8.s, 36BA50.s, 3A26B0.s;
  asm/mh2/main/text/main_18B7A8.s), the earlier docs (result_screen.md, result_screen2.md, save.md, host.md), our G C
  (src/main/reward/f_reward_g.c) and the host stand-in (src/pc/rt/rt_mh2_quest.c). The community mh2-decomp repo was not opened.
- **Marks on every claim:**
  - **[V]** verified from asm in this pass (followed instruction by instruction).
  - **[D]** taken from result_screen.md / result_screen2.md / save.md and **not re-read** in this pass.
  - **[G]** a guess (a meaning the code does not name, or something not checked).
- Short names: QW = quest_w 0x5D8260, GW = game_w 0x6ADCB0, UD = User_data 0x5D4A60, RW = the result work (0x3B88 bytes,
  PS2 pointer at 0x6AE018), resw = result_w plsel 0xD7BD90 (0xC4 bytes), rewd = reward_w plsel 0xD7BE60, PLW = player_work
  0x5F89D0 (0x970 each), "master" = PLW[GW+0x3C], "players" = the byte GW+0x3E.
- The draft C is mine, written from the asm in the host style of rt_mh2_quest.c (raw MH2 offsets on the host's MH2-layout
  quest_w / game_w / player_work / User_data). It was never compiled. Treat it as a careful first version, not as checked code.

## 1. What this pass found that the earlier docs have wrong or missing

All **[V]**.

1. **The failed path calls sub_3A0040 with argument 1, not 0.** At 0xD687B0 the register is set to 1 before the branch and
   0xD68920 calls with it unchanged. Cleared: sub_3A0040(0). So on a failed quest the "arg 0 only" parts (the 20007-20010
   counter, sub_39FA80, the quest counters inside sub_39FD40) do not run.
2. **Only two bonus entries are matched against kills / captures** (QW+0x1F4 and QW+0x1FC). The third entry (QW+0x204) is
   only ever used as the delivery-item entry (type 3). result_screen.md said "3 quest bonus entries".
3. **Luck multiplier:** the 0x8000 chance row is 11 bytes per luck level (table pointer + luck x 11), not x 13. 0x8001 is
   x 9 and 0x8002 / 0x8003 x 6 as written. The label gaps in the data agree (0x40, 0x30, 0x20 bytes).
4. **0x44B620..0x44B63C are eight pointers** to the chance tables (0x44B550, 0x44B590, 0x44B5C0, 0x44B5E0, 0x44B5E8,
   0x44B5F8, 0x44B600, 0x44B608), not the tables themselves.
5. **The "first passing row only" rule covers four ranges**, not three: 0xF8-0x10C, 0x30-0x93, 0x94-0xF7 **and 0x29-0x2D**
   share one flag.
6. **The 0x8002 / 0x8003 lists have 4 slots** (GW+0x1A0..0x1AF, GW+0x1B0..0x1BF). The counter stops at 3 and later picks
   overwrite slot 3. The sort does not move zeros: it only swaps a smaller non-zero id forward.
7. **Monster rewards test a bit, not "killed and carved":** sub_3A2BB0(kind, mode) returns bit `mode` of the u16
   QW+0x48C[kind]. The row's mode byte is the bit number (or 0x80 = captured). What sets those bits was not read; **[G]**
   broken parts / carves. The tables are in **gm_sub** (0x931060, 0x930B00), not "game".
8. **The reward list has no "send to the box".** reward_mv (0xD69630, read whole) offers: take an entry into the pouch
   (Pl_item_stack; pouch full -> swap with a pouch slot), sell everything left (Gold_add_mh2), or finish. Nothing in it or
   in step 3 / 4 touches the item box UD+0x182C. Untaken, unsold entries are dropped. (Pl_item_stack's own body, MH2's
   4-argument form, was not read: if it spills into the box, that is inside it. **[G]** it does not.)
9. **The sale total is computed inside the drawing code.** rewd+0x10 is written only by 0xD6A220, which is called only from
   reward_itembox (the list's draw function) while the "sell" line is selected. A port that does not run that draw must call
   the total itself before paying.
10. **sub_D702F0 is not "online 25001 unlocks".** It returns at once only for flag-0x200000 quests. Otherwise it is the
    general unlock check of the money page: unlock 0x1E when money + this payout reaches 2,000,000, counters UD+0x2CAC[],
    quest-list unlocks 0x8F-0x93, unlock 0x81.
11. **sub_D730F0 runs only for flag-0x200000 quests** that were not cleared before (RW+0x3B83 = 0). Offline story quests
    never queue code 0x300 through it.
12. **The UD+0x2928 state roll below 80 is the other way round:** state 0 at 10 %, else 1 (result_screen2.md had 1 at 10 %).
13. **Offline the fee factors are always 1.0.** RW+0x3B81 (the quest's own bounty met) doubles the second part only online.
14. **The count bands 0x44B530 are indexed for 10 conditions (0x1A-0x23) but the label gap is 0x20 bytes (8 pairs).**
    Conditions 0x22 / 0x23 would read the start of the first chance table. **[G]** no quest file uses them.
15. Item_data flag masks, to stop a mix-up: **mask 0x04 = removed at quest end**, **mask 0x02 = handed in and sold**
    (result_screen.md's "bit 4" / "bit 2" are these mask values).

## 2. Places and tables

### 2.1 Work areas the port needs as host objects

| object | PS2 | size | note |
|---|---|---|---|
| RW | pointer at 0x6AE018 -> 0xBDA200 | 0x3B88 | **[V]** memset in step 0. If the shared plsel C (src/mh2/plsel/p00D6FE90.c, p00D73280.c) is linked on the PC, point its `D_006AE018` at the host buffer |
| resw | plsel 0xD7BD90 | 0xC4 | **[V]** +0x08 s32 fee at departure, +0x10 u8 handed-in flag, +0x11 u8 bounty flag, +0x12 u8, +0x16 20 x {u16 id, s16 n}, +0x66 / +0x68 s16 delivery item / count, +0x6A 8 x {s16 type, s16 id, s16 n, s16 value} |
| rewd | plsel 0xD7BE60 | 0x18 | **[V]** +0 u8 mode, +1 u8 menu line, +2 u8 sub, +3 u8, +4 u8 (always 0 after init), +5 u8 = 2 (last menu line), +6 u8 list cursor, +7 u8 pouch cursor, +8 s16 time left (3600), +0x0A s8, +0x0B u8, +0x0C u8 yes / no, +0x10 s32 sale total, +0x14 s32 "crossed 2,000,000" |
| bounty values | 0x5D4790 | s32[74] | **[V]** bss. main 0x18D660 reads it; main 0x18D6A0 fills it from UD+0x2808 (u16[74]) and copies UD+0x28C8 (0x60 bytes) to 0x8BEEA0 |

### 2.2 Fields read and written by the reward logic

| place | type | read / written by | mark |
|---|---|---|---|
| QW+0x08 | u16 quest number | everywhere | V |
| QW+0x14 | s32 main reward now | 0xD6F8D0 | V |
| QW+0x1C | s16, condition 0x2F passes when <= 0 | 0x3A9FF0 | V (meaning G: no faints) |
| QW+0x28 | s32 quest flags: 0x200000 (0x36BA50 offline), 0x400000 (0x39F9D0), 0x4000000 (0x39F970) | | V |
| QW+0x4C | pointer; s8 at +0x5C = rank index 0..2 for monster rewards | 0x3A9FF0 | V |
| QW+0x70 | pointer to reward rows {u16 cond, u16, u32 offset into mission_area}, 0xFFFF ends | 0x3A9FF0 | V |
| QW+0x7C | pointer to the info block: +0x08 s32, +0x0C s32 base reward, +0x14 / +0x18 s32 secondary rewards | 0xD6F8D0 | V |
| QW+0x134 | s16 | conditions 0x0B-0x0F | V |
| QW+0x154 | u8 target mode | 0x39FC00 | V |
| QW+0x160 + 8 i | targets {s32 flags, u16 id, s16 count}, i = 0..2; copies at +0x178 | 0x3A87D0, 0x3A8830, 0x3A8A30, 0x3A8B10, 0x3A8B70 | V |
| QW+0x1EC | s32 clear time | condition 0x2E | V |
| QW+0x1F4, +0x1FC, +0x204 | bonus entries {s16 type, s16 id, s16 per, s16 value} | 0xD67C30, 0xD6FD00 | V |
| QW+0x20C, +0x2AC | u16[74] kills / captures per kind | 0xD74060, 0x39FC00 | V |
| QW+0x34C, +0x3EC | u16[74] biggest / smallest size per kind (zeroed by 0xD676E0) | 0xD676E0 | V |
| QW+0x48C | u16[74] per-kind bits | 0x3A2BB0 | V |
| GW+0x13A | s16 | conditions 0x0B-0x0F | V |
| GW+0x140 | 48 x {u16 item, s16 n}: 24 main, 4 (0x8002) at +0x1A0, 4 (0x8003) at +0x1B0, 16 monster at +0x1C0 | 0x3A9FF0 writes, 0xD69630 / 0xD6A220 read | V |
| GW+0x200, +0x204 | s32, cleared by 0x3A9FF0 | | V |
| GW+0x270 | u8 (online) | | V |
| PLW+0x77C | pouch 20 x {u16 id, s16 n} | | V |
| PLW+0x84C | 4 x {u16 id, s16 n} delivered items | 0x3A8B70 | V (meaning G) |
| UD+0x60 | s32 money, 0..9,999,999 | Gold_add_mh2 0x3B6500 | V |
| UD+0x1FFC | u32[16] quest clear bits | 0x3B9480 | V |
| UD+0x2040 | pouch (ItemCopy_Pl2Ud) | step 3 exit, failed path | D |
| UD+0x21D2 / +0x22D2 | u16 per kind biggest / smallest record | 0xD676E0 | V |
| UD+0x23D2 / +0x24D2 | u16 per kind kills (cap 9999) / captures (no cap) | 0x39FC00 | V |
| UD+0x2724 | **u8** counter, cap 200, quests 20007-20010, cleared only | 0x3A0040 | V (save.md says u16: the code uses byte load / store) |
| UD+0x2808 | u16[74] bounty per kind | main 0x18D6A0 | V |
| UD+0x2928 + 0x1C i | three records: +8 s16 strength, +0xA s16 kind, +0x18 u8 state | 0x3A0040 | V |
| UD+0x2B5C | s32 counter, cap 9999 | 0x39FC00 | V |
| UD+0x3660 | unlock bits (0x3BD550 set, 0x3BD560 test) | main 0x18E700 | V (callers); D (the bit layout) |

### 2.3 Tables read from the disc images (never copied into the repo)

The host can read every one with `rt_addr(va, size)` (as rt_mh2_quest.c does for sub_main data) once the image is loaded.
The `config/mh2/pc_data.txt` lines below follow the format of the lines already in that file; they are only needed if the
table should be a host symbol. **The lines were not run through tools/gen_rt_tables.py.** Sizes come from the label gaps in
our data asm unless said.

| table | address | entry | count / size | mark | pc_data.txt line |
|---|---|---|---|---|---|
| reward rows of the quest | mission file, pointer QW+0x70 | 8 bytes {u16 cond, u16, u32 list offset} | 0xFFFF ends | V | none (in mission_area) |
| item lists of a row | mission_area + offset | 6 bytes {u16 weight, u16 item, u16 n} | 0xFFFF ends | V | none |
| chance table pointers | sub_main 0x44B620 | 4 (pointer) | 8 = 0x20 | V | `mh2_rem_chance_ptrs = 0x0044B620; // size:0x20 allptr` |
| chance tables | sub_main 0x44B550 | s8 per roll | 0xD0 bytes to 0x44B620 (rows: 5 x 11, 5 x 9, 5 x 6, then single rows of 8, 16, 8, 8, 24) | V (gaps); G (that every row ends in a 0) | `mh2_rem_chance = 0x0044B550; // size:0xD0 noptr` |
| delivery bands (cond 0x15-0x19) | sub_main 0x44B518 | 4 {u16 min, u16 max} | 5 used, 0x18 bytes | V | `mh2_rem_deliver_bands = 0x0044B518; // size:0x18 noptr` |
| count bands (cond 0x1A-0x23) | sub_main 0x44B530 | 4 {u16 min, u16 max} | 10 indexed, 0x20 bytes before the chance tables | V | `mh2_rem_count_bands = 0x0044B530; // size:0x20 noptr` |
| score bands (cond 0x29-0x2D) | sub_main 0x44B430 | s32 | 5 used, 0x18 bytes | V | `mh2_rem_score_bands = 0x0044B430; // size:0x18 noptr` |
| monster reward rows | gm_sub 0x931060 | 8 {u8 kind, u8 mode, u16 list id by rank x 3} | 115 rows = 0x398, kind 0xFF ends | V | `mh2_rem_em_rows = 0x00931060; // size:0x398 noptr` |
| monster reward lists | gm_sub 0x930B00 | 4 (pointer to a 6-byte item list) | 342 pointers + 2 zero words = 0x560 | V | `mh2_rem_em_lists = 0x00930B00; // size:0x560 allptr` |
| clear-bit quest list | sub_main 0x44C3A0 | u16 quest number | 327 + the 60000 end mark = 0x290 | V | `mh2_qclear_list = 0x0044C3A0; // size:0x290 noptr` |
| Item_data | sub_main 0x45F110 | 0x18: +4 u8 flags, +0x10 s32 price | count not checked | V (row, fields); G (count) | check how the PC names it today: G's line is 0x14-byte rows |
| hunt_group_tbl | sub_main 0x44C800 | pointer | 74 | V | already in pc_data.txt |
| event-flag list | plsel 0xD78C80 | 4 {u16 code, u16 event flag} | at most 0x39 rows, 0xFFFF ends, 0x90 bytes to the next label | V (reader); G (0x90) | `mh2_res_event_tbl = 0x00D78C80; // size:0x90 noptr` |
| first-clear list (0x200000 quests) | plsel 0xD78E70 | u16 quest number | 0 ends | V | read with rt_addr |
| unlock tables | plsel 0xD78D80, 0xD78F60, 0xD78F70, 0xD78FF8, 0xD79000, 0xD79010, 0xD790D0, 0xD79180; sub_main 0x44B2D0 | see result_screen2.md 6 and section 1 item 10 | | D / V (their readers in 0xD702F0) | read with rt_addr |
| unlock message | sub_main 0x446A24 | pointer given to set01_set2 | 1 | V | read with ps2_ptr() as rt_mh2_quest.c's msg() |

## 3. The 26 steps

Addresses are the jump-table targets (plsel 0xD7BAD0, **[V]**). Class **(a)** = reward logic that matters for play,
**(b)** = drawing / paging that can be a stand-in at first, **(o)** = online or score-attack only. "G" = the nearest step of
f_reward_g.c's result_prog (**[D]** from result_screen.md; only step 0 was compared again here).

Every tick before the switch: font_set_stack_no(4). After it (label 0xD694B8): if the frame callback at 0x6A3A24 is set,
add_prim2(0x6A9AF0, 0x6A3A10, 0, 1). Steps that leave to mode 6 / 7 skip that. **[V]**

"Page pattern" below **[V]**: if GW+4 (s16) is not 0, count it down; else count RW+0x6BC (s32) down, and when it reaches 0
or the page's input function returned non-zero: step + 1, fade_set(1), GW+4 = 30. The page's draw function runs every tick.
"Fade wait" **[V]**: GW+4 counts down; while above 0 the old page is drawn; at 0 the next step is set with RW+0x6BC = 3600
and RW+0x6C0 = 0.

| step | address | class | what it does | reads / writes | G step and difference |
|---|---|---|---|---|---|
| 0 | 0xD68420 | **(a)** | Quest end. Everything that changes the save except the money: see 4.2 | QW kills / sizes / targets / bonus entries, pouch, UD records / log / clear bit / counters, GW+0x140 rewards, RW, resw | G 0. G: fixed hand-in ids, biggest records only, G's reward roll, no bounty lines, no hunting-log add here |
| 1 | 0xD69200 | (o) | Online bonus page: sub_D72290 returns > 0 while open; then step 2, fade_set(1), GW+4 = 30 | UD+0x2928, QW+0x53C | new |
| 2 | 0xD69230 | (o) | Fade wait. Cleared: reward_init, step 3, fade_set(2), GW+4 = 30. Else: textures (sub_D72E70), step 5, ItemCopy_Pl2Ud(master), money init, TRANS = sub_D71110, fade_set(2), GW+4 = 30 | | new |
| 3 | 0xD68AE0 | **(a)** + (b) | The reward list: reward_mv (0xD69630). When it returns <= 0: step 4, fade_set(1), GW+4 = 30, str_fadeout(0, 30), **ItemCopy_Pl2Ud(master)** | GW+0x140 list, pouch, UD+0x60 (sale), rewd | G 1. G / MH1 reward_mv sends to the box; MH2 takes, sells or drops (section 1 item 8) |
| 4 | 0xD68B40 | (b) | Fade wait, then textures, str_fadein(0, 30). Flag 0x200000: step 20, fade_set(2), GW+4 = 30. Online 25001: sub_D702F0, step 10 or 21. Else: step 5, **money init (0xD70FD0)**, TRANS = sub_D71110, fade_set(2), GW+4 = 30 | money init: see 4.5 | G 2 |
| 5 | 0xD68C40 | (b) | Money page, page pattern: input sub_D71BD0(GW), draw sub_D71660(0). The money was already paid in the init | RW money lines, UD+0x60 (shown) | G 3. G counts the money up while drawing; MH2 pays at once |
| 6 | 0xD68CB0 | (b) | Fade wait -> step 7 (RW+0x6BC = 3600, sub 0) | | G 4 |
| 7 | 0xD68CF0 | (b) | Offline: step 10. Online: step 8, hunter point page init (sub_D71FB0), fade_set(2), GW+4 = 30, TRANS = sub_D71110, jingle str_play(1, 0x1D) when RW+0x734 = 1 | | G 4 / 7 |
| 8 | 0xD68D68 | (o) | Hunter point page, page pattern: input sub_D71FE0, draw sub_D71660(0) | | G 7 |
| 9 | 0xD68DD8 | (o) | Fade wait -> step 10 | | G 8 |
| 10 | 0xD68E20 | (b) | Unlock list empty (RW+0x39FC = 0): step 13, TRANS = 0, fade_set(2). Else step 11, unlock texts (sub_D73930), TRANS = sub_D71110, fade_set(2), GW+4 = 30, str_play(1, 0x1D) | RW+0x39FC / +0x3A00 | new |
| 11 | 0xD68EA8 | (b) | Unlock page, page pattern: input sub_D73BB0, draw sub_D73D10 | | new |
| 12 | 0xD68F18 | (b) | Fade wait -> step 13, TRANS = 0 | | new |
| 13 | 0xD68F68 | (b) | Record list empty (RW+0x1EC = 0): step 16, fade_set(2). Else record page init (sub_D71DF0), step 14, fade_set(2), GW+4 = 30, TRANS = sub_D71110 | RW+0x1EC / +0x30 | G 9 |
| 14 | 0xD68FE0 | (b) | Record page, page pattern: input sub_D71E50(GW), draw sub_D71660(0) | | G 9 |
| 15 | 0xD69050 | (b) | Fade wait -> step 16 | | G 10 |
| 16 | 0xD690E0 | (b) | Event list empty (sub_D73280() = 0): RW+0x6BC = 3600, GW+4 = 30, end_fade_set, step 25, TRANS = 0. Else event texts (sub_D732D0), step 17, fade_set(2), GW+4 = 30, TRANS = sub_D71110 | RW+0x3984 | G 13-16 are the nearest |
| 17 | 0xD69158 | (b) | Event page, page pattern with input sub_D734B0, draw sub_D73610; leaves to step 18 with fade_set(**10**), GW+4 = 30 | | new |
| 18 | 0xD691C0 | (b) | While GW+4 is not 0: count down and draw sub_D73610. Then GW+4 = 30, RW+0x6BC = 3600, end_fade_set, step 25 | | new |
| 19 | 0xD69098 | (o) | Sets step 20. Nothing in this function sets step 19 | | new |
| 20 | 0xD690A8 | (o) | Score sheet of flag-0x200000 quests: sub_D6C660(GW) non-zero -> step 10; else draw sub_D6CCC0(GW) | UD+0x2984 (score counter, **not money**) | new |
| 21 | 0xD692E8 | (o) | Online 25001 page, page pattern: input sub_D721A0(GW), draw sub_D71660(0) | | new |
| 22 | 0xD69358 | (o) | Fade wait -> step 10 | | new |
| 23 | 0xD693A0 | (b) | Error end: GW+4 counts down (150); at 0 step 24, fade_set(1). error_disp every tick | | G 17 |
| 24 | 0xD693E0 | (b) | GW+4 counts down again (it is 0, so the first tick leaves: **[G]** unless the error page reloads it); then mode 6, step 0, all_reset. error_disp while waiting | | G 18 |
| 25 | 0xD69420 | **(a)** small | GW+4 counts down; at 0: the byte 0x6AE070 = 0; sub_D68270() = 1 -> 0x6AE070 = 1, mode 7, step 0, sub 0, all_reset; else sub_D68330() = 1 -> mode 7, step 0, sub 1, all_reset; else mode 6, step 0, all_reset | event flags (story end) | G 19 |

Step 0's special ends **[V]**:
- GW+0x40 = 8 (error): step 23, sub 0, GW+4 = 150, GW+6 = 1, Quest_price_return (0xD67530), fade_set(2), TRANS =
  trans_result_2, pouch_restore (0xD67630). Same as G.
- GW+0x40 = 7: event list (0xD72F70), Quest_price_return, pouch_restore; no event: step 25, RW+0x6BC = 3600, GW+4 = 30,
  fade_set(10), end_fade_set; else textures, step 16, sub 0, TRANS = sub_D71110, fade_set(2). Leaves without add_prim2.

## 4. The reward logic (a): draft C

One new host file, for example `src/pc/rt/rt_mh2_result.c`, replacing the stand-in `result_prog` in rt_mh2_quest.c. It
needs from rt_mh2_quest.c (make them non-static or move them): `clear_ck` (Quest_clear_ck 0x3A1F60), `tgt_done`
(must equal 0x3A87D0: flags & 0x10 set; (flags & 0x440) == 0x40 -> 0; flags & 0x20 -> 1; else 0 **[V]**), `online_quest`
(0x39E400), `qflag_200000` (0x36BA50), `qflag_4000000`, `qflag_400000`, `ps2_ptr`, the Q* / G* macros.

### 4.1 Helpers

```c
#ifdef VERSION_MH2
/* DRAFT, never compiled. Written from our own disassembly (docs/mh2/result_draft.md). Host C, raw MH2 offsets. */
extern u8 quest_w[], game_w[], player_work[], User_data[];
extern u8 *mission_area;
extern u8 *hunt_group_tbl[];            /* sub_main 0x44C800, 74 pointers (config/mh2/pc_data.txt) */
extern s32 quest_price;                 /* sub_main 0x5BC4A0 */

#define RW_SIZE 0x3B88
static u8 rw[RW_SIZE];                  /* PS2: *(u8 **)0x6AE018 (0xBDA200) */
static u8 resw[0xC4];                   /* plsel 0xD7BD90 */
static u8 rewd[0x18];                   /* plsel 0xD7BE60 */
static s32 bounty[74];                  /* sub_main 0x5D4790 */

#define RW16(o)  (*(u16 *)(rw + (o)))
#define RW32(o)  (*(s32 *)(rw + (o)))
#define RWF(o)   (*(float *)(rw + (o)))
#define RS16(o)  (*(s16 *)(resw + (o)))
#define RS32(o)  (*(s32 *)(resw + (o)))
#define UD8(o)   (*(u8 *)(User_data + (o)))
#define UD16(o)  (*(u16 *)(User_data + (o)))
#define US16(o)  (*(s16 *)(User_data + (o)))
#define UD32(o)  (*(s32 *)(User_data + (o)))
#define GS16(o)  (*(s16 *)(game_w + (o)))
#define GU16(o)  (*(u16 *)(game_w + (o)))
#define POUCH_ID(pl, i) (*(u16 *)((pl) + 0x77C + 4 * (i)))
#define POUCH_N(pl, i)  (*(s16 *)((pl) + 0x77E + 4 * (i)))
#define NKIND 74

static int species(int kind) { return *hunt_group_tbl[kind & 0xFF]; }        /* 0x3BC090 */
static const u8 *item_row(int id) { return rt_addr(0x45F110 + (id & 0xFFFF) * 0x18, 0x18); }
static int item_flags(int id) { return item_row(id)[4]; }
static s32 item_price(int id) { s32 v; memcpy(&v, item_row(id) + 0x10, 4); return v; }
/* 0x3B1E80(pl, id, n) = MH2's Pl_item_stack(pl, id, n, 0). Results (include/plf.h): 0 / 1 all in, 2 part in, 3 full,
 * 5 no slot. CHECK: that the PC's Pl_item_stack works on MH2's pouch (PLW+0x77C) and Item_data rows (0x18) */
static int pl_take(u8 *pl, int id, int n) { return Pl_item_stack((PLW *)pl, id, n); }

/* main 0x18D6A0: the session's bounty values from the save. Call before the quest (or at step 0 while that is not ported) */
static void bounty_load(void)
{
    int k;
    for (k = 0; k < NKIND; k++)
        bounty[k] = UD16(0x2808 + 2 * k);
    /* also memcpy(0x8BEEA0, UD + 0x28C8, 0x60): lobby data, not needed here */
}

/* sub_main 0x3B6500 */
void Gold_add_mh2(int n)
{
    UD32(0x60) += n;
    if (UD32(0x60) >= 10000000)
        UD32(0x60) = 9999999;
    if (UD32(0x60) < 0)
        UD32(0x60) = 0;
    else if (UD32(0x60) >= 2000000)
        unlock(0x1E);                                   /* main 0x18E700 */
}

/* main 0x18E700: 1 when the unlock is new */
static int unlock(int id)
{
    if (unlock_ck(id))                                  /* 0x3BD560: bit of UD+0x3660 ([D], body not re-read) */
        return 0;
    unlock_set(id);                                     /* 0x3BD550 */
    set01_set2(ps2_ptr(0x446A24));
    return 1;
}
static void unlock_push(int id)                         /* plsel 0xD6FE90 (src/mh2/plsel/p00D6FE90.c) */
{
    if (RW32(0x39FC) < 0x20)
        *(s16 *)(rw + 0x3A00 + 2 * RW32(0x39FC)++) = (s16)id;
}

/* sub_main 0x3B9420 / 0x3B9480 */
static int qclear_index(int quest)
{
    const u16 *l = (const u16 *)rt_addr(0x44C3A0, 0x290);
    int i;
    for (i = 0; l[i] != 60000; i++)
        if (l[i] == (u16)quest)
            return i;
    return 0xFFFF;
}
static void clear_bit_set(int quest)
{
    int i;
    if (!tgt_done(0))
        return;
    i = qclear_index(quest);
    if (i == 0xFFFF)
        return;
    *(u32 *)(User_data + 0x1FFC + (i >> 5) * 4) |= 1u << (i & 31);
}
```

All of 4.1 is **[V]** except `unlock_ck` / `unlock_set` (the bit layout in UD+0x3660 is **[D]**) and the Pl_item_stack check.

### 4.2 Step 0, normal ends

```c
/* plsel 0xD74060: kills and captures of this quest, summed per species */
static void kill_sums(void)
{
    int k, sp;
    for (k = 0; k < NKIND; k++)
        RW16(0x464 + 2 * k) = RW16(0x4F8 + 2 * k) = 0;
    for (k = 0; k < NKIND; k++)
        if (QU16(0x20C + 2 * k)) {
            sp = species(k);
            RW16(0x464 + 2 * sp) += QU16(0x20C + 2 * k);
        }
    for (k = 0; k < NKIND; k++)
        if (QU16(0x2AC + 2 * k)) {
            sp = species(k);
            RW16(0x4F8 + 2 * sp) += QU16(0x2AC + 2 * k);
        }
    for (k = 0; k < NKIND; k++) {
        RW16(0x58C + 2 * k) = RW16(0x464 + 2 * k);      /* working copies, used up by bounty_lines */
        RW16(0x620 + 2 * k) = RW16(0x4F8 + 2 * k);
    }
}

/* plsel 0xD67C30: the bounty lines (at most 8) */
static void bounty_lines(u8 *pl)
{
    int n = 0, i, k, sp, id, type, per;
    s16 *ln;
    u16 *cnt;

    resw[0x11] = 0;
    memset(resw + 0x6A, 0, 0x40);
    for (i = 0; i < 2; i++) {                           /* bonus entries 0 and 1 only */
        type = QS16(0x1F4 + 8 * i);
        id = QS16(0x1F6 + 8 * i);
        per = QS16(0x1F8 + 8 * i);
        if (type == 0 || id == 0)
            continue;
        sp = species(id);
        if (type == 1)
            cnt = &RW16(0x58C + 2 * sp);                /* kills */
        else if (type == 2)
            cnt = &RW16(0x620 + 2 * sp);                /* captures */
        else
            continue;
        if (*cnt < per)
            continue;
        ln = (s16 *)(resw + 0x6A + 8 * n);
        ln[0] = (s16)type;
        ln[1] = (s16)sp;
        if (i == 0) {                                   /* entry 0 pays per full set */
            ln[2] = (s16)(per ? *cnt / per : 0);        /* host guard: the PS2 divides without a check */
            *cnt -= (u16)(ln[2] * per);
        } else {                                        /* entry 1 pays once */
            ln[2] = 1;
            *cnt = 0;
        }
        ln[3] = QS16(0x1FA + 8 * i);
        n++;
        resw[0x11] = 1;
    }
    for (k = 0; k < NKIND && n < 8; k++) {              /* species bounties on what is left */
        sp = species(k);
        if (bounty[sp] == 0)
            continue;
        if (RW16(0x58C + 2 * sp) + RW16(0x620 + 2 * sp) <= 0)
            continue;
        ln = (s16 *)(resw + 0x6A + 8 * n);
        ln[0] = 0;
        ln[1] = (s16)k;                                 /* the loop's kind, not the species */
        ln[2] = (s16)(RW16(0x58C + 2 * sp) + RW16(0x620 + 2 * sp));
        ln[3] = (s16)bounty[sp];
        RW16(0x58C + 2 * sp) = RW16(0x620 + 2 * sp) = 0;
        n++;
        resw[0x11] = 1;
    }
    if (n < 7 && QS16(0x204) == 3 && QS16(0x206) != 0) {/* bonus entry 2: a delivery item still in the pouch */
        ln = (s16 *)(resw + 0x6A + 8 * n);
        for (i = 0; i < 20; i++) {
            if (POUCH_ID(pl, i) != (u16)QS16(0x206) || POUCH_N(pl, i) < QS16(0x208))
                continue;
            ln[0] = 3;
            ln[1] = QS16(0x206);
            ln[2] = QS16(0x208);
            ln[3] = QS16(0x20A);
            pl_take(pl, POUCH_ID(pl, i), -QS16(0x208));
            resw[0x11] = 1;                             /* the PS2 does not stop at the first slot and does not count the line */
        }
    }
}

/* plsel 0xD67FE0: pouch items with Item_data flag 0x02 are taken out and listed for sale */
static int handin_items(u8 *pl)
{
    int i, n = 0, id;
    resw[0x10] = 0;
    memset(resw + 0x16, 0, 0x50);
    for (i = 0; i < 20; i++) {
        id = POUCH_ID(pl, i);
        if (id == 0 || !(item_flags(id) & 0x02))
            continue;
        *(u16 *)(resw + 0x16 + 4 * n) = (u16)id;
        *(s16 *)(resw + 0x18 + 4 * n) = POUCH_N(pl, i);
        pl_take(pl, id, -POUCH_N(pl, i));
        resw[0x10] = 1;
        n++;
    }
    return n;
}

/* sub_main 0x39FC00: the hunting log */
static void hunt_log(void)
{
    int k, i, v;
    if (online_quest())
        return;
    for (k = 0; k < NKIND; k++) {
        if (QU16(0x20C + 2 * k) > 0) {                  /* 0x3BBA10 */
            v = (u16)(UD16(0x23D2 + 2 * k) + QU16(0x20C + 2 * k));
            UD16(0x23D2 + 2 * k) = (u16)(v >= 10000 ? 9999 : v);
        }
        if (QU16(0x2AC + 2 * k) > 0)
            UD16(0x24D2 + 2 * k) += QU16(0x2AC + 2 * k);/* no cap */
    }
    if (qflag_200000() || qflag_4000000() || QU8(0x154) != 2)
        return;
    for (i = 1; i < 3; i++)
        if ((TF(i) & 0x30) == 0x30 && UD32(0x2B5C) < 9999)
            UD32(0x2B5C)++;
}

/* sub_main 0x3A0040(arg): arg 0 on a clear, 1 on a failure */
static void quest_stats(int arg)
{
    int i, s;
    u8 *r;
    if (!online_quest()) {
        for (i = 0; i < 3; i++) {
            r = User_data + 0x2928 + 0x1C * i;
            if (*(s16 *)(r + 0xA) == 0)
                continue;
            *(s16 *)(r + 8) = (s16)(int)(1.08f * (float)*(s16 *)(r + 8));
            if (*(s16 *)(r + 8) > 300)
                *(s16 *)(r + 8) = 300;
        }
    }                                                   /* else 0x39EDB0 (online 25001): not ported */
    for (i = 0; i < 3; i++) {
        r = User_data + 0x2928 + 0x1C * i;
        if (*(s16 *)(r + 0xA) == 0)
            continue;
        s = *(s16 *)(r + 8);
        if (s < 80)
            r[0x18] = ((ran_suu(0) & 0xFFFF) % 100 < 10) ? 0 : 1;
        else if (s < 150)
            r[0x18] = 2;
        else
            r[0x18] = ((ran_suu(0) & 0xFFFF) % 100 < 10) ? 4 : 3;
    }
    /* 0x39FB70 (online: UD+0x2998 += 1): not ported   [D] */
    /* 0x39FBC0 (flag 0x200000: UD+0x2C04 += 1, cap 9999)   [D] */
    hunt_log();
    /* 0x39FD40(arg): counters UD+0x2CAC[], UD+0x2CCC and, arg 0 only, UD+0x2CC8 / 0x2CCA / 0x2CBC..0x2CC6   [D],
     * see result_screen2.md 5; port from the asm before relying on unlocks 0x63, 0x81 */
    if (arg == 0) {
        /* 0x39FA80 (online): not ported */
        if (Q_NO >= 20007 && Q_NO <= 20010 && UD8(0x2724) < 200)
            UD8(0x2724)++;
    }
}
```

The size records (plsel 0xD676E0). Long, but it only moves numbers; ported line by line. Helpers first (**[V]**):

```c
static int big_get(int k) { return UD16(0x21D2 + 2 * k); }                    /* 0x3BBAF0 */
static int small_get(int k) { return UD16(0x22D2 + 2 * k); }                  /* 0x3BBB10 */
static void big_set(int k, int v) { if (big_get(k) < (u16)v) UD16(0x21D2 + 2 * k) = (u16)v; }               /* 0x3BBA50 */
static void small_set(int k, int v)                                           /* 0x3BBA90 */
{
    if ((u16)v && ((u16)v < small_get(k) || small_get(k) == 0))
        UD16(0x22D2 + 2 * k) = (u16)v;
}
static int sp_big(int k)                                                      /* 0x3BBBC0(UD, k, NULL) */
{
    const u8 *l;
    int best = 0;
    for (l = hunt_group_tbl[k & 0xFF]; *l != 0xFF; l++)
        if (best < big_get(*l))
            best = big_get(*l);
    return best;
}
static int sp_small(int k)                                                    /* 0x3BBCE0(UD, k, NULL) */
{
    const u8 *l;
    int best = sp_big(k), v;        /* starts from the species' biggest record; 0 = no record at all */
    if (best == 0)
        return 0;
    for (l = hunt_group_tbl[k & 0xFF]; *l != 0xFF; l++) {
        v = small_get(*l);
        if (v && v < best)
            best = v;
    }
    return best;
}
static void rec_list_add(int sp)                                              /* plsel 0xD67680 */
{
    int i;
    for (i = 0; i < RW32(0x1EC); i++)
        if (RW16(0x30 + 2 * i) == sp)
            return;
    RW16(0x30 + 2 * RW32(0x1EC)++) = (u16)sp;
}

static void records_update_mh2(void)
{
    int k, sp, best;
#define OLDB(s) RW16(0x33C + 2 * (s))   /* record before this quest, per species */
#define OLDS(s) RW16(0x3D0 + 2 * (s))
#define NOWB(s) RW16(0x3A40 + 2 * (s))  /* this quest's size, per kind, then gathered on the species' slot */
#define NOWS(s) RW16(0x3AE0 + 2 * (s))
#define KB(s)   RW16(0x0C4 + 2 * (s))   /* 1 first record ever, 2 record beaten */
#define KS(s)   RW16(0x158 + 2 * (s))
    for (k = 1; k < NKIND; k++) {
        sp = species(k);
        OLDB(sp) = (u16)sp_big(k);
        OLDS(sp) = (u16)sp_small(k);
    }
    for (k = 1; k < NKIND; k++) {
        int b = QU16(0x34C + 2 * k), s = QU16(0x3EC + 2 * k);
        if (b > 0)
            NOWB(k) = (u16)b;
        if (s > 0)
            NOWS(k) = (u16)s;
        if (big_get(k) < b)
            big_set(k, b);
        if (s > 0)
            small_set(k, s);
        QU16(0x34C + 2 * k) = 0;
        QU16(0x3EC + 2 * k) = 0;
    }
    for (k = 1; k < NKIND; k++) {
        sp = species(k);
        if (NOWB(k) > 0 && (best = sp_big(k)) > 0) {
            if (OLDB(sp) == 0) {
                if (KB(sp) != 0) {
                    if (NOWB(sp) < NOWB(k)) {
                        NOWB(sp) = NOWB(k); NOWB(k) = 0; KB(sp) = 1; RW16(0x1F4) = 1; rec_list_add(sp);
                    }
                } else {
                    KB(sp) = 1; RW16(0x1F4) = 1; NOWB(sp) = (u16)best; rec_list_add(sp);
                }
            }
            if (OLDB(sp) < best) {
                if (KB(sp) != 0) {
                    if (NOWB(sp) < NOWB(k)) {
                        NOWB(sp) = NOWB(k); NOWB(k) = 0; KB(sp) = 2; RW16(0x1F4) = 1; rec_list_add(sp);
                    }
                } else {
                    KB(sp) = 2; RW16(0x1F4) = 1; NOWB(sp) = (u16)best; rec_list_add(sp);
                }
            } else {
                if (k != sp && NOWB(sp) < NOWB(k)) {
                    NOWB(sp) = NOWB(k); NOWB(k) = 0;
                }
                rec_list_add(sp);
            }
        }
        if (NOWS(k) > 0 && (best = sp_small(k)) > 0) {
            if (OLDS(sp) == 0) {
                if (KS(sp) != 0) {
                    if (NOWS(k) < NOWS(sp)) {
                        NOWS(sp) = NOWS(k); NOWS(k) = 0; KS(sp) = 1; RW16(0x1F4) = 1; rec_list_add(sp);
                    }
                } else {
                    KS(sp) = 1; RW16(0x1F4) = 1; NOWS(sp) = (u16)best; rec_list_add(sp);
                }
            }
            if (best < OLDS(sp)) {
                if (KS(sp) != 0) {
                    if (NOWS(k) < NOWS(sp)) {
                        NOWS(sp) = NOWS(k); NOWS(k) = 0; KS(sp) = 2; RW16(0x1F4) = 1; rec_list_add(sp);
                    }
                } else {
                    KS(sp) = 2; RW16(0x1F4) = 1; NOWS(sp) = (u16)best; rec_list_add(sp);
                }
            } else {
                if (k != sp) {
                    if (NOWS(sp) == 0)
                        NOWS(sp) = NOWS(k);
                    else if (NOWS(k) < NOWS(sp))
                        NOWS(sp) = NOWS(k);
                    NOWS(k) = 0;
                }
                rec_list_add(sp);
            }
        }
    }
}
```

Note on the records draft: the branch shapes were followed, but this is the easiest function here to get subtly wrong
(delay-slot stores, the same slot when kind = species). It does not affect money or items. Compare it against 0xD676E0
again when the record page is ported. One odd thing is kept as the code has it: with no old smallest record the species
is put on the list but the "beaten" branch is not taken (0 is never above the new size).

The event list (plsel 0xD72F70, **[V]**) and step 0 itself:

```c
static void events_collect(void)
{
    const u16 *t = (const u16 *)rt_addr(0xD78C80, 0x39 * 4);    /* {code, event flag} */
    int i;
    memset(rw + 0x3984, 0, 0x72);
    for (i = 0; i < 0x39 && t[2 * i] != 0xFFFF; i++) {
        int bit = t[2 * i] & 0xFF;
        if (session_bit_ck(bit) == 1)                           /* 0x3BD9C0 on the set at 0x6ADAB4   [D] */
            continue;
        if (Event_flag_ck(t[2 * i + 1]) != 1)
            continue;
        session_bit_set(bit);                                   /* 0x3BD970   [D] */
        RW16(0x3984 + 2 * RW32(0x397C)++) = t[2 * i];
    }
}

static void result_step0(void)
{
    u8 *pl = PL(G_MASTER);
    int i, sp, n;

    memset(resw, 0, sizeof resw);
    /* main 0x195230 (-> 0x18F0C0): not read */
    GS16(0x0A) = 0;
    /* stage_work x01 (0x5EC461) = 0; resw+0x12 = 0; card_prim (0x6A3A10, 2 x 0x20) cleared */
    /* main 0x18D770: a "last quest" summary at 0x5D4920   [D], skipped */
    /* 0x3A6E30: flag-0x200000 kill tallies   [D], skipped */
    memset(rw, 0, RW_SIZE);
    kill_sums();
    if (qflag_200000()) {
        rw[0x3B83] = (u8)Quest_clear_bit_ck(Q_NO);
        /* 0xD6AC30(master): the score sheet, not ported */
        ItemCopy_Ud2Pl((PLW *)pl);
    }
    if (qflag_4000000())
        ItemCopy_Ud2Pl((PLW *)pl);

    if (G_STATE == 8) { /* see section 3, special ends */ return; }
    if (G_STATE == 7) { /* see section 3, special ends */ return; }

    events_collect();
    all_sprite_free();
    /* TRANS (0x6A3A24) = 0xD67570: draws the reward list */
    RS32(8) = quest_price;                              /* the contract fee paid at departure */
    quest_price = 0;
    for (i = 0; i < 20; i++)                            /* quest-only items leave the pouch */
        if (item_flags(POUCH_ID(pl, i)) & 0x04)
            pl_take(pl, POUCH_ID(pl, i), -POUCH_N(pl, i));
    bounty_lines(pl);
    handin_items(pl);
    if (!qflag_4000000() && !qflag_200000())
        for (sp = 0; sp < NKIND; sp++) {
            n = RW16(0x464 + 2 * sp) + RW16(0x4F8 + 2 * sp);
            if (n > 0)
                hunted_ring_add(sp, (s8)n);             /* main 0x18DBB0(species, count): rings at UD+0x27B8   [D] */
        }
    records_update_mh2();
    /* online 25001: 0xD72C80, 0x3BC5A0(master, 1), 0x39ED30: not ported */

    if (clear_ck(1) == 1) {
        quest_stats(0);
        if (Online_ck() != 1 || !qflag_400000() || GU8(0x270))
            clear_bit_set(Q_NO);
        if (qflag_4000000())
            ;                                           /* 0xD70C00: unlock 0x8C   [D] */
        if (qflag_200000())
            ;                                           /* 0xD70810, 0xD67B20, 0xD70CA0   [D] */
        ;                                               /* 0xD731D0: event code 0x500, unlock 0x7A (see 4.6) */
        if (tgt_done(0))
            ;                                           /* 0xD74320 (online), 0xD730F0 (0x200000 quests only) */
        ;                                               /* 0x3A09F0: UD+0x1C slots of flag-0x20 stages   [D] */
        remuneration_item_set_mh2();                    /* 4.3 */
        /* online and 0xD68130() == 1: step 1, sub 0, 0xD721F0 */
        GU8(1) = 3;
        GU8(2) = 0;
        reward_init_mh2();                              /* 4.4 */
        GS16(4) = 30;
        fade_set(2);
    } else {
        quest_stats(1);
        ;                                               /* 0xD731D0 */
        /* flag 0x200000: textures, 0xD70810, 0xD67B20, 0xD70CA0, step 10, sub 0, RW+0x6BC = 3600, RW+0x6C0 = 0, TRANS = 0 */
        /* online: 25001 page or the step-1 page */
        /* textures: 0xD72E70 */
        GU8(1) = 5;
        ItemCopy_Pl2Ud((PLW *)pl);
        money_init();                                   /* 4.5: a failed quest still pays bounties and sales */
        /* TRANS = 0xD71110 */
        GS16(4) = 30;
        fade_set(2);
    }
}
```

**[V]** for the order and conditions; the callees marked **[D]** were not re-read. G counterpart: f_reward_g.c result_prog
case 0 (same start, same special ends), `handin_items` (G: five fixed ids, MH2: flag 0x02), `records_update` (G: biggest
only, G's QW+0x1D4 / UD places). G has nothing like bounty_lines, quest_stats or the smallest records.

### 4.3 The reward roll, sub_main 0x3A9FF0 (all **[V]** unless marked)

```c
static int tgt_count0(void)                             /* 0x3A8A30(0): target 0's count field, or -1 */
{
    return (TF(0) & 0x11) == 0x11 ? TCNT(0) : -1;
}
static int deliver_id0(void)                            /* 0x3A8B10(0): the id of the start copy of target 0 */
{
    return (QS32(0x178) & 0x12) == 0x12 ? QU16(0x17C) : 0;
}
static int delivered(int id)                            /* 0x3A8B70 */
{
    int j, p, s, sum = 0;
    u8 *pl;
    for (j = 0; j < 3; j++)
        if ((TF(j) & 0x12) == 0x12 && TID(j) == (u16)id)
            break;
    if (j >= 3)
        return 0;
    if (TF(j) & 0x80) {                                 /* the master's own deliveries only */
        pl = PL(G_MASTER);
        for (s = 0; s < 4; s++)
            if (*(u16 *)(pl + 0x84C + 4 * s) == (u16)id)
                return *(s16 *)(pl + 0x84E + 4 * s);
        return 0;
    }
    for (p = 0; p < G_PLNUM; p++)
        for (s = 0; s < 4; s++)
            if (*(u16 *)(PL(p) + 0x84C + 4 * s) == (u16)id)
                sum = (s16)(sum + *(s16 *)(PL(p) + 0x84E + 4 * s));
    return sum;
}
static const s8 *chance_tbl(int n)                      /* the n-th pointer of sub_main 0x44B620 */
{
    return (const s8 *)ps2_ptr(0x44B620 + 4 * n);
}
/* pick one {weight, item, n} entry of a 0xFFFF-ended list; r0 forces the first entry. Returns the entry or NULL */
static const u16 *list_pick(const u16 *list, int r0)
{
    const u16 *p;
    unsigned total = 0, acc = 0, r;
    for (p = list; p[0] != 0xFFFF; p += 3)
        total = (total + p[0]) & 0xFFFF;
    r = ran_suu(0) & 0xFFFF;                            /* the PS2 draws the number even when it is then forced to 0 */
    if (total == 0)
        return NULL;                                    /* host guard (the PS2 would divide by zero) */
    r %= total;
    if (r0)
        r = 0;
    for (p = list; p[0] != 0xFFFF; p += 3) {
        acc = (acc + p[0]) & 0xFFFF;
        if (r < acc)
            return p;
    }
    return NULL;
}

void remuneration_item_set_mh2(void)
{
    u8 *pl = PL(G_MASTER);
    int luck, once = 0, n_main = 0, n_t1 = 0, n_t2 = 0, n_em = 0x20, j, i, k, c, v, pass;
    const u8 *row;
    const u16 *list, *e;
    const s8 *ch;
    u16 *out, t;

    *(s32 *)(game_w + 0x200) = 0;
    *(s32 *)(game_w + 0x204) = 0;
    memset(game_w + 0x140, 0, 0x30 * 4);
    if (Pl_Skill_ck((PLW *)pl, 0x9C) == 1) luck = 2;
    else if (Pl_Skill_ck((PLW *)pl, 0x9E) == 1) luck = 3;
    else if (Pl_Skill_ck((PLW *)pl, 0x9D) == 1) luck = 1;
    else if (Pl_Skill_ck((PLW *)pl, 0x9F) == 1) luck = 4;
    else luck = 0;

    for (row = QPTR(const u8 *, 0x70); *(const u16 *)row != 0xFFFF && n_main < 24; row += 8) {
        c = *(const u16 *)row;
        pass = 0;
        if (c >= 0xF8 && c < 0x10D) {
            if (!once && ((20 - tgt_count0()) & 0xFFFF) >= c - 0xF8) pass = once = 1;
        } else if (c >= 0x30 && c < 0x94) {
            if (!once && ((99 - tgt_count0()) & 0xFFFF) >= c - 0x30) pass = once = 1;
        } else if (c >= 0x94 && c < 0xF8) {
            if (!once && (delivered(deliver_id0()) & 0xFFFF) >= c - 0x94) pass = once = 1;
        } else if (c >= 0x29 && c < 0x2E) {
            if (!once && score_sheet_score() >= rd_s32(0x44B430 + (c - 0x29) * 4)) pass = once = 1;
                                                        /* plsel 0xD6ABF0: RW+0x20A4, or -1 when not a 0x200000 quest   [D] */
        } else if (c == 0x2F) {
            pass = QS16(0x1C) <= 0;
        } else if (c == 0x2E) {
            pass = QS32(0x1EC) <= (par_minutes(Q_NO) & 0xFFFF) * 1800;      /* main 0x18D410(quest)   [D] */
        } else if (c >= 0x1A && c <= 0x23) {
            v = (20 - tgt_count0()) & 0xFFFF;
            pass = v >= rd_u16(0x44B530 + (c - 0x1A) * 4) && v < rd_u16(0x44B532 + (c - 0x1A) * 4);
        } else if (c >= 0x15 && c <= 0x19) {
            v = delivered(deliver_id0()) & 0xFFFF;
            pass = v >= rd_u16(0x44B518 + (c - 0x15) * 4) && v < rd_u16(0x44B51A + (c - 0x15) * 4);
        } else if (c >= 0x0B && c <= 0x0F) {
            static const s16 lim[5] = { 0x6400, 0x4B00, 0x3200, 0x1900, 0x1900 };
            pass = GS16(0x13A) > lim[c - 0x0B] && QS16(0x134) <= lim[c - 0x0B];
        } else if (c == 0x8003) {
            pass = tgt_done(2) != 0;
        } else if (c == 0x8002) {
            pass = tgt_done(1) != 0;
        } else if (c == 0x8001) {
            pass = tgt_done(0) != 0;
        } else if (c == 0x8000) {
            pass = 1;
        }
        if (!pass)
            continue;
        list = (const u16 *)(mission_area + *(const u32 *)(row + 4));
        for (j = 0; n_main < 24; j++) {
            if (c == 0x2F) ch = chance_tbl(6);                          /* 0x44B638 */
            else if (c == 0x8002 || c == 0x8003) ch = chance_tbl(2) + luck * 6;
            else if (c == 0x8001) ch = chance_tbl(1) + luck * 9;
            else if (c == 0x8000)
                ch = qflag_200000() ? chance_tbl(4) : qflag_4000000() ? chance_tbl(7) : chance_tbl(0) + luck * 11;
            else ch = chance_tbl(3);                                    /* 0x44B62C */
            if (!((int)(ran_suu(0) & 0x1F) < ch[j]))
                break;                                                  /* this row is finished */
            e = list_pick(list, (c == 0x8000 || c == 0x8001) && j == 0);
            if (!e || e[1] == 0)
                continue;                                               /* an empty pick still uses up the roll */
            if (c == 0x8002) {
                out = (u16 *)(game_w + 0x1A0 + 4 * n_t1);
                out[0] = e[1]; out[1] = e[2];
                if (n_t1 < 3) n_t1++;
            } else if (c == 0x8003) {
                out = (u16 *)(game_w + 0x1B0 + 4 * n_t2);
                out[0] = e[1]; out[1] = e[2];
                if (n_t2 < 3) n_t2++;
            } else {
                out = (u16 *)(game_w + 0x140 + 4 * n_main++);
                out[0] = e[1]; out[1] = e[2];
            }
        }
    }

    if (!no_em_rewards()) {                             /* 0x39F9F0: offline always 0 (it needs Online_ck) */
        for (row = rt_addr(0x931060, 0x398); row[0] != 0xFF; row += 8) {
            if (row[1] == 0x80) {
                if (QU16(0x2AC + 2 * row[0]) == 0)
                    continue;                           /* not captured */
            } else if (!((QU16(0x48C + 2 * row[0]) >> (row[1] & 31)) & 1)) {
                continue;                               /* 0x3A2BB0(kind, mode) */
            }
            t = *(const u16 *)(row + 2 + 2 * *(s8 *)(QPTR(u8 *, 0x4C) + 0x5C));
            if (t == 0xFFFF)
                continue;
            list = (const u16 *)ps2_ptr(0x930B00 + 4 * t);
            for (j = 0; n_em < 0x30; j++) {             /* host guard: the PS2 checks the count only after a store */
                ch = chance_tbl(row[1] == 0x80 ? 6 : 5);/* 0x44B638 / 0x44B634 */
                if (!((int)(ran_suu(0) & 0x1F) < ch[j]))
                    break;
                e = list_pick(list, 0);
                if (!e || e[1] == 0)
                    continue;
                out = (u16 *)(game_w + 0x140 + 4 * n_em++);
                out[0] = e[1]; out[1] = e[2];
            }
        }
    }

    {   /* each of the four lists: a smaller non-zero id moves forward (zeros stay where they are) */
        static const u8 lo[4] = { 0, 0x18, 0x1C, 0x20 }, hi[4] = { 0x18, 0x1C, 0x20, 0x30 };
        u16 *a = (u16 *)(game_w + 0x140), ti, tn;
        for (k = 0; k < 4; k++)
            for (i = lo[k]; i < hi[k]; i++)
                for (j = i + 1; j < hi[k]; j++)
                    if (a[2 * j] < a[2 * i] && a[2 * j] != 0) {
                        ti = a[2 * i]; tn = a[2 * i + 1];
                        a[2 * i] = a[2 * j]; a[2 * i + 1] = a[2 * j + 1];
                        a[2 * j] = ti; a[2 * j + 1] = tn;
                    }
    }
}
```

Notes:
- `rd_u16` / `rd_s32` = a little helper over rt_addr. `par_minutes` and `score_sheet_score` are **[D]**; for a first port
  `score_sheet_score()` may return -1 and condition 0x2E may be left failing, with a logged stand-in.
- The order and number of ran_suu calls is as the PS2's (one for the chance, one for the pick, per roll), so a run with the
  same seed gives the same rewards. This matters for reproducible hidden runs.
- **Not checked:** that every chance row holds a 0 before 24 rolls. The main list also stops at 24 entries.
- The mode byte as a shift count: the PS2 uses `sllv` (low 5 bits). Modes above 15 can never match a u16; the draft masks
  the same way.
- The rank byte at (QW+0x4C)+0x5C is used as an index 0..2 without a check on the PS2.
- G counterpart: f_quest_nm.c `remuneration_item_set` (pairing score 0.53 **[D]**). Different design: G walks QREM rows by
  quest_w.x13C bits; MH2 walks condition rows of the mission file. Do not reuse G's.

### 4.4 The reward list, logic only (plsel 0xD695A0 and 0xD69630, **[V]**)

```c
static void reward_init_mh2(void)                       /* 0xD695A0 */
{
    memset(rewd, 0, 4);                                 /* mode, line, sub, +3 */
    rewd[4] = 0;
    rewd[5] = 2;
    rewd[6] = 0;
    *(s16 *)(rewd + 8) = 3600;
    rewd[0x0A] = 0xFF;
    rewd[0x0B] = 0xFF;
    /* PitMenu 0x5BB0AC = 0, 0x5BB0AD = 6, 0x5BB0B0 = 0; sub_main 0x363190 (window open) and 0x33E4B0: drawing */
}
static s32 reward_total(void)                           /* 0xD6A220: all 48 slots at their price */
{
    s32 sum = 0;
    int i;
    for (i = 0; i < 0x30; i++)
        if (GU16(0x140 + 4 * i))
            sum += item_price(GU16(0x140 + 4 * i)) * GS16(0x142 + 4 * i);
    return sum;
}
/* "take" on list slot i (mode 1, line 0, sub 0, confirm). Returns Pl_item_stack's result, or -1 when it cannot be taken */
static int reward_take(u8 *pl, int i)
{
    int id = GU16(0x140 + 4 * i), room, r;
    room = (s16)Pl_item_num_ck3((PLW *)pl, id);
    if (id == 0 || room == 0 || room == 0xFF)
        return -1;                                      /* buzzer se 0x15 */
    r = (u16)pl_take(pl, id, GS16(0x142 + 4 * i));
    if (r == 0 || r == 1) {                             /* all in: the slot empties, se 0x19 */
        GU16(0x140 + 4 * i) = 0;
        GS16(0x142 + 4 * i) = 0;
    } else if (r == 2) {                                /* part in: the count drops by what Pl_item_num_ck3 said, se 0x19 */
        GS16(0x142 + 4 * i) -= (s16)room;
    }                                                   /* 3: buzzer; 5: the swap menu (sub 1) opens */
    return r;
}
/* the swap (sub 1, confirm on pouch slot s): the reward slot and the pouch slot trade places */
static void reward_swap(u8 *pl, int i, int s)
{
    u16 id = GU16(0x140 + 4 * i);
    s16 n = GS16(0x142 + 4 * i);
    GU16(0x140 + 4 * i) = POUCH_ID(pl, s);
    GS16(0x142 + 4 * i) = POUCH_N(pl, s);
    Pl_item_erase((PLW *)pl, s);
    pl_take(pl, id, n);
}
/* "sell everything left" confirmed with yes (mode 1, line 1, sub 0, rewd+0x0C = 0) */
static void reward_sell_all(void)
{
    *(s32 *)(rewd + 0x10) = reward_total();             /* on the PS2 the draw code has already stored it */
    *(s32 *)(rewd + 0x14) = !unlock_ck(0x1E);
    Gold_add_mh2(*(s32 *)(rewd + 0x10));
    if (!unlock_ck(0x1E))
        *(s32 *)(rewd + 0x14) = 0;                      /* 1 only when this sale crossed 2,000,000 */
    rewd[2] = 1;                                        /* next tick: time left = 0, the list ends */
}
```

The state machine around these (all **[V]**), for the full port:
- Every tick: time left (rewd+8) minus 1. Pad = trigger word 0x6AE0B4 | (repeat word 0x6AE0C8 & 0x3C00) | sub_main
  0x33E4F0(). Bits: 0x20 confirm, 0x40 cancel, 0x200 the help toggle (rewd+3), 0x400 / 0x800 the yes / no cursor.
  **[G]** which buttons those are (result_screen2.md 2.5 assumes MH1's).
- Mode 0, the three-line menu (ListSelect on rewd+1, last line rewd+5 = 2). Confirm on line 0 "take": mode 1. Line 1
  "sell": flag-0x200000 quest -> mode 2 and return 0 at once; else the yes / no box (rewd+0x0C = 1 = no), mode 1. Line 2
  "finish": if less than 300 ticks are left the time becomes 300, mode 1 (and from there mode 2).
- Mode 1 line 0: sub 0 cursor (reward_cursor_mv on rewd+6) and take; sub 1 swap menu (Reibun_select_mv on rewd+7); sub 2
  a short wait counted in rewd+0x0B until confirm. Cancel goes back to mode 0.
- Mode 1 line 1: sub 0 yes / no; cancel or "no" -> mode 0; "yes" -> reward_sell_all; sub 1 -> time left = 0.
- Mode 1 line 2 -> mode 2. Mode 2 -> time left = 0.
- The function returns the time left; step 3 ends when it is <= 0 (also when the 3600 ticks run out with nothing chosen:
  then nothing is taken or sold).
- Step 3's exit copies the pouch to the save (ItemCopy_Pl2Ud). The rewards never reach the save any other way.

G counterpart: MH1-form reward_mv in f_reward4.c and reward_init (same idea, other reward_w offsets, box instead of
sale). **[D]** for the G side.

### 4.5 The money (plsel 0xD70FD0 and its callees, **[V]**)

```c
/* plsel 0xD6FD00: bounty money */
static void pay_bounty(void)
{
    int i;
    s16 *ln;
    for (i = 0; i < 8; i++) {
        ln = (s16 *)(resw + 0x6A + 8 * i);
        if (ln[1] == 0 || !((u16)ln[0] < 2 || ln[0] == 2))
            continue;
        if (QS16(0x1F4) == ln[0] && QS16(0x1F6) == ln[1])
            rw[0x3B81] = 1;                             /* the quest's own first bonus entry was met */
        RW32(0x0C) += ln[3] * ln[2] / (G_PLNUM ? G_PLNUM : 1);
    }
}

/* plsel 0xD6F8D0: quest money, cleared quests only */
static void pay_quest(void)
{
    const u8 *info = Q_INFO;
    int pn = G_PLNUM ? G_PLNUM : 1;
    if (clear_ck(1) != 1)
        return;
    if (Online_ck() == 1) {
        RW32(0x6F4) = GU8(0x270) ? *(s32 *)(info + 8) : 0;
        RWF(0x6FC) = 2.0f;
        RW32(0x6F8) = RS32(8) - RW32(0x6F4);
        if (RW32(0x6F8) < 0) RW32(0x6F8) = 0;
        RWF(0x700) = rw[0x3B81] ? 2.0f : 1.0f;
    } else {
        RW32(0x6F4) = *(s32 *)(info + 8);
        RWF(0x6FC) = 1.0f;
        RW32(0x6F8) = RS32(8) - RW32(0x6F4);
        if (RW32(0x6F8) < 0) RW32(0x6F8) = 0;
        RWF(0x700) = 1.0f;
    }
    if (RW32(0x6F4) > 0) RW32(8) += (s32)((float)RW32(0x6F4) * RWF(0x6FC));
    if (RW32(0x6F8) > 0) RW32(8) += (s32)((float)RW32(0x6F8) * RWF(0x700));
    if (tgt_done(0) == 1) {
        RW32(0x24) = 1;
        if (QS32(0x14) != *(s32 *)(info + 0x0C))
            RW32(0x18) = 1;                             /* the reward changed during the quest */
        RW32(0x704) = QS32(0x14);
    }
    if (qflag_400000())
        RW32(0x20) = 1;                                 /* combined line */
    if (TF(1) & 0x10) {                                 /* 0x3A8830(1): target 1 exists */
        if (tgt_done(1) == 1) {
            if (RW32(0x20) == 0) RW32(0x28) = 1;
            RW32(0x708) = *(s32 *)(info + 0x14) / pn;
        } else {
            RW32(0x708) = 0;
        }
    }
    if (TF(2) & 0x10) {
        if (tgt_done(2) == 1) {
            if (RW32(0x20) == 0) RW32(0x2C) = 1;
            RW32(0x70C) = *(s32 *)(info + 0x18) / pn;
        } else {
            RW32(0x70C) = 0;
        }
    }
    if (Online_ck() == 1 && rw[0x3B80]) {               /* the low-rank cut */
        RW32(0x18) = 1;
        RW32(0x704) = RW32(0x704) * 60 / 100;
        RW32(0x708) = RW32(0x708) * 60 / 100;
        RW32(0x70C) = RW32(0x70C) * 60 / 100;
    }
    if (RW32(0x20) == 1) {
        RW32(0x704) += RW32(0x708) + RW32(0x70C);
        RW32(0x708) = RW32(0x70C) = 0;
    }
    RW32(8) += RW32(0x704) + RW32(0x708) + RW32(0x70C);
}

/* plsel 0xD6FDB0: the sale of handed-in items */
static void pay_sales(void)
{
    int i;
    s16 *ln;
    RW32(0x39F8) = 0;
    for (i = 0; i < 20; i++) {
        int id = *(u16 *)(resw + 0x16 + 4 * i);
        if (id == 0)
            continue;
        RW32(0x39F8)++;
        RW32(0x14) += item_price(id) * *(s16 *)(resw + 0x18 + 4 * i);
    }
    for (i = 0; i < 8; i++) {
        ln = (s16 *)(resw + 0x6A + 8 * i);
        if (ln[0] != 3)
            continue;
        RW32(0x39F8)++;
        RW32(0x14) += ln[3];                            /* the delivery line pays its value once, not times the count */
        RS16(0x66) = ln[1];
        RS16(0x68) = ln[2];
    }
}

/* plsel 0xD70FD0 */
static void money_init(void)
{
    /* 0xD6FF90: hunter points; returns at once when Online_ck() is 0 */
    pay_bounty();
    pay_quest();
    if (Online_ck() == 1) {
        if (G_PLNUM >= 2) RW32(0x1C) = 1;
        if (rw[0x3B80]) { RW32(0x1C) = 1; RW32(0x0C) = RW32(0x0C) * 60 / 100; }
    }
    pay_sales();
    unlock_checks();                                    /* 0xD702F0, see 4.6 */
    resw[0x12] = 0;
    /* 0xD67B20(GW, 2): reads only, result not used here */
    /* 0xD70CA0: hunting-log / crown unlocks 0x63-0x6C, title bit 9   [D] */
    RW32(4) = RW32(8) + RW32(0x10) + RW32(0x0C) + RW32(0x14);
    Gold_add_mh2(RW32(4));
    RW32(0x6BC) = 3600;
    RW32(0) = 0;
    RW32(0x6B8) = 4;
    /* 0xD6D610(RW+0x6B4): builds the page text (drawing) */
}
```

Things to know:
- RW+0x10 is added but nothing here writes it (stays 0 after the memset). **[V]** for this file's callees.
- **The fee is given back.** RW+0x6F4 + RW+0x6F8 = the contract fee stored in step 0 (resw+8 = quest_price), split at
  info+0x08. If the host's quest start never charged the fee (quest_price = 0), a clear still pays info+0x08: RW+0x6F4 =
  info+0x08 and RW+0x6F8 = 0. So a hidden `--quest` run that skips the counter pays info+0x08 more than it charged. Port or
  fake the fee at departure before judging the total. **[G]** that info+0x08 is a fixed part of the fee.
- The x 60 / 100 on the PS2 is a multiply-high by 0x51EB851F (signed divide by 100 after x 60): the C above gives the same
  result for the positive values that occur.
- G counterpart: f_reward_g.c steps 3 / 4 (`gold_init` and the count-up). G adds the money while the page counts; MH2 adds
  it once here, before the page is first drawn.

### 4.6 Unlocks and events that change the save (not money, not items)

Not drafted in full. In the order they run offline:

| function | when | what | mark |
|---|---|---|---|
| 0xD72F70 | step 0, every end but 8 | event list from plsel 0xD78C80 (drafted in 4.2) | V |
| 0xD731D0 | step 0, cleared and failed | only when sub_main 0x3A03A0() = 1 (not read): event flag 0xB6 set and RW+0x3B82 clear -> queue code 0x500, RW+0x3B82 = 1; UD+0x27B4 bit 0x800 set and unlock 0x7A clear -> set the bit (0x3BD550, no message) and push 0x7A | V |
| 0xD730F0 | step 0, cleared, target 0 done | flag-0x200000 quests not cleared before: the quest's row in plsel 0xD78E70 -> code 0x300 + row; quest 10103 also 0x400 | V |
| 0x3A09F0 | step 0, cleared | UD+0x1C slots for flag-0x20 stages | D |
| 0xD702F0 | money init (not for flag 0x200000) | UD+0x60 + RW+8 + RW+0x10 + RW+0x0C + RW+0x14 >= 2,000,000 -> unlock(0x1E), pushed when new or when rewd+0x14 = 1; 0xD70760 (not read); per row of sub_main 0x44B2D0 {u16 id, u16 group}: UD+0x2CAC[group] >= 30 -> unlock(plsel 0xD78F60[row]); the sum of groups 2, 3 (once) and 5 >= 30 -> 0x81; rows of plsel 0xD78F70 {group, unlock}: UD+0x2CAC[group] >= 100; quest in list 0xD78FF8 and UD+0x2CC8 >= 30 -> 0x8F (then return); quest in list 0xD79000 and UD+0x2CCA >= 30 -> 0x90 (then return); all quests of 0xD79010 cleared -> 0x91; all of 0xD790D0 -> 0x92; all of 0xD79180 and 0x92's list also complete -> 0x93 | V (read once, not line by line) |
| 0xD70CA0 | money init | hunting-log rows plsel 0xD78D80, UD+0x2CCC >= 100 -> 0x63, crown counts -> 0x64-0x6C, title bit | D (call list seen) |
| 0xD68270 / 0xD68330 | step 25 | choose mode 7 (story end movies) from event flags 0x184 / 0x187 / 0x185, the byte 0x5D8148, quest 5007 and flag 0x58 | D |

For the first port: call `unlock()` only from Gold_add_mh2 (it is inside the money path) and log the rest as stand-ins.
The unlock and event pages then stay empty and steps 10, 13 and 16 fall through.

## 5. The drawing (b): what can stay a stand-in at first

All of these only show what section 4 computed. Layout facts are in result_screen2.md section 2 (**[D]**).

| piece | PS2 | first stand-in |
|---|---|---|
| reward list draw | TRANS 0xD67570 -> disp_reward 0xD69F10 -> reward_itembox 0xD6A4E0, 0xD6A2A0 | a plain host text list of GW+0x140 (id, count), or nothing with an auto-take (section 6) |
| backdrop | TRANS 0xD71110, textures 0xD72E70 | a dark screen |
| money / hunter point / record pages | builder 0xD6D610, drawer 0xD71660, inputs 0xD71BD0 / 0xD71FE0 / 0xD71E50 | print RW+4, +8, +0xC, +0x14 and UD+0x60 with the host font; leave on confirm or after 3600 ticks |
| unlock / event pages | 0xD73930 / 0xD73BB0 / 0xD73D10, 0xD732D0 / 0xD734B0 / 0xD73610 | skipped while the lists are empty |
| score sheet | 0xD6AC30, 0xD6C660, 0xD6CCC0 | step 20 -> step 10 at once |
| error page | error_disp 0xD69500 | the wait only |
| sounds | se 0x13 / 0x14 / 0x15 / 0x17 / 0x19 / 0x09, jingle str_play(1, 0x1D) | as is, or none |
| mode 7 | sub_main 0x327820 | do its flag writes (result_screen2.md 8), then mode 6 |

Keep the tick counts of the real steps (the 30-tick fades, 3600-tick page timeouts) so hidden runs have stable timing, but
let a stand-in page end on its own after a short time (say 60 ticks) when no input is scripted. Log each stand-in once with
rt_log_standin.

## 6. What to port first so a cleared quest pays correctly

In this order. Each item is small and can be checked alone.

1. **Gold_add_mh2** (4.1) with the unlock stub. Check save.md's warning first: UDMO(0x20) points at UD+0x2984 on MH2; all
   money code here must use UD+0x60.
2. **Step skeleton**: steps 0, 3, 4, 5, 6, 7, 10, 13, 16, 25 with the transitions of section 3; pages as 60-tick stand-ins.
   Offline paths only: cleared 0 -> 3 -> 4 -> 5 -> 6 -> 7 -> 10 -> 13 -> 16 -> 25 -> mode 6; failed 0 -> 5 -> 6 -> ... .
   Keep `rt_cap_drop()` at the mode-6 exit as the stand-in has it.
3. **Step 0 reward parts** (4.2): the flag-0x04 removal, kill_sums, bounty_lines (with bounty_load before it),
   handin_items, quest_stats (hunting log), clear_bit_set.
4. **remuneration_item_set_mh2** (4.3).
5. **Reward list without its screen** (4.4): reward_init_mh2, then a logged stand-in for step 3 that takes every slot that
   fits (reward_take over the 48 slots) and ends the list. It must not sell on its own: the sale is the player's choice and
   would blur the money check. Then ItemCopy_Pl2Ud as step 3's exit does. Replace it with the real reward_mv state machine
   as soon as a plain text list can be drawn.
6. **money_init** (4.5) in step 4 (cleared) and in step 0's failed branch.
7. records_update_mh2, events_collect, the unlock checks and the pages: after the above is seen working.

Not needed for a correct payout offline: steps 1, 2, 8, 9, 19-24, the score sheet, hunter points, sub_3A09F0, the hunted
ring (main 0x18DBB0; it only steers later bounty prices).

What the host must already do for the numbers to be right (**check each, none was verified in this pass**):
- The quest code fills QW+0x20C / +0x2AC / +0x34C / +0x3EC and the target flags QW+0x160 (rt_mh2_quest.c does targets;
  kills need MH2's Quest_enemy_die path).
- QW+0x14 (main reward), QW+0x70 (reward rows), QW+0x7C (info) and QW+0x4C are set by the host's Quest_start for MH2.
- quest_price is charged at departure (or is 0, see 4.5).
- Pl_item_stack, Pl_item_num_ck3, Pl_item_erase, ItemCopy_Pl2Ud and Pl_Skill_ck work on MH2's PLW and Item_data rows.
- bounty[] is loaded from UD+0x2808; on a save made by the host those are 0 until main 0x18DAE0 (new-save set-up, **[D]**)
  is ported, so species bounties pay 0. Entry-0 / entry-1 bonus lines still pay (their value comes from the quest file).

## 7. How to check it in a hidden run

Add traces under `RT_QUEST_TRACE` in the new file (stderr lines, as rt_mh2_quest.c does). Runs as in host.md Round 5, muted
and hidden, one at a time:

    RT_MH2_TARGET=0@100 RT_QUEST_TRACE=1 build/mh2/pc/mhview_2 disc/mh2 --quest 1014 --input "idle*30" --time 110
    RT_QUEST_TIME=200  RT_QUEST_TRACE=1 build/mh2/pc/mhview_2 disc/mh2 --quest 1014 --input "idle*30" --time 40

Values to print and what to expect:

| when | print | cleared run | time-up run |
|---|---|---|---|
| every step change | GW+1 (step), GW+2, GW+4 | 0, 3, 4, 5, 6, 7, 10, 13, 16, 25, then GW+0 = 6 | 0, 5, 6, 7, 10, 13, 16, 25, then GW+0 = 6 |
| step 0 start | UD+0x60, quest_price, QW+0x14, s32 at info+0x08 / +0x0C / +0x14 / +0x18, target flags QW+0x160 / +0x168 / +0x170 | target 0 has 0x20 set | 0x20 clear |
| after bounty_lines | the 8 lines resw+0x6A, resw+0x11 | lines only for kinds with kills and a non-zero bounty or a met bonus entry | same |
| after handin_items | resw+0x16 list, the pouch before / after | flag-0x02 and flag-0x04 items gone from the pouch | same |
| after quest_stats | UD+0x23D2[k] and UD+0x24D2[k] for each k with QW+0x20C[k] / +0x2AC[k] non-zero | up by this quest's counts | up as well (failed quests log kills too) |
| after clear_bit_set | index of the quest in 0x44C3A0, the u32 at UD+0x1FFC + 4 (index >> 5) | bit (index & 31) set | unchanged |
| after the roll | the 48 slots GW+0x140, and the count of ran_suu calls | main list non-empty, each of the four lists in rising id order, first main entry = the first entry of the 0x8000 row's list | not rolled (all 0) |
| end of step 3 | pouch (PLW+0x77C) and UD+0x2040 | taken items present in both | - |
| after money_init | RW+0x6F4, +0x6F8, +0x704, +0x708, +0x70C, RW+8, +0x0C, +0x10, +0x14, RW+4, UD+0x60 | RW+8 = RW+0x6F4 + RW+0x6F8 + RW+0x704 (+ secondaries); RW+0x704 = QW+0x14; UD+0x60 after = before + RW+4 | RW+8 = 0; RW+4 = bounties + sales only |

Exact numbers for quest 1014 were **not** worked out here (result_screen.md quotes a main reward of 2200, **[D]**, not
re-checked). Take them from the trace line of step 0: the check is that the payout equals the sum of the printed parts.

Extra checks with test aids (an env var that pokes memory before step 0, as the existing RT_MH2_* aids do):
- Poke QW+0x20C[1] = 2 and UD+0x2808[species of 1] = 500: expect one type-0 line {0, 1, 2, 500}, RW+0x0C = 1000, UD+0x60
  up by 1000 more, UD+0x23D2[1] up by 2. This also passes on a time-up run.
- Put an item with flag 0x02 (find one by scanning Item_data + 4 at run time and print its id) in the pouch: it leaves the
  pouch, shows in resw+0x16, and RW+0x14 = its price x count.
- Set UD+0x60 to 1,999,000 before a clear: unlock bit 0x1E becomes set, one set01_set2 message, money not above 9,999,999.
- Same seed twice: the 48 slots must be identical (the roll uses ran_suu only).
- Records (later): poke QW+0x34C[1] and QW+0x3EC[1]; expect UD+0x21D2[1] / +0x22D2[1] set, RW+0x1EC = 1, RW+0x30[0] = 1,
  and both QW fields 0 afterwards.

## 8. Verified, guessed, open

**Verified from asm in this pass:** the jump table and every step's transitions; step 0's order of calls and its three
branches; 0xD74060, 0xD67C30, 0xD67FE0, 0xD676E0 and its helpers, 0xD67680, 0xD67B20 (reads only), 0xD6F8D0, 0xD6FD00,
0xD6FDB0, 0xD70FD0, 0xD695A0, 0xD69630 (whole), 0xD6A220, 0xD6A490, 0xD72F70, 0xD731D0, 0xD730F0, 0xD702F0 (once through);
sub_main 0x3B6500, 0x3B9420, 0x3B9480, 0x3A0040, 0x39FC00, 0x3BBA10, 0x3BC090, 0x3A87D0, 0x3A8830, 0x3A8A30, 0x3A8B10,
0x3A8B70, 0x3A2BB0, 0x36BA50, 0x39E400, 0x39F970, 0x39F9D0, 0x39F9F0, 0x3B1E80 (a jump into Pl_item_stack with a fourth
argument 0), 0x3A9FF0 (whole); main 0x18D660, 0x18D6A0, 0x18E700; the head of 0xD6FF90 (returns offline).

**From the earlier docs, not re-read:** the pages and their layout, mode 7, 0xD68270 / 0xD68330, 0xD70810, 0xD70C00,
0xD70CA0 (only its call list was looked at), 0xD74320, 0xD6AC30, 0x3A09F0, 0x39FB70, 0x39FBC0, 0x39FD40, main 0x18DBB0 /
0x18D770 / 0x18D410 / 0x18DAE0, the unlock bit layout, the session bits at 0x6ADAB4, the G step mapping.

**Guessed:** what the per-kind bits QW+0x48C mean; that info+0x08 is a fixed part of the fee; QW+0x1C as the faint count;
PLW+0x84C as delivered items; that chance rows end in 0; the pad buttons; the table counts marked G in 2.3; that MH2's
Pl_item_stack does not spill into the box.

**Not read at all (open):** MH2's Pl_item_stack / Pl_item_num_ck3 / Pl_item_erase bodies; reward_itembox and disp_reward
beyond their call lists; main 0x195230; sub_main 0x3A03A0, 0x3A6E30; plsel 0xD70760, 0xD68130, 0xD721F0, 0xD72290,
0xD72C80. Whether the PC's shared C for the item, skill and quest-clear helpers is right on MH2's layouts was not checked
and decides how much of section 6 works on the first try.
