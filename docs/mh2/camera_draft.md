# MH Dos (MH2): camera drafts, build-ready (2 Dec 2026)

- **What this is:** docs/mh2/camera.md (4 Nov) turned into a draft header and draft C for the quest camera on the PC.
- **Read only.** Nothing was built, compiled or run. No draft here has been through a compiler. Nothing is byte-checked.
- **Source:** our split asm of MH2 JP 1.04, asm/mh2/sub_main/text (files sub_main_31A2E0, 31D9A0, 31FEF4, 3204A8, 32083C,
  320DA0, 322AD8), asm/mh2/game for one callee, config/mh2/*, include/cam.h, include/mh2_plw.h, src/main/cam/, src/pc/rt/rt_cam.c.
  The community repo was not opened.
- **Marks on every claim:**
  - **[V]** verified from the asm by me in this pass (I read the function's loads and stores).
  - **[D]** taken from the 4 Nov note (it was read from the asm then). I did not re-read it.
  - **[G]** guessed.
- **Names:** our G / MH1 names where the field or function is the same. New functions keep the asm label
  `sub_main_func_00XXXXXX` (that is the name the split uses); a short role is given beside each.

## 0. Things the 4 Nov note had wrong or did not have

1. **[V]** The wall line test (sub_main 0x330570) is called with radius **28.0** everywhere in the std camera, and **33.0**
   once (the lock target test). The note said 30.
2. **[V]** Slot head +0x18 (12 bytes) is the slot's **up vector**. sub_main 0x31FBA0 has 0x377BD0 write it (view direction
   rolled by the slot's roll, applied to 0,1,0). The note listed 0x18-0x23 as unseen.
3. **[V]** MH2's RollView (0x377B20) writes lpView + **0x40** and SetAngleOfView (0x377B30) writes lpView + **0x38**. G uses
   +0x34 and +0x2C. The host owns both functions and lpView, so nothing breaks as long as no game C reads those two words itself.
4. **[V]** config/mh2/data_map.txt has `cam_sub_jmp 0x0041CDB4`. CameraMove indexes the move table from **0x41CDB0**. The data
   map is one entry late (the new slot 1 shifted it). `cam_init_sub_jmp 0x0041CD90` is right.
5. **[V]** std block +0x74 is not a plain lock timer. See 2.6 (sub_main 0x31BE10): it is set to 15 when the lock is allowed
   and a wall blocks the wanted eye; while it is non-zero the camera uses the close entry at 0x41C930 and a 70 degree view.
6. **[V]** The std camera does not add hit_h to the eye any more. k_HitWallCamera still writes it (std +0x5C); cam_sub_std
   only passes its address. Other readers were not searched.
7. **[V]** G's "hunter flag x10: target height 140" case and G's "eye farther than 700: jump" are gone. The jump is now: wanted
   eye blocked by a wall and the eye farther than (zoom distance + 150) on the ground plane.
8. **[V]** In CameraMove's first-frame path cam_no is set **before** the six init functions run (G: after), and area->no /
   area->type are read with no NULL test.
9. **[G]** config/mh2/c_renames.txt `CameraWork_mh2_005D7FE4` (part camd_151, function 0x3A6A10) is not inside CameraWork
   (0x5AF420..0x5AFA9F). That twin is probably a different one-store function, not NPCZoomInCameraCancel. Worth a look
   before the re-carry.

## 1. CameraWork layout

### 1.1 Where it goes

- config/mh2/struct_map.txt only feeds PLW and EMW (tools/mh2_structs.py `gen`). The small structs go in
  **config/mh2/layouts.txt** (`layouts`), which writes a flat typedef and an offset macro. **[V]** (read the tool)
- CameraWork has nested blocks and typed pointers. A flat generated typedef would also clash with cam.h's CAMW. So:
  - the typed struct is hand-written in include/cam.h under `VERSION_MH2` (1.3), and
  - layouts.txt gets a flat list only for the **CWO(o)** macro (G offset to MH2 offset), under a struct name nothing
    else uses (1.2). The macro is for C that reaches CameraWork by number (camarea03.c's StageCamInit, rt_village.c).
- Two hunter bytes the camera reads have no name in include/mh2_plw.h: PLW **0x8B1** and **0x8D5** (manual_cam_chk). They
  have no MH1 twin, so struct_map.txt (MH1 offset to MH2 offset) cannot carry them. Read them by number for now. **[V]**

### 1.2 Block for config/mh2/layouts.txt

Columns as the file wants: G offset (or `-`), MH2 offset, declaration, `;` tag and note. Tags are the file's own
(`code` = read from code). My mark follows in brackets. The macro maps a G offset range up to the next listed G offset,
so every place where the shift changes has a line.

```
# CameraWork: 0x5AF420, 0x680 bytes: CameraWorkInit (0x31A580) memsets exactly that. Flat list for CWO only; the typed struct is in cam.h.
# OLD is G's offset (include/cam.h under VERSION_MHG).
STRUCT CAMW_MH2_FLAT 0x680 CWO
0x000 0x000 f32 eye[3]; ; code cam2view [V]
0x00C 0x00C f32 tar[3]; ; code cam2view [V]
0x060 0x060 f32 roll; ; code cam2view [V]
0x068 0x064 f32 fov; ; code cam2view [V]
0x080 0x080 u8 sl0_head[0x60]; ; code slot 0 head, eye..tar_f as G [V]
0x0E0 0x0E0 f32 sl0_roll; ; code [V]
0x0E8 0x0E4 f32 sl0_fov; ; code [V]
0x0E4 0x0E8 f32 sl0_roll_f; ; code [V]
0x0EC 0x0EC f32 sl0_fov_f; ; code [V]
0x0F0 0x0F0 u8 sl0_no; ; code [V]
0x0F1 0x0F1 u8 sl0_act; ; code [V]
0x0F2 0x0F2 u8 sl0_req; ; code [V]
- 0x0F3 u8 sl0_x73; ; code only slot 5 uses it [V]
0x0F4 0x0F4 s16 sl0_cnt; ; code [V]
0x0F6 0x0F6 s16 sl0_cnt_max; ; code [D]
0x0F8 0x0F8 u8 sl0_mode; ; code [V]
0x0FC 0x0FA u8 sl0_step; ; code [V]
0x164 0x0FC f32 sl0_rate; ; code G's d.std.rate [V]
- 0x100 u8 sl1[0x80]; ; code new slot 1 head [V]
0x180 0x180 u8 sl2_head[0x60]; ; code G slot 1 (stage) head sits at the same place [V]
0x1E0 0x1E0 f32 sl2_roll; ; code [V]
0x1E8 0x1E4 f32 sl2_fov; ; code [V]
0x23C 0x1E8 f32 sl2_roll_f; ; code G's d.stg.roll_f [V]
0x238 0x1EC f32 sl2_fov_f; ; code G's d.stg.fov_f [V]
0x1F0 0x1F0 u8 sl2_no; ; code [V]
0x1F1 0x1F1 u8 sl2_act; ; code [V]
0x254 0x1F4 s16 sl2_cnt; ; code G's d.stg.cnt [V]
0x1F8 0x1F8 u8 sl2_mode; ; code [V]
0x1FC 0x1FA u8 sl2_step; ; code [V]
0x250 0x1FC f32 sl2_rate; ; code G's d.stg.rate [V]
0x280 0x200 u8 sl3[0x80]; ; code G slot 2 (cannon) head; inner fields move as slot 0's [D]
0x380 0x280 u8 sl4[0x80]; ; code G slot 3 (player EX) head [D]
0x480 0x300 u8 sl5[0x80]; ; code G slot 4 (demo) head [V]
0x580 0x380 s32 init; ; code [V]
0x584 0x384 void *pl; ; code [V]
0x588 0x388 void *data; ; code [V]
0x58C 0x38C void *area; ; code [V]
0x590 0x390 u8 x590[0x18]; ; code StageCamInit: 4 halfwords, 4 words [V]
0x5A8 0x3A8 s16 gx; ; code CameraMove writes 0 [V]
0x5AA 0x3AA s16 gz; ; code [V]
0x5DC 0x3AC s8 grid; ; code [V]
0x5DD 0x3AD u8 area_no; ; code [V]
0x5DE 0x3AE u8 area_old; ; code [V]
0x5DF 0x3AF u8 area_chg; ; code [V]
0x100 0x3B0 f32 std_eye[3]; ; code [V]
0x10C 0x3BC f32 std_tar[3]; ; code [V]
0x118 0x3C8 f32 std_old[3]; ; code [V]
0x130 0x3D4 f32 std_eye_d[3]; ; code [V]
0x13C 0x3E0 f32 std_tar_d[3]; ; code [V]
0x158 0x3EC void *std_cnf; ; code [V]
0x15C 0x3F0 void *std_cnfe; ; code [V]
0x148 0x3F4 f32 std_fov; ; code [V]
0x14C 0x3F8 f32 std_fov_d; ; code [V]
0x150 0x3FC f32 std_roll; ; code [V]
0x124 0x400 f32 std_gnd; ; code [V]
0x128 0x404 s8 std_gflag; ; code [V]
0x129 0x405 u8 std_x29; ; code water state [V]
0x12A 0x406 s16 std_x2A; ; code water timer [V]
0x12C 0x408 f32 std_x2C; ; guess zeroed by init only; the name is a guess [G]
0x160 0x40C f32 std_hit_h; ; code [V]
0x168 0x410 f32 std_x68; ; guess zeroed by init only; the name is a guess [G]
0x170 0x418 s16 std_ang; ; code [V]
0x172 0x41A s16 std_ang2; ; code [V]
0x174 0x41C u16 std_on; ; code [V]
0x176 0x41E u16 std_trg; ; code [V]
0x5F6 0x420 u8 std_zoom; ; code G's CameraWork.zoom [V]
0x179 0x422 u8 std_wall; ; code [V]
- 0x423 u8 std_new[0xA]; ; code 0x423..0x42C, see cam.h block [V]
- 0x430 u8 aim[0x40]; ; code new slot 1 block [D]
0x200 0x470 f32 stg_eye[3]; ; code [V]
0x20C 0x47C f32 stg_tar[3]; ; code [V]
0x234 0x488 f32 stg_roll; ; code [V]
0x230 0x48C f32 stg_fov; ; code [V]
0x240 0x490 s16 stg_vx; ; code [V]
0x242 0x492 s16 stg_vy; ; code [V]
0x248 0x498 s16 stg_ax; ; code [V]
0x24A 0x49A s16 stg_ay; ; code [V]
0x300 0x4B0 u8 pch[0x67]; ; code G's CAMD_PCH field for field [D]
0x404 0x520 u8 fish[0x10]; ; code [D]
0x418 0x530 f32 zoom_pos[3]; ; code [D]
0x424 0x53C f32 zoom_tar[3]; ; code [D]
0x410 0x548 u8 zoom_step; ; code [D]
0x414 0x54C void *zoom_npc; ; code [D]
0x434 0x550 f32 zoom_x24; ; code [D]
0x438 0x554 f32 zoom_x28; ; code [D]
0x43C 0x558 f32 zoom_x2C; ; code [D]
0x432 0x55C s16 zoom_cnt; ; code [D]
0x430 0x55E u8 zoom_req; ; code agrees with the 0x5AF54E alias of the matched NPCZoomInCameraCancel [V]
0x431 0x55F u8 zoom_x21; ; code [D]
0x500 0x580 f32 demo_eye[3]; ; code [D]
0x50C 0x58C f32 demo_eye_o[3]; ; code [D]
0x518 0x598 f32 demo_tar[3]; ; code [D]
0x524 0x5A4 f32 demo_tar_o[3]; ; code [D]
0x540 0x5B0 void *demo_cmd; ; code [D]
0x548 0x5B8 u8 demo_move[6]; ; code move, pos_mode, tar_mode, pos_part, tar_part, x4D [D]
0x54E 0x5BE u8 demo_no; ; code DemoCameraCancel, sub 0x31E0C0 [V]
0x54F 0x5BF s8 demo_state; ; code DemoCameraCheck [V]
0x550 0x5C0 s32 demo_arg_d; ; code DemoCameraCancel [V]
0x554 0x5C4 f32 demo_x54; ; code [D]
0x558 0x5C8 f32 demo_x58; ; code [D]
0x55C 0x5CC s16 demo_ang[4]; ; code ax, ay, ax0, ay0 [D]
0x5BC 0x610 u8 qk0[0x14]; ; code on at +0xC agrees with the 0x5AF474 alias of the matched set_quake_sub2 [V]
0x5CC 0x624 u8 qk1[0x14]; ; code [V]
- 0x638 u8 qk2[0x14]; ; code new [V]
0x5AC 0x64C f32 rail_t; ; code cam_sub_stg [V]
0x5B0 0x650 f32 rail_u; ; code [V]
0x5B4 0x654 u8 rail_no; ; code [V]
0x5E0 0x65C u8 cam_old; ; code [V]
0x5E1 0x65D u8 cam_no; ; code [V]
0x5E2 0x65E u16 sw_on; ; code [V]
0x5E4 0x660 u16 sw_trg; ; code [V]
0x5E6 0x662 u16 sw_x5E6; ; code [V]
0x5E8 0x664 u16 an_ang; ; code [V]
0x5EA 0x666 u16 an_pow; ; code [V]
0x5EC 0x668 s32 reset; ; code [V]
0x5F0 0x66C s32 demo_arg; ; code [V]
0x5F4 0x670 u8 demo_req; ; code [V]
- 0x671 s8 x671; ; code the special slot cam2view chose, -1 none [V]
0x5FC 0x672 u8 x5FC; ; code [V]
0x5FD 0x673 u8 x5FD; ; code CameraInit clears it [V]
0x5F8 0x674 f32 x5F8; ; code [V]
- 0x678 s32 x678; ; code CameraMove's argument [V]
```

Notes on that block:
- **[G]** Check before use that the tool accepts the lines as written (`void *`, array sizes): I read the tool, I did not run it.
- G fields with **no MH2 place**: d.std.roll_d (0x154), d.std.x6E (0x178), d.std.x6C, x7A, x7B, CameraWork.x5F7, the stage
  block's own eye_f / tar_f (now the slot head's), d.demo.roll / roll_o / fov / fov_o, d.demo.stop and x65 (now bits 0 and 1
  of slot 5's +0x73). CWO would map them to whatever range they fall in, which is wrong: C that uses them must have an MH2
  branch, not the macro. **[V]** for std and stage, **[D]** for demo.
- The 0x5AF54E and 0x5AF474 aliases in config/mh2/c_aliases.txt were made by matching, before any layout existed. Both agree
  with this table (G 0x430 + 0x12E = 0x55E, G 0x5C8 + 0x54 = 0x61C). That is an independent check on those two blocks.

### 1.3 Draft for include/cam.h (MH2 block)

Goes under `#ifdef VERSION_MH2`, before the G / MH1 forms (the PC's MH2 build defines both VERSION_MHG and VERSION_MH2, so the
MH2 test must come first). CAMCNFE, CAMCNF, CAMAREA, CAMD_PCH (G form) and CAMFISH stay as they are. Written by me; every
offset comment carries its mark.

```c
#ifdef VERSION_MH2
/* MH2 (JP 1.04): CameraWork is 0x680 bytes at 0x5AF420. Six 0x80 slot heads, the per-mode work in fixed blocks. */

typedef struct CAMS {            /* one slot head, 0x80 */
    f32 eye[3];         /* 0x00 [V] */
    f32 tar[3];         /* 0x0C [V] */
    f32 up[3];          /* 0x18 [V] written by sub_main 0x377BD0 (from 0x31FBA0) */
    f32 vec[3];         /* 0x24 [V] tar - eye, written by 0x31FBA0 */
    f32 eye_f[3];       /* 0x30 [V] blend from */
    f32 tar_f[3];       /* 0x3C [V] */
    u8 _pad48[0x60 - 0x48];     /* [G] no reader seen */
    f32 roll;           /* 0x60 [V] */
    f32 fov;            /* 0x64 [V] (G 0x68) */
    f32 roll_f;         /* 0x68 [V] (G 0x64) */
    f32 fov_f;          /* 0x6C [V] */
    u8 no;              /* 0x70 [V] */
    u8 act;             /* 0x71 [V] */
    u8 req;             /* 0x72 [V] slot to take the yaw from, 0xFF none */
    u8 x73;             /* 0x73 [V] slot 5: bit 1 set by the skippable request; bit 0 [D] the followed monster is gone */
    s16 cnt;            /* 0x74 [V] blend frames left */
    s16 cnt_max;        /* 0x76 [D] */
    union {
        struct { union { s32 w; u16 h; u8 b; } mode; };            /* 0x78 [V] byte; CameraMove clears the word, stage the halfword */
        struct { u8 _p78[2]; union { u8 b; } step; u8 _p7B; };     /* 0x7A [V] blend step 0 / 1 / 2 (G 0x7C) */
    };
    f32 rate;           /* 0x7C [V] 1 / frames (G: d.std.rate, d.stg.rate) */
} CAMS;

typedef struct CAMD_STD {        /* CameraWork + 0x3B0, 0x80 */
    f32 eye[3];         /* 0x00 [V] */
    f32 tar[3];         /* 0x0C [V] */
    f32 old[3];         /* 0x18 [V] */
    f32 eye_d[3];       /* 0x24 [V] (G 0x30) */
    f32 tar_d[3];       /* 0x30 [V] (G 0x3C) */
    CAMCNF *cnf;        /* 0x3C [V] */
    CAMCNFE *cnfe;      /* 0x40 [V] */
    f32 fov;            /* 0x44 [V] */
    f32 fov_d;          /* 0x48 [V] */
    f32 roll;           /* 0x4C [V] */
    f32 gnd;            /* 0x50 [V] */
    s8 gflag;           /* 0x54 [V] */
    u8 x29;             /* 0x55 [V] water state (G's x29) */
    s16 x2A;            /* 0x56 [V] water timer */
    f32 x2C;            /* 0x58 [V] zeroed by init; name [G] */
    f32 hit_h;          /* 0x5C [V] k_HitWallCamera writes it */
    f32 x68;            /* 0x60 [V] zeroed by init; name [G] */
    u8 _pad64[4];       /* [G] no access seen */
    s16 ang;            /* 0x68 [V] wanted yaw */
    s16 ang2;           /* 0x6A [V] camera yaw */
    u16 on;             /* 0x6C [V] */
    u16 trg;            /* 0x6E [V] */
    u8 zoom;            /* 0x70 [V] zoom level 0..3 (G: CameraWork.zoom) */
    u8 _pad71;
    u8 wall;            /* 0x72 [V] */
    u8 x73;             /* 0x73 [V] zeroed by init only */
    u8 x74;             /* 0x74 [V] close-camera timer (15), see 0x31BE10 */
    u8 x75;             /* 0x75 [V] eye pulled in by a wall */
    u8 x76;             /* 0x76 [V] hold timer: 8 after pad turn / zoom change / pull-in, 20 after a reset */
    u8 x77;             /* 0x77 [V] reset behind in progress */
    u8 x78;             /* 0x78 [V] slot 1 request */
    u8 x79;             /* 0x79 [V] eye was lifted over the ground last frame */
    s8 x7A;             /* 0x7A [V] weapon action state: -1 none, 0, 1 */
    s8 x7B;             /* 0x7B [V] hold count for x7A (3) */
    u8 x7C;             /* 0x7C [V] lock allowed this frame */
    u8 _pad7D[3];
} CAMD_STD;

typedef struct CAMD_AIM {        /* CameraWork + 0x430, 0x40: the new slot 1. All [D] */
    f32 eye[3];         /* 0x00 */
    f32 tar[3];         /* 0x0C */
    f32 eye0[3];        /* 0x18 std's eye when slot 1 started */
    s16 pitch;          /* 0x24 */
    s16 yaw;            /* 0x26 */
    s16 yaw_d;          /* 0x28 */
    u8 _pad2A[0x40 - 0x2A];
} CAMD_AIM;

typedef struct CAMD_STG {        /* CameraWork + 0x470, 0x40 */
    f32 eye[3];         /* 0x00 [V] */
    f32 tar[3];         /* 0x0C [V] */
    f32 roll;           /* 0x18 [V] (G 0x34) */
    f32 fov;            /* 0x1C [V] (G 0x30) */
    s16 vx;             /* 0x20 [V] offset; meaning as G [D] */
    s16 vy;             /* 0x22 [V] */
    u8 _pad24[4];
    s16 ax;             /* 0x28 [V] */
    s16 ay;             /* 0x2A [V] */
    u8 _pad2C[0x40 - 0x2C];
} CAMD_STG;

/* CAMD_PCH: G's form, CameraWork + 0x4B0 (0x67 used, block 0x70). [D]; the base is [V] (GetPachingerInfo) */

typedef struct CAMZOOM {         /* CameraWork + 0x530. All [D] except req */
    f32 pos[3];         /* 0x00 */
    f32 tar[3];         /* 0x0C */
    u8 step;            /* 0x18 */
    PLW *npc;           /* 0x1C */
    f32 x24;            /* 0x20 */
    f32 x28;            /* 0x24 */
    f32 x2C;            /* 0x28 */
    s16 cnt;            /* 0x2C */
    u8 req;             /* 0x2E [V] by the matched alias */
    u8 x21;             /* 0x2F */
    u16 x30;            /* 0x30 new */
    u8 x32;             /* 0x32 new */
} CAMZOOM;

typedef struct CAMD_EX {         /* CameraWork + 0x520, 0x60 */
    CAMFISH fish;       /* 0x00 [D] */
    CAMZOOM zoom;       /* 0x10 [D] */
    u8 _pad44[0x60 - 0x44];
} CAMD_EX;

typedef struct CAMD_DEMO {       /* CameraWork + 0x580, 0x90. [D] unless marked */
    f32 eye[3];         /* 0x00 */
    f32 eye_o[3];       /* 0x0C */
    f32 tar[3];         /* 0x18 */
    f32 tar_o[3];       /* 0x24 */
    s8 *cmd;            /* 0x30 */
    u8 _pad34[4];
    u8 move;            /* 0x38 */
    u8 pos_mode;        /* 0x39 */
    u8 tar_mode;        /* 0x3A */
    u8 pos_part;        /* 0x3B */
    u8 tar_part;        /* 0x3C */
    u8 x4D;             /* 0x3D */
    u8 no;              /* 0x3E [V] */
    s8 state;           /* 0x3F [V] */
    s32 arg;            /* 0x40 [V] */
    f32 x54;            /* 0x44 */
    f32 x58;            /* 0x48 */
    s16 ax;             /* 0x4C */
    s16 ay;             /* 0x4E */
    s16 ax0;            /* 0x50 */
    s16 ay0;            /* 0x52 */
    u8 x54b[0x28];      /* 0x54 roll and fov as s16 angles with their from / to pairs: not laid out */
    u8 x7C[4];          /* 0x7C */
    s8 *loop;           /* 0x80 [G] */
    u8 x84[0x90 - 0x84];
} CAMD_DEMO;

typedef struct CAMQUAKE {        /* 0x14 */
    f32 pos[3];         /* 0x00 [D] */
    u8 on;              /* 0x0C [V] */
    u8 type;            /* 0x0D [D] */
    s16 time;           /* 0x0E [V] */
    u8 range;           /* 0x10 [D] index into 0x41C820 */
    u8 _pad11[3];
} CAMQUAKE;

typedef struct CAMW {
    f32 eye[3];         /* 0x000 [V] */
    f32 tar[3];         /* 0x00C [V] */
    u8 _pad018[0x60 - 0x18];
    f32 roll;           /* 0x060 [V] */
    f32 fov;            /* 0x064 [V] (G 0x068) */
    u8 _pad068[0x80 - 0x68];
    CAMS sl[6];         /* 0x080 [V] std, aim (new), stage, cannon, player EX, demo */
    union { s32 w; u8 b; } init;    /* 0x380 [V] */
    PLW *pl;            /* 0x384 [V] */
    void *data;         /* 0x388 [V] */
    CAMAREA *area;      /* 0x38C [V] */
    u8 x590[0x18];      /* 0x390 [V] */
    s16 gx;             /* 0x3A8 [V] always 0 */
    s16 gz;             /* 0x3AA [V] always 0 */
    s8 grid;            /* 0x3AC [V] always 0 */
    u8 area_no;         /* 0x3AD [V] */
    u8 area_old;        /* 0x3AE [V] */
    u8 area_chg;        /* 0x3AF [V] */
    CAMD_STD std;       /* 0x3B0 [V] */
    CAMD_AIM aim;       /* 0x430 [D] */
    CAMD_STG stg;       /* 0x470 [V] */
    CAMD_PCH pch;       /* 0x4B0 [V] base */
    u8 _pad517[0x520 - 0x517];
    CAMD_EX ex;         /* 0x520 [D] */
    CAMD_DEMO demo;     /* 0x580 [V] base (0x31E130) */
    CAMQUAKE qk[3];     /* 0x610 [V] [1] with slot 3, [2] with slot 5 */
    f32 rail_t;         /* 0x64C [V] */
    f32 rail_u;         /* 0x650 [V] */
    u8 rail_no;         /* 0x654 [V] */
    u8 _pad655[0x65C - 0x655];
    u8 cam_old;         /* 0x65C [V] */
    u8 cam_no;          /* 0x65D [V] 0 std, 1 aim, 2 stage */
    u16 sw_on;          /* 0x65E [V] */
    u16 sw_trg;         /* 0x660 [V] */
    u16 sw_x5E6;        /* 0x662 [V] */
    u16 an_ang;         /* 0x664 [V] */
    u16 an_pow;         /* 0x666 [V] */
    s32 reset;          /* 0x668 [V] */
    s32 demo_arg;       /* 0x66C [V] */
    u8 demo_req;        /* 0x670 [V] */
    s8 x671;            /* 0x671 [V] special slot chosen by cam2view, -1 none */
    u8 x5FC;            /* 0x672 [V] */
    u8 x5FD;            /* 0x673 [V] */
    f32 x5F8;           /* 0x674 [V] */
    s32 x678;           /* 0x678 [V] CameraMove's argument */
    u8 _pad67C[4];
} CAMW;

/* offset checks: a wrong one stops the compile */
#define CAM_OFS(t, f, o) typedef char cam_ofs_##t##_##f[(int)&((t *)0)->f == (o) ? 1 : -1]
CAM_OFS(CAMS, roll, 0x60); CAM_OFS(CAMS, cnt, 0x74); CAM_OFS(CAMS, step, 0x7A); CAM_OFS(CAMS, rate, 0x7C);
CAM_OFS(CAMD_STD, cnf, 0x3C); CAM_OFS(CAMD_STD, ang, 0x68); CAM_OFS(CAMD_STD, zoom, 0x70); CAM_OFS(CAMD_STD, x7C, 0x7C);
CAM_OFS(CAMW, sl, 0x80); CAM_OFS(CAMW, init, 0x380); CAM_OFS(CAMW, std, 0x3B0); CAM_OFS(CAMW, aim, 0x430);
CAM_OFS(CAMW, stg, 0x470); CAM_OFS(CAMW, pch, 0x4B0); CAM_OFS(CAMW, ex, 0x520); CAM_OFS(CAMW, demo, 0x580);
CAM_OFS(CAMW, qk, 0x610); CAM_OFS(CAMW, rail_t, 0x64C); CAM_OFS(CAMW, cam_old, 0x65C); CAM_OFS(CAMW, reset, 0x668);
CAM_OFS(CAMW, x678, 0x678);
typedef char cam_size_CAMS[sizeof(CAMS) == 0x80 ? 1 : -1];
typedef char cam_size_CAMW[sizeof(CAMW) == 0x680 ? 1 : -1];

/* slot numbers and the blocks, one spelling for G and MH2 (G's forms go in the #else) */
#define CAM_SLOTS 6
#define CS_STD 0
#define CS_AIM 1
#define CS_STG 2
#define CS_PCH 3
#define CS_EX 4
#define CS_DEMO 5
#define CW_STD(cw) (&(cw)->std)
#define CW_STG(cw) (&(cw)->stg)
#define CW_PCH(cw) (&(cw)->pch)
#define CW_EX(cw) (&(cw)->ex)
#define CW_DEMO(cw) (&(cw)->demo)
#define CW_ZOOM_LV(cw) ((cw)->std.zoom)
#define CS_STD_ANG(cs) (CameraWork.std.ang2)
#endif
```

Open points of the header:
- **[G]** The anonymous struct / union pair for mode and step: include/mh2_plw.h and mh2_layouts.h already use anonymous
  unions, so both compilers should take it. Not tried.
- **[G]** `CAMD_PCH` is 0x67 bytes of fields; whether sizeof rounds to 0x68 is the compiler's choice, so the pad after it may
  need to be `0x520 - 0x4B0 - sizeof(CAMD_PCH)`. The CAM_OFS line for `ex` catches it.
- **[D]** The inside of CAMD_AIM, CAMZOOM, CAMD_DEMO and CAMD_PCH is the 4 Nov note's reading. The quest camera of sections
  2.1 to 2.9 does not touch them, except demo.no / state / arg, which are [V].

## 2. Functions the quest camera needs

Common to all drafts:
- They go in one new file, **src/main/cam/cam_mh2_nm.c**, whole file inside `#ifdef VERSION_MH2` (rule 8 of docs/mh2_port.md:
  tools/build.py compiles everything under src/main for MH1). The same functions in cam_nm.c / camm.c / camarea_nm.c /
  camr5_nm.c / camr_nm.c get `#ifndef VERSION_MH2` around them.
- Hunter fields are include/mh2_plw.h's names. Their MH2 offsets, all **[V]** in the camera's code: ang[1] 0xA4 (word), pos
  0xAC, kind 0x02, id 0x0C, flag12 0x12, flag14 0x14, flag15 0x15, sw.now 0x36C, st 0x390, x3A8 0x3AC, x56E 0x536, work5A0 0x568,
  work5A4 0x56C, flag604 0x588, stg 0x680, x763 0x6AF, work8C2 0x81A, x8C6 0x81E. No name: 0x8B1, 0x8D5.
- game_w (0x6ADCB0): master 0x3C, x0F 0x0F, stage 0x14 (16 bits), x1DC 0x41 are **[V]** as addresses the code reads; that
  include/game.h's MH2 form puts those names there is **[V]** for master (0x3A + 2) and stage, **[G]** for x1DC (G 0x3F + 2).
  Byte 0x27 has no name.
- `PLB(p, o)` = `(*((u8 *)(p) + (o)))`, `GWB(o)` = `(*((u8 *)&game_w + (o)))`.
- Prototypes used below and not in our headers yet:

```c
s32 sub_main_func_0031AA30(void);                              /* CameraMove's argument */
s32 sub_main_func_0031BF80(CAMD_STD *d);                       /* water camera, 0 / 1 */
f32 sub_main_func_0031C0E0(f32 *pos, PLW *pl);                 /* ground under pos, second try 150 higher */
void sub_main_func_0031C160(CAMD_STD *d, PLW *pl);             /* weapon action state and lock allowed */
s32 sub_main_func_0031C240(void);                              /* (s8) std.x7A */
s32 sub_main_func_0031C250(void);                              /* std.x7C != 0 */
void sub_main_func_0031BE10(CAMW *cw, CAMD_STD *d);            /* close camera when the lock view is blocked */
void sub_main_func_0031FBA0(CAMW *cw, CAMS *cs);               /* vec, and the hunter's head kept in view */
s32 sub_main_func_0031FD70(f32 *out, PLW *pl, CAMS *cs);
void sub_main_func_00320A10(CAMW *cw, CAMS *cs, CAMAREA *area);/* start the blend on an area change */
f32 sub_main_func_00320AB0(CAMS *cs);                          /* blend weight of this frame */
void sub_main_func_00320B70(CAMS *cs, s32 frames);             /* blend start */
s16 sub_main_func_00320BB0(f32 *a, f32 *b);                    /* yaw from b to a */
s32 sub_main_func_00320C10(u32 diff, f32 lo, f32 hi, f32 k);   /* auto turn amount */
s32 sub_main_func_00320DA0(PLW *pl);                           /* weapon actions: -1, 0, 1 */
s32 sub_main_func_003210C0(PLW *pl, CAMD_STD *d);              /* reset behind wanted */
s32 sub_main_func_003208B0(void);                              /* master hunter in acts 0x27..0x2B or 0x77..0x78 of state 0 */
u8 sub_main_func_00330570(f32 r, f32 *from, f32 *to, f32 *out, s32 mask);   /* NOT read: see 2.10 */
s32 func_734640(PLW *pl);                                      /* game 0x734640 */
void sub_main_func_00377BD0(f32 *up, f32 *eye, f32 *tar, f32 roll);
```

  **[G]** In every prototype with a float the float's place among the arguments is a guess (the PS2 ABI passes it in f12
  wherever it stands). The pointer order is **[V]**.

### 2.1 Init: CameraWorkInit 0x31A580, Q_camera_init 0x31A5A0, CameraInit 0x31A5C0

Against G: CameraWorkInit and Q_camera_init are the same (size 0x680; the zoom is the std block's). CameraInit clears three
quakes and also x5FD, x5FC, demo_req and demo_arg (G: two quakes, x5FD, x5FC). All **[V]**. Store order in the draft is
the asm's order; whether that order gives the same bytes is **[G]**.

```c
void CameraWorkInit(void) {
    flMemset(&CameraWork, 0, sizeof(CAMW));     /* 0x680 */
}

void Q_camera_init(void) {
    CameraWork.demo_req = 0;
    CameraWork.demo_arg = 0;
    CameraWork.std.zoom = 2;
}

void CameraInit(void) {
    CameraWork.init.w = 0;
    CameraWork.qk[2].on = 0;
    CameraWork.qk[1].on = 0;
    CameraWork.qk[0].on = 0;
    CameraWork.reset = 0;
    CameraWork.x5FD = 0;
    CameraWork.x5FC = 0;
    CameraWork.demo_req = 0;
    CameraWork.demo_arg = 0;
    CameraWork.pl = &player_work[game_w.master];
    StageCamInit(&CameraWork, game_w.master);
}
```

SetCameraData (0x31A640): **[V]** read once; same steps as G's C in cam_nm.c (store the pointer at 0x388, turn the file's
offsets into pointers). It touches CameraWork only through `data`. Carry as it is.

### 2.2 The per-frame move: CameraMove 0x31A760, 0x31AA30, cam2view 0x31F4E0, set_to_std_cam 0x31BDD0, cam_sw_set_sub 0x3203E0

Against G, all **[V]**:
- One argument, stored at 0x678. Bit 0 makes k_HitEmCamera return at once, bit 1 k_HitWallCamera.
- gx, gz, grid are set to 0. No Get_cam_grid_XZ call.
- First frame: SetAreaData's result is not tested; area_no = area->no; cam_no = 0 or **2**; then the six inits.
- Area type 1, 2, 3 gives cam_no 2. Six slots. After View_move: if x5FC is set, sub_main 0x31F750 runs.
- cam2view: three quake timers; special slot order demo 5, cannon 3, player EX 4, kept in x671; a special slot wins when
  x671 >= 0 and then **x5FC is cleared**; quake qk[2] with slot 5, qk[1] with slot 3, qk[0] with no special slot.
- set_to_std_cam: 5 becomes -1 (G: 4).
- cam_sw_set_sub: the "pad allowed" test is its own function, 0x320370.

```c
typedef void (*CAMFN)(CAMW *, CAMS *);
extern CAMFN cam_init_sub_jmp[];    /* 0x41CD90, 6 entries */
extern CAMFN cam_sub_jmp[];         /* 0x41CDB0, 6 entries (the data map's 0x41CDB4 is one late) */
void sub_main_func_0031F750(void);

void CameraMove(s32 flags) {
    CAMW *cw = &CameraWork;
    PLW *pl;
    CAMS *cs;
    CAMFN *f;
    u32 i;

    cw->x678 = flags;
    cw->x5FC = 0;
    pl = cw->pl;
    if (pl->be_flag == 0) {
        return;
    }
    cam_sw_set_sub(cw);
    cw->grid = 0;
    cw->gz = 0;
    cw->gx = 0;
    cw->area_chg = 0;
    if (cw->init.b == 0) {
        cw->init.b++;
        cw->area = NULL;
        cw->area_old = 0xFF;
        cw->area_no = 0xFF;
        SetAreaData(cw);
        cw->area_no = cw->area->no;
        cw->cam_no = 0;
        if (cw->area->type == 0) {
            cw->cam_no = 0;
        } else {
            cw->cam_no = 2;
        }
        cw->cam_old = cw->cam_no;
        cs = cw->sl;
        f = cam_init_sub_jmp;
        for (i = 0; i < 6; i++, f++, cs++) {
            cs->no = i;
            cs->mode.w = 0;
            (*f)(cw, cs);
        }
    }
    if (cw->area_no == 0) {
        if (SetAreaData(cw) > 0) {
            cw->area_old = cw->area_no;
            cw->area_no = cw->area->no;
            cw->area_chg = 1;
        }
    } else if (CameraAreaCheck(cw->area, pl, 2) != 0) {
        cw->area_old = cw->area_no;
        cw->area_chg = 1;
        if (SetAreaData(cw) >= 0) {
            cw->area_no = cw->area->no;
        }
    }
    cw->cam_old = cw->cam_no;
    switch (cw->area->type) {
    case 0:
        cw->cam_no = 0;
        break;
    case 1:
    case 2:
    case 3:
        cw->cam_no = 2;
        break;
    }
    cs = cw->sl;
    for (i = 6; i != 0; i--, cs++) {
        cam_sub_jmp[cs->no](cw, cs);
    }
    cam2view(cw);
    cw->reset = 0;
    View_move();
    if (cw->x5FC != 0) {
        sub_main_func_0031F750();
    }
}

s32 sub_main_func_0031AA30(void) {
    return CameraWork.x678;
}

void cam2view(CAMW *cw) {
    CAMQUAKE *q = cw->qk;
    CAMS *cs;
    s32 i;

    for (i = 3; i > 0; i--, q++) {
        if (q->on != 0) {
            if (--q->time <= 0) {
                q->on = 0;
            }
        }
    }
    cs = &cw->sl[cw->cam_no];
    flvecCopy(cw->eye, cs->eye);
    flvecCopy(cw->tar, cs->tar);
    cw->roll = cs->roll;
    cw->fov = cs->fov;
    cw->x671 = -1;
    if (cw->sl[5].act != 0) {
        cw->x671 = 5;
    } else if (cw->sl[3].act != 0) {
        cw->x671 = 3;
    } else if (cw->sl[4].act != 0) {
        cw->x671 = 4;
    }
    if (cw->x671 >= 0) {
        cs = &cw->sl[cw->x671];
        flvecCopy(lpView, cs->eye);
        flvecCopy(lpView + 3, cs->tar);
        if (cw->x671 == 5) {
            quake_sub(&cw->qk[2]);
        } else if (cw->x671 == 3) {
            quake_sub(&cw->qk[1]);
        }
        RollView(cs->roll);
        SetAngleOfView(cs->fov);
        cw->x5FC = 0;
    } else {
        flvecCopy(lpView, cw->eye);
        flvecCopy(lpView + 3, cw->tar);
        quake_sub(&cw->qk[0]);
        RollView(cw->roll);
        SetAngleOfView(cw->fov);
    }
    set_to_std_cam(cw->x671);
}

void set_to_std_cam(s32 no) {
    CAMS *cs = &CameraWork.sl[0];

    if (no == 5) {
        no = -1;
    }
    if (no >= 0) {
        cs->req = no;
        return;
    }
    cs->req = 0xFF;
}

/* 0x320370: may the pad drive the camera */
s32 sub_main_func_00320370(CAMW *cw) {
    if (game_w.x1DC == 0 && Game_clear_ck(1) == 1) {       /* game_w + 0x41 */
        return 0;
    }
    if (cw->pl->x8C6 != 0) {                               /* PLW 0x81E */
        return 0;
    }
    return (Cockpit_menu_chk() ^ 1) != 0;
}

void cam_sw_set_sub(CAMW *cw) {
    if (sub_main_func_00320370(cw) == 0) {
        cw->sw_x5E6 = 0;
        cw->sw_trg = 0;
        cw->sw_on = 0;
        cw->an_pow = 0;
        cw->an_ang = 0;
    } else {
        cw->sw_on = Psw[0];
        cw->sw_trg = Psw[2];
        cw->sw_x5E6 = Psw[4];
        cw->an_ang = Psw[9];
        cw->an_pow = Psw[11];
    }
}
```

- **[V]** The five pad words are read from 0x6AE0B0 + 0, 4, 8, 0x12, 0x16. That they are Psw[0, 2, 4, 9, 11] holds if Psw is
  0x6AE0B0 (the first read is through the name Psw).
- **[G]** quake_sub (0x3201E0) is "changed" in the 4 Nov note (range table). G's C will shake without the range limit. Fine
  for a first run; not drafted.
- **Callers [D]:** game13, game2 after pl_init and plsel pass 1; move (0x33D7D0) and the lobby per-frame paths pass 0. For
  the host: rt_cam_tick calls CameraMove(0), and CameraMove(1) on the first tick after rt_cam_init.
- The demo-only tick (0x31A9C0, plsel calls it) is cam_sub_demo on slot 5, then eye, tar, roll (0x60) and fov (0x64) of
  that slot straight to lpView and View_move. **[V]** rt_cam_demo_tick is its twin: change `sl[4]` to `sl[CS_DEMO]`.

### 2.3 Hunter-follow camera, set-up: cam_init_sub_std 0x31AA40

Against G **[V]**: the config entry comes from the block's own zoom; fov and fov_d both from the config; no roll_d; no x5F7;
the new bytes are cleared and x7B starts at 3.

```c
void cam_init_sub_std(CAMW *cw, CAMS *cs) {
    CAMD_STD *d = &cw->std;
    PLW *pl = cw->pl;
    f32 in[3];
    f32 o[3];
    s32 a[3];
    FLMAT m;

    cs->req = 0xFF;
    if (cw->area->type != 0) {
        d->cnf = &cam_cnf_chs;              /* 0x41C830 */
    } else {
        d->cnf = &cw->area->u.cnf;
    }
    d->cnfe = &d->cnf->e[d->zoom];
    d->fov = d->fov_d = d->cnf->fov;
    d->roll = d->cnf->roll;
    d->ang2 = pl->ang[1] + 0x7FFF + 1;
    a[0] = 0;
    a[1] = d->ang2;
    a[2] = 0;
    cpRotMatrix(a, (f32 *)&m);
    in[0] = 0;
    in[1] = d->cnfe->y;
    in[2] = d->cnfe->z;
    flvecApplyMat33(o, in, (f32 *)&m);
    d->tar[0] = pl->pos[0];
    d->tar[1] = pl->pos[1] + d->cnfe->tar_y;
    d->tar[2] = pl->pos[2];
    d->eye[0] = d->tar[0] + o[0];
    d->eye[1] = pl->pos[1] + o[1];
    d->eye[2] = d->tar[2] + o[2];
    d->ang = d->ang2;
    flvecCopy(d->eye_d, d->eye);
    flvecCopy(d->tar_d, d->tar);
    d->gnd = GetGroundHit(d->tar);
    d->gflag = -1;
    flvecCopy(d->old, d->eye);
    d->x79 = 0;
    d->hit_h = 0;
    d->x2C = 0;
    d->x68 = 0;
    d->x73 = 0;
    d->x29 = 0;
    d->x2A = 0;
    d->x75 = 0;
    d->x74 = 0;
    d->x77 = 0;
    d->x78 = 0;
    d->x76 = 0;
    d->x7B = 3;
}
```

### 2.4 Hunter-follow camera, pad: std_cam_sw_set_sub 0x31BC80, manual_cam_chk 0x321190, 0x3210C0, BBQcamera_set, WyvernFindPlayer

Against G **[V]**:
- std_cam_sw_set_sub: also off while slot 5 (demo) acts. The "bari" case is PachiTypeCheck(pl) == 1 with sw.now & 8, mask
  **0xC3FF** (G: Pl_bari_ck, 0xF3FF). The fallback uses SoftKeyboard_alive_check (G: Cockpit_chat_chk); a kind 10 hunter
  with flag12 set and flag14 not 2 or 6 keeps buttons 0x88, others 0x08.
- manual_cam_chk: one argument (the hunter). Two more hunter bytes (0x8D5, 0x8B1). The weapon test is gone; instead the
  pad is refused while std.x7A >= 0.

```c
s32 manual_cam_chk(PLW *pl) {
    if (Cockpit_menu_chk() == 1) return 0;
    if (pl->x56E != 0) return 0;            /* PLW 0x536 */
    if (pl->work8C2 != 0) return 0;         /* 0x81A */
    if (PLB(pl, 0x8D5) != 0) return 0;
    if (PLB(pl, 0x8B1) != 0) return 0;
    if (pl->x763 != 0) return 0;            /* 0x6AF */
    if (fishing_cam_chk(pl) != 0) return 0;
    return (s8)sub_main_func_0031C240() < 0;
}

void std_cam_sw_set_sub(CAMW *cw, CAMD_STD *d) {
    PLW *pl;

    if (cw->cam_no == 0 && cw->sl[5].act == 0) {
        pl = cw->pl;
        if (manual_cam_chk(pl) == 1) {
            d->on = cw->sw_on;
            d->trg = cw->sw_trg;
            if (PachiTypeCheck(pl) == 1 && (pl->sw.now & 8)) {
                d->on &= 0xC3FF;
                d->trg &= 0xC3FF;
            }
            return;
        }
        if ((s8)SoftKeyboard_alive_check() == 0) {
            if (pl->kind == 10 && pl->flag12 != 0 && pl->flag14 != 2 && pl->flag14 != 6) {
                d->on = cw->sw_on & 0x88;
                d->trg = cw->sw_trg & 0x88;
            } else {
                d->on = cw->sw_on & 8;
                d->trg = cw->sw_trg & 8;
            }
            return;
        }
    }
    d->trg = 0;
    d->on = 0;
}

/* 0x3210C0: should the camera swing behind the hunter now */
s32 sub_main_func_003210C0(PLW *pl, CAMD_STD *d) {
    if (sub_main_func_003208B0() == 1 && d->x75 != 0) return 1;
    if (d->trg & 8) return 1;
    if (pl->kind == 10 && (d->trg & 0x80) && (pl->sw.now & 0x80) && pl->flag12 != 0
        && pl->flag14 != 2 && pl->flag14 != 6) return 1;
    return 0;
}

void WyvernFindPlayer(PLW *pl) {
    if (pl->id == game_w.master) CameraWork.reset = (s32)pl;
}

void BBQcamera_set(PLW *pl) {
    if (pl->id == game_w.master) {
        CameraWork.std.wall = 0;
        CameraWork.std.ang = pl->ang[1] + 0x2000;
        CameraWork.std.zoom = 2;
    }
}

s32 sub_main_func_0031C240(void) { return CameraWork.std.x7A; }
s32 sub_main_func_0031C250(void) { return CameraWork.std.x7C != 0; }

/* 0x31BBC0 (called from game 0x70E060): the std camera is swinging behind and no special slot has the view */
s32 sub_main_func_0031BBC0(void) {
    if (CameraWork.x671 >= 0) return 0;
    if (CameraWork.cam_no != 0) return 0;
    return CameraWork.std.x77 != 0;
}
```

- **[V]** `pl->sw.now` stands for the halfword at PLW 0x36C; that the first member of PLSW is `now` is from mh2_plw.h's line
  for 0x36C, **[G]** for the member name.
- **[G]** What kinds 1, 5 and 10 are (weapon classes) was not looked up.

### 2.5 Hunter-follow camera, small helpers

All **[V]**. The blend helpers replace code G has inline in each slot.

```c
/* 0x320B70 */
void sub_main_func_00320B70(CAMS *cs, s32 frames) {
    cs->step.b = 1;
    cs->cnt = frames - 1;
    cs->rate = 1.0f / (f32)frames;
}

/* 0x320AB0: ease in / ease out weight of the "from" view; counts the blend down */
f32 sub_main_func_00320AB0(CAMS *cs) {
    f32 t = (f32)cs->cnt * cs->rate;
    f32 r;

    if (t < 0.5f) {
        r = 0.5f * flPow(2.0f * t, 2.0f);
    } else {
        r = 1.0f - 0.5f * flPow(2.0f * (1.0f - t), 2.0f);
    }
    cs->cnt--;
    if (cs->cnt == 0) {
        cs->step.b = 0;
    }
    return r;
}

/* 0x320A10: on an area change look the old area up in the new area's list (16 pairs) and start the blend */
void sub_main_func_00320A10(CAMW *cw, CAMS *cs, CAMAREA *area) {
    s32 f, n;
    u8 *p;

    if (cw->area_chg == 0) {
        return;
    }
    f = 0xF;
    if (area != NULL && (p = area->blend) != NULL) {
        for (n = 16; n != 0; n--, p += 2) {
            if (p[0] == cw->area_old) {
                f = p[1];
                break;
            }
        }
    }
    if (f != 1 && f != 0) {
        sub_main_func_00320B70(cs, f);
    } else {
        cs->step.b = 0;
    }
}

/* 0x320BB0 */
s16 sub_main_func_00320BB0(f32 *a, f32 *b) {
    return (s16)(s32)(10430.378f * flArcTan2(a[0] - b[0], a[2] - b[2]));
}

/* 0x320C10: how far to turn this frame. diff = (hunter's back - camera yaw) as 0..0xFFFF. Nothing inside lo of straight
 * behind, nothing past hi, a smooth bump in between; the far side mirrors it. */
s32 sub_main_func_00320C10(u32 diff, f32 lo, f32 hi, f32 k) {
    f32 x = (f32)diff;

    if (x <= lo) {
        return 0;
    }
    if (!(x < hi)) {
        if (x <= 65536.0f - hi) return 0;
        if (!(x < 65536.0f - lo)) return 0;
        diff = 0x10000 - diff;
        k = -k;
    }
    x = (f32)(s32)diff;
    return (s32)(k * ((1.0f / 65536.0f) * ((x - lo) * (x - lo)) * ((1.0f / 65536.0f) * ((hi - x) * (hi - x)))));
}

/* 0x31C0E0: ground height under pos; when the hunter stands above that ground, look again from 150 higher */
f32 sub_main_func_0031C0E0(f32 *pos, PLW *pl) {
    f32 p[3];
    f32 g = GetGroundHit(pos);

    if (pl->pos[1] <= g) {
        return g;
    }
    flvecCopy(p, pos);
    p[1] += 150.0f;
    return GetGroundHit(p);
}

/* 0x31BF80: G's func_001DACA0 (water camera) on MH2's fields */
s32 sub_main_func_0031BF80(CAMD_STD *d) {
    PLW *pl = CameraWork.pl;
    s32 lvl = 0;

    if (pl->flag14 == 2) {
        d->x29 = 0;
        return 0;
    }
    if (pl->st == 2) {
        lvl = 1;
        if (pl->pos[1] < pl->work5A4 - 10.0f) {             /* PLW 0x56C */
            lvl = 2;
            if (!(pl->pos[1] <= 300.0f + GetGroundHit(pl->pos))) {
                lvl = 3;
            }
        }
    }
    switch (d->x29) {
    case 0:
        if (lvl < 3) {
            d->x2A = 4;
            return 0;
        }
        d->x2A--;
        if (d->x2A > 0) return 0;
        d->x29++;
        /* fall through */
    case 1:
        if (lvl & 1) {
            d->x2A = 0xF;
            return 1;
        }
        d->x2A--;
        if (d->x2A > 0) return 1;
        d->x29 = 0;
        return 0;
    default:
        return 0;
    }
}

/* 0x320DA0: -1 no weapon action; else 1 for the listed acts, 0 for the rest */
s32 sub_main_func_00320DA0(PLW *pl) {
    if (sub_main_func_0031C250() == 1) return -1;
    if (pl->flag12 == 0) return -1;
    if (pl->kind == 1 || pl->kind == 5) {
        if (!(pl->sw.now & 8)) return -1;
        if ((s16)act_ck(pl, 0, 0)) return 1;
        if ((s16)act_ck(pl, 1, 0)) return 1;
        if ((s16)act_ck(pl, 1, 4)) return 1;
        if ((s16)act_ck(pl, 1, 5)) return 1;
        if ((s16)act_ck(pl, 1, 1)) return 1;
        if ((s16)act_ck(pl, 1, 6)) return 1;
        return (s16)act_ck(pl, 1, 2) != 0;
    }
    if (pl->kind == 10) {
        if (!(pl->sw.now & 0x80)) return -1;
        if ((s16)act_ck(pl, 1, 1)) return 1;
        if ((s16)act_ck(pl, 1, 9)) return 1;
        if ((s16)act_ck(pl, 1, 0xB)) return 1;
        if ((s16)act_ck(pl, 1, 0xF)) return 1;
        if ((s16)act_ck(pl, 1, 5)) return 1;
        if ((s16)act_ck(pl, 1, 7)) return 1;
        if ((s16)act_ck(pl, 1, 0)) return 1;
        if ((s16)act_ck(pl, 1, 0xE)) return 1;
        if ((s16)act_ck(pl, 1, 8)) return 1;
        return (s16)act_ck(pl, 1, 0xA) != 0;
    }
    return -1;
}

/* 0x31C160 */
void sub_main_func_0031C160(CAMD_STD *d, PLW *pl) {
    s32 s = (s8)sub_main_func_00320DA0(pl);

    if (s < 0) {
        d->x7B = 3;
    } else if (d->x7A < 0) {
        if (pl->kind == 10) {
            d->x7B--;
        } else if (s == 1) {
            d->x7B--;
        }
        if (d->x7B > 0) {
            s = -1;
        }
    }
    d->x7A = s;
    d->x7C = 0;
    if (game_w.x1DC == 0 && func_734640(pl) == 1) {     /* game_w + 0x41 */
        d->x7C = 1;
    }
}

/* game 0x734640: flag14 == 2 with flag15 one of 2, 5, 7, 14 */
s32 func_734640(PLW *pl) {
    if (pl->flag14 != 2) return 0;
    return pl->flag15 == 0xE || pl->flag15 == 7 || pl->flag15 == 5 || pl->flag15 == 2;
}

/* 0x3208B0 / 0x320840 */
s32 sub_main_func_00320840(PLW *pl) {
    if (pl->flag14 == 0 && pl->flag15 >= 0x27 && pl->flag15 < 0x2C) return 1;
    if (pl->flag14 == 0 && pl->flag15 >= 0x77 && pl->flag15 < 0x79) return 1;
    return 0;
}
s32 sub_main_func_003208B0(void) {
    return sub_main_func_00320840(&player_work[game_w.master]);
}

/* 0x31BE10: with the lock allowed, when a wall stands between the wanted target and the wanted eye (more than 50 from the
 * wanted eye on the ground plane): 15 frames of the close camera, zoom level 1, and (no hold running) the yaw turned to the
 * line from the hunter to the point at PLW 0x568 */
void sub_main_func_0031BE10(CAMW *cw, CAMD_STD *d) {
    f32 v[3];
    PLW *pl;

    if (d->x74 == 15) {
        if (sub_main_func_0031C250() != 1) {
            d->x74--;
        }
        return;
    }
    if (d->x74 != 0) {
        d->x74--;
        if (d->trg & 0x3000) {
            d->x74 = 0;
        }
    }
    if (sub_main_func_0031C250() != 1) return;
    if (sub_main_func_00330570(28.0f, d->tar_d, d->eye_d, v, 0x8009) == 0) return;
    v[0] -= d->eye_d[0];
    v[2] -= d->eye_d[2];
    if (v[0] * v[0] + v[2] * v[2] <= 2500.0f) return;
    pl = cw->pl;
    d->x74 = 15;
    d->zoom = 1;
    SubVector(v, &pl->work5A0, pl->pos);                /* PLW 0x568 as a point */
    if (d->x76 == 0) {
        d->ang = (s16)(s32)(10430.378f * flArcTan2(v[0], v[2]));
    }
}
```

- **[G]** That PLW 0x568 is the lock target's position: it is used as three floats; mh2_plw.h has it as `work5A0` (one f32).
  What the point is was not checked in the player code.
- **[G]** The (s16) casts on act_ck stand for the 16-bit sign extension the code does after each call.

### 2.6 Hunter-follow camera, per frame: cam_sub_std 0x31AC00 (4024 bytes)

Written from the asm top to bottom; every branch below was read **[V]**. What changed against G's cam_sub_std, in order:
- Zoom buttons act on std.zoom; a zoom change sets the hold timer x76 = 8. Config entry: water camera 0x41C970, close
  camera 0x41C930 with fov 70 degrees while x74 is set, else e[zoom] (e[4] in state 1 at zoom 2). No x5F7 states.
- Yaw: pad turn is **0x47E** per frame (G 950) and sets x76 = 8; coming back from slot 1 (cam_old 1) no longer snaps the yaw;
  the reset (0x3210C0) sets x77 and x76 = 20; a new **auto turn** (0x320C10) runs when no water, weapon state >= 0 and
  game_w+0x27 is 0, and it asks for slot 1 (x78); holding button 8 with pl_flag_ck(pl, 8) turns gently instead of snapping.
- Yaw easing is always signed 1/4. The reset flag x77 clears within 0x1000 of the goal.
- Coming back from slot 1 with no request: start a blend (frame count at 0x41CDC8) and pick the zoom level whose height is
  nearest to slot 1's eye height.
- First frame of the slot (mode 0): snap eye, target, fov.
- fov eases 1/20 per frame (G 1/2). Ground step limit 210 (G 100); the eye-over-ground limit is 256 after a lift.
- New eye logic with the wall line test: free eye (ease y 1/8, x and z direct), or **pulled in** (x75) to the hit point;
  while pulled in, the eye is re-placed on the line at zoom distance when it can, and the yaw follows the eye.
- New: pulled-in eye pushes the target forward to keep the wanted distance; looking up steeper than 30 degrees lowers the target.
- Blend through the shared helpers; ends with 0x31FBA0.

```c
extern f32 push00[];        /* 0x41D2D0 (data map name; three floats added to the hunter's position) */
extern s16 D_0041CDC8;      /* frames of the blend back from slot 1 */
extern CAMCNFE D_0041C930;  /* close camera entry (data map: stage_camera_data_ex) */
extern CAMCNFE D_0041C970;  /* water camera entry */
void k_HitEmCamera(f32 *, f32 *);

void cam_sub_std(CAMW *cw, CAMS *cs) {
    CAMD_STD *d;
    PLW *pl;
    CAMAREA *area;
    CAMS *o2;
    FLMAT m;
    f32 in[3], o[3], v[3], hit[3], p[3], q[3];
    s32 a[3];
    f32 lim, g, t, dx, dz, s, want2, have2, have, xx, yy, zz, all, best, y;
    s32 e, k, i, bi, req1;
    u32 u;
    u8 r, zoom0, h1;

    if (cw->cam_no != 0) {
        cs->act = 0;
        cs->mode.b = 0;
        cs->step.b = 0;
        return;
    }
    cs->act = 1;
    d = &cw->std;
    cw->x5FC = 1;
    cw->x5F8 = 1.0f;
    pl = cw->pl;
    area = cw->area;
    sub_main_func_0031C160(d, pl);
    std_cam_sw_set_sub(cw, d);
    flvecCopy(d->old, d->eye);
    d->fov_d = d->cnf->fov;
    if (area->type != 0) {
        d->cnf = &cam_cnf_chs;
    } else {
        d->cnf = &area->u.cnf;
    }

    /* which zoom entry */
    if (sub_main_func_0031BF80(d) == 1) {
        e = 7;
        d->cnfe = &D_0041C970;
    } else if (d->x74 != 0) {
        e = 6;
        d->cnfe = &D_0041C930;
        d->fov_d = 1.2217305f;                  /* 70 degrees */
    } else {
        zoom0 = d->zoom;
        if (game_w.x0F == 0) {
            if ((d->trg & 0x1000) && zoom0 > 0) d->zoom = zoom0 - 1;
            if ((d->trg & 0x2000) && d->zoom < 3) d->zoom++;
        } else {
            if ((d->trg & 0x2000) && zoom0 > 0) d->zoom = zoom0 - 1;
            if ((d->trg & 0x1000) && d->zoom < 3) d->zoom++;
        }
        if (zoom0 != d->zoom) {
            d->x76 = 8;
        }
        if (pl->st == 1 && d->zoom == 2) {
            e = 4;
            d->cnfe = &d->cnf->e[4];
        } else {
            d->cnfe = &d->cnf->e[d->zoom];
            e = d->zoom;
        }
    }

    /* wanted yaw */
    req1 = 0;
    if (cw->reset != 0) {
        d->wall = 0;
        d->ang = pl->x3A8 + 0x7FFF + 1;         /* PLW 0x3AC */
    } else if ((r = cs->req) != 0xFF) {
        cs->req = 0xFF;
        o2 = &cw->sl[r];
        d->ang = d->ang2 = sub_main_func_00320BB0(o2->eye, o2->tar);
    } else if (cw->cam_old != 0 && cw->cam_old != 1) {
        d->ang = d->ang2 = sub_main_func_00320BB0(cw->eye, cw->tar);
    } else if (d->on & 0xC00) {
        k = game_w.x0F == 2 ? -0x47E : 0x47E;
        if (d->on & 0x800) d->ang = d->ang + k;
        if (d->on & 0x400) d->ang = d->ang - k;
        d->x76 = 8;
    } else if (sub_main_func_003210C0(pl, d) != 0) {
        d->ang = pl->ang[1] + 0x7FFF + 1;
        d->x77 = 1;
        d->x76 = 0x14;
        req1 = d->x78;
    } else if (d->x29 == 0 && d->x7A >= 0 && GWB(0x27) == 0) {
        u = (u16)((pl->ang[1] ^ 0x8000) - d->ang);
        if (d->x7A == 0) {
            d->ang = d->ang + sub_main_func_00320C10(u, 4096.0f, 26624.0f, 0.00021701389f);
        } else {
            d->ang = d->ang + sub_main_func_00320C10(u, 0.0f, 26624.0f, 0.00021701389f);
        }
        req1 = 1;
    } else if (d->on & 8) {
        if (pl_flag_ck(pl, 8) != 0) {
            u = (u16)((pl->ang[1] ^ 0x8000) - d->ang);
            d->ang = d->ang + sub_main_func_00320C10(u, 4096.0f, 26624.0f, 0.00013563368f);
        }
    } else if (d->wall != 0) {
        d->ang = d->ang + (s16)((s16)((pl->ang[1] ^ 0x8000) - d->ang) >> 3);
        d->wall = 0;
    }
    d->x78 = req1;
    d->ang2 = d->ang2 + (s16)((s16)(d->ang - d->ang2) >> 2);
    if (d->x77 != 0) {
        u = (u16)(d->ang - d->ang2);
        if (u < 0x1000 || u >= 0xF001) {
            d->x77 = 0;
        }
    }

    /* back from slot 1: blend, and take the zoom level nearest to its height */
    if (cw->cam_old == 1 && d->x78 == 0) {
        sub_main_func_00320B70(cs, D_0041CDC8);
        SubVector(v, cw->sl[1].eye, pl->pos);
        best = 100000000.0f;
        bi = 0;
        for (i = 1; i < 4; i++) {
            y = d->cnf->e[i].y - v[1];
            y = y * y;
            if (!(best <= y)) {
                best = y;
                bi = i;
            }
        }
        d->zoom = bi;
        e = bi;
        d->cnfe = &d->cnf->e[bi];
    }

    /* wanted target and eye */
    in[0] = 0;
    if (pl->flag604 != 3 && pl->flag604 != 0) {             /* PLW 0x588 */
        in[1] = 400.0f;
        in[2] = 400.0f;
        d->tar_d[1] = 100.0f + pl->pos[1];
    } else if (pl->flag604 != 0 || act_ck(pl, 0, 0x11) != 0 || act_ck(pl, 0, 0x1B) != 0
               || act_ck(pl, 0, 0x1E) != 0 || act_ck(pl, 0, 0x3A) != 0) {
        in[1] = 20.0f;
        in[2] = d->cnfe->z;
        d->tar_d[1] = 30.0f + pl->pos[1];
    } else {
        in[1] = d->cnfe->y;
        in[2] = d->cnfe->z;
        d->tar_d[1] = pl->pos[1] + d->cnfe->tar_y;
    }
    d->tar_d[0] = pl->pos[0];
    d->tar_d[2] = pl->pos[2];
    a[0] = 0;
    a[1] = d->ang2;
    a[2] = 0;
    cpRotMatrix(a, (f32 *)&m);
    flvecApplyMat33(o, in, (f32 *)&m);
    d->eye_d[0] = d->tar_d[0] + o[0];
    d->eye_d[1] = pl->pos[1] + o[1];
    d->eye_d[2] = d->tar_d[2] + o[2];
    if (cs->mode.b == 0) {
        cs->mode.b++;
        flvecCopy(d->eye, d->eye_d);
        flvecCopy(d->tar, d->tar_d);
        d->fov = d->fov_d;
    }
    d->tar[0] = d->tar_d[0];
    d->tar[2] = d->tar_d[2];
    d->tar[1] = d->tar[1] + 0.5f * (d->tar_d[1] - d->tar[1]);
    if (sub_main_func_0031C250() == 1) {
        AddVector(p, pl->pos, push00);
        if (sub_main_func_00330570(33.0f, p, d->tar, hit, 4) != 0) {
            flvecCopy(d->tar, hit);
        }
    }
    d->fov = d->fov + 0.05f * (d->fov_d - d->fov);

    /* ground under the target and under the wanted eye */
    lim = 100.0f;
    g = GetGroundHit(d->tar_d);
    if (-(g - d->gnd) < 210.0f) {
        d->gflag = 0;
        d->gnd = g;
        if (d->x79 != 0) {
            lim = 256.0f;
            d->x79 = 0;
        }
    } else {
        switch (d->gflag) {
        case 0:
            d->gflag = 1;
            /* fall through */
        case 1:
            lim = 256.0f;
            break;
        default:
            d->gflag = 0;
            d->gnd = g;
            break;
        }
        d->x79 = 0;
    }
    g = sub_main_func_0031C0E0(d->eye_d, pl);
    if (g - d->eye_d[1] < lim) {
        g = g + d->cnfe->gnd;
        if (!(g <= d->eye_d[1])) {
            d->eye_d[1] = g;
            d->x79 = 1;
        } else {
            d->gflag = -1;
        }
    }

    /* the eye */
    if (d->x29 != 0) {                          /* water */
        d->x75 = 0;
        d->eye[1] = d->eye[1] + 0.25f * (d->eye_d[1] - d->eye[1]);
        d->eye[0] = d->eye_d[0];
        d->eye[2] = d->eye_d[2];
    } else if (d->x75 == 0) {                   /* free */
        h1 = sub_main_func_00330570(28.0f, d->eye, d->eye_d, hit, 0x8009);
        d->wall = sub_main_func_00330570(28.0f, d->tar, d->eye_d, hit, 0x8009);
        if (h1 != 0 && d->wall != 0) {
            d->eye[0] = hit[0];
            d->eye[1] = hit[1];
            d->eye[2] = hit[2];
            d->x75 = 1;
            d->x76 = 8;
        } else {
            d->eye[1] = d->eye[1] + 0.125f * (d->eye_d[1] - d->eye[1]);
            d->eye[0] = d->eye_d[0];
            d->eye[2] = d->eye_d[2];
        }
    } else {                                    /* pulled in */
        flvecCopy(p, d->tar);
        if (d->eye_d[1] < p[1]) {
            p[1] = 0.5f * (p[1] + d->eye_d[1]);
        }
        if (sub_main_func_00330570(28.0f, p, d->eye_d, hit, 0x8009) != 0) {
            if (d->x76 != 0) {
                d->eye[0] = hit[0];
                d->eye[1] = hit[1];
                d->eye[2] = hit[2];
                d->old[0] = hit[0];
                d->old[1] = hit[1];
                d->old[2] = hit[2];
            } else {
                s = d->cnfe->z;
                dz = d->eye[2] - d->tar[2];
                dx = d->eye[0] - d->tar[0];
                have2 = dx * dx + dz * dz;
                if (!(have2 <= s * s)) {
                    s = s / flSqrt(have2);
                    q[0] = d->tar[0] + dx * s;
                    q[1] = d->eye[1];
                    q[2] = d->tar[2] + dz * s;
                    d->wall = sub_main_func_00330570(28.0f, d->tar, q, hit, 0x8009);
                    if (d->wall != 0) {
                        flvecCopy(d->eye, hit);
                    } else {
                        flvecCopy(d->eye, q);
                    }
                }
                if (d->x78 == 0) {
                    d->ang = sub_main_func_00320BB0(d->eye, d->tar);
                }
            }
        } else {
            d->x75 = 0;
        }
    }
    if (d->x76 != 0) {
        d->x76--;
    }

    /* out of monsters and walls */
    if (d->x75 == 0) {
        if (d->x29 == 0) {
            k_HitEmCamera(d->eye, d->old);
            k_HitWallCamera(d->eye, d->old, &d->hit_h);
        } else {
            p[0] = d->tar[0];
            p[1] = d->eye[1];
            p[2] = d->tar[2];
            if (sub_main_func_00330570(28.0f, p, d->eye, hit, 0x8009) != 0) {
                flvecCopy(d->eye, hit);
                d->ang = d->ang + 0x400;
            }
        }
    }
    if (sub_main_func_00330570(28.0f, d->eye, d->eye_d, hit, 0x8009) != 0) {
        SubVector(v, d->eye, d->tar);
        t = 150.0f + d->cnfe->z;
        if (!(v[0] * v[0] + v[2] * v[2] <= t * t)) {
            flvecCopy(d->eye, d->eye_d);
            flvecCopy(d->old, d->tar_d);
            k_HitEmCamera(d->eye, d->old);
            k_HitWallCamera(d->eye, d->old, &d->hit_h);
        }
    }

    /* pulled-in eye at zoom entries 1..4: push the target forward to the wanted distance */
    if (d->x75 != 0 && e > 0 && e < 5) {
        dx = d->tar_d[0] - d->eye_d[0];
        dz = d->tar_d[2] - d->eye_d[2];
        want2 = dx * dx + dz * dz;
        dx = d->tar[0] - d->eye[0];
        dz = d->tar[2] - d->eye[2];
        have2 = dx * dx + dz * dz;
        if (!(want2 <= have2)) {
            have = flSqrt(have2);
            if (!(have <= 0.0f)) {
                s = flSqrt(want2) / have;
                d->tar[0] = d->eye[0] + dx * s;
                d->tar[2] = d->eye[2] + dz * s;
            }
        }
    }

    /* eye over the ground; target not more than 30 degrees above the eye */
    g = sub_main_func_0031C0E0(d->eye, pl) + d->cnfe->gnd;
    if (!(g <= d->eye[1])) {
        d->eye[1] = g;
    }
    if (d->eye[1] < d->tar[1]) {
        SubVector(v, d->tar, d->eye);
        xx = v[0] * v[0];
        yy = v[1] * v[1];
        zz = v[2] * v[2];
        all = zz + (xx + yy);
        if (!(all <= 0.0f)) {
            if (!(0.75f <= (xx + zz) / all)) {
                d->tar[1] = d->eye[1] + flSqrt(xx + zz) * 0.57735026f;
            }
        }
    }

    sub_main_func_00320A10(cw, cs, area);
    sub_main_func_0031BE10(cw, d);
    flvecCopy(cs->eye, d->eye);
    flvecCopy(cs->tar, d->tar);
    switch (cs->step.b) {
    case 0:
        cs->roll = d->roll;
        cs->fov = d->fov;
        break;
    case 1:
        flvecCopy(cs->eye_f, cw->eye);
        flvecCopy(cs->tar_f, cw->tar);
        cs->roll_f = cw->roll;
        cs->fov_f = cw->fov;
        cs->step.b++;
        /* fall through */
    case 2:
        t = sub_main_func_00320AB0(cs);
        cpInterVector(cs->eye, cs->eye_f, cs->eye, t);      /* argument order as cam_nm.c writes its calls */
        cpInterVector(cs->tar, cs->tar_f, cs->tar, t);
        cs->roll = cs->roll_f * t + d->roll * (1.0f - t);
        cs->fov = cs->fov_f * t + d->fov * (1.0f - t);
        break;
    }
    sub_main_func_0031FBA0(cw, cs);
}
```

Marks on the draft:
- **[V]** Every condition, constant and field in it. Float constants were worked out from the instruction words by hand:
  4096, 26624, 1/4608, 1/7373 (the two auto turn gains), 1e8, 400, 20, 30, 100, 33, 28, 0.05, 210, 256, 0.25, 0.125, 150,
  0.75, 0.57735 (tan 30), 70 degrees.
- **[G]** Local variable types and the exact C shapes (this is a reading aid that should behave the same, not a matching
  attempt). In the pulled-in branch the draft reuses `s` for two things; the asm keeps them apart.
- **[G]** `if (zoom0 != d->zoom)`: the asm compares the old level, widened to 16 bits, with the new byte. Same thing for 0..3.
- **[G]** game_w + 0x27 has no name; what it switches (the auto turn off) may be an option. Not looked up.
- **Not in the draft:** nothing was left out on purpose. The one stretch I am least sure of is the pulled-in branch
  (eye re-placed at zoom distance): read twice, but its purpose is a guess.

### 2.7 The view's last step: 0x31FBA0 and 0x31FD70 (hunter's head kept in view)

**[V]** as a reading; the draft is less certain than 2.6 because of the library calls (their argument meanings are by name).
0x31FBA0 always writes vec = tar - eye. Then, only when 0x31FD70 says the head joint (20, or 2 when 20 is behind the camera)
is below the eye height and in front of the camera: it builds the view matrix, the two frustum edge directions for half the
screen height 224, and if the head is above the top edge it turns the view direction up by that angle (target = eye +
turned vec). **Leaving the second half out only loses that tilt.**

```c
s32 sub_main_func_0031FD70(f32 *out, PLW *pl, CAMS *cs) {
    f32 v[3];

    flvecCopy(out, &(*get_joint_wmat(pl, 20))[3][0]);
    if (!(out[1] < cs->eye[1])) return 0;
    SubVector(v, out, cs->eye);
    if (!(flvecInnerProduct(cs->vec, v) <= 0.0f)) return 1;
    flvecCopy(out, &(*get_joint_wmat(pl, 2))[3][0]);
    SubVector(v, out, cs->eye);
    if (flvecInnerProduct(cs->vec, v) <= 0.0f) return 0;
    return 1;
}

void sub_main_func_0031FBA0(CAMW *cw, CAMS *cs) {
    FLMAT view, inv, rot;
    f32 head[3], eye[3], top[3], bot[3], v[3], axis[3];
    f32 sn, cn, k, a, b;

    SubVector(cs->vec, cs->tar, cs->eye);
    if (sub_main_func_0031FD70(head, cw->pl, cs) != 1) return;
    sub_main_func_00377BD0(cs->up, cs->eye, cs->tar, cs->roll);
    flmatMakeLookAt((f32 *)&view, cs->eye, cs->tar, cs->up);
    flmatInvert((f32 *)&inv, (f32 *)&view);
    flSinCos(&sn, &cn, 0.5f * cs->fov);
    k = -(224.0f * (cn / sn));
    flvecCopy(eye, cs->eye);
    top[0] = 0; top[1] = k; top[2] = 224.0f;
    flvecApplyMat33_2(top, (f32 *)&inv);
    flvecNormalize(top);
    bot[0] = 0; bot[1] = -224.0f; bot[2] = k;
    flvecApplyMat33_2(bot, (f32 *)&inv);
    flvecNormalize(bot);
    SubVector(v, head, eye);
    a = flvecInnerProduct(v, top);
    if (a <= 0.0f) return;
    b = flvecInnerProduct(v, bot);
    flvecOuterProduct(axis, bot, top);
    flmatInit((f32 *)&rot);
    CngNetAQcommandSort((f32 *)&rot, axis, flArcTan2(a, b));   /* sub_main 0x337C30: axis + angle to a matrix; the name is a wrong pairing */
    flvecApplyMat33(axis, cs->vec, (f32 *)&rot);
    AddVector(cs->tar, cs->eye, axis);
}
```

- **[V]** Call order, constants (224, 0.5), which buffers go where. **[G]** which of flSinCos's two outputs is the sine;
  the argument meanings of flmatMakeLookAt, flvecApplyMat33_2 and the function mislabelled CngNetAQcommandSort (it calls
  flQuatSetRot2 then flQuatCnv, so "rotation about an axis" **[V]**, argument roles **[G]**).

### 2.8 Out of walls: k_HitWallCamera 0x323040, k_HitEmCamera 0x323160

- k_HitWallCamera **[V]**: returns at once when bit 1 of CameraMove's argument is set; one offset + radius entry at 0x41CE40
  (data map: push01) instead of G's table loop; mask always 0x8001 (no gate_open case).
- k_HitEmCamera **[V]** for its head only: two arguments (G three), returns at once when bit 0 is set, skips monsters whose
  stage (EMW 0x680) is not game_w.stage. The rest (0x808 bytes) was **not read**. G's C (camr5_nm.c) with the third argument
  dropped is the stand-in: **[G]**.

```c
extern f32 push01[][4];     /* 0x41CE40 */

f32 k_HitWallCamera(f32 *cam, f32 *tar, f32 *dist) {
    f32 a[3], b[3], c[3];

    if (sub_main_func_0031AA30() & 2) {
        return 0.0f;
    }
    a[0] = tar[0] + push01[0][0];
    a[1] = tar[1] + push01[0][1];
    a[2] = tar[2] + push01[0][2];
    b[0] = cam[0] + push01[0][0];
    b[1] = cam[1] + push01[0][1];
    b[2] = cam[2] + push01[0][2];
    SetVector(c, cam[0], cam[1], cam[2]);
    if ((u8)GetWallHitBit2(push01[0][3], a, b, cam, 0x8001) > 0) {
        *dist = flvecCalcDistance(c, cam);
    } else {
        *dist = 0.0f;
    }
    return 0.0f;
}
```

### 2.9 Stage and area change: StageCamInit 0x320580, SetAreaData 0x320600, 0x320A10, cam_sub_stg 0x31C800

How I read "stage/area change": the stage's camera data is set up once per stage, and during play the camera area under
the hunter changes. Both ends:

- **Stage start.** LoadCameraData (host) then SetCameraData, CameraInit, StageCamInit. StageCamInit **[V]**: if data is NULL
  build the default area (0x3204B0, already in camarea03.c under VERSION_MH2), then copy the data's four halfwords at 0x04
  and four words at 0x0C to CameraWork 0x390..0x3A7. Same as G with the offsets moved by -0x200:

```c
void StageCamInit(CAMW *cw, u8 no) {
    u8 *d;

    if (cw->data == 0) {
        default_area_data(cw);
    }
    d = cw->data;
    EH(cw, 0x390) = EH(d, 0x4);
    EH(cw, 0x392) = EH(d, 0x6);
    EH(cw, 0x394) = EH(d, 0x8);
    EH(cw, 0x396) = EH(d, 0xA);
    EW(cw, 0x398) = EW(d, 0xC);
    EW(cw, 0x39C) = EW(d, 0x10);
    EW(cw, 0x3A0) = EW(d, 0x14);
    EW(cw, 0x3A4) = EW(d, 0x18);
}
```

  In camarea03.c that is `CWO(0x590)` and so on once the macro exists, with no other change: a byte-match candidate.
  0x3204B0 **[V]** for the asm (header 0x102, 1 x 1 grid of 20000, 400, 2400, 1.0, 0.75); that camarea03.c's MH2 form
  writes the same is **[D]** (I only read that file's G tail). It calls 0x320470 (the copy helper;
  mh2_map.csv's name for it is a wrong pairing) and stores the pointer at 0x388.
- **Area change during play.** CameraMove (2.2) sets area_old, area_no, area_chg and the cam_no (0 or 2). SetAreaData is
  matched already (camarea05.c, **[D]**). The std camera starts its blend through 0x320A10 (2.5).
- **cam_sub_stg (0x31C800, 1848 bytes): not drafted.** I read its head and listed every field it touches. **[V]**: it runs
  only when cam_no == 2; an area of type 0 sends cam_no back to 0; it clears mode as a halfword; its work is CameraWork +
  0x470 with roll 0x18, fov 0x1C, vx 0x20, vy 0x22, ax 0x28, ay 0x2A; blend from / to and rate, cnt are in the slot head;
  rail position at 0x64C / 0x650 / 0x654; it calls 0x320A10 and 0x320AB0 for the blend, and GetPanTarget, GetRailTarget,
  GetRailCamPos, CamRailMove, CamRailPoint, RollAngleRail, ZoomBaseAngleRail, ZoomRateCalc as G does. **[G]** So G's
  cam_sub_stg (cam_nm.c) moved onto the MH2 fields, with its inline blend replaced by the two helpers, should be close.
  The `--quest 1014` stage (110) uses the default follow area, so the first hunt does not need it.

### 2.10 Quest-clear camera request: 0x3239B0 (wrappers 0x323C90, 0x323CA0), 0x31E0A0, 0x31E0C0, DemoCameraRequest 0x31E080

Against G's QuestClearCameraRequest (camq0.c), all **[V]** unless marked:
- It takes an argument: 0 = plain request (wrapper 0x323C90), 1 = only replace a demo camera that is already running with
  another number (wrapper 0x323CA0). Who calls which wrapper was **not looked up**.
- G's `quest_w.x40 & 1` test is replaced: three bytes at quest_w + 0x541..0x543, scanned from the last; the first that is
  not 0xFF indexes 8-byte entries at quest_w + 0x160 (word 0 = flags, halfword 4 = a monster kind). The request goes on only
  if flags & 5, and, when quest_w.x3C (MH2 0x24) is set, only if that monster's kind is the entry's kind. If all three are
  0xFF the test is skipped. **[G]** These look like the quest's goals (up to three) with their kill flags.
- The fallback monster (quest_w.xB0, MH2 0x98) must be kind 7, 50, 2, 36, 71 or 55 (G: 7, 50, 2, 36).
- Stage test: game_w.stage (16 bits) against the monster's EMW 0x680.
- Kinds 59, 60, 54, 64, 65: camera 7 when quest_w.x34 (MH2 0x1C) is 0. Kind 55: camera 0x87. Kinds 71, 36, 2: 0x8A.
  Kinds 50, 7: 0x86, and only when sub_main 0x379AC0 returns 12 (G tests game_w.stage == 12; **[G]** that function maps the
  stage to its old number). Kinds 46, 21: not while flag14 == 5 with flag15 == 2, else the table.
- Table: byte at 0x41CE60 indexed by the species byte (sub_main 0x3BC090 = first byte of the entry at 0x44C800[kind], our
  em_species_tbl). 0xFF = none. No "past the end" rule like G's.
- The request itself (0x31E0A0): demo_req, demo_arg, slot 5's x73 = 2, then 0x33E490 which sets lpPit[0xA9] = 1 (G lpPit[0x95]).

```c
extern u8 quest_clear_camera_tbl[];     /* 0x41CE60, by species */
extern u8 *em_species_tbl[];            /* 0x44C800 */
extern u8 *lpPit;
s32 sub_main_func_00379AC0(void);

void DemoCameraRequest(s8 no, s32 arg) {
    CameraWork.demo_req = no;
    CameraWork.demo_arg = arg;
    CameraWork.sl[5].x73 = 0;
}

/* 0x31E0A0: a request the player may skip */
void sub_main_func_0031E0A0(s32 no, s32 arg) {
    CameraWork.demo_req = no;
    CameraWork.demo_arg = arg;
    CameraWork.sl[5].x73 = 2;
    lpPit[0xA9] = 1;                    /* sub_main 0x33E490 */
}

void DemoCameraCancel(void) {
    CameraWork.sl[5].mode.b = 0;
    CameraWork.demo.no = 0;
    CameraWork.demo.state = 0;
    CameraWork.demo.arg = 0;
    CameraWork.sl[5].x73 = 0;
    CameraWork.demo_req = 0;
}

s8 DemoCameraCheck(void) {
    return CameraWork.demo.state;
}

/* 0x31E170 */
s32 sub_main_func_0031E170(void) {
    return (CameraWork.sl[5].x73 & 2) != 0;
}

/* 0x31E0C0: only when a demo camera with another number is running: stop it and ask for this one */
void sub_main_func_0031E0C0(s32 no, s32 arg) {
    if (DemoCameraCheck() != 0 && CameraWork.demo.no != no) {
        DemoCameraCancel();
        sub_main_func_0031E0A0(no, arg);
    }
}

typedef struct QCLR { s32 flags; u16 kind; u16 _pad6; } QCLR;   /* quest_w + 0x160, 8 bytes each: names are mine */

void sub_main_func_003239B0(s32 mode) {
    u8 *qw = (u8 *)&quest_w;
    u8 *e;
    s32 i, cam;
    QCLR *c;

    for (i = 2; i >= 0; i--) {
        if (qw[0x541 + i] != 0xFF) {
            c = (QCLR *)(qw + 0x160) + qw[0x541 + i];
            if (!(c->flags & 5)) return;
            if (quest_w.x3C != 0 && ((u8 *)quest_w.x3C)[2] != c->kind) return;
            break;
        }
    }
    e = (u8 *)quest_w.x3C;
    if (e == 0) {
        e = (u8 *)quest_w.xB0;
        if (e == 0) return;
        if (e[2] != 7 && e[2] != 50 && e[2] != 2 && e[2] != 36 && e[2] != 71 && e[2] != 55) return;
    }
    if (game_w.stage != *(u16 *)(e + 0x680)) return;
    switch (e[2]) {
    case 7:
    case 50:
        if ((u16)sub_main_func_00379AC0() != 0xC) return;
        if (quest_w.x34 != 0) return;
        cam = 0x86;
        break;
    case 2:
    case 36:
    case 71:
        if (quest_w.x34 != 0) return;
        cam = 0x8A;
        break;
    case 55:
        if (quest_w.x34 != 0) return;
        cam = 0x87;
        break;
    case 54:
    case 59:
    case 60:
    case 64:
    case 65:
        if (quest_w.x34 != 0) return;
        cam = 7;
        break;
    case 21:
    case 46:
        if (e[0x14] == 5 && e[0x15] == 2) return;
        /* fall through */
    default:
        cam = quest_clear_camera_tbl[*em_species_tbl[e[2]]];
        if (cam == 0xFF) return;
        break;
    }
    if (mode == 0) {
        sub_main_func_0031E0A0(cam, (s32)e);
    } else {
        sub_main_func_0031E0C0(cam, (s32)e);
    }
}

void sub_main_func_00323C90(void) { sub_main_func_003239B0(0); }    /* G's QuestClearCameraRequest */
void sub_main_func_00323CA0(void) { sub_main_func_003239B0(1); }
```

- **[V]** quest_w.x3C at MH2 0x24, xB0 at 0x98 and x34 at 0x1C are what the code reads (addresses 0x5D8284, 0x5D82F8,
  0x5D827C) and config/mh2/layouts.txt has the same places. quest_w + 0x160 and + 0x541 are **not** in layouts.txt.
- **[G]** That 0x41CE60 should be named quest_clear_camera_tbl (by role). The data map was not checked for it.
- **[G]** That camera numbers 0x86, 0x87, 0x8A are 0x80 + an index: the 4 Nov note says entries below 0x80 are indexes
  into a file-loaded set. So the script runner (point_camera and below) must be MH2's before a kill shows the right
  camera. Those functions are "changed" in the 4 Nov note and **not drafted here**: see the build order, step 5.

### 2.11 Not read, and needed

| function | size | what the drafts assume | mark |
|---|---|---|---|
| sub_main 0x330570 | 1620 | sphere of radius r swept from `from` to `to` against walls with `mask`; returns non-zero on a hit and writes where the sphere stops to `out` | [G] from its ten call sites; only its first 70 instructions were looked at |
| k_HitEmCamera 0x323160 body | 0x808 | G's logic | [G] |
| sub_main 0x31F750 (+3 helpers) | | "camera close to the hunter" fade; G's is an empty stub on the PC too | [D] |
| sub_main 0x379AC0 | 96 | returns a stage number in G's numbering | [G] |
| quake_sub 0x3201E0 | | G's without the range byte | [D] |
| slot 1 move 0x31C270 | 1392 | stub that sets act 0 until ported | [D] |

A first host stand-in for 0x330570, until it is ported: GetWallHitLine(from, to, out, mask) ignoring the radius. **[G]**,
and it will let the camera clip closer to walls than the game does.

## 3. Which shared C carries as it is, which needs an MH2 branch

"Carry" = the same source should compile to MH2's bytes once CAMW is MH2's and the alias is 0x5AF420 (a byte-match
candidate; none of this was compiled). Basis: my reads above where marked [V], else the 4 Nov note's same / changed table [D].

**Already carried (config/mh2/c_files.txt) [V] from the config:** camarea01.c (CameraAreaCheck), part of camarea02.c
(GetRailCamPos), camarea03.c's copy helper, camc.c's fishing_cam_chk, camd_p1 (NPCZoomInCameraCancel), camg.c's
set_quake_sub2, camr2s01.c, camarea_gnps.c, camr2x01.c, camr2n01.c, camr2.c's CamRailPoint, camr1.c, camr01.c, camr02.c,
camr03.c, camr3.c, camr4.c. Of these only camd_p1 and camg's part touch CameraWork; both sit on a shifted alias today and
must be re-carried on the real base. The pure rail and spline math does not touch CameraWork at all.

**Carry as they are once the struct is right:**

| file | functions | mark |
|---|---|---|
| cam.c | CameraWorkInit; Q_camera_init with CW_ZOOM_LV | [V] |
| camb.c | WyvernFindPlayer; BBQcamera_set through CW_STD / CW_ZOOM_LV; set_to_std_cam with CS_DEMO for the 4; cam_init_sub_stg | [V], cam_init_sub_stg [D] |
| camc.c | cam_init_sub_playerEX, cam_sub_playerEX, cam_plEX_fishing, GetPachingerInfo, fish_cam_sub | [D] (fish_cam_sub "same?" there) |
| camd.c | cam_init_sub_demo, cam_sub_demo, DemoCameraCheck, get_em_local (its stop flag is the head's x73 bit 0), cmd_set_pos, cmd_set_tar, get_angle, NPCZoomInCameraCheck | [D]; DemoCameraCheck [V] |
| camg.c | PachingerCamChk | [D] |
| camp.c | cam_init_sub_pchngr | [D] |
| camarea03.c | StageCamInit with CWO on its four-digit offsets | [V] |
| camarea05.c | SetAreaData (matched already) | [D] |
| camarea06.c | Area_XZ_Check | [D] |
| camr2.c | CamRailMove, with the rail position taken as &cw->rail_t | [D] |
| cam_nm.c | SetCameraData | [V] |

**Need an MH2 branch (logic changed):**

| file | functions | what | mark |
|---|---|---|---|
| cam.c | CameraInit | more stores (2.1) | [V] |
| camm.c | CameraMove, cam_init_sub_std | 2.2, 2.3 | [V] |
| cam_nm.c | cam_sub_std | 2.6: effectively a new function | [V] |
| camb.c | manual_cam_chk, std_cam_sw_set_sub | 2.4 | [V] |
| camg.c | cam2view, cam_sw_set_sub | 2.2 | [V] |
| camg.c | set_quake_sub, Pl_set_quake_sub, Em_set_quake_sub, Pachinger_set_quake_sub, quake_sub | the setters also clear the new range byte; quake_sub has the range table | [D] |
| camd.c | DemoCameraRequest, DemoCameraCancel | clear slot 5's x73 (2.10) | [V] |
| camd.c | NPCZoomInCameraRequest, cam_plEX_zoom, point_camera, cmd_copy, cmd_cam_move, point_cam_sub | zoom reordered, s16 roll / fov, table indexes | [D] |
| camp.c | cam_sub_pchngr | mode from 0x31D550 | [D] |
| camc.c | PachiTypeCheck | moved to 0x3ACE10 and changed | [D] |
| cam_nm.c | cam_sub_stg | 2.9 | [V] head, rest [G] |
| camarea04.c | CamAreaAttribChk | MH2's is 0x3208D0: area byte 6 bit 0x80 counts only while 0x3208B0 is true | [V] |
| camr7.c | k_HitWallCamera | 2.8 | [V] |
| camr5_nm.c | k_HitEmCamera | 2.8 | head [V] |
| camq0.c, camq1.c | QuestClearCameraRequest and the other request wrappers | 2.10; the rest renumbered | [V], rest [D] |
| camarea_nm.c | Get_cam_grid_XZ | gone: CameraMove does not call it | [V] |

**New, no G twin:** 0x31AA30, 0x31BBC0, 0x31BE10, 0x31C0E0, 0x31C160, 0x31C240, 0x31C250, 0x31F6A0 (cam_no == 2 [V]),
0x31F710 (hunter fade value: 1.0 when x5FC is clear, else x5F8 [V]), 0x31FBA0, 0x31FD70, 0x320370, 0x320840, 0x3208B0,
0x320A10, 0x320AB0, 0x320B70, 0x320BB0, 0x320C10, 0x320DA0, 0x3210C0, 0x31E0A0, 0x31E0C0, 0x31E170 (all drafted above),
and slot 1 (0x31C260 / 0x31C270), 0x31F750 family, 0x31D440 / 0x31D4C0 / 0x31D550, 0x3200C0, 0x320020 (not drafted).

**Host files:** src/pc/rt/rt_cam.c (slot loops to CAM_SLOTS, the trace's std block and `step.w`, rt_cam_demo_tick's slot,
CameraMove's argument), src/pc/rt/rt_village.c (three raw G offsets: slot 4 + 0x66, slot 4's demo work, 0x5F4), camm.c's
static slot tables for the MH2 PC build (six entries; slot 1 a stub). **[V]** by reading those files.

## 4. Build order, and what a hidden run should show

Rules that apply to every step: hidden runs only (`--shot` / `--time`), laptop muted first, builds with nice and -j4, one
heavy job at a time. After any edit to shared C: MH1 and G must still rebuild byte-identical. The run line is the one in
docs/mh2_port.md: `build/mh2/pc/mhview_2 disc/mh2 --quest 1014 --shot <png>`, with `RT_CAM_TRACE=1` for the camera lines.
What each run "should show" is my expectation from the code, so all of it is **[G]** until seen.

0. **Baseline.** Before any change, save a trace and a shot of `--quest 1014` (G's camera on G's CAMW). Later steps compare
   against it.
1. **Header.** The MH2 block of 1.3 in cam.h with the CAM_OFS checks, G's forms of the CS_* / CW_* macros in the #else, and
   the CWO block in layouts.txt. Move G's camera C and rt_cam.c / rt_village.c onto the macros with **no logic change**
   (the 4 Nov plan's step 2). Functions that use fields MH2 does not have get `#ifndef VERSION_MH2` and a temporary MH2
   body from section 2 (they are all drafted: cam_init_sub_std, cam_sub_std, cam2view, CameraMove, the demo requests).
   - Check: MH1 and G byte-identical. The MH2 PC build compiles; a CAM_OFS failure names the wrong field.
   - Run: nothing new yet if step 2 is taken together; otherwise only the compile is the test.
2. **Init, CameraMove, cam2view** (2.1, 2.2), six-entry slot tables in camm.c with slot 1 as a stub (init empty, move sets
   act 0), `CameraMove(1)` on the first tick and `CameraMove(0)` after.
   - Run: trace shows `no 0`, area type 0 on stage 110, x671 = -1, the view following the hunter. No divide by zero from the
     grid (the call is gone; the guard in the host can go).
3. **Follow camera** (2.3 to 2.8) in cam_mh2_nm.c, with the 0x330570 stand-in and G's k_HitEmCamera.
   - Run, standing still: eye behind the hunter at the config's height and distance (300 / 160 for cam_cnf_chs at zoom 0,
     per the 4 Nov note; zoom starts at 2), fov easing in over about a second instead of at once.
   - Run, with pad input from a replay: right / left turns 0x47E per frame; the zoom buttons step 0..3 and the turn pauses
     8 frames after; button 8 swings behind and the trace's wanted yaw equals the hunter's facing + 0x8000.
   - Run, walking sideways with no pad on the camera: the yaw drifts toward the hunter's back (the auto turn), by at most
     about 800 units a frame, and not at all inside 22.5 degrees. If it never drifts, look at game_w + 0x27 and at std.x7A.
   - Add std's x74..x7C to the trace line; they explain most wrong pictures.
4. **Byte checks of the small ones** with tools/mh2_diff.py: CameraWorkInit, Q_camera_init, CameraInit, StageCamInit,
   set_to_std_cam, WyvernFindPlayer, BBQcamera_set, 0x31AA30, 0x31BBC0, 0x31C240, 0x31C250, 0x31F6A0, 0x31F710, 0x320370,
   cam_sw_set_sub, 0x320840, 0x3208B0, 0x3208D0, 0x320A10, 0x320AB0, 0x320B70, 0x320BB0, 0x31C0E0, 0x31E0A0, 0x31E0C0,
   0x31E170, DemoCameraRequest / Cancel / Check, 0x323C90, 0x323CA0. Then the re-carry: CameraWork alias back to 0x5AF420,
   drop CameraWork_mh2_005AF474 and the 0x5AF54E alias, look at the 0x5D7FE4 one (section 0, item 9).
   - Check: tools/mh2_progress.py goes up; mh2_rebuild still byte-identical.
5. **Quest-clear camera** (2.10). First the request alone: at the kill the trace shows demo_req = the table's value and
   slot 5's x73 = 2. The camera itself needs MH2's point_camera, point_cam_sub, cmd_cam_move, cmd_copy and the Demo_cam_tbl
   lookup (0x41C5E0, and the index form below 0x80): a separate reading pass. Until then keep the request from reaching
   the script runner (or the quest end will run G's script reader on MH2's scripts).
   - Run after that pass: slot 5 act 1, x671 = 5, the view on the monster, then back to std with the yaw taken from slot 5.
6. **Stage camera** (cam_sub_stg), then slot 1, the cannon, k_HitEmCamera's body, 0x31F750, 0x330570 itself.
   - Run on a stage with fixed or rail areas (stage 120 was the G test): `no 2` in those areas, a blend of the area's frame
     count at each border, `no 0` again in follow areas.

## 5. Summary of what is verified and what is not

- **Verified from the asm in this pass:** the CameraWork head, all six slot heads' fields except cnt_max, the tail at
  0x380, the whole std block, the stage block's offsets, the three quakes' on / time, the rail position, everything from
  0x65C to 0x67B, the demo block's no / state / arg; and the logic of every function drafted in section 2.
- **From the 4 Nov note, not re-read:** the insides of the slot 1, cannon, player EX and demo blocks; the same / changed
  verdicts for the functions I did not draft; CameraMove's callers.
- **Guessed:** float argument positions in prototypes; meanings of the new std bytes beyond what the code does with them;
  what 0x330570 returns and writes; that the drafts compile; every "should show" in section 4.
- **Nothing here was compiled, built, run or byte-checked.**
