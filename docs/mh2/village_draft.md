# MH Dos (MH2): village Part 1, build-ready draft (2 Dec 2026)

- **Scope:** everything needed to build "the hunter standing and walking in MH2's offline village on the PC", entered by the
  same shortcut G uses (`--quest N` with `RT_VILLAGE_START=1`). It follows docs/mh2/village.md (4 Nov) section 10, Part 1.
  Nothing was built or run. No tracked file was changed. Only this file was added.
- **Source:** our own split asm of the owner's disc (asm/mh2/lobby, sub_main, main), read with two throwaway scripts in the
  scratchpad (print one function; dump words of a table). Compared with our G / MH1 C (src/lobby, src/pc/rt/rt_village.c,
  src/pc/viewer.c) and with config/mh2/c_files.txt (which C already matches MH2 bytes). The community mh2-decomp repo was not opened.
- **Proof marks used on every claim:**
  - **[V]** verified from asm: read instruction by instruction in this session.
  - **[S]** skimmed: only its calls, constants and globals were looked at.
  - **[D]** taken from village.md / menus.md and not re-read here.
  - **[G]** guess: a meaning or a count the code does not state.
- All addresses are MH2 JP 1.04. lobby.bin is at 0x6AF200. Draft C in section 7 was written by me from the asm; it has not
  been compiled.
- Day / night and season detail is left out on purpose. Section 9 only lists where they hook in.

## 1. In plain words

The PS2 path is: village task (lobby 0x7C90C0) -> offline tick (0x7C9C50) -> `Local_main` (0x7B97B0) -> a 5-entry step table.
Step 0 runs a staged set-up function (0x7BA260) that loads everything and puts the hunter on area 0x89 (or 0x57).
Step 2 is the walking loop (`Lb_move_common` 0x7A4810).

For Part 1 the PC needs about 20 functions as new host C (section 7), four small layouts (section 5), and stand-ins for
sound, the story-event check, the world clock and the NPCs. Almost none of G's top-level village C fits. The leaf walking
code (the `lb_pl_mv*` action functions) is the good news: 26 of them already match MH2's bytes (section 6).

### Corrections to village.md found while re-reading

| village.md says | what the asm says |
|---|---|
| 0x7A6760 loads "the area's model file" from 0x7FE280 | It loads a packed file (category 3, numbers 0x2C..0x38) into the buffer at `*(system_w+0xC8)`. The only readers of that buffer are at lobby 0x7AEE3C / 0x7AEECC / 0x7AEEE8, inside the talk code. **[V]** for the load and the readers; that it is the area's **talk data** is a **[G]**. Not needed for Part 1 |
| lbguild's loader "was not found" | Village task step 0 calls 0x7C9000 = `Load_overlay(10)` **[V]**. Overlay 10 is in region 5 = 0x8FAE00 **[V]** (region table main 0x1BB130, address table 0x1C8580). Load_overlay(10) also sets `*(system_w+0xC8)` = that address + 0x30000 = 0x92AE00 **[V]**. Only lbguild.bin (0x29480 long) fits under 0x30000 there, so overlay 10 = lbguild.bin is a strong **[G]** (check: the MWo3 name of DATA.BIN entry 1, file 9) |
| mini data is 0x100 bytes | The member record keeps 0x100 bytes for it, but 0x775C00 builds and copies **0xD8** bytes **[V]** |
| offline second NPC list "from 0x7FE230[index]" | On 0xAD / 0xAE / 0xAF / 0x56 it scans **area 0x89's** list and adds **one** NPC: the first record whose id passes 0x6D4E90 **[V]** |
| mode 3 "places the hunter at (5762, -30, 10434)" | It writes that position to the **warp fields PLW+0x688..0x690** and 0 to PLW+0x538 (warp angle) **[V]**. 0x7A60E0 copies them to the position later |
| "world-clock start 0x7D82E0" in the set-up | 0x7D82E0 is only called when `system_w+0x3F` is set, i.e. on the way back from a quest **[V]**. Offline (with `system_w+0x44` == 0) the set-up sets the word 0x8BF0C8 to 0x960 (2400) and calls 0x7D7990(time); otherwise it does both only while 0x8BF0C8 is 0 **[V]**. That 0x8BF0C8 is the day length is [D] |
| 0x7C9C50 "adds one to game_w+0x20" | That is 0x7C9010, called from Local_main **[V]** |
| game_w+0x14 (stage) | It is a **u16** in MH2 (lhu / sh at 0x6ADCC4) **[V]** |

## 2. The task chain, boot to Local_main

| # | function | MH2 address | what it sets up | proof |
|---|---|---|---|---|
| 1 | scheduler tail | sub_main 0x33D2C0 | next-task code 1 (`system_w+0xBD`): Load_overlay(4) = lobby.bin, Tsk_Execute(0x7C90C0, slot 5) | [D] |
| 2 | village task | lobby 0x7C90C0 | task work +8 = step, +9 = sub. Every tick first calls sub_main 0x36CCE0, which is an empty function | [V] |
| 2a | task step 0 | | `system_w+0xE5` = 1. Offline and Event_flag_ck(0) == 0: step 4 (first-visit movie). Else: Clear_lobby_ram 0x79EAA0; 0x36B600 (clears select_w, 0xE4 bytes, keeps the slot byte 0x6ADC90); if game_w.mode == 6 and game_w.step == 0 it waits for 0x7C9D80 (online return); main 0x194690 (sound ports, [S]); **Load_overlay(10)**; fade_set(2). Coming from a quest (game_w.mode == 6): 0x36B130 (ten memsets, [S]), game_init, `game_w+0x41` = 1, step 2. First entry: game_init, `system_w+0x3F` = 0, `game_w+0x41` = 1, `game_w+0x3D` = 1, `game_w+0x26E` = 0, step 1 | [V] |
| 2b | task step 1 | | offline: 0x7BC680 (network work reset, [S]), 0x7CF5A0(0) (0x7CF890, release_texture(0xA3, 9) and (2, 0xA), clears 16 words at net_common_w+0x94, flCompact), all_reset, step 2 | [V] |
| 2c | task step 2 | | offline: 0x7C9C50. Result -2: 0x7C9530 (quit) | [V] |
| 2d | task step 3 | | quest accepted: `system_w+0x35` = 0; offline `game_w+0x3E` = 1, `game_w+0x224+i` = (i < players); `system_w+0x3F` = 1; Tsk_Execute_mh2(game task 0x3260B0, 5) | [V] |
| 2e | task step 4 | | first visit: fade_set(0), movie 0x3D4070(6), wait for end (status 3) or START (`Psw+4 & 0x8000` while status 2), fade_set(1), stop, exit; then step 0's path from Clear_lobby_ram on | [V] |
| 3 | offline tick | lobby 0x7C9C50 | m = `game_w+0x25` (0x7CA110 returns it). m < 2: Local_main. m == 4: `game_w+0x25` = 0, then Local_main. Other m: x8E countdown, `cw+0x3932` = Lb_shop_sw(0), Pit_mv_lb, 0x36D3D0, return 0. Local_main 0: `trans` (0x7C8FA0). 1: task step + 1, byte 0x59D662 = 0x14, `system_w+0x3F` = 1, `system_w+0x40` (s16) = 0. -1: return -2 | [V] |
| 4 | Local_main | lobby 0x7B97B0 | section 7 | [V] |
| 5 | step 0 | lobby 0x7BB880 | offline: `pNet+0x3D` = 1 every tick. sub 0: fade_set(10). sub 1, 2: wait for the fade. sub 3: 0x7BA260(0) until it returns 0 (sub = 0, x8E = 6, step = 2) or 3 (sub = 0, x8E = 6, step = 4, `lb_sys+8` = 1, x68 = 0x22) | [V] |
| 6 | offline set-up | lobby 0x7BA260(mode) | staged on `cw+0x3934` (s16), section 7. Returns 2 = busy, 0 = ready, 3 = event | [V] |
| 6a | set-up part A | lobby 0x7B9B10(mode) | load work reset (main 0x1935B0), member flags cleared, all_reset, Q_camera_init, BGM work reset (0x366950), two random u16 into lb_sys, smell_init, clock start values, member records cleared, name / id / Set_userdata / mini data for the master | [V] |
| 6b | set-up part B | lobby 0x7B9F10 | `system_w+0x35` = 1; 0x36BE30; 0x75F7C0(1) (pays `quest_price` back through 0x3B6500 and clears it); 0x794330 (common motions, NPC model slots, starts the hunters' model loads); load_pit; 0x327DA0 (four model slots, [S]); eft01_set(pl, 1) for all 10 players; 0x36BE50; `system_w+0x35` = 0 | [V] |
| 6c | set-up part C | lobby 0x7BA000 | Lb_Pl_basic_flagset, Lb_act_set(pl, 0, 1), many cw / lb_sys fields (section 7), Lbc_set_prim(0), Quest_init, 0x33DA10 ([S]: menu / keyboard / chat reset), 0x79F590 (clears lb_sys+0xF1F, 8 bytes) | [V] |
| 6d | area + NPCs | lobby 0x7BA170(mode) | `system_w+0x35` = 1; 0x36BC70(0) (the loading screen, [S]); Lb_stage_load 0x7A67C0(PLW+0x684, flag); if it returned 0: Lb_npc_set 0x7A6C30(PLW+0x684); 0x36BE50; `cw+0x3968` = 1. flag = 0 for modes 0, 1, 5, else 1 | [V] |
| 7 | Lb_stage_load | lobby 0x7A67C0 | section 7 | [V] |
| 8 | hunter placement | lobby 0x7A60E0 | section 7 | [V] |
| 9 | step 2 | lobby 0x7A4810 Lb_move_common | section 7 | [V] |

The other two steps (1 = 0x7BBA30 area load after an exit, 3 = 0x7BBD50 exit, 4 = 0x7BBF70 event) are not part of Part 1 and
were not re-read ([D]). The step table is at lobby 0x819610, five words: 0x7BB880, 0x7BBA30, 0x7A4810, 0x7BBD50, 0x7BBF70
**[V]** (read from build/mh2/lobby.bin; the same five words sit at 0x8195F0).

## 3. Data the chain loads

### Files

| what | how the PS2 asks for it | proof |
|---|---|---|
| lobby.bin | Load_overlay(4), by the scheduler | [D] |
| lbguild.bin | Load_overlay(10) in task step 0 (section 1) | [V] call, [G] identity |
| common motions | `com_motion_load(n)` (sub_main 0x3288F0, already matched C: src/main/game/flow02.c). Offline village: n = **1**. Stages 0x56 / 0x57, or `User_data+0x36E8` set (in 0x794330): n = **3**. Online: n = 2. Table `common_motion_data` sub_main 0x41ED80, 4 words: file numbers 0x1353, 0x1354, 0x1355, 0x1356 | [V] calls and table. That 1 / 2 / 3 are lbcom_off / lbcom_on / lbcom_coco is a [G] from mh2_port.md's file names |
| the area (stage) | sub_main 0x328760(stage): 0x334AC0, load_stage_hit, st_model_work_set from table 0x425510[stage], 0x33CED0, LoadCameraData. The viewer's `load_stage_file` already reads these tables for MH2 (viewer.c line 107) | [S] |
| NPC model slots 0..3 | sub_main 0x33C8C0(model, motion, slot): slot record {model, motion} at 0x5B3620 + 8 * slot; model file from 0x422460[model] (through 0x334DF0); a second file number from 0x42F1E0[model] passed to pl_model_work_set ([G]: its texture); motion list pointer 0x422410[model]; `game_w+0xE0 + 2*slot` = 1, `+0xE8 + 2*slot` = model work id, `+0xD0 + 4*slot` = model work pointer | [V] for the reads and writes |
| which models per area | lobby 0x7FE3E0[area index] -> 4 pairs of s32 {model, motion}; -1 = none; -2 = 0x33C8C0(0xC, 0, slot) offline. Area 0x83: {4,0} {5,2} {-1} {10,0}. Area 0x84: {4,0} {5,2} {11,0} {9,0} | [V] |
| fixed slots | 0x794330 offline: 0x33C8C0(0xB, 0, 2) and (0xC, 0, 3) | [V] |
| hunter model | 0x794760(pl) -> sub_main 0x335C90 (starts the load, [S]); when it returns 1, `cw+0x3954+id` = 1 ("loading"). 0x794660(pl, 1) finishes: armor_create_model, pl_chr_set3(pl, 1, ...) and (pl, 0x65, ...), parts_init, then `cw+0x3954+id` = 0, `cw+0x394A+id` = 1, `cw+0x152E+id` = 1, `pl+1` = 1 | [V] |
| pit, effects | load_pit (matched C, main/menu/pit01); 0x327DA0 | [S] |
| talk data of the area | 0x7A6760: load_file_mdl(`*(system_w+0xC8)`, 0x7FE280[area index]); load_file_mdl loads file (n \| 0x30000) and Meltw-unpacks it. Skipped when `system_w+0x44` != 0 | [V]; content [G]. **Not needed for Part 1** |
| sound packs, streams, card | 0x7BB2C0 (init_se) | [S]. Stand-in for Part 1 |

### Areas (stage numbers)

Area list lobby 0x80ACD0, u16, **16 entries scanned** (0x79EB50 returns the index, or 0 when not found) **[V]**:

| index | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| stage | 0x83 | 0x84 | 0x85 | 0x86 | 0x87 | 0x88 | 0x89 | 0xAA | 0xAB | 0xAC | 0x57 | 0xAD | 0xAE | 0xAF | 0x56 |
| NPC count | 16 | 11 | 8 | 9 | 11 | 8 | 25 | 1 | 1 | 1 | 19 | 6 | 8 | 14 | 0 |
| talk file | 0x2C | 0x31 | 0x2D | 0x2E | 0x2F | 0x30 | 0x32 | 0x34 | 0x34 | 0x34 | 0x33 | 0x35 | 0x36 | 0x37 | 0x38 |

All are below 199, so the host's 199-entry per-stage tables cover them **[V]**.

Which area the offline set-up (mode 0) picks **[V]**: `User_data+0x36E8` (s8 at 0x5D8148) non-zero -> **0x57**, else **0x89**.
Start position on 0x89 **[V]** (0x7A60E0): if progress check 0x75E360(1) is 0, the first-arrival spot (9837, 6, 10675) with a
forced talk to NPC slot 0; else, coming back from a quest (`system_w+0x3F` == 1) (10250, 40, 12520) facing 0x8000; else
(11090, 2, 9810) facing 0xACCD. On 0x57: (10540, 0, 11446) after a quest, else (10988, 0, 14355).
**[G]:** 0x89 is the offline village (Jumbo) and 0x56 / 0x57 the second village (they use common motion set 3).

### Tables

Lobby tables live inside the host's `rt_lb_mem` (the whole lobby image, pointer words already turned into host pointers), so
they need **no pc_data.txt line**: read them at `rt_lb_mem + (addr - 0x6AF200)`. I checked that the pointer scan
(build/mh2/pc/ptrs.txt) holds the pointer words of 0x7FE230, 0x7FE3E0, the NPC records' +0x10 and the step table **[V]**.
The two jump tables (0x846BE0, 0x846C00) are not needed: the draft C uses a switch.

| table | address | entry | count | used by | proof |
|---|---|---|---|---|---|
| step table | lobby 0x819610 | 4 (function) | 5 | Local_main | [V] |
| area list | lobby 0x80ACD0 | 2 (u16) | 16 | 0x79EB50 | [V] |
| NPC count per area | lobby 0x7FE270 | 1 | 16 | Lb_npc_set | [V] |
| NPC list per area | lobby 0x7FE230 | 4 (pointer) | 16 | 0x77C490, 0x77DA10, Lb_npc_set | [V] |
| NPC records | lobby 0x7FBA20..0x7FDCxx | **0x48** | per area | section 5 | [V] stride |
| talk file per area | lobby 0x7FE280 | 4 | 16 | 0x7A6760 | [V] |
| NPC model slots per area | lobby 0x7FE3E0 -> 0x7FE2C0.. | pointer -> 4 x {s32, s32} | 16 | Lb_stage_load | [V] |
| start position, general | lobby 0x7EBE10 | 0x10 {f32 x, y, z; u16 angle at +0xC} | by area index | 0x7A60E0 (angle + 0x4000) | [V] |
| start positions, named areas | lobby 0x80DC70 (0x84, 5 entries, random), 0x80DCC0 (0x86), 0x80DCD0 (0x87), 0x80DCE0 (0x88), 0x80DCF0 / 0x80DD00 / 0x80DD10 (0x89), 0x80DD20 (0x83), 0x80DD30 / 0x80DD40 (0x57) | 0x10, same shape | 1 each | 0x7A60E0 | [V] |
| event positions | lobby 0x8195A0 | 0xC {f32 x, y, z} | 6 (entry 0 is scratch: the set-up saves the hunter's position there) | 0x7BA260 | [V] |
| common motions | sub_main 0x41ED80 | 4 (file number) | 4 | com_motion_load | [V] |
| NPC model file | sub_main 0x422460 | 4 | 20 | 0x334DF0 | [V] address; count [G] (0x422410 to 0x422460 is exactly 20 words) |
| NPC motion list | sub_main 0x422410 | 4 (pointer) | 20 | 0x33C8C0 | [V] address; count [G] |
| NPC second file | sub_main 0x42F1E0 | 4 | 20 | 0x33C8C0 | [V] address; count [G] |

### config/mh2/pc_data.txt lines (sub_main tables only)

Format copied from the existing file. Whether tools/gen_rt_tables.py needs each name in src/pc/rt/tables.txt as well was
**not checked**; the host can also read these through `rt_addr(va, 4)` the way rt_village.c reads G's tables, with no line at all.

    # village (docs/mh2/village_draft.md): com_motion_load (sub_main 0x3288F0) indexes it 0..3 (quest, village, town, stages 0x56/0x57)
    common_motion_data = 0x0041ED80; // size:0x10 noptr
    # NPC model slots, sub_main 0x33C8C0(model, motion, slot): model file by model number (0x334DF0); 20 entries is a guess from the spacing
    npc_model_file_mh2 = 0x00422460; // size:0x50 noptr
    # the same function's motion list pointer per model (0 = none)
    npc_model_mot_mh2 = 0x00422410; // size:0x50 allptr
    # the same function's second file number per model (a guess: the texture)
    npc_model_tex_mh2 = 0x0042F1E0; // size:0x50 noptr

### config/mh2/pc_names.txt lines (lobby work areas)

`cw` is today named in the **game** module at the same address (build/mh2/pc/symbols/game.txt, from data_map.txt): the village
needs it as a lobby name, an alias into rt_lb_mem. lb_sys and lbCommer have MH1's sizes in build/mh2/pc/symbols/lobby.txt.

    lobby cw 0x008EA908 0x4  # village_draft: Clear_lobby_ram 0x79EAA0 stores 0x8EA910 here
    lobby cw_body_mh2 0x008EA910 0x102F0  # the client work itself; the size is an upper bound (the clock at 0x8FAC00 follows)
    lobby lb_sys 0x008BDC10 0xF68  # Clear_lobby_ram memsets 0xF68
    lobby lbCommer 0x008C0140 0xB18  # 10 x 0x11C (0x7B9B10 memsets 0xB18)
    lobby network_work 0x008BFAC0 0x44  # Lbc_init_network_work memsets 0x44
    lobby lb_pad_mh2 0x008BDBBC 0x2  # Lb_move_common stores cw+0x3932 here every tick

`lb_player` is mapped to the same address as lbCommer (0x8C0140). MH2's code uses 0x8C0140 only as the 0x11C member records
**[V]**; any G-form C that reads `lb_player` there reads member records.

## 4. What the PS2 does that the host replaces

| PS2 | host for Part 1 |
|---|---|
| task slots, Tsk_Execute | `village_step` in viewer.c calls enter / tick, as G |
| Load_overlay(4), (10) | rt_lb_reload on re-entry, as G. lbguild is not read in Part 1 |
| first-visit movie (task step 4) | skipped: treat Event_flag 0 as set, log a stand-in |
| 0x36BC70 loading screen, Lbc_connect | not called (Lbc_connect is a network keep-alive in G; [G] the same here) |
| 0x36BE30 / 0x36BE50 | not called ([S]: they bracket loads with 0x3D4750 / 0x3D4C70; meaning not known) |
| hunter model load (0x794760 / 0x794660) | the host draws the hunter itself: set the three member flags at once (section 7, `mv_member_ready`) |
| 0x33C8C0 NPC model slots | a host loader like G's `npc_create_model`, only when NPCs are turned on (build step 7) |
| 0x7BB2C0 init_se | returns 0 (done), logged |
| 0x7BAB20 event check | returns 0 (no event), logged |
| 0x75E360(n) progress checks | return 1 ("past it"), logged: no forced first talk |
| world clock 0x7D8010 / 0x7D7990 / 0x7D82E0 / 0x7D8C30, BGM server 0x367150 / 0x7A6590 | stand-ins, section 9 |
| 0x796880 talk target, lb_check_status 0x7A4FD0 | not called in Part 1 (x68 stays 0) |

## 5. Structs (MH2 offsets, each checked against the code named)

### lb_sys ("lobby work"), lobby 0x8BDC10, 0xF68 bytes [V] (Clear_lobby_ram)

| offset | address | type | meaning | where read |
|---|---|---|---|---|
| +0x000 | 0x8BDC10 | s32 | x68: talk mode. 0x21 = leave for a quest, 0x25 = quit, 0x22 = event start | Local_main, 0x7BB880 [V] |
| +0x004 | 0x8BDC14 | s32 | event number (0 and -1 = no warp) | 0x7BA260 [V] |
| +0x008 | 0x8BDC18 | s32 | 1 while set-up / talk holds the hunter; Lb_stage_load clears it | 0x7BA000, 0x7A67C0 [V]; meaning [G] |
| +0x00C | 0x8BDC1C | pointer | an NPC work; its +0xAC is used as a sound position | Lb_move_common [V] |
| +0xF1F | 0x8BEB2F | u8[8] | cleared by 0x79F590 | [V] |
| +0xF29 | 0x8BEB39 | s8 | x03: step (index into 0x819610) | Local_main [V] |
| +0xF2A | 0x8BEB3A | s8 | x04: sub step | 0x7BB880 [V] |
| +0xF2B | 0x8BEB3B | s8 | x05: cleared before the area load | 0x7BA260 [V] |
| +0xF32 | 0x8BEB42 | u8 | copied into mini data +0xCB | 0x775C00 [V] |
| +0xF33 | 0x8BEB43 | u8[9] | copied into mini data +0xCC | 0x775C00 [V] |
| +0xF3C | 0x8BEB4C | s8 | 1 = keep the warp position (set-up mode 3) | 0x7BA260, 0x7A60E0 [V] |
| +0xF3D | 0x8BEB4D | s8 | countdown | 0x7A47A0 [V] |
| +0xF40 | 0x8BEB50 | s32 | countdown; at 0 plays sound `+0xF44` at the NPC of +0xC | Lb_move_common [V] |
| +0xF44 | 0x8BEB54 | s32 | that sound's number | [V] |
| +0xF4B | 0x8BEB5B | u8 | countdown; 0x7BA000 sets 0x14 | [V] |
| +0xF4D | 0x8BEB5D | u8 | countdown | 0x7A47A0 [V] |
| +0xF4E | 0x8BEB5E | u8 | x8E: pad lock countdown (Lb_shop_sw returns 0 while it runs) | Local_main, Lb_shop_sw [V] |
| +0xF51 | 0x8BEB61 | u8 | 0x7BA000 clears | [V] |
| +0xF53 | 0x8BEB63 | u8 | 0x7BA000 sets 1 | [V] |
| +0xF54, +0xF56 | 0x8BEB64, 66 | u16 | two random numbers (ran_suu(1)) | 0x7B9B10 [V] |
| +0xF5C | 0x8BEB6C | u8 | 1 on the first-arrival start | 0x7A60E0 [V] |
| +0xF65 | 0x8BEB75 | u8 | copied into mini data +0xD7 | 0x775C00 [V] |

These agree with `LBM()` in include/mh2_lay_ofs.h for x03 (0xF29), x04 (0xF2A), x05 (0xF2B), x68 (0), x6C (8), x80 (0xC),
x8E (0xF4E), x71 (0xF3C), x72 (0xF3D), x7C (0xF40), x8D (0xF4D) **[V]** (arithmetic on the macro).

Near lb_sys but not inside it **[V]**: 0x8BDC08 (6 bytes, cleared by Clear_lobby_ram), 0x8BCD08 and 0x8BCD10 (u16, cleared),
0x8BDBBC (u16, the pad word), 0x8BDB00 (0x1C bytes, cleared at the end of Lb_npc_set), 0x8BDB11 (u8, cleared each tick),
0x8BECA0 (+4: 0x48 bytes, three 0x18-byte records copied from User_data+0x369A in 0x7B9B10).

### cw ("Local work" / client work), pointer at lobby 0x8EA908 -> 0x8EA910 [V]

| offset | type | meaning | where |
|---|---|---|---|
| +0x0000 | s8 | set-up mode 5 tests it (non-zero -> area 0x84) | 0x7BA260 [V] |
| +0x001E | u8[8] | the highest member id present, rebuilt every tick | Lb_move_common [V] |
| +0x0A16 | 10 x 0x11C | member records (a copy of lbCommer; mini data at record +0x1C = cw+0xA32) | 0x7BA260, 0x7B9B10 [V] |
| +0x152E | s8[10] | member i is on screen (model ready). **Lb_pl_move skips a hunter while this is 0** | 0x797040, 0x794660 [V] |
| +0x1538 | s8[10] | compared between a member and the master on 0xAD-0xAF / 0x56 | 0x795F50 [V]; meaning [G] |
| +0x1562 | u16 | cleared in 0x7BA000 | [V] |
| +0x1564 | u8[0x80] | cleared in 0x7BA000 | [V] |
| +0x3928 | s32 | non-zero: run Lb_check_newCommer this tick | 0x7BCB50 [V] |
| +0x3932 | u16 | this tick's pad bits from Lb_shop_sw(0) | Local_main [V] |
| +0x3934 | s16 | set-up stage (0..4) | 0x7BA260 [V] |
| +0x3948 | u8 | cleared in 0x7BA000 (village.md: flagged quest) | [V] |
| +0x3949 | s8 | common motions loaded | 0x794330, 0x7A67C0 [V] |
| +0x394A | u8[10] | member i's model was loaded once | 0x794660, 0x793C40 [V] |
| +0x3954 | s8[10] | member i's model is loading | 0x794760, 0x793C40 [V] |
| +0x395E | u8 | 0 during set-up, 1 when the village is ready | 0x7BA260 [V] |
| +0x3968 | u8 | 1 after an area load | 0x7BA170 [V] |
| +0x3969 | u8 | cleared in 0x7BA000 | [V] |
| +0x396A | u8 | a quest is held (cleared in 0x7BA000) | [V] clear; meaning [D] |
| +0x396D | u8 | cleared online in 0x7B9B10 | [V] |
| +0x3989 | s8[10] | non-zero: skip member i in Lb_pl_move and in the name-plate draw | 0x797040, 0x793C40 [V]; meaning [G] |

None of these match G's `CW_OFS` map (G keeps members at +0x3A8, 0x5C each): **CW_OFS must not be used on MH2.**

### pNet -> network_work, pointer at lobby 0x8BFAB8 -> 0x8BFAC0, 0x44 bytes [V]

+0x00..+0x1C: eight prim pointers (0x6A38D0, +0x20 each) set by Lbc_init_network_work **[V]**. +0x39 u8: non-zero = the pad is
not read for the hunter (0x7949D0) **[V]**. +0x3D u8: non-zero = skip lbc_text_lobby_trans this tick **[V]**. Local_main clears
both every tick; step 0 sets +0x3D offline.

### lbCommer, lobby 0x8C0140, 10 x 0x11C [V]

| offset | size | meaning | where |
|---|---|---|---|
| +0x00 | 8 | member id; byte 0 non-zero = in use. Offline the 8 bytes come from lobby 0x846BD8 through `my_user_id` (0x5CAA38) | 0x7B9B10 [V] |
| +0x08 | 0x10 | name (from 0x5CAA20, which got `User_data+8`, 0x11 bytes) | 0x7B9B10 [V] |
| +0x1C | 0xD8 used of 0x100 | mini data | 0x775C00 [V] |
| +0xE6 | 1 | = mini data +0xCA; Lb_stage_load uses it online for a model number | 0x7A67C0 [V] |

### Mini data, 0xD8 bytes [V] (0x775C00 builds it, 0x775F30 puts it on a hunter)

| offset | type | from | to (0x775F30) |
|---|---|---|---|
| +0x00 | u16 | User_data+0x2726 | |
| +0x02 | u8 | byte 0x5BFB98 | |
| +0x03 | u8 | Get_weapon_job2(User_data+0x2091, u16 User_data+0x2092) | |
| +0x04 | s32 | PLW+0x580 | PLW+0x580 |
| +0x08 | u8 | PLW+0x86E (quest flag) | PLW+0x86E |
| +0x09 | u8 | User_data+3 | PLW+0x30E |
| +0x0A | u8 | PLW+0x11 (sex) | PLW+0x11 |
| +0x0B | u8 | User_data+0x20D8 | PLW+0x82B |
| +0x0C | u8 | User_data+0x2C97 ? User_data+0x27B6 : 0xFF | 0xFF -> PLW+0x8CB = 0xFF, else 0x3BCC80(pl, v) |
| +0x0D | u8 | User_data+0x2994 | PLW+0x8BC |
| +0x0E | u8 | User_data+0x3695 | |
| +0x0F | u8 | User_data+0x37F6 | |
| +0x10 | 0x62 | User_data+0x2123 | |
| +0x72 | u16 | User_data+0x297C | |
| +0x74 | 12 | User_data+0x2090 (worn weapon record) | PLW+0x35A; Get_weapon_id of it -> PLW+0x30C; Battle_type[id] -> PLW+2 |
| +0x80 | 6 x 12 | PLW+0x312, 0x31E, 0x32A, 0x336, 0x342, 0x34E (byte 1 of each record is overwritten with 0..5) | the same six PLW places |
| +0xC9 | u8 | 0x3BCBD0(4) | |
| +0xCA | u8 | User_data+0x2C98 ? User_data+0x2CAA : 0xFF | |
| +0xCB | u8 | lb_sys+0xF32 | |
| +0xCC | 9 | lb_sys+0xF33 | |
| +0xD5 | u8 | 0x3BCBD0(5) | |
| +0xD6 | u8 | byte 0x5CA9F6 | |
| +0xD7 | u8 | lb_sys+0xF65 | |

0x775F30 also sets PLW+3 = tuto_message_num(PLW+2), PLW+0x774 = 0x3B4F60(PLW+2), PLW+0x8C7 = 0x3B4E40(PLW+0x35A) **[V]**.
What the User_data fields mean belongs to docs/mh2/save.md; the offsets above are arithmetic on the addresses in the code.

### Player work fields the chain touches (MH2 PLW, 0x970 each, base 0x5F89D0) [V]

+0 in use; +1 active this tick; +2 weapon type; +0xC u16 index; +0xE u16 angle; +0x11 sex; +0x15 = 1 (Lb_set_player);
+0xA4 s32 angle copy; +0xAC position; +0xB8 / +0xBC / +0xC0 scale 1.0; +0x160, +0x1B0, +0x6E4 = 1.0; +0x2C0 s16 = 2;
+0x30C u16 weapon id; +0x3B4 talk target; +0x3D0 pointer to the table at sub_main 0x44A190, whose entry +0xC is called at once;
+0x437 = 1; +0x52C prim pointer; +0x530 s16 prim number; +0x538 u16 warp angle; +0x680 u16 **the area the hunter is on**;
+0x682 u8; +0x684 u16 **the area to load**; +0x688 / +0x68C / +0x690 warp position; +0x739, +0x7D0 (s32), +0x844, +0x867, +0x892
cleared by 0x7A60E0; +0x754 position copy on an event warp; +0x81C; +0x82C name, 0x11 bytes; +0x86E quest flag.

### NPC record, 0x48 bytes [V] (0x77C490 stride x9 x8, 0x77DA10, Lb_npc_set +0x48)

| offset | type | meaning | goes to |
|---|---|---|---|
| +0x00 | u8 | NPC id (also the talk id, [D]); 0xFF = never shown; 0x14 takes its name from User_data+0x2C98 | NPC work +0 |
| +0x01 | u8 | type | EMW+0x1B, NPC work +0x4B |
| +0x04 | u32 | start angle; its low u16 is the default "route value" | EMW+0xA4 |
| +0x08 | f32 | scale | EMW+0xB8, 0xBC, 0xC0 |
| +0x0C | f32 | a speed | EMW+0x884 |
| +0x10 | pointer | spot list, 0x14 a spot: {f32 x, y, z; s32 key (0 ends; 0x81, 0x83, 0xB3 are markers); s32 value} | NPC work +0xC |
| +0x14 | u8 | model slot (0..3) | EMW+2, EMW+0x30F, NPC work +0x4A |
| +0x15 | u8 | kind byte; 4 is special | NPC work +0x48 |
| +0x16 | char[] | name, to the end of the record | NPC work +8 (pointer) |

The NPC's own work is inside its em_work entry at **EMW+0x438** **[V]**: +0 id, +4 state byte (0 / 1 / 2 from 0x6C14B0), +8 name
pointer, +0xC spot list, +0x3C s16 spot index, +0x48..+0x4C. EMW+0xC = slot index in the area, EMW+0x1E = 1 (is an NPC),
EMW+0x680 = stage, EMW+0xAC = position (from the chosen spot) **[V]**. G's trace reads the talk kind at EMW+0x452: on MH2 use
EMW+0x438.

Whether an NPC is placed: 0x77C490(i, stage) -> 0x77C500(id, stage, 0), a long switch on the id against event flags and
progress checks ([S]). Stand-in for the first NPC step: "placed unless id == 0xFF".

### game_w (0x6ADCB0) and system_w (0x6ADF90) fields in the chain [V]

game_w: +0 mode, +1 step, +0xD u8 = 1 while a hunter moves (Lb_pl_move), +0xE u8 cleared in 0x7BA000, +0x14 **u16** stage,
+0x20 u16 tick count, +0x25 menu state (0x7CA110), +0x3C master, +0x3D, +0x3E players (rebuilt every tick by Lb_move_common),
+0x41 in the lobby, +0xD0 / +0xE0 / +0xE8 NPC model slots, +0x224.. per-player, +0x26E.
system_w: +0x1B, +0x2F (= 0xFF in Lb_stage_load), +0x35 (1 during loads), +0x3F (1 = back from / leaving for a quest; the
set-up clears it when it finishes), +0x40 s16, +0x44 (1 = skip clock start, talk file and event check), +0x52, +0x53, +0x58
(a load pointer), +0x5C (the unpack source buffer), +0x94 (a 0x8000-byte buffer, cleared online), +0x9A.. (which overlay sits
in each region), +0xC8 / +0xCC (talk buffer and its size), +0xD8, +0xE5.

## 6. Our G lobby C: carry or branch

"Matches MH2" means the file is in config/mh2/c_files.txt: the MH2 build already compiles it to MH2's bytes, so its C is right
for MH2 as it stands **[V]** (list read; not rebuilt here). Scores are docs/survey/mh2_map.csv's.

### Carry as they are (already match MH2's bytes)

| MH2 | function | file |
|---|---|---|
| 0x794580 | Lb_pl_init | src/lobby/f/lb_f01.c (has its own VERSION_MH2 form) |
| 0x7948D0, 0x794980 | Lb_pl_chr_set, Lb_pl_chr_set0 | lb_f02 (part), lb_c06 |
| 0x794A10, 0x794C00 | lb_sw_set_sub, Lb_pl_chr_sub | lb_g01 (part 259) |
| 0x795090, 0x795140 | lb_pl_to_normal_clr, _clr2 | lb_tu_act (part 331) |
| 0x795430 | Lb_stick_dir_set | lb_tu_act (part 332) |
| 0x7957E0, 0x795830 | lb_pl_flag_clr, Lb_pl_flag_set | lb_tu_act (part 333) |
| 0x796300 | lb_target_angle | lb_fz05 |
| 0x797730 | lb_pl_horm_sub | lb_gi01 |
| 0x797890, 0x797BE0, 0x797E30 | lb_pl_mv001 (stand), mv031, mv044 | lb_j15, lb_j16, lb_j01 |
| 0x7981C0..0x79A480 | lb_pl_mv045, 046, 047, 053, 063, 077, 079, 084, 043, 042, 089, 090, 078, 092, 094, 041, 095, 099 | lb_j02, j12, j03, j04, j05, j11, j10, j13, j14 (whole or parts) |
| sub_main 0x3288F0 | com_motion_load | src/main/game/flow02.c (the PS2 form; the PC uses rt_village.c's host form, see section 8) |
| sub_main 0x36CD10 | the pad read Lb_pl_move calls | src/main/pad/pad_get |
| sub_main 0x3549F0 | load_pit | src/main/menu/pit01 |
| sub_main | old_pos_save, ItemCopy_Ud2Pl, eft01_set, add_prim, move_stage, move_item, move_eft, light_move, yure_move, player_mk | matched (c_files.txt) |

### Same shape (score 1.00 "shape") but not in c_files.txt: likely fine, check the offsets once

Lb_Pl_basic_flagset 0x795480, Lb_Pl_act_set 0x794DE0, lb_pl_turn_sub 0x7974F0, Lb_Em_pos_adj 0x795790,
lb_insert_target_list 0x796240, Lb_send_pl_warp 0x79F5C0. **[G]** that they carry: "shape" means the same instructions with
other constants, and the constants are where MH2's offsets differ.

### Need a VERSION_MH2 branch (differences read in this session)

| function | MH2 | G-form C | differences on MH2 |
|---|---|---|---|
| Lb_pl_move | 0x797040 | src/lobby/f/lb_i02.c | 10 players (G-form loops 8). Skip test is `cw+0x3989+i` != 0, then `be_flag && cw+0x152E+i` (G-form: `cw+0x2BFE+i`). The stage check is 0x795F50 (new, below). `pl+1` is set to 1 only when `cw+0x152E + pl->id` == 1. `game_w+0xD` = 1. Master: pad read 0x36CD10, then 0x7949D0 (= `if (pNet[0x39] == 0) lb_sw_set_sub(master)`). Lb_send_pl_pos(master) is called always (G-form has a condition) **[V]** |
| Lb_Pl_stg_ck -> 0x795F50 | 0x795F50 | (G: Lb_Pl_stg_ck) | 0 if `pl+0x680` != game_w stage; offline 1. The rest is online **[V]** |
| lb_pl_move_sub | 0x797180 (0.91) | lb_i02.c | not read line by line. Calls [S]: Lb_pl_timer_calc, lb_pl_normal / lb_pl_chat, lb_pl_turn_sub, lb_pl_horm_sub, 0x7956D0, 0x795720, Lb_pl_chr_sub, HitWallPlayer, GetGroundHitStatusAreaPl, 0x795F50, GetPlayerMaterialData, 0x7958B0, 0x7973B0, one pointer call. G-form uses raw MH1 PLW offsets (0x90B, 0x608, 0x60A, 0x601, 0x3F4, 0x6FF): each needs MH2's place |
| lb_pl_normal | 0x79BC90 (0.83) | lb_j*.c family | a switch on `pl+0x15` with more actions than G (about 20 new handlers 0x79A5C0..0x79BB90, 0x79D6C0). For Part 1 only actions 1 (mv001) and 31 (mv031) and the walk handler behind them matter; unknown action numbers should log and fall back to stand |
| Lb_set_player | 0x794480 (0.76) | several | MH2 form in section 7 (name to PLW+0x82C, 0x11 bytes; prim through get_prim2; the 0x44A190 table call). Write new |
| Lb_act_set, Lb_pl_to_normal, lb_to_normal, Lb_pl_timer_calc, Lb_stick_pow_get, Lb_Pl_adj_calc | 0x7960D0 (0.89), 0x795010 (0.93), 0x795170 (0.93), 0x794C90 (0.94), 0x7952C0 (0.97), 0x795520 (0.97) | lb_tu_act.c and others | not read. High scores: expect offset-only changes |
| Lb_shop_sw | 0x7A4410 (0.95) | lb_sh1a.c | reads x8E at lb_sys+0xF4E, sets it to 3 after a press; pad words 0x6AE0B4 + 0x22 * n and 0x6AE0C8 + 0x22 * n with mask 0x3C00 **[V]**. Check the G-form's lb_sys offset goes through LBSYS_OFS |
| Lb_npc_mv, Lb_npc_mk | 0x77E020 (0.92), 0x77E1F0 (0.78) | lb_village_nm.c | not read. NPC work is at EMW+0x438 on MH2 |
| Lbc_set_prim, Lbc_init_network_work | 0x7BCA00 (0.85), 0x7BC420 (0.61) | lbui / gonl | not read beyond the memset size (0x44) and the prim list |
| Lb_check_newCommer | 0x794170 (0.78) | lb_ab.c | only runs when `cw+0x3928` != 0: not needed offline in Part 1 ([G] that nothing sets it offline) |

### New host C (no G counterpart, or G's does not fit): section 7

Clear_lobby_ram 0x79EAA0, the village task's offline steps, 0x7C9010, Local_main 0x7B97B0, 0x7BB880, 0x7BA260, 0x7B9B10,
0x7B9F10, 0x7BA000, 0x7BA170, Lb_stage_load 0x7A67C0, 0x7A60E0, Lb_npc_set 0x7A6C30, Lb_move_common 0x7A4810, 0x7A47A0,
Lb_set_mini_data 0x775C00, Lb_set_mini_data_to_pl 0x775F30, Lb_set_player 0x794480, Lb_pl_move 0x797040.

### Must not run on MH2

`Local_main`, `vs_square_*`, `Lb_stage_load`, `Lb_npc_set`, `Lb_move_common`, `Lb_set_mini_data*` and `Clear_lobby_ram` as
linked today (src/lobby/f/lb_village_nm.c and friends, G / MH1 form), src/lobby/f/lb_guild_g.c, and rt_village.c's
`rt_village_enter` / `rt_village_tick` (they call the G-form Local_main and use G's User_data and select_w offsets).
The draft keeps them untouched and gives the MH2 functions their own names (`mv_` prefix), as src/pc/title_mh2.c does.

## 7. Draft C (written from the asm; not compiled)

File suggestion: src/pc/rt/rt_mh2_village.c, built only with VERSION_MH2. `LB(a)` reaches a lobby address inside the host's
lobby image. Every `standin()` call is a place where the PS2 does more. Calls marked `// [leaf]` are existing C to link
(section 6); their declarations are left loose on purpose.

```c
/* rt_mh2_village.c - MH2's offline village, Part 1 (docs/mh2/village_draft.md). Draft. */
#include "rt.h"
#include "rt_log.h"
#include "types.h"
#include "version.h"            /* PLW_STRIDE 0x970, EMW_STRIDE 0x9D0 */
#include <stdlib.h>
#include <string.h>

extern u8 rt_lb_mem[];
extern u8 player_work[], em_work[], game_w[], system_w[], User_data[], stage_work[];
#define LB(a)     (rt_lb_mem + ((a) - 0x6AF200u))
#define LBSYS     LB(0x8BDC10)                      /* lb_sys, 0xF68 */
#define X68       (*(s32 *)(LBSYS + 0x000))
#define LB_EVENT  (*(s32 *)(LBSYS + 0x004))
#define LB_HOLD   (*(s32 *)(LBSYS + 0x008))
#define LB_STEP   (*(s8 *)(LBSYS + 0xF29))
#define LB_SUB    (*(s8 *)(LBSYS + 0xF2A))
#define LB_X8E    (*(u8 *)(LBSYS + 0xF4E))
#define CW        LB(0x8EA910)                      /* the client work itself */
#define CW_SETUP  (*(s16 *)(CW + 0x3934))
#define NETW      LB(0x8BFAC0)                      /* network_work, 0x44 */
#define COMMER(i) (LB(0x8C0140) + 0x11C * (i))
#define GW_STAGE  (*(u16 *)(game_w + 0x14))
#define GW_MASTER (game_w[0x3C])
#define PL(i)     (player_work + PLW_STRIDE * (i))
#define PLM       PL(GW_MASTER)
#define P16(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define P32(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define PF(p, o)  (*(float *)((u8 *)(p) + (o)))

static void standin(const char *what) { rt_log_standin(what); }

/* leaves that exist (section 6) */
void all_reset(void), Q_camera_init(void), smell_init(void), Set_userdata(void *), Quest_init(void), load_pit(void);
void fade_set(int), font_set_stack_no(int), CameraInit(void), CameraMove(int), player_mk(void), yure_move(void);
void light_init(int), light_move(void), stage_fog_set(int), stage_set_set(int), set_viewproj(int);
void move_eft(void), move_item(void), move_stage(void), Pit_mv_lb(void), Info_control(void), ItemCopy_Ud2Pl(void *);
void old_pos_save(void *), eft01_set(void *, int), com_motion_load(int), Lb_pl_init(int);
void Lb_Pl_basic_flagset(void *, int, int, int), Lb_act_set(void *, int, int), Lb_pl_to_normal(void *, int, int, int);
void Lbc_set_prim(int, int, int, int), lb_pl_move_sub(void *), lb_sw_set_sub(int);
int Fade_busy_ck(void), Online_ck(void), ran_suu(int), Lb_shop_sw(int), Get_weapon_id(void *), Get_weapon_job2(int, int);
extern u8 Battle_type[];

/* ---- lobby 0x79EAA0, Clear_lobby_ram [V] */
static void mv_clear_lobby_ram(void)
{
    memset(LBSYS, 0, 0xF68);
    memset(LB(0x8BDC08), 0, 6);
    *(u16 *)LB(0x8BCD08) = 0;
    *(u8 **)LB(0x8EA908) = CW;                  /* cw */
    *(u8 **)LB(0x8BFAB8) = NETW;                /* pNet */
    *(u16 *)LB(0x8BCD10) = 0;
    memset(NETW, 0, 0x44);                      /* Lbc_init_network_work 0x7BC420: the memset only; it also stores
                                                   eight prim pointers and their draw functions (not drafted) */
    standin("mh2 village: Lbc_init_network_work prims");
    /* PS2: if the master's be_flag is set, Lb_set_mini_data(0x5CA920). Left out: online only reads it */
}

/* ---- lobby 0x7C9010: tick counter and play time [V] */
static void mv_play_time(void)
{
    u16 t = ++*(u16 *)(game_w + 0x20);
    if (game_w[0x25] >= 2)                      /* offline: a menu screen is up (0x7CA110) */
        return;
    if (t % 30 == 0) {
        u32 *sec = (u32 *)(User_data + 0x203C);
        if (++*sec >= 0x2255100u)
            *sec = 0x22550FFu;
    }
}

/* ---- lobby 0x775C00, Lb_set_mini_data(dst): 0xD8 bytes [V] (table in section 5) */
static int ud_progress(int n) { standin("mh2 village: 0x3BCBD0 (a User_data level)"); (void)n; return 0; }
static void mv_set_mini_data(u8 *dst)
{
    u8 b[0xD8], *pl = PLM, *ud = User_data;
    int k;
    memset(b, 0, sizeof b);
    P32(b, 4) = P32(pl, 0x580);
    b[0x0C] = ud[0x2C97] ? ud[0x27B6] : 0xFF;
    for (k = 0; k < 6; k++) {
        memcpy(b + 0x80 + 12 * k, pl + 0x312 + 12 * k, 12);
        b[0x81 + 12 * k] = (u8)k;
    }
    b[0x0A] = pl[0x11];
    b[0x02] = *(u8 *)rt_addr(0x5BFB98, 1);      /* bss byte: needs a host name, section 8 */
    b[0x08] = pl[0x86E];
    b[0xD6] = *(u8 *)rt_addr(0x5CA9F6, 1);
    b[0x0E] = ud[0x3695];
    P16(b, 0) = P16(ud, 0x2726);
    memcpy(b + 0x74, ud + 0x2090, 12);
    b[0x03] = (u8)Get_weapon_job2(ud[0x2091], P16(ud, 0x2092));
    b[0x09] = ud[3];
    b[0x0B] = ud[0x20D8];
    b[0x0D] = ud[0x2994];
    P16(b, 0x72) = P16(ud, 0x297C);
    b[0xC9] = (u8)ud_progress(4);
    b[0xD5] = (u8)ud_progress(5);
    b[0xCA] = ud[0x2C98] ? ud[0x2CAA] : 0xFF;
    b[0xCB] = LBSYS[0xF32];
    b[0xD7] = LBSYS[0xF65];
    b[0x0F] = ud[0x37F6];
    memcpy(b + 0xCC, LBSYS + 0xF33, 9);
    memcpy(b + 0x10, ud + 0x2123, 0x62);
    memcpy(dst, b, 0xD8);
}

/* ---- lobby 0x775F30, Lb_set_mini_data_to_pl(index, mini) [V] */
static void mv_mini_data_to_pl(int i, const u8 *mini)
{
    u8 b[0xD8], *pl = PL(i);
    int id, k;
    memcpy(b, mini, 0xD8);
    P32(pl, 0x580) = P32(b, 4);
    pl[0x11] = b[0x0A];
    pl[0x30E] = b[0x09];
    pl[0x82B] = b[0x0B];
    pl[0x86E] = b[0x08];
    id = Get_weapon_id(b + 0x74);
    P16(pl, 0x30C) = (u16)id;
    memcpy(pl + 0x35A, b + 0x74, 12);
    pl[2] = Battle_type[P16(pl, 0x30C)];
    /* PS2: pl[3] = tuto_message_num(pl[2]); pl[0x774] = 0x3B4F60(pl[2]); pl[0x8C7] = 0x3B4E40(pl + 0x35A) */
    standin("mh2 village: mini data to player, three weapon-type bytes (PLW+3, +0x774, +0x8C7)");
    pl[0x8BC] = b[0x0D];
    if (b[0x0C] == 0xFF)
        pl[0x8CB] = 0xFF;
    else
        standin("mh2 village: 0x3BCC80(pl, mini+0xC)");
    for (k = 0; k < 6; k++)
        memcpy(pl + 0x312 + 12 * k, b + 0x80 + 12 * k, 12);
}

/* ---- lobby 0x794480, Lb_set_player(index, member, name) [V] */
static void mv_set_player(int i, const u8 *name)
{
    u8 *pl = PL(i);
    pl[0] = 1;
    P16(pl, 0xC) = (u16)i;
    memcpy(pl + 0x82C, name, 0x11);
    PF(pl, 0xB8) = PF(pl, 0xBC) = PF(pl, 0xC0) = 1.0f;
    *(s16 *)(pl + 0x2C0) = 2;
    PF(pl, 0x6E4) = PF(pl, 0x160) = PF(pl, 0x1B0) = 1.0f;
    /* PS2: prim = get_prim2(); P16(pl, 0x530) = prim; pl[0x437] = 1; if (prim != -1) { p = 0x376EB0(prim);
     * P32(pl, 0x52C) = p; p[0x18] = index; p[0x14] = sub_main 0x36D5E0 (the name-plate draw) } */
    pl[0x437] = 1;
    *(s16 *)(pl + 0x530) = -1;
    standin("mh2 village: Lb_set_player name-plate prim");
    Lb_pl_to_normal(pl, 0, 0, 0);               /* [leaf] 0x795010 */
    pl[0x15] = 1;
    /* PS2: P32(pl, 0x3D0) = 0x44A190 and a call of that table's +0xC entry with pl. Which C function that entry is on
     * the PC was not looked up: the quest path's hunter set-up shows how the host fills PLW+0x3D0 on MH2 */
    standin("mh2 village: Lb_set_player class table 0x44A190 (+0xC called)");
}

/* the PS2's model load (0x794760 start, 0x794660(pl, 1) finish): the host draws the hunter itself */
static void mv_member_ready(int i)
{
    CW[0x3954 + i] = 0;
    CW[0x394A + i] = 1;
    CW[0x152E + i] = 1;
    PL(i)[1] = 1;
}

/* ---- lobby 0x7B9B10(mode): set-up part A, offline path [V] */
static void mv_setup_a(int mode)
{
    u8 *m;
    standin("mh2 village: main 0x1935B0 (load work reset)");
    memset(CW + 0x394A, 0, 10);
    CW[0x3949] = 0;
    all_reset();
    Q_camera_init();
    standin("mh2 village: 0x366950 (BGM work reset)");
    P16(LBSYS, 0xF54) = (u16)ran_suu(1);
    P16(LBSYS, 0xF56) = (u16)ran_suu(1);
    if (system_w[0x44] == 0) {
        smell_init();
        /* world clock start: section 9, hook C1. Then 0x7B98E0 ([S], 548 bytes, not read) and three 0x18-byte
         * records User_data+0x369A -> lobby 0x8BECA4 */
        standin("mh2 village: world clock start (0x18D9C0, 0x7D7990, 0x7D82E0) and 0x7B98E0");
        memset(LB(0x8BECA4), 0, 0x48);
        memcpy(LB(0x8BECA4), User_data + 0x369A, 0x48);
    }
    if (mode != 5) {
        memset(CW + 0xA16, 0, 0xB18);
        memset(COMMER(0), 0, 0xB18);
        memset(CW + 0x152E, 0, 10);
        memset(CW + 0x3989, 0, 10);
    }
    game_w[0x3E] = 1;
    /* PS2: name User_data+8 (0x11 bytes) -> 0x5CAA20; my_user_id (0x5CAA38) <- 8 bytes at lobby 0x846BD8 */
    Set_userdata(PLM);                          /* [leaf] sub_main 0x3B61D0 (0.93 to G's: check it first) */
    m = COMMER(GW_MASTER);
    memcpy(m + 8, User_data + 8, 0x10);
    memcpy(m, LB(0x846BD8), 8);
    mv_set_mini_data(m + 0x1C);
}

/* ---- lobby 0x7B9F10: set-up part B [V] for the order, [S] for what the callees load */
static void mv_setup_b(void)
{
    int i;
    system_w[0x35] = 1;
    /* PS2: 0x75F7C0(1): Gold_add(quest_price), quest_price = 0 (a held quest's fee comes back) */
    standin("mh2 village: 0x75F7C0 (quest fee paid back)");
    /* PS2 0x794330: if (!cw[0x3949]) { cw[0x3949] = 1; com_motion_load(User_data[0x36E8] ? 3 : 1); }
     * NPC model slots 0x33C8C0(0xB, 0, 2), (0xC, 0, 3); then 0x794760 for every hunter with cw[0x152E+i] == 0 */
    if (!CW[0x3949]) {
        CW[0x3949] = 1;
        com_motion_load(User_data[0x36E8] ? 3 : 1);
    }
    for (i = 0; i < 10; i++)
        if (PL(i)[0] && !CW[0x152E + i])
            mv_member_ready(i);
    load_pit();
    standin("mh2 village: 0x327DA0 (four model slots)");
    for (i = 0; i < 10; i++)
        eft01_set(PL(i), 1);
    system_w[0x35] = 0;
}

/* ---- lobby 0x7BA000: set-up part C [V] */
static void mv_setup_c(void)
{
    u8 *pl = PLM;
    Lb_Pl_basic_flagset(pl, 0, 0, 0);
    Lb_act_set(pl, 0, 1);
    LB_HOLD = 1;
    memset(CW + 0x1564, 0, 0x80);
    P16(CW, 0x1562) = 0;
    CW[0x396A] = 0;
    CW[0x3948] = 0;
    memset(CW + 0x3954, 0, 10);
    CW[0x3969] = 0;
    game_w[0xE] = 0;
    pl[0x844] = 0;
    LBSYS[0xF4B] = 0x14;
    LBSYS[0xF53] = 1;
    X68 = 0;
    LBSYS[0xF51] = 0;
    Lbc_set_prim(0, 0, 0, 0);
    Quest_init();
    standin("mh2 village: 0x33DA10 (menu, keyboard, chat reset)");
    memset(LBSYS + 0xF1F, 0, 8);                /* 0x79F590 */
}

/* ---- lobby 0x79EB50: area index of a stage (0 when not in the list) [V] */
static int mv_area_index(int stage)
{
    const u16 *t = (const u16 *)LB(0x80ACD0);
    int i;
    for (i = 0; i < 16; i++)
        if (t[i] == (u16)stage)
            return i;
    return 0;
}

/* ---- lobby 0x7A60E0(stage): put the hunter on the area [V] */
static int progress_ck(int n) { standin("mh2 village: 0x75E360 progress check (answers 1)"); (void)n; return 1; }
static void mv_pl_place(int stage)
{
    u8 *pl = PLM;
    const u8 *e = NULL;
    pl[0x844] = 0; pl[0x867] = 0; P32(pl, 0x7D0) = 0; pl[0x892] = 0; pl[0x739] = 0;
    memcpy(pl + 0xAC, pl + 0x688, 12);
    P16(pl, 0xE) = P16(pl, 0x538);
    P32(pl, 0xA4) = P16(pl, 0x538);
    if (LBSYS[0xF3C] == 0) {
        int add = 0;
        switch (stage & 0xFFFF) {
        case 0x57: e = LB(system_w[0x3F] == 1 ? 0x80DD30 : 0x80DD40); break;
        case 0x88: e = LB(0x80DCE0); break;
        case 0x87: e = LB(0x80DCD0); break;
        case 0x86: e = LB(0x80DCC0); break;
        case 0x83: e = LB(0x80DD20); break;
        case 0x84: e = LB(0x80DC70) + 0x10 * ((u16)ran_suu(1) % 5); break;
        case 0x89:
            if (!progress_ck(1)) {              /* first arrival: forced talk with NPC slot 0 */
                *(u8 **)(pl + 0x3B4) = em_work;
                LB_HOLD = 1;
                LBSYS[0xF5C] = 1;
                e = LB(0x80DD10);
            } else
                e = LB(system_w[0x3F] == 1 ? 0x80DCF0 : 0x80DD00);
            break;
        default: e = LB(0x7EBE10) + 0x10 * mv_area_index(stage); add = 0x4000; break;
        }
        memcpy(pl + 0xAC, e, 12);
        P16(pl, 0xE) = (u16)(P16(e, 0xC) + add);
        P32(pl, 0xA4) = P16(pl, 0xE);
    }
    if (!Online_ck() && progress_ck(1) == 1)
        P32(pl, 0x3B4) = 0;
    if (X68 != 0x22)
        Lb_pl_to_normal(pl, 0, 0, 0);
}

/* ---- sub_main 0x3786A0(stage): stage work reset [V]; the day / night and season bytes are hook C3 in section 9 */
void *Stage_data_get(int);
static void mv_stage_w_init(int stage)
{
    /* PS2 clears stage_work +4..+7, +0x10..+0x30, +0xF8..+0xFB, +0xFC..+0x119 (single stores), sets stage_work[0] = 1,
     * u16 +0x4E = stage, pointer +0x48 = Stage_data_get(stage). Offsets are MH2's stage_work (0x5EC460) */
    memset(stage_work + 4, 0, 4);
    memset(stage_work + 0x10, 0, 0x24);
    stage_work[0] = 1;
    P16(stage_work, 0x4E) = (u16)stage;
    *(void **)(stage_work + 0x48) = Stage_data_get(stage);
    memset(stage_work + 0xF8, 0, 8);
    stage_work[0x118] = stage_work[0x119] = 0;
    standin("mh2 village: stage_work+0xF8.. day/night, season, village level bytes");
}

/* ---- lobby 0x7A67C0, Lb_stage_load(stage, flag): returns 1 when only 0x56 <-> 0x57 changed [V] */
void st_model_load(int);                        /* rt_flow.c: the host's area load (viewer load_stage_models) */
static int mv_stage_load(int stage, int flag)
{
    u8 *pl = PLM;
    int same = (GW_STAGE == 0x57 && P16(pl, 0x684) == 0x56) || (GW_STAGE == 0x56 && P16(pl, 0x684) == 0x57);
    P16(pl, 0x680) = (u16)stage;
    if (!same) {
        if (system_w[0x44] == 0)
            standin("mh2 village: 0x7A6760 area talk file");
        if (!CW[0x394A + P16(pl, 0xC)])
            mv_member_ready(P16(pl, 0xC));      /* PS2: 0x794330 */
        if (!CW[0x3949]) {
            CW[0x3949] = 1;
            com_motion_load(stage == 0x56 || stage == 0x57 ? 3 : 1);
        }
        /* PS2: flCompact; then the four NPC model slots of this area: t = *(0x7FE3E0 + 4 * area index);
         * for slot 0..3: a == -2 -> 0x33C8C0(0xC, 0, slot); a != -1 -> 0x33C8C0(a, b, slot). Build step 7 */
        standin("mh2 village: NPC model slots (0x33C8C0)");
    }
    LB_HOLD = 0;
    mv_stage_w_init(stage);
    if (!same)
        stage_work[1] = 1;                      /* 0x7A6460(1) */
    set_viewproj(0);
    if (!same) {
        GW_STAGE = (u16)stage;                  /* 0x328760 stores it first */
        st_model_load(stage);                   /* PS2: sub_main 0x328760 */
        Lb_pl_init(flag);                       /* [leaf] matched for MH2 */
    }
    light_init(stage);
    system_w[0x2F] = 0xFF;
    stage_fog_set(stage);
    stage_set_set(stage);
    if (X68 != 0x22) {
        X68 = 0;
        pl[0x682] = 0;
    }
    standin("mh2 village: 0x7A6470 (set objects by event flags)");
    mv_pl_place(stage);
    GW_STAGE = (u16)stage;
    /* PS2: on 0x84, 0x86, 0x87, 0x88, 0xAD-0xAF (0x77AD50) it starts the model load of every hunter present */
    CameraInit();
    player_mk();
    CameraMove(0);
    return same;
}

/* ---- lobby 0x7A6C30, Lb_npc_set(stage) [V]. Build step 7; until then the village has no NPCs */
static void mv_npc_set(int stage)
{
    (void)stage;
    standin("mh2 village: Lb_npc_set (no NPCs yet)");
    memset(LB(0x8BDB00), 0, 0x1C);
    /* PS2: n = *(u8 *)(0x7FE270 + area index); for i < n: if (0x77C490(i, stage) == 1 && (e = pull_enemy_work())) {
     * e[0x1E] = 1; e[0x30F] = 0; P16(e, 0xC) = i; P16(e, 0x680) = game_w stage; 0x77DA10(e, 0, game_w stage); }
     * offline on 0xAD / 0xAE / 0xAF / 0x56: one more from area 0x89's list (the first record whose id passes
     * 0x6D4E90), with P16(e, 0xC) = its index there and 0x77DA10(e, 0, 0x89) */
}

/* ---- lobby 0x7BA170(mode) [V] */
static void mv_area_and_npcs(int mode)
{
    int flag = (mode == 0 || mode == 1 || mode == 5) ? 0 : 1;
    int stage = P16(PLM, 0x684);
    system_w[0x35] = 1;
    if (!(mv_stage_load(stage, flag) & 0xFF))
        mv_npc_set(P16(PLM, 0x684));
    system_w[0x35] = 0;
    CW[0x3968] = 1;
}

/* ---- lobby 0x7BA260(mode): the staged set-up. 2 = busy, 0 = ready, 3 = play an event. Mode 0 is the offline
 * village; the other modes are kept for the stage choice only [V] */
static int mv_setup(int mode)
{
    u8 *pl;
    CW[0x395E] = 0;
    switch (CW_SETUP) {
    case 0:
        CW_SETUP = 1;
        fade_set(10);
        if (mode == 0 || mode == 1) {
            int m;
            mv_setup_a(mode);
            m = GW_MASTER;
            mv_mini_data_to_pl(m, COMMER(m) + 0x1C);
            mv_set_player(m, COMMER(m) + 8);
            memcpy(CW + 0xA16 + 0x11C * m, COMMER(m), 0x11C);
            if (mode == 0)
                game_w[0x3E] = 1;
        } else if (mode == 5 || mode == 6) {
            int i;
            mv_setup_a(mode);
            for (i = 0; i < 10; i++)
                if (COMMER(i)[0]) {
                    mv_mini_data_to_pl(i, COMMER(i) + 0x1C);
                    mv_set_player(i, COMMER(i) + 8);
                }
        } else
            CW_SETUP = 2;
        return 2;
    case 1:
        mv_setup_b();
        CW_SETUP++;
        /* falls through, as the PS2 does */
    case 2:
        mv_setup_c();
        pl = PLM;
        switch (mode) {
        case 0: LBSYS[0xF3C] = 0; P16(pl, 0x684) = (s8)User_data[0x36E8] ? 0x57 : 0x89; break;
        case 1: case 2: LBSYS[0xF3C] = 0; P16(pl, 0x684) = 0x83; break;
        case 3:
            PF(pl, 0x688) = 5762.0f; PF(pl, 0x68C) = -30.0f; PF(pl, 0x690) = 10434.0f;
            P16(pl, 0x538) = 0; P16(pl, 0x684) = 0x83; LBSYS[0xF3C] = 1;
            break;
        case 4: LBSYS[0xF3C] = 0; P16(pl, 0x684) = 0x84; break;
        case 5: {
            u16 v = *(u16 *)rt_addr(0x5CA910, 2);
            LBSYS[0xF3C] = 0;
            P16(pl, 0x684) = ((s8)CW[0] != 0 || v == 0) ? 0x84 : v;
            break;
        }
        case 6: CW_SETUP = 3; return 2;
        default: LBSYS[0xF3C] = 0; P16(pl, 0x684) = 0x83; break;
        }
        if (mode == 0 || mode == 1 || mode == 5) {
            CW_SETUP++;                         /* -> 3 */
            LBSYS[0xF2B] = 0;
            mv_area_and_npcs(mode);
        } else if (mode == 2) {
            CW_SETUP = 4;
            mv_pl_place(P16(pl, 0x680));
            CameraInit();
        } else {
            CW_SETUP = 4;
            mv_area_and_npcs(mode);
        }
        stage_work[1] = 0;                      /* 0x7A6460(0) */
        return 2;
    case 3:
        /* PS2: if (0x7BB2C0()) return 2;  (sound packs, card, streams) */
        standin("mh2 village: init_se 0x7BB2C0 (answers done)");
        CameraMove(0);
        CW_SETUP = 0;
        CW[0x395E] = 1;
        standin("mh2 village: area BGM 0x7A6590");
        fade_set(15);
        stage_work[1] = 1;
        Lbc_set_prim(0, 0, 0, 0);
        if (!Online_ck()) {
            if (system_w[0x44] == 1)
                return 0;
            /* PS2: if (0x7BAB20() == 1) { ev = LB_EVENT; if (ev != 0 && ev != -1) { save PLW+0xAC to 0x8195A0[0];
             * PLW+0xAC = PLW+0x754 = 0x8195A0[ev] (12 bytes each) } system_w[0x1B] = 0; system_w[0x3F] = 0; return 3; } */
            standin("mh2 village: story event check 0x7BAB20 (answers no event)");
        }
        system_w[0x3F] = 0;
        return 0;
    case 4:                                     /* modes 2, 3, 4: not reached offline in Part 1 */
        LB_HOLD = 0;
        system_w[0x1B] = 1;
        CW_SETUP = 0;
        CW[0x395E] = 1;
        CameraMove(0);
        fade_set(15);
        stage_work[1] = 1;
        Lbc_set_prim(0, 0, 0, 0);
        system_w[0x3F] = 0;
        return 0;
    }
    return 2;
}

/* ---- lobby 0x7BB880: step 0 [V] */
static void mv_step0(void)
{
    int r;
    if (!Online_ck())
        NETW[0x3D] = 1;
    switch (LB_SUB) {
    case 0: fade_set(10); LB_SUB++; break;
    case 1: if ((Fade_busy_ck() & 0xFF) != 1) LB_SUB++; break;
    case 2: if ((Fade_busy_ck() & 0xFF) != 1) LB_SUB++; break;       /* online: sub = 0, step++ */
    case 3:
        r = mv_setup(0);
        if (r == 0) { LB_SUB = 0; LB_X8E = 6; LB_STEP = 2; }
        else if (r == 3) { LB_SUB = 0; LB_X8E = 6; LB_STEP = 4; LB_HOLD = 1; X68 = 0x22; }
        break;
    }
}

/* ---- lobby 0x797040, Lb_pl_move [V] */
static int mv_pl_stage_ck(u8 *pl) { return P16(pl, 0x680) == GW_STAGE; }      /* 0x795F50, offline */
void rt_pad_read(void);
static void mv_pl_move(void)
{
    int i;
    for (i = 0; i < 10; i++) {
        u8 *pl = PL(i);
        if ((s8)CW[0x3989 + i])
            continue;
        if (!pl[0] || !(s8)CW[0x152E + i]) {
            pl[1] = 0;
            continue;
        }
        if (!mv_pl_stage_ck(pl))
            pl[1] = 0;
        else if ((s8)CW[0x152E + P16(pl, 0xC)] == 1)
            pl[1] = 1;
        if (!pl[1])
            continue;
        game_w[0xD] = 1;
        if (P16(pl, 0xC) == GW_MASTER) {
            rt_pad_read();                      /* PS2: sub_main 0x36CD10 (viewer.c already does this for G's swset) */
            if (NETW[0x39] == 0)
                lb_sw_set_sub(GW_MASTER);       /* [leaf] matched for MH2 */
        }
        lb_pl_move_sub(pl);                     /* [leaf] needs its MH2 branch first (section 6) */
    }
    /* PS2: Lb_send_pl_pos(master): online */
}

/* ---- lobby 0x7A4810, Lb_move_common: step 2 [V] for the order */
static void mv_move_common(void)
{
    int i;
    if ((s8)LBSYS[0xF3D]) LBSYS[0xF3D]--;       /* 0x7A47A0 */
    if (LBSYS[0xF4B]) LBSYS[0xF4B]--;
    if (LBSYS[0xF4D]) LBSYS[0xF4D]--;
    /* 0x367150: BGM / time-of-day server, hook C4 */
    *(u16 *)LB(0x8BDBBC) = P16(CW, 0x3932);
    /* if (cw+0x3928) Lb_check_newCommer();  0x77F800 (NPCs come and go with progress): build step 7 */
    memset(CW + 0x1E, 0, 8);
    game_w[0x3E] = 0;
    for (i = 0; i < 10; i++)
        if ((s8)COMMER(i)[0] && P16(PL(i), 0x680)) {
            game_w[0x3E]++;
            if (!(s8)CW[0x1E] || memcmp(CW + 0x1E, COMMER(i), 8) < 0)
                memcpy(CW + 0x1E, COMMER(i), 8);
        }
    if (P32(LBSYS, 0xF40) && --P32(LBSYS, 0xF40) == 0 && P32(LBSYS, 0xC))
        standin("mh2 village: delayed NPC sound (main 0x195170)");
    ItemCopy_Ud2Pl(PLM);
    Info_control();
    mv_pl_move();
    *LB(0x8BDB11) = 0;
    for (i = 0; i < 20; i++) {
        u8 *e = em_work + EMW_STRIDE * i;
        if (!e[0])
            continue;
        old_pos_save(e);
        /* e[0x1E] == 0: if (!enemy_mv(e)) { enemy_mk(e); em_ride_sub(e); }
         * else:         if (!Lb_npc_mv(e)) Lb_npc_mk(e);          both with build step 7 */
    }
    player_mk();
    yure_move();
    /* 0x796880 (talk target) and lb_check_status 0x7A4FD0: not in Part 1; x68 stays 0 */
    CameraMove(0);
    light_move();
    move_eft();
    move_item();
    move_stage();
    if (X68 != 0xE)
        Pit_mv_lb();
    /* 0x78EFF0: three HUD prims (add_prim2). Name plates: for each active hunter that passes 0x793C40, its prim
     * (PLW+0x52C) gets the position at +8 / +0xC / +0x10 and add_prim(ot1, prim, 0x20, 0). 0x7D8C30: hook C5 */
}

/* ---- lobby 0x7B97B0, Local_main [V] */
static void (*const mv_steps[5])(void) = { mv_step0, NULL /* 0x7BBA30 */, mv_move_common, NULL /* 0x7BBD50 */, NULL /* 0x7BBF70 */ };
static int mv_local_main(void)
{
    mv_play_time();
    /* 0x7BCB60 -> 0x7D8010: world clock tick, hook C2 */
    NETW[0x39] = 0;
    NETW[0x3D] = 0;
    font_set_stack_no(6);
    if (LB_X8E)
        LB_X8E--;
    P16(CW, 0x3932) = (u16)Lb_shop_sw(0);
    if (LB_STEP >= 0 && LB_STEP < 5 && mv_steps[LB_STEP])
        mv_steps[LB_STEP]();
    else
        standin("mh2 village: Local_main step 1 / 3 / 4 not written");
    /* if (NETW[0x3D] == 0) lbc_text_lobby_trans();   0x7B2FE0: one add_prim2 */
    if (X68 == 0x21) {
        game_w[0x41] = 0;
        /* Pit_reset (sub_main 0x33DEA0) */
        Lbc_set_prim(0, 0, 0, 0);
        return 1;
    }
    if (X68 == 0x25) {
        Lbc_set_prim(0, 0, 0, 0);
        return -1;
    }
    return 0;
}

/* ---- the village task's offline steps (lobby 0x7C90C0 steps 0-2, 0x7C9C50), as enter / tick for viewer.c */
void rt_world_reset(void), rt_lb_reload(void), game_init(void), rt_font_tick_begin(void), rt_prims_reset(void), rt_game_move(void);
static int mv_active, mv_ticks;
int rt_mh2_village_active(void) { return mv_active; }

void rt_mh2_village_enter(void)
{
    static int visits;
    int from_quest = game_w[0] == 6;
    rt_world_reset();
    if (visits++)
        rt_lb_reload();                         /* Load_overlay(4) */
    system_w[0xE5] = 1;
    standin("mh2 village: first-visit movie (task step 4) skipped");
    mv_clear_lobby_ram();
    /* 0x36B600 (select_w cleared, slot byte kept), main 0x194690, Load_overlay(10) = lbguild: not in Part 1 */
    fade_set(2);
    /* PS2: game_init() here in both branches. It clears game_w (shape 1.00 to G's): on the PC keep the master
     * and stage the host needs, or call it and set them again; check against the quest path's use first */
    if (from_quest) {
        standin("mh2 village: 0x36B130 (ten memsets after a quest)");
        game_w[0x41] = 1;
    } else {
        system_w[0x3F] = 0;
        game_w[0x41] = 1;
        game_w[0x3D] = 1;
        *(u8 *)(game_w + 0x26E) = 0;
        /* task step 1: 0x7BC680, 0x7CF5A0(0), all_reset */
    }
    LB_STEP = 0;                                /* (Clear_lobby_ram zeroed them already) */
    LB_SUB = 0;
    mv_active = 1;
    mv_ticks = 0;
}

/* One tick. Returns the accepted quest number, -1 for "quit", else 0. */
int rt_mh2_village_tick(void)
{
    int r;
    mv_ticks++;
    rt_font_tick_begin();
    rt_prims_reset();
    rt_game_move();
    if (game_w[0x25] == 4)
        game_w[0x25] = 0;
    if (game_w[0x25] >= 2) {                    /* a menu screen: 0x7C9C50's other branch */
        if (LB_X8E)
            LB_X8E--;
        P16(CW, 0x3932) = (u16)Lb_shop_sw(0);
        Pit_mv_lb();
        return 0;
    }
    r = mv_local_main();
    if (r == 1) {
        system_w[0x3F] = 1;
        *(s16 *)(system_w + 0x40) = 0;
        mv_active = 0;
        return *(u16 *)rt_addr(0x6ADB48, 2);    /* the quest number main 0x18DED0 stored (village.md) */
    }
    if (r == -1) {
        mv_active = 0;
        return -1;
    }
    return 0;
}
```

Notes on the draft:

- The memset ranges in `mv_stage_w_init` are a simplification of single stores read at 0x3786A0: the PS2 clears stage_work
  +4..+7, +0x10..+0x30 (nine words), +0xF8..+0xFB, +0xFC..+0xFF, +0xFE (u16), +0x118, +0x119 and sets +0, +0x48, +0x4E **[V]**.
  Check the exact set against the asm when writing the real function; do not clear +0x34..+0x47 (the model pointers the host
  filled).
- `rt_addr(0x5BFB98, 1)` and friends stand for sub_main bss bytes with no host name yet (section 8).
- `mv_setup` case 1 falls into case 2 on the same tick, as the PS2 does **[V]**.
- Lb_stage_load is called with flag 0 in mode 0, so Lb_pl_init does not allocate a second prim **[V]**.
- The real game_init call is left as a comment on purpose: on the PS2 it runs before the set-up and its effect on the
  host's own game_w fields was not checked.

## 8. What the host (src/pc/rt, viewer.c) must provide

1. **viewer.c `village_step`, VERSION_MH2:** replace the "not ported" block with enter / tick calls to the two functions
   above, and feed the result to the existing `quest_from_village()` / `village_quit()`. `RT_VILLAGE_START=1` with
   `--quest N` already reaches `village_step` on MH2 (the env test sits after the `mh2_boot` label) **[V]** (read of viewer.c).
2. **`rt_village_active()`** must also be true while the MH2 village runs (viewer.c uses it to pick the camera, the pad
   read and the draw paths): make it `active || rt_mh2_village_active()` under VERSION_MH2.
3. **Names** (section 3's pc_names lines): `cw` as a lobby alias; lb_sys and lbCommer at MH2's sizes.
4. **com_motion_load** (rt_village.c host form): allow n = 3 and read MH2's table (0x41ED80). Today it refuses n > 2 and
   reads `RTVA(0x2EBC70)`; whether RTVA lands on 0x41ED80 for MH2 was not checked.
5. **rt_village_leave** equivalent for MH2: `game_w+0x41` = 0, release NPC motions, com_motion_load(0).
6. **Stage load:** `st_model_load(stage)` (rt_flow.c -> viewer `load_stage_models`) for stages 0x89 and 0x57. The viewer's
   MH2 table switch covers the four per-stage tables; village areas were never loaded, so a missing file shows here first.
   Stages 131 and 132 (0x83, 0x84) have day / night files the viewer does not handle (its own comment).
7. **The hunter:** the quest path already builds an MH2 hunter (PLW 0x970, model, motions). The village needs the same host
   hunter with the village's common motions (set 1). viewer.c line 1783 has the note on G's lbcom motion layout; MH2's was
   not checked.
8. **sub_main bss bytes without names:** 0x5BFB98, 0x5CA9F6, 0x5CA910 (u16), 0x5CAA20 (name, 0x11), 0x6ADB48 (u16 quest
   number). `rt_addr` may not return writable bss for them: give them names in pc_names.txt or zeroed host storage.
9. **Stand-in log:** every `standin()` above through rt_log_standin, so a run lists what is still missing.
10. **Trace aid** like RT_VILLAGE_TRACE: every 30 ticks print lb_sys step / sub, `cw+0x3934`, PLW+0x680 / +0x684,
    `game_w+0x14`, the hunter's position and act (PLW+0x14 / +0x15), and `cw+0x152E[master]`.
11. **Test aids to carry over from rt_village.c with MH2's offsets:** RT_NAME (User_data+8), RT_LB_WARP (PLW+0xAC / +0xB4).
    RT_MONEY must write User_data+0x60 on MH2 ([D]: village.md), not +0x20.

## 9. Where day / night and the seasons hook in (detail left out)

| hook | where | what happens there |
|---|---|---|
| C1 | set-up part A, 0x7B9B10, offline and `system_w+0x44` == 0 | season bit: main 0x18D9C0(User_data+0x2728); clock words 0x8BF0A8..0x8BF0D8 from User_data+0x2728 / +0x2729 / +0x272C and the constants 3 and 0x960; 0x7D7990(time); 0x7D82E0 only when `system_w+0x3F` is set [V] |
| C2 | Local_main, every tick | 0x7BCB60 -> 0x7D8010 (the clock tick) [V] call |
| C3 | Lb_stage_load -> sub_main 0x3786A0 | `stage_work+0xF8` = day (0) or night (0xFF) from 0x7BCBA0 when in the lobby; on stage 0x83 `stage_work+0xF9` = season from 0x7D8460 (2 outside the lobby); on 0x89 `stage_work+0xF9..0xFB` = 0x3BCBD0(1..3); on 0xAD-0xAF `+0xF9` = 0x7A85E0() [V] |
| C4 | Lb_move_common -> sub_main 0x367150; set-up -> 0x7A6590 | BGM by season and time of day (they call 0x7D8460, 0x7BCBC0, 0x367B10, 0x367C10, 0x386D30) [S] |
| C5 | Lb_move_common, last call: 0x7D8C30 | a screen-side routine in the clock's code range (0x7D84E0..0x7DB300 helpers) [S]; **[G]** the day-change / season display |
| C6 | NPC placement 0x77C500 and 0x77DA10 (0x75D790) | NPCs depend on time and progress [S] |

For Part 1 all six are stand-ins: daytime, the saved season, no clock tick. `stage_work+0xF8` = 0 (day) is what the stand-in
in `mv_stage_w_init` leaves.

## 10. Build order, with what a hidden screenshot should show

Every run hidden and muted, with an empty /dev/input, as for G (tools/gvil.sh is the model:
`RT_VILLAGE_START=1 RT_NAME=TEST RT_STEP=1 ... --quest 1014 --play --input ... --shot ... --mute`).

| step | build | check (log) | hidden shot |
|---|---|---|---|
| 1 | Names (section 3), the new file with `mv_clear_lobby_ram`, enter, an empty tick; viewer hook | "village enter", lb_sys step 0, `cw` and `pNet` words point into the lobby image; stand-in lines listed; no crash for 300 ticks | black (as today) |
| 2 | Local_main, step 0, `mv_setup` case 0 (part A, mini data, Lb_set_player) | `cw+0x3934` goes 0 -> 1; lbCommer[master] has the id and the name TEST; PLW+0x82C holds TEST; the fade runs | black, fading |
| 3 | Cases 1 and 2 without the area load: parts B and C, the stage choice | PLW+0x684 = 0x89 (or 0x57 with User_data+0x36E8 set by a test aid); common motion set 1 loaded | black |
| 4 | Lb_stage_load + `mv_pl_place` + case 3 | `st_model_load(137)` logged; `game_w+0x14` = 0x89; hunter at (11090, 2, 9810); step becomes 2; `cw+0x395E` = 1 | **the village area drawn in daylight, the hunter standing on it, the game camera behind the hunter** |
| 5 | Step 2 with `mv_pl_move` commented out (everything else) | 600 ticks, no crash; game_w+0x3E = 1 each tick | the same picture, HUD (pit) drawn if Pit_mv_lb is on |
| 6 | `mv_pl_move` + `lb_pl_move_sub` with its MH2 branch | `--input "idle*30,up*120"`: PLW+0xAC changes, act goes to the walk action and back to stand | **the hunter some metres further on, mid-walk in a shot at tick ~100, standing again at the end** |
| 7 | (optional, still Part 1) NPCs: `mv_npc_set` with 0x77DA10, the model slots, Lb_npc_mv / Lb_npc_mk | a trace line per NPC: slot, id (EMW+0x438), model slot, position | villagers standing at their spots |
| 8 | Area 0x57 through the test aid; then RT_VILLAGE_START from a finished quest (`system_w+0x3F` = 1) | start positions (10988, 0, 14355) and (10250, 40, 12520) | the second village; the hunter at the other start spot |

Stop rule: if step 4's picture is wrong (no stage, hunter under the floor), fix it before step 5. The per-stage tables for
0x89 / 0x57 (ground, wall, light, fog, camera file) are the first suspects, because no run has loaded these stages yet.

## 11. Not verified, and guesses to settle

- **Overlay 10 = lbguild.bin** (by size only).
- **What 0x89, 0x57, 0x56 and the others are** (village, second village, house ...).
- **The area file of 0x7A6760 is talk data** (by its readers' place in the code).
- **Counts of the three NPC model tables** (20, from spacing).
- **Common motion sets 1 / 2 / 3 = off / on / coco.**
- `lb_pl_move_sub` 0x797180, `lb_pl_normal` 0x79BC90, Lb_act_set, Lb_pl_to_normal, Lb_npc_mv / mk, Lbc_set_prim,
  Set_userdata, CameraInit / CameraMove in the lobby, light_init: **not read**. Section 6 says what is known of each.
- The table at sub_main 0x44A190 that Lb_set_player hangs on PLW+0x3D0, and which entry +0xC is.
- `game_init` on the host for MH2 (what it clears that the host set).
- 0x77C500 (NPC presence), 0x7B98E0, 0x33DA10, 0x327DA0, 0x36BC70, 0x36BE30 / 0x36BE50: skimmed only.
- Whether `RTVA()` gives MH2's `common_motion_data`, and whether gen_rt_tables accepts the pc_data lines as written.
- Steps 1, 3 and 4 of the step table (area changes, events): [D], for the next round, with lb_basic_master 0x79C540.
