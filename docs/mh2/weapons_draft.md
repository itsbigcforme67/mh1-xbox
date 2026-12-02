# MH Dos weapons, second pass (draft, 2 Dec 2026)

Follow-up to docs/mh2/weapons.md (4 Nov). Read-only: nothing compiled or run. MH2 = JP 1.04.

**Marks.** **[V]** = I read it in our asm or in the rebuilt data this pass. **[G]** = guess, reason given.
"weapons.md" = taken from the 4 Nov note and not re-read. Addresses are MH2 (game overlay unless "sub_main" / "main").
PLW offsets are MH2's (PLW is 0x970). Names of unnamed functions (`pl_attack_w04`, ...) are mine, not the game's.

Tools (stdlib, read-only) in scratchpad/weapons/: `fn.py` (one function from asm/mh2), `disp.py` (decode a jump-table
switch), `sig.py` / `cmp.py` (calls and constants of one function by objdump on build/mhg and build/mh2 ELFs, and the
G-vs-MH2 difference), `peek.py` (data from build/mh2/*.bin). The scratchpad can vanish; the scripts are short.

---

## 1. The four new kinds: settled

Result: **7 = Long Sword, 8 = Hunting Horn, 9 = Gunlance, 10 = Bow.** Each has at least two independent [V] facts.
What stays a guess is only the English name we give them (the code has no name strings for kinds).

### 1.1 How a weapon gets its kind [V]

- `Get_weapon_id` (sub_main 0x3B4DA0) returns the **first u16** of the weapon's row: Ken_data (0x44CCA0, 0x18-byte
  rows, melee, equipment type 6) or Gun_data (0x44FA30, 0x18-byte rows, type 7). That u16 is the **weapon model id**.
- kind = `Battle_type[model id]` (sub_main 0x45DF80, one byte per model id). Seen in init_pl_work (sub_main 0x3285B8),
  in the save-to-player copy (sub_main 0x3B6088) and in 0x3353C0. The model id is kept at **PLW 0x30C (u16)**.
- Right after, the same three places fill three more bytes:
  - **PLW 0x003** = byte 0 of a 2-byte-per-kind table at sub_main **0x44A1E0** (helper 0x3B4F40; symbol view calls it
    `tuto_message_num`, a wrong vote).
  - **PLW 0x774** = byte 1 of the same table (helper 0x3B4F60).
  - **PLW 0x8C7** = byte **+0x13 of the Ken_data row** (helper 0x3B4E40; 0 for type 7).
- Table sizes [V]: Ken_data 486 rows (0x44CCA0-0x44FA30, exact). Gun_data 128 rows (to Armor_Head_Data 0x450630).
  Battle_type is used for model ids 0-336 (337 entries; the area up to Shell_data 0x45E0E0 is 0x160 bytes).

### 1.2 Evidence table

| fact | 7 | 8 | 9 | 10 |
|---|---|---|---|---|
| **Base class**, table 0x44A1E0 byte 0 -> PLW 0x003 [V]. Old kinds: 0->0, 1->1, 2->2, 3->3, 4->4, 5->1, 6->4 (Dual Swords sit under Sword and Shield, the two bowguns share 1) | **0** (Great Sword family) | **2** (Hammer family) | **3** (Lance family) | **1** (bowgun family) |
| **Source order** of the `switch (kind)` in pl_attack (0x71B830) and in basic_atack_ck (0x70F3D0): case bodies sit in the order 0, **7**, 1/5, **10**, 2, **8**, 3, **9**, 4, 6 [V]. Each new kind was written right after its parent | after 0 | after 2 | after 3 | after 1/5 |
| **Which table the weapons are in** [V] | Ken_data, 48 rows (first ids 0, 5, 10, 11, 12) | Ken_data, 23 rows (first id 294) | Ken_data, 23 rows (first id 110) | **Gun_data**, 30 rows (first row 78): a ranged weapon that is not kind 1 / 5 |
| **Cut % / blunt %** per kind, table sub_main 0x45EE00 -> PLW 0x8A2 / 0x8A3 (setter 0x3B5BA0) [V]. Old: GS 100/0, Hammer 0/100, Lance 100/72, SnS 120/0, DS 100/0, guns 100/100 | 100 / 0: pure cutting | **0 / 100: pure blunt** | 95 / 0: cutting, no blunt part (the Lance has one) | 100 / 100, as the bowguns |
| **Row byte +0x13** (-> PLW 0x8C7) [V]: 0 on every row of kinds 0, 2, 3, 4, 6, 7 | 0 | 0-10 (11 values) | 0-8 (9 values) | - |
| **Kind-only code** [V] | gauge 0-100 at PLW 0x776: test helper sub_main 0x3B5B60 returns 0 unless kind == 7; called 8 times, all inside the kind-7 block (0x6BA9BC, 0x6BAF4C, 0x6BAFAC, 0x6BB00C, 0x6BB04C, 0x6BB08C, 0x6BB0CC, 0x6BB1A0). The R1 hook 0x6BB190 picks attack 0x1E when gauge >= 15, else 0x1F | 0x6BD6C0 builds a message from a note-symbol prefix plus one entry of a table of **status-effect names** (speed up, attack up, ... at sub_main 0x447E60) and shows it (master player only). 0x6BE9C0 clears a 9-byte queue at PLW 0x8BD-0x8C5 every frame it is called from pl_move_sub. 0x8C7 picks the set (0x6BE960, 0x6BEBF8) | 0x6BEF90 fires one of three shells by **0x8C7 % 3** (game 0x6EB4C0); 0x6BF010 then takes sharpness: -3 / -3 / -4 by the same % 3. 0x6BEC30 allows it only when the sharpness level (PLW 0x7DF) is not 0. 0x6BF800 is one big blast: sharpness -10, shell 0x6EB4C0(pl, 4), quake and rumble. A weapon that shoots and pays in sharpness | 0x6C0F90 shoots: spends one item from the pouch slot in PLW 0x775 (`Pl_item_stack(pl, id, -1)`), picks the next with Pl_shell_set / Shell_type_set when it runs out. 0x6C0B00 turns a hold timer (PLW 0x7D4) into a charge level 0-3 (30 ticks per level; cap 2, or 3 with skill 0xB8). Its Gun_data rows have small masks at +0x14 (5 low bits) where bowguns have wide ammo masks |
| from hits.md (4 Nov, not re-read) | hits fill the gauge (sub_main 0x3B5A90) | - | can guard (0/3/4/9) | never loses sharpness, skips slash_adj_tbl |

Plain reading of 0x8C7: for kind 8 it is the horn's note set (11 sets) [G], for kind 9 the shell type and level, 3 types
x 3 levels [G: the code only uses `% 3` in the two places read].

Battle_type holds only values 0-10 in its 337 entries, and the 15 bytes after them (up to Shell_data) are 0 [V].
`Get_weapon_job2` (sub_main 0x3B4E90) reads a different byte table (base 0x44BF3B + id) for ids of 0x385 and up;
not looked at.

Not settled here: which bowgun is 1 and which is 5 (kind 5 has 60 Gun_data rows from row 0, kind 1 has 38 from row 13 [V]).

---

## 2. pl_attack in MH2

### 2.1 The shared layer [V]

`pl_attack` = game **0x71B830**, size 0x104. It clears PLW 0x310 (G's work350). If flag15 == **0x63** it calls
`pl_at020(pl, 0)` (carried G code, 0x71B790). Otherwise `switch (kind)`, bound 11, through **jtbl 0x8ECB60**
(11 words) to one dispatcher per kind. Each dispatcher is `switch (pl->flag15)` through its own table, ids from 0.

| kind | dispatcher | size | jump table | ids | functions called (args) |
|---|---|---|---|---|---|
| 0 Great Sword | 0x6B1290 | 0x204 | 0x8DCC10 | 29 (0-0x1C) | see 2.2 |
| 1, 5 bowguns | 0x6B2390 | 0xE4 | 0x8DCC90 | 9 (0-8) | |
| 2 Hammer | 0x6B3ED0 | 0x174 | 0x8DCCE0 | 20 (0-0x13) | |
| 3 Lance | 0x6B5340 | 0x144 | 0x8DCD30 | 17 (0-0x10) | |
| 4 Sword and Shield | 0x6B6460 | 0x104 | 0x8DCD80 | 13 (0-0xC) | |
| 6 Dual Swords | 0x6B7F20 | 0x184 | 0x8DCDE0 | 21 (0-0x14) | |
| 7 Long Sword | 0x6BA6B0 | 0x264 | 0x8DCEC0 | 32 (0-0x1F) | |
| 8 Hunting Horn | 0x6BCAF0 | 0x2FC | 0x8DCF80 | 40 (0-0x27) | |
| 9 Gunlance | 0x6C0190 | 0x1F4 | 0x8DD0F0 | 28 (0-0x1B) | |
| 10 Bow | 0x6C22B0 | 0x184 | 0x8DD180 | 21 (0-0x14) | |

All table entries are 4-byte code pointers. They become C `switch` statements, so **no pc_data.txt line is needed
for any of them**. The other per-kind jump tables, same remark [V]:

| shared function | address | table | entries | targets by kind 0..10 |
|---|---|---|---|---|
| basic_atack_ck (MH2 takes `(pl, arg)`; only kind 10 gets arg) | 0x70F3D0 (0x13C) | 0x8EC780 | 11 | 6B1520, 6B2480, 6B4050, 6B5490, 6B6570, 6B2480, 6B81F0, 6BA920, 6BCDF0, 6C0390, 6C2440(pl, arg) |
| draw attack inside basic_com_ck (0x711030) | at 0x71198C | 0x8EC7B0 | 11 | 6B1A20, 6B2680, 6B4590, 6B5700, 6B67B0, 6B2680, 6B8470, 6BB180, 6BD510, 6C0910, 6C2810 |
| job_special_com_ck (R1), first switch | 0x70E950 (0x2F0) | **0x8EC6F0** | 11 | 0, 3, 4, 9: Pl_act_set2(pl, 2, ...); 1, 5: nothing; 2: 6B45B0; 6: 6B8490(pl, 0); 7: 6BB190; 8: 6BD520(pl, 1); 10: 6C2870. Each after eft12_set(pl, 4) |
| job_special_com_ck, second switch | same | **0x8EC6C0** | 10 (kinds 0-9) | 0, 3, 4, 9: Pl_act_set2; 2: 6B45B0; 6: 6B8490(pl, 0); 8: 6BD520(pl, 0); 1, 5, 7: nothing |

(This fills the two addresses weapons.md left open.)

### 2.2 Action numbers per kind [V] (decoded from each jump table)

`f(a)` = function called with second argument a; `f(a, b)` where a third argument is passed.

- **0 Great Sword**: 0 pl_at000(0); 1 pl_at001(0); 2 6AFBE0(0); 3 pl_at006; 4 pl_at014; 5-8 pl_at000(1-4);
  9-C pl_at001(1-4); D-12 6AFBE0(1-6); 13-19 6B06E0(0-6); 1A-1C 6B0BD0(0-2).
- **1 / 5 bowguns**: 0 6B1C20(1, 0); 1 pl_at009; 2 pl_at012; 3 pl_at061; 4 6B1C20(0, 0); 5 6B1C20(2, 0);
  6 6B20B0(0); 7 6B20B0(1); 8 6B1C20(1, 1). (6B1C20 takes two arguments; weapons.md had one.)
- **2 Hammer**: 0 pl_at022; 1 pl_at023(0); 2 pl_at078; 3 pl_at024(0); 4 pl_at026; 5 pl_at028; 6 pl_at029(0);
  7 pl_at030; 8 pl_at032; 9 pl_at077(0); A pl_at031; B pl_at023(1); C-E pl_at024(1-3); F-12 pl_at029(1-4);
  13 pl_at077(1).
- **3 Lance**: 0 pl_at036(0); 1 pl_at045(0); 2 pl_at040; 3 pl_at034(0); 4 pl_at035(0); 5 pl_at037(0); 6 pl_at074;
  7 6B5210; 8-B pl_at036(1-4); C, D pl_at045(1, 2); E pl_at034(1); F pl_at035(1); 10 pl_at037(1).
- **4 Sword and Shield**: 0 pl_at048(0); 1 pl_at049(0); 2 pl_at051; 3 pl_at052; 4 6B6050(0); 5 6B6330;
  6-8 pl_at048(1-3); 9, A pl_at049(1, 2); B 6B6050(1); C 6B6050(2).
- **6 Dual Swords**: 0 6B68B0(0); 1 6B6E30(0); 2 6B6F90(0); 3 6B7240(0); 4 6B7470(0); 5 6B75F0(0); 6 6B7AD0;
  7 6B7D60; 8 6B7DF0; 9-B 6B68B0(1-3); C-E 6B6E30(1-3); F, 10 6B6F90(1, 2); 11 6B7240(1); 12, 13 6B7470(1, 2);
  14 6B75F0(1).
- **7 Long Sword**: 0 6B85B0(0, 0); 1 6B8A70(0); 2 6B8D10(0); 3 6B90C0; 4 6B91F0; 5, 6 6B8D10(1, 2); 7 6B93B0(0);
  8 6B9860; 9 6B9A70(0); A 6B9D30; B 6B85B0(1, 0); C 6B85B0(0, 1); D 6B85B0(1, 1); E 6B9EF0(0); F 6BA170(0);
  10 6BA510; 11 6B85B0(2, 0); 12 6B93B0(1); 13 6B85B0(3, 0); 14 6B9EF0(1); 15, 16 6B8D10(3, 4); 17 6BA170(1);
  18 6B8A70(1); 19, 1A 6B8D10(5, 6); 1B 6B9A70(1); 1C-1F 6B93B0(2-5).
- **8 Hunting Horn**: 0-3 6BB4B0(0-3, 0); 4-7 6BB4B0(0-3, 1); 8 nothing; 9 6BB9D0(0); A 6BBCD0; B 6BBE70;
  C 6BBFF0(0); D 6BB9D0(1); E 6BC350(0); F-12 6BC480(0-3); 13 6BC7F0(0); 14 6BC9B0; 15 6BB9D0(2);
  16 6BB4B0(3, 2); 17 6BC480(4); 18 6BC200; 19 6BB9D0(3); 1A, 1B 6BC7F0(1, 2); 1C-22 6BC480(5-11);
  23 6BBFF0(1); 24 6BB4B0(3, 3); 25 6BB9D0(4); 26 6BC350(1); 27 6BB4B0(3, 4).
- **9 Gunlance**: 0 6BECF0(0); 1 6BF090(0); 2 6BF520(0); 3 6BF800; 4 6BFAE0(0); 5 6BFC50(0); 6 6BFD40(0);
  7 pl_at065; 8-B 6BECF0(1-4); C, D 6BF090(1, 2); E pl_at042(0); F, 10 6BF520(1, 2); 11, 12 6BFAE0(1, 2);
  13 pl_at042(1); 14 6BFD40(1); 15, 16 6BF520(3, 4); 17-1A 6BF090(3-6); 1B 6BFC50(1).
- **10 Bow**: 0 6C0F90(0); 1 6C1270(0); 2 6C1630; 3 6C16C0(0); 4 6C19A0; 5 6C1A60(0); 6 6C1C00; 7 6C1A60(1);
  8 6C1D60(0); 9 6C1270(1); A 6C1D60(1); B 6C1270(2); C 6C1F90; D 6C16C0(1); E 6C0F90(1); F 6C1270(3);
  10 pl_at025 (0x6C2030); 11 6C20C0; 12 6C1D60(2); 13, 14 6C1270(4, 5).

### 2.3 Data tables the weapon code reads, with pc_data.txt lines

Checked this pass [V] unless marked. The PC imports MH2 tables "G's size, MH2's address by name" (comment in
tools/gen_rt_tables.py, read, not run), so every table that grew needs its own line in config/mh2/pc_data.txt.
Proposed lines, in that file's format:

```
# Weapons (docs/mh2/weapons_draft.md 1.1): MH2's weapon row starts with a u16 model id; kind = Battle_type[model id], 337 model ids
Battle_type = 0x0045DF80; // size:0x151 noptr    # G's 0xE1 stops at model 224: every new-kind weapon (models 231+) would read 0 = Great Sword
Ken_data = 0x0044CCA0; // size:0x2D90             # 486 rows of 0x18 (G 381); +0x00 u16 model id, +0x13 u8 -> PLW 0x8C7
Gun_data = 0x0044FA30; // size:0xC00              # 128 rows of 0x18 (G 78): rows of kind 1, 5 and 10 (the Bow)
# one file per weapon model: load_file_mdl(data_load_ptr, tbl[model id]) in sub_main 0x334C40, then amo_ahi_expand
mh2_weapon_file_tbl = 0x004211A0; // size:0x544 noptr    # 337 s32 file numbers, consecutive from the first
# per kind {base class -> PLW 0x003, second byte -> PLW 0x774}, 11 kinds (helpers sub_main 0x3B4F40 / 0x3B4F60)
mh2_kind_base_tbl = 0x0044A1E0; // size:0x16 noptr
# per kind {cut %, blunt %} -> PLW 0x8A2 / 0x8A3 (sub_main 0x3B5BA0), 11 kinds
mh2_kind_cut_tbl = 0x0045EE00; // size:0x16 noptr
# weapon-block statics at the start of game's data (0x896DE0-0x897040, before shell00_hit_t00)
mh2_at004_tbl = 0x00896DE0; // size:0x1C noptr    # Great Sword 0x6AFBE0: 7 pairs of s16, one per variant
at008_tbl = 0x00896E00; // size:0x20 noptr         # bowgun 0x6B1C20 (G's name; read at 0x6B1CC8-0x6B1F44)
ds_chr_tbl = 0x00896E20; // size:0x10 noptr        # Dual Swords (carried pl_at091)
mh2_gl_at_tbl = 0x00897020; // size:0x1C noptr     # Gunlance 0x6BF090: 7 pairs of s16 {motion, blend}, one per variant
```

Sizes marked by me: 0x1C for the two 7-pair tables is from the 7 variants and the pair layout seen in the data [G for
the exact end]. at008_tbl's 0x20 is the gap to ds_chr_tbl [G]; G's struct has 3 entries.

Not given lines yet (come with their port): the Horn's tables 0x896E30-0x896FA0 (read by 0x6BB4B0, 0x6BC480,
0x6BE7E4), sub_main 0x44AE30 (Horn, by 0x8C7), sub_main 0x45F118 (item rows of 0x18 bytes; the Bow reads the first
s16 by item id into PLW 0x534), sub_main 0x45EE20 (read by 0x6B1A70 for the bowguns), sub_main 0x45F020 (gauge rate,
hits.md), sub_main 0x43BC80 (s16 per model id; main 0x195668 adds 0x39 to get the weapon's sound set).

**data_map.txt is wrong for MH2 here [V]:** it puts WEAPON_TEX at 0x420784 and weapon_model_data at 0x420B40. Both
addresses fall inside runs of 235 and 228 consecutive file numbers that are not 337 long and are not read through
PLW 0x30C anywhere I found. The table indexed by weapon model id is 0x4211A0 (readers: sub_main 0x334C44 and 0x335E20).
MH2 has **one** file per weapon (model and texture expanded together), not G's two tables.

### 2.4 Draft C (mine, from the asm; not compiled)

In src/main/pl/f_pl.c, beside G's pl_attack. The G switch stays for MH1 / G.

```c
#ifdef VERSION_MH2
/* MH2 game 0x71B830: attack ids are per weapon; 0x63 is the one shared attack (G's 0x14). */
static void pl_attack(PLW *pl) {
    pl->work350 = 0;                    /* MH2 PLW 0x310 */
    if (pl->flag15 == 0x63) {
        pl_at020(pl, 0);
        return;
    }
    switch (pl->kind) {                 /* case order as the original (jtbl 0x8ECB60) */
    case 0:  pl_attack_w00(pl); break;  /* 0x6B1290 Great Sword */
    case 7:  pl_attack_w07(pl); break;  /* 0x6BA6B0 Long Sword */
    case 1:
    case 5:  pl_attack_w01(pl); break;  /* 0x6B2390 bowguns */
    case 10: pl_attack_w10(pl); break;  /* 0x6C22B0 Bow */
    case 2:  pl_attack_w02(pl); break;  /* 0x6B3ED0 Hammer */
    case 8:  pl_attack_w08(pl); break;  /* 0x6BCAF0 Hunting Horn */
    case 3:  pl_attack_w03(pl); break;  /* 0x6B5340 Lance */
    case 9:  pl_attack_w09(pl); break;  /* 0x6C0190 Gunlance */
    case 4:  pl_attack_w04(pl); break;  /* 0x6B6460 Sword and Shield */
    case 6:  pl_attack_w06(pl); break;  /* 0x6B7F20 Dual Swords */
    }
}

/* MH2 game 0x6B6460 (jtbl 0x8DCD80, 13 ids) */
static void pl_attack_w04(PLW *pl) {
    switch (pl->flag15) {
    case 0x0: pl_at048(pl, 0); break;
    case 0x1: pl_at049(pl, 0); break;
    case 0x2: pl_at051(pl, 0); break;
    case 0x3: pl_at052(pl, 0); break;
    case 0x4: pl_at_w04_4(pl, 0); break;    /* 0x6B6050, new */
    case 0x5: pl_at050(pl, 0); break;       /* 0x6B6330 */
    case 0x6: pl_at048(pl, 1); break;
    case 0x7: pl_at048(pl, 2); break;
    case 0x8: pl_at048(pl, 3); break;
    case 0x9: pl_at049(pl, 1); break;
    case 0xA: pl_at049(pl, 2); break;
    case 0xB: pl_at_w04_4(pl, 1); break;
    case 0xC: pl_at_w04_4(pl, 2); break;
    }
}

/* MH2 game 0x70F3D0: the per-kind part moved out; arg only reaches the Bow. */
static void basic_atack_ck(PLW *pl, s32 arg) {
    if ((Pl_master_ck(pl) != 0 || Online_ck() != 1) && pl->work88C == 0 && Game_clear_ck(1) != 1) {
        switch (pl->kind) {
        case 0:  basic_atack_w00(pl); break;        /* 0x6B1520 */
        case 7:  basic_atack_w07(pl); break;        /* 0x6BA920 */
        case 1:
        case 5:  basic_atack_w01(pl); break;        /* 0x6B2480 */
        case 10: basic_atack_w10(pl, arg); break;   /* 0x6C2440 */
        case 2:  basic_atack_w02(pl); break;        /* 0x6B4050 */
        case 8:  basic_atack_w08(pl); break;        /* 0x6BCDF0 */
        case 3:  basic_atack_w03(pl); break;        /* 0x6B5490 */
        case 9:  basic_atack_w09(pl); break;        /* 0x6C0390 */
        case 4:  basic_atack_w04(pl); break;        /* 0x6B6570 */
        case 6:  basic_atack_w06(pl); break;        /* 0x6B81F0 */
        }
    }
}

/* MH2 game 0x6B6570, 0x11C: Sword and Shield from the drawn stance. Returns 1 when it started something. */
static s32 basic_atack_w04(PLW *pl) {
    s32 a;
    if (pl->sw.trg & 1) {
        Pl_act_set(pl, 1, 0xC, 4);
        return 1;
    }
    if (pl->sw.an_trg & 0x3C) {
        a = (pl->sw.ang[1] + 0x2AAB) & 0xFFFF;
        if (a < 0x4001)      Pl_act_set(pl, 1, 2, 4);
        else if (a < 0x9556) Pl_act_set(pl, 1, 0, 4);
        else if (a < 0xD556) Pl_act_set(pl, 1, 2, 4);
        else                 Pl_act_set(pl, 1, 1, 4);
        return 1;
    }
    if ((pl->sw.trg & 0x40) && pl->stamina >= 0x4B) {
        Pl_act_set(pl, 0, 0x1C, 4);
        return 1;
    }
    return 0;
}

/* the 0x10-byte starters, e.g. MH2 0x6B67B0 (draw attack), 0x6B67C0 (from guard_atk_ck), 0x6B67D0 (pl_mv028 / 049) */
static void draw_atk_w04(PLW *pl)   { Pl_act_set(pl, 1, 9, 4); }
static void guard_atk_w04(PLW *pl)  { Pl_act_set(pl, 1, 3, 4); }
static void mv_atk_w04(PLW *pl)     { Pl_act_set(pl, 1, 0xB, 4); }
#endif
```

Field names assume the usual views: `sw.trg` = PLW 0x370, `sw.an_trg` 0x384, `sw.ang[1]` 0x38A, `stamina` 0x694,
`work88C` 0x7E4 (all [V] as offsets in the asm; the name mapping is include/mh2_plw.h's). Note the order inside
0x6B6570 differs from G's case 4: the button test comes first and the roll last, and `trg & 1` now starts attack
0xC instead of nothing.

---

## 3. The seven old kinds: what is identical, what changed

"Identical" = listed in config/mh2/c_files.txt (MH2 bytes rebuilt from our G C). For the others I compared the list
of calls and constants (cmp.py) between the G function and the MH2 one: same instruction count plus only renumbered
ids = "renumbered only". docs/survey/mh2_differ.csv counts differing instructions per G source part; its rows for
these blocks are f_pl_p20 (54), p21 (0), p22 (328), p23 (105), p33 (39).

### 3.1 Byte-identical in MH2 [V, c_files.txt]

| kind | functions (MH2 address) |
|---|---|
| all | pl_at020 0x71B790, pl_move 0x722600, pl_move_sub_sub 0x722660, pl_turn_sub / pl_horm_sub 0x723220 |
| 0 Great Sword | pl_at014 0x6B05D0 |
| 1 / 5 bowguns | pl_at061 0x6B22F0 |
| 2 Hammer | we02_hit_sub 0x6B2790, pl_at078 0x6B2CF0, pl_at024 0x6B2F00, pl_at026 + pl_at028 0x6B3140, pl_at030 0x6B3910, pl_at031 0x6B3DB0, tame_pow_ck + tame_release 0x6B4270 |
| 3 Lance | lance_kan_ck 0x6B45C0, pl_at040 0x6B4B40, pl_at035 0x6B4F40, pl_at037 0x6B5010, pl_at074 0x6B5130 |
| 4 Sword and Shield | we04_hit_sub 0x6B5710, pl_at051 + pl_at052 0x6B5EA0 |
| 6 Dual Swords | G 0x55CC90 (pl_at091) at 0x6B6E30; G pl_mv037's bytes at 0x6B7D60 (id 7) |
| in new kinds | pl_at065 at 0x6BFFB0 (Gunlance id 7), pl_at025 at 0x6C2030 (Bow id 0x10) |

Shared pl_mv / pl_dm carried: pl_mv017, 022, 025, 030, 033, 038, 042, 044, 046, 053, 055, 057, 058, 060, 062-065,
076-078, 084, 103-106, 111; pl_dm016, 017, 020, 023; pl_demo001-003; pl_egg00, 03, 07; pl_chat00, 01, 03, 07-12, 16;
basic_kabe_ck, kabe_hosei, kabe_com_ck, pl_item_sel, pl_status_ck, em_ninshiki_ck(2), scope_add, piyo_reset.
"Identical" here includes the MH2V(G, MH2) constants already in f_pl.c.

### 3.2 Changed [V: call and constant comparison; "why" is G]

**Great Sword**

| MH2 | G | change |
|---|---|---|
| 0x6AF280 pl_at000 | 0x557350 | 4 instructions shorter. Two frame numbers moved earlier: 78 -> 72 and 104 -> 98 (cancel windows 6 frames sooner). The follow-up check is called with direction 1 where G passed 2. Next id passed in a register instead of the constant 6 |
| 0x6AF6F0 pl_at001 | 0x5577D0 | 2 instructions shorter. Follow-up direction 2 where G passed 1 (the two swapped). Same register-passed id |
| 0x6AFBE0 (pl_at004's slot) | 0x557CD0 | rewritten: 560 instructions against 384. G's four 0x579 start variants are gone; it now uses motions 0x594-0x596 with its own landing (quake, eft00, rumble, a 150.0 forward push), new windows at 24 / 26 / 58 / 42 / 48 / 102, and the per-variant table 0x896DE0. Follow-up direction 3 |
| 0x6B04A0 pl_at006 | 0x5582D0 | 30 instructions shorter. Pl_basic_flagset(0, 0, 0) (G: 0, 1, 0). One exit left: attack 0x10 (G had 7 and two exits to 1); the 0x579 restart is gone |
| 0x6B06E0 (ids 0x13-0x19) | - | **new: the charge.** Holds through motions 0x597, 0x58C, 0x58A, 0x590, 0x592; 0x6B0670 turns the hold timer PLW 0x7D4 into a level (0 below 40 ticks, then one more per 20 [V]); releases into attack 0x1A / 0x1B / 0x1C |
| 0x6B0BD0 (ids 0x1A-0x1C) | - | **new: the charged slash**, three strengths. 0x6B0B30 picks its hit data (shell00 numbers 3, 0x5B, 0x5C, 0x5D) |
| 0x6B1520, 0x6B1630, 0x6B1A20 | cases 0 of basic_atack_ck, ex_atk_ck, basic_com_ck | renumbered; the stance check can start 0x13 (the charge); the draw attack is 0x14 or 0xD; 0x6B14A0 is a new shared test both use |

**Bowguns (1 / 5)**

| MH2 | G | change |
|---|---|---|
| 0x6B1C20 | pl_at008 0x558470 | 214 instructions against 117, a second argument. Shooting now goes through shell06_set(pl, 0, 0xE) here, a 0.5 factor, frames 28 / 34; skill number 0x33 where G had 0x48; G's Pachinger_set_quake_sub call is gone |
| 0x6B1F80 pl_at009 | 0x558650 | same length; three speed constants halved (2.5 / 2 / 1.5 -> 1.25 / 1 / 0.75) |
| 0x6B20B0 (ids 6, 7) | pl_at009-like | new variant of the above with motions 0x58E / 0x58F and a 0x57C restart at blend 0x1E |
| 0x6B2250 pl_at012 | 0x558780 | same calls, same length (ids only; why it is not carried: not looked at) |
| 0x6B2480, 0x6B2680 | basic_atack_ck / basic_com_ck gun cases | ids 0-8; 0x6B1AD0 / 0x6B1A70 read table sub_main 0x45EE20 before attack 8 |

**Hammer**

| MH2 | G | change |
|---|---|---|
| 0x6B28D0 pl_at022 | 0x558B30 | renumbered only (0x4C -> 0xD) |
| 0x6B2A10 pl_at023 | 0x558C70 | same length. Blend 0x18 -> 0x10 and frame 66 -> 58 (earlier), id 0x4E -> 2 |
| 0x6B3580 pl_at029 | 0x5599A0 | 10 instructions longer. Two new Pl_master_ck tests; an angle constant doubled (3.14 -> 6.28) and the 2.0 gone; ids 0x67 / 0x4C -> 0xE / 0xD |
| 0x6B3A40 pl_at032 | 0x559F50 | 22 instructions longer: new exit at frame 80 to attack 0xE, master player only |
| 0x6B3C10 pl_at077 (ids 9, 0x13) | 0x55BE40 | 35 longer: new variant 1 with motions 0x585 / 0x583 and hit data 0x20 |
| 0x6B43F0 | tame_com_ck 0x5590D0 | 8 shorter: one act_ck (id 4) instead of five; G's stick_dir_set replaced by game 0x70E060; ids 4 and 0xC |
| 0x6B4050, 0x6B4100 | hammer cases | renumbered (0, 1; follow-up 0xB = G 0x4B) |

**Lance**

| MH2 | G | change |
|---|---|---|
| 0x6B4630 pl_at036, 0x6B4910 pl_at045 | 0x55A4C0, 0x55AC60 | renumbered only (0x35 / 0x36 / 0x3B / 0x3C -> 9 / A / C / D) |
| 0x6B4C40 pl_at034 | 0x55A0C0 | 14 longer: new Pl_Skill_ck(0x24) and (0x25) tests (the two skills hits.md saw cancel a bounce); ids renumbered |
| 0x6B5210 (id 7) | pl_at065 0x55BA00 | same length; Pl_basic_flagset(0, 0, 0) (G 0, 1, 0); next id 0xB |
| 0x6B5490, 0x6B5560, 0x6B56B0, 0x6B5700 | lance cases | renumbered; hops stay normal ids 0x6B-0x6E |

**Sword and Shield**

| MH2 | G | change |
|---|---|---|
| 0x6B57E0 pl_at048 | 0x55AF60 | 14 shorter: G's fifth variant (arg 4: motion 0x579 blend type 0xC) is gone. Frames 24 / 20 / 64 / 50 / 92 / 52 unchanged. Ids 0x37 / 0x38 / 0x33 -> 6 / 7 / 2 |
| 0x6B5C20 pl_at049 | 0x55B3E0 | 4 longer; exit 0x46 -> 4 |
| 0x6B6330 (id 5) | pl_at050 0x55B650 | 12 shorter: one exit (Pl_act_set2 to 0xA) where G had two (0x50, 0x61); Pl_basic_flagset(0, 0, 0) |
| 0x6B6050 (ids 4, 0xB, 0xC) | - | **new move**, three variants: motions 0x57E and 0x589, hit data 0x1E and 0x64, windows 18 / 26 / 38, then attack 8 or 2. Variant 2 is what `trg & 1` starts from the stance |
| 0x6B6570, 0x6B6690, starters | SnS cases | see the draft C in 2.4; 0x6B6690 is the roll / side-step part only |

**Dual Swords**

| MH2 | G | change |
|---|---|---|
| 0x6B68B0 | 0x55C4C0 | renumbered only (0x56 / 0x57 -> 9 / A); calls the DS copy of we04_hit_sub (0x6B67E0, ends in attack 8) and 0x6B80B0 in place of ds_atk_set |
| 0x6B6F90 | 0x55CDF0 | renumbered only (0x5E -> 3) |
| 0x6B7240 | 0x55D0A0 | 4 shorter; ids 0x58 -> 0xB; two exits now go through 0x6B80B0 |
| 0x6B7470 | 0x55C160 | 20 longer: new exit at frame 60 to attack 2 (master only); Pl_basic_flagset(0, 0, 0) |
| 0x6B75F0 (ids 5, 0x14) | 0x55C290 | 311 instructions against 139: adds its own roll / side-step exits (normal 0x31, 0x1C, 0x32), an exit to attack 2 at frame 22, and a call to 0x6B80B0(pl, 3, 1) |
| 0x6B7AD0 | 0x55CA40 | 14 longer: new exit at frame 132 (master only); 0x66 -> 7 |
| 0x6B7DF0 (id 8) | pl_at050's shape | one exit, Pl_act_set2 to 0x10 |
| 0x6B80B0, 0x6B81F0, 0x6B82E0, 0x6B8490 | ds_atk_set, DS cases | renumbered; R1 (0x6B8490) starts 4 or 0x12; the demon toggle is 0x12 / 0x13 (G 0x62 / 0x63) |

weapons.md's pairings 0x6B6F90 = G 0x55CDF0 and 0x6B7240 = G 0x55D0A0 were guesses there; the comparison confirms
both, and adds 0x6B75F0 = G 0x55C290 (extended).

**New PLW use in the old blocks** [V]: the Great Sword charge reads the hold timer at 0x7D4 (include/mh2_plw.h
work87C, the hammer's charge counter). No other new field shows up in blocks 0-6 beyond weapons.md section 4.

Not done: instruction-level diffs. "Renumbered only" means equal instruction counts and equal call / constant lists;
a changed branch condition with the same constants would not show.

---

## 4. The Bow in full (the smallest new block)

Sizes by block [V]: Bow 0x6C0AB0-0x6C2880 = **0x1DD0**; Gunlance 0x6BEC30-0x6C0AB0 = 0x1E80; Long Sword
0x6B84E0-0x6BB1F0 = 0x2D10; Horn 0x6BB1F0-0x6BEC30 = 0x3A40. The Bow wins by 0xB0 bytes, but it leans on code
outside its block (list at the end). If "fewest outside needs" matters more, the Long Sword is the better first port.

Roles: **[V]** where I read the body, **[G]** where the role comes from the call list only.

| address | size | role |
|---|---|---|
| 0x6C0AB0 | 0x50 | [V] coating type: if the coating slot PLW 0x775 is 0xFF, PLW 0x534 = 0; else PLW 0x534 = first s16 of the item row (sub_main 0x45F118, 0x18 per item) of the item in pouch slot 0x775 |
| 0x6C0B00 | 0xE0 | [V] charge level: hold timer PLW 0x7D4 (x 1.176 with skill 0x33) / 30, capped at 2, or 3 with skill 0xB8 |
| 0x6C0BE0 | 0x40 | [G] copy of blend_calc (the symbol view's name) |
| 0x6C0C20 | 0x30 | [V] one tick of holding: tame_cnt_up(pl), then stamina - 1 (sub_main 0x3B3930) |
| 0x6C0C50 | 0x21C | [G] aim update while drawn: blend steps and the up / down aim pose for motion pairs 0x57A/0x57B, 0x57E/0x57F, 0x58B/0x58C (master only) |
| 0x6C0E70 | 0xB0 | [V] aim pose: from the signed pitch byte PLW 0x821, sets the two upper-body blend flags 0x66C / 0x66D, motions 0x670 / 0x672 (given motion and motion + 100; first argument when pitching one way, second the other), weights 0x678 / 0x67A = abs(pitch) capped at 100 |
| 0x6C0F20 | 0x70 | [V name by the symbol view] the Bow's copy of lance_kan_ck: on a bounce, quake and attack 0x10 |
| 0x6C0F90 | 0x2D4 | [V] **id 0 / 0xE: the shot.** Motion 0x580 (arg 0) or 0x587 (arg 1) with the aim pose; rumble; stores the charge level in PLW 0x7D8 and clears 0x7D4; fires through game 0x6DC010(pl, 0); lowers the byte at PLW 0x1C unless skill 0x33; master player: takes one coating item, and when that slot is empty picks the next (Pl_shell_set(pl, 0x14, 2), Shell_type_set); copies 0x814 -> 0x826, 0x1D -> 0x82A, 0x1C -> 0x829, 0x775 -> 0x8B9 (what the other players are told [G]). Later frames: no shot left (PLW 0x154 == 0) -> attack 7; after frame 36 (arg 0) or 22 (arg 1): evade button -> attack 8, hold button -> attack 0xF |
| 0x6C1270 | 0x3B4 | [G] **ids 1, 9, B, F, 13, 14: drawing and holding the string** (six entries). Motions 0x57D, 0x58A, 0x3F4, 0x3F5; ticks 0x6C0C20; effect 0x894740(pl, 2) at each level step; on release reads the level and the coating and goes to attack 0 or 0xE |
| 0x6C1630 | 0x90 | [G] id 2: motion 0x584, then back to normal |
| 0x6C16C0 | 0x2D4 | [G] **ids 3, 0xD: the close-range arrow slash.** Motion 0x585, hit data through game 0x6C2A20(pl, 0x3C), bounce test, a 3.0 forward push; can go on to 0x12 or 0x13 |
| 0x6C19A0 | 0xB8 | [G] id 4: second slash, motion 0x586, hit data 0x6C2A20(pl, 0x3D) |
| 0x6C1A60 | 0x19C | [G] ids 5, 7: aim stance (R1): motion 0x579 with the aim pose; runs 0x6C0C50 and the follow-up check |
| 0x6C1C00 | 0x160 | [G] id 6: moving while holding the charge (motion 0x3F1, stick power test, hold tick); release as 0x6C1270 |
| 0x6C1D60 | 0x22C | [G] **ids 8, 0xA, 0x12: evade hop.** Stamina - 75, camera reset (Pl_view_reset), motions 0x3EE / 0x3F3; can chain into 5 or 0xA |
| 0x6C1F90 | 0xA0 | [G] id 0xC: motion 0x3F2, then attack 7; started by the R1 hook |
| 0x6C2030 pl_at025 | 0x90 | [V carried] id 0x10: the bounce reaction (motion 0x583, then normal 4) |
| 0x6C20C0 | 0x1F0 | [G] **id 0x11: put a coating on.** Motion 0x57C at a speed set by skills 0x2E-0x32 (factors 1.17, 1.33, 1.53, 0.91, 0.71); then sub_main 0x3B3250 / 0x3B3240 |
| 0x6C22B0 | 0x184 | [V] the dispatcher (2.1) |
| 0x6C2440 | 0x1B4 | [V] **from the stance** (basic_atack_ck's part; returns 1 if it started something). In order: evade button with stamina >= 75 -> roll (normal 0x1C) with the stick, hop (attack 8) without; R1 (held when arg == 0, pressed otherwise) -> 5; PLW 0x6B0 set -> 7; `an_now & 0x10` -> 0xB; `an_trg & 0x20` with 0x6AF and 0x6B0 clear -> coating type, attack 3; `trg & 1` with no coating on and the selected item not 0x87 -> 0x11 |
| 0x6C2600 | 0x204 | [V] **follow-up check** called by the attacks. With stick power: arg 0 -> attack 6 (if not already in it), arg 1 -> **normal 0x74**. Then the same button list as 0x6C2440 (arg != 0 only), with attack 1 for the hold button |
| 0x6C2810 | 0x54 | [V] draw attack (sheathed): hold button -> 0x14, else coating type and 0xD |
| 0x6C2870 | 0x10 | [V] R1 special from job_special_com_ck: attack 0xC |

Outside code the Bow needs [V called, roles G]: game 0x6DC010 (spawn the arrows), 0x6C2A20 (hit data for the
slash, beside shell00_set), 0x894740 (charge flash), 0x70E060, 0x723B50, Pl_view_reset; sub_main 0x320150,
0x3B1E80 (MH2 Pl_item_stack), 0x3B3930 (MH2 Pl_stamina_calc), 0x3B3240 / 0x3B3250, Pl_shell_set, Shell_type_set;
pl_normal id 0x74; the per-frame gun-style pieces that test kind 1 / 5 in shared code (pl_shell_sel has a kind-10 case,
weapons.md).

Bow PLW fields [V as offsets]: 0x534 coating type (G name ammo_type), 0x775 coating pouch slot (0xFF none),
0x77C + 4n pouch {u16 id, s16 count} (so weapons.md's "0x77E" is item[n].count, not a new field), 0x7D4 hold timer,
0x7D8 charge level of the last shot, 0x7E6 selected slot, 0x814 / 0x826 count copies, 0x821 aim pitch, 0x8B9 last
coating slot, 0x6AF / 0x6B0 two state bytes (G names x763, pch_on), 0x1C a counter the shot lowers.

---

## 5. What the PC host needs for `--quest 1014` with each kind

Read from src/pc/rt/rt_player.c, src/pc/viewer.c, include/*.h; not run.

1. **Model id, 16 bits, at PLW 0x30C** [V game side]. rt_player.c does `pl->work34C = Ken_data[wid][0]` with byte
   rows, and include/mh2_ofs.h maps MH1 0x34C to MH2 **0x002**, the kind byte. So on MH2 the model id is never stored
   where the game keeps it, and `rt_player_weapon_model()` hands the viewer the kind. Needed under VERSION_MH2: read
   the u16 (include/plequip.h's MH2 EQ_KEN / EQ_GUN already have `u16 type`), store it at 0x30C, kind =
   Battle_type[u16]. rt_np.c's `u8 Get_weapon_id` has the same 8-bit limit.
2. **Table sizes** (2.3): Battle_type 337, Ken_data 486 rows, Gun_data 128 rows. rt_player.c's limits are G's
   (`nken` 381, `ngun` 78): the Bow's rows (78-90, 106-122) are refused today. plequip.h declares `Battle_type[0x7C]`.
3. **The three per-kind bytes** init_pl_work sets (1.1): PLW 0x003, 0x774 from table 0x44A1E0, PLW 0x8C7 from the row's
   +0x13. Without 0x8C7 every Gunlance is shell type 0 and every Horn has note set 0. Also PLW 0x8A2 / 0x8A3
   (sub_main 0x3B5BA0; hits.md step 1).
4. **Weapon model**: one file per model id from table 0x4211A0 (file number = entry; 337 of them), holding model and
   texture together (sub_main 0x334C40 loads and expands it; 0x33AE20 builds it for a player). viewer.c's weapon_load
   wants two AFS entries from weapon_model_data / WEAPON_TEX and rt_weapon_afs stops at 225: both are G's shape and
   the MH2 addresses behind those two names are wrong (2.3). Needed: an MH2 branch that loads the single file and
   splits it the way amo_ahi_expand does. How the file is laid out inside: **not read** this pass.
5. **Weapon motions**: nothing new. viewer.c builds "w%02d_tbl.bin" from the kind; w00-w10 exist (weapons.md). The
   new blocks use bank 4 ids (1401-1432) and bank 0 ids 1006-1014 like the old ones [V: constants in sections 3, 4].
6. **Weapon sound set**: main 0x195668 loads set (table sub_main 0x43BC80[model id]) + 0x39 for a hunter. Not needed
   to start; needed for swing sounds.
7. **A weapon to pick per kind** (RT_WEAPON; first row of each kind in the tables [V]): 0: 1; 2: 55; 3: 103; 4: 156
   (today's default); 6: 220; 7: 5; 8: 294; 9: 110; kind 5: g0; kind 1: g13; **10: g78**. Row 0 of Ken_data has
   model 0, which Battle_type maps to 7: an empty slot would come out as a Long Sword, so guard `wid > 0`.
8. **Code**: G's f_pl.c runs G's flat numbering; MH2's carried functions already use MH2 ids (weapons.md section 7).
   Until a kind's dispatcher and hooks exist, that kind should fall back to pl_to_normal instead of G's switch.

"Starts" then means: the quest loads, the hunter stands with the right model and motions, draws and sheathes. Attacks
come kind by kind (section 6).

---

## 6. Build order

1. **Tables and views, no game code.** The pc_data.txt lines of 2.3; Battle_type / Ken_data / Gun_data declared at
   MH2 sizes; mh2_plw.h: model id u16 at 0x30C (and drop work34C's 0x002 overlap), 0x003, 0x774, 0x775, 0x776,
   0x8B9, 0x8C7 (today's work8C7 view says 0x81F: check which is which), 0x8A2 / 0x8A3.
2. **Host set-up** (section 5 items 1-3, 7): MH2 branch in rt_player_game_init doing what init_pl_work does. Check
   with RT_WEAPON for one row of each kind that kind, base class and w%02d file come out right (log only).
3. **Weapon model** for MH2 (item 4): read the file layout first, then the viewer branch. All 11 kinds then stand in
   quest 1014 with their own model.
4. **pl_attack + basic_atack_ck in MH2 form** (2.4) with every kind falling back to pl_to_normal, then **kind 4**
   complete: dispatcher, 0x6B6570, 0x6B6690, the three starters, pl_at048 / 049 / 050 renumbered, new 0x6B6050.
   First swing in 1014. Byte-check each against game.elf where it compiles.
5. **Lance, then Hammer** (most carried code; what is left is renumbering plus the small additions in 3.2).
6. **Great Sword** (two rewritten or new big functions: 0x6AFBE0, 0x6B06E0 / 0x6B0BD0) and **Dual Swords**
   (0x6B75F0 grew; place G's demon flag in the MH2 PLW first).
7. **Bowguns** (0x6B1C20 changed most; needs the shell side).
8. **Long Sword** (gauge helpers in sub_main, 0x776 / 0x598 / 0x629; fewest outside needs of the new four).
9. **Gunlance** (reuses lance pieces; needs game 0x6EB4C0 and the effect calls 0x878A00 / 0x88F2B0).
10. **Bow** (section 4 is the template; needs arrows 0x6DC010 and the coating item path).
11. **Hunting Horn** last (largest block, songs, per-frame hooks from pl_move_sub, effects on other hunters).

Steps 1-3 are host work and can run beside 4. Everything stays behind VERSION_MH2; MH1 and G must stay byte-identical.

## 7. Open

- The inside of a weapon model file and the role of the per-model word table at sub_main 0x42E8F0 (passed on by
  0x33AE20).
- Table 0x44A1E0 byte 1 (PLW 0x774): values 5, 2, 1, 5, 5, 2, 1, 1, 1, 5, 2 by kind; meaning not looked at.
- Kind 7's follow-up function (0x6BABB0 is weapons.md's candidate) and the Long Sword / Horn / Gunlance function
  lists at the Bow's level of detail.
- Get_weapon_job2's second table (ids >= 0x385).
- Button names: the tests are given as bit masks (`trg & 0x40`, `an_trg & 0x20`, ...); which pad button each is
  was not mapped here.
- Whether the PC really shows the wrong weapon model on MH2 today (section 5 item 1) should be confirmed by one run
  before anyone builds on it; it is a reading of the headers, not an observation.
