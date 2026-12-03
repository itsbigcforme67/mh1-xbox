#ifndef LBNET_H
#define LBNET_H
/* lobby network layer (cnLBS / __cnet*). CnetSys_w is one big work area of
 * the online lobby client; fields are added as functions are matched. */
#include "types.h"
#if defined(VERSION_MHG) && defined(MHG_ONLINE) && !defined(MHG_NET)
#define MHG_NET 1       /* GV() gives G's values in the G PC online build (g_alias.h) */
#endif
#include "g_alias.h"
#if defined(MHG_NET) && !defined(MHG_PS2)
/* a file that included g_alias.h before this header (most do since the G matching work put it on their first line)
 * got GV = the MH1 value there: from here on it is G's, as when this header came first */
#undef GV
#define GV(mh1, g) (g)
#endif
/* G's layout of the lobby-server client's work (CnetSys_w, CNO): the PS2 G build, and the G PC online build, whose
 * lobby client runs on G's lobby.bin data and G's new handlers (written from G's code with G's offsets) */
#if defined(MHG_PS2) || defined(MHG_NET)
#define LBNET_G 1
#else
#define LBNET_G 0
#endif

/* event/result record passed by value (8 bytes) to notice and completion callbacks */
typedef struct CNET_RES {
    s8 val;             /* 0x00 result (0 ok, -1 error; 1 for events) */
    s8 id;              /* 0x01 event id */
    u8 _pad02[6];
} CNET_RES;

/* background request slot: 0x80 slots at CnetSys_w+0x18, stride 0x1C */
typedef struct CNET_BG {
    void (*cb)();       /* 0x00 (CnetSys_w+0x18) per-frame run callback, else completion callback */
    void (*done)();     /* 0x04 (CnetSys_w+0x1C) completion callback */
    u8 _pad08[0x0E];
    u16 cmd;            /* 0x16 (CnetSys_w+0x2E) command id the reply is matched against */
    u8 state;           /* 0x18 (CnetSys_w+0x30) 0 free, 1 waiting for reply, 2 running */
    u8 x19;             /* 0x19 (CnetSys_w+0x31) */
    u8 _pad1A[2];
} CNET_BG;

/* burst slot: 12 slots at CnetSys_w+0xE18, stride 0x24 */
typedef struct CNET_BURST {
    void (*run)(int);   /* 0x00 job function, called each frame while state == 1 */
    void (*cb)();       /* 0x04 completion callback of the request */
    s32 a08;            /* 0x08 */
    s32 a0C;            /* 0x0C next index */
    u8 _pad10[4];
    s32 x14;            /* 0x14 request id (room rule allocation: room id) */
    s32 val;            /* 0x18 request argument (start index / count) */
    u8 _pad1C[4];
    u8 state;           /* 0x20 (CnetSys_w+0xE38) 1 = run */
    u8 x21;             /* 0x21 progress */
#ifdef MHG_PS2
    u8 cnt;             /* 0x22 (G: assumed, swapped with res) */
    u8 res;             /* 0x23 G: result: 1 ok, 2 failed */
#else
    u8 res;             /* 0x22 result: 1 ok, 2 failed */
    u8 cnt;             /* 0x23 */
#endif
#if LBNET_G || defined(VERSION_MH2)
    u8 gx24[4];         /* 0x24 G: the slot is 0x28 bytes (4 more at the end: a guess) */
#endif
} CNET_BURST;

/* plaza / lobby / room table entries (0x164 bytes each); the entry of id n is table[n - 1] */
typedef struct CNET_PIECE {
    u32 flags;          /* 0x00 which parts have been received (bit 2 name, 2 status, 8 explain, ...) */
    s32 prop;           /* 0x04 room property */
    u16 id;             /* 0x08 */
    u16 ja;             /* 0x0A joined users (mh) */
    u16 jb;             /* 0x0C */
    u16 ri[5];          /* 0x0E room join info */
    u16 ma;             /* 0x18 match entry users */
    u16 mb;             /* 0x1A */
    u8 status;          /* 0x1C */
    u8 pwinfo;          /* 0x1D password info */
#if LBNET_G
    u8 gx1E[2];         /* 0x1E G: two bytes more before the name (read from G's getters); the explanation is 2 shorter */
    char name[0x42];    /* 0x20 */
    char explain[0x102];/* 0x62 */
#else
    char name[0x42];    /* 0x1E */
    char explain[0x104];/* 0x60 */
#endif
} CNET_PIECE;
/* offsets of the name / explanation inside a table entry written as raw MH1 offsets (CNO + G's 2 byte shift) */
#if LBNET_G
#define CNOE(o) (CNO(o) + 2)
#else
#define CNOE(o) (o)
#endif

/* personal data of the hunter (copied by value, 0x1D0 bytes) */
typedef struct CNET_PDATA {
    char name[0x41];    /* 0x00 */
    char zip[0xB];      /* 0x41 */
    char address[0x81]; /* 0x4C */
    char tel[0x81];     /* 0xCD */
    u8 age;             /* 0x14E */
    char mail[0x81];    /* 0x14F */
} CNET_PDATA;

/* condition-search request (copied by value, 0x224 bytes) */
typedef struct CNET_COND {
    u8 b[0x224];
} CNET_COND;

/* blobs copied by value out of CnetSys_w (struct assignment; the element type fixes the copy loop) */
typedef struct CNET_B5C { u8 b[MH2V(0x5C, 0x11C)]; } CNET_B5C;
typedef struct CNET_BATRES {    /* battle result being reported (0x24 bytes) */
    char name[0x10];    /* 0x00 */
    u8 flag;            /* 0x10 0 = nothing to report */
    u8 _pad11[3];
    u16 v[8];           /* 0x14 */
    u8 _pad24[4];
} CNET_BATRES;
typedef struct CNET_CSEARCH {   /* condition search result (0x1CC4 bytes) */
    u8 n;               /* 0x00 number of hits */
    u8 _pad01[3];
    CNET_B5C rec[0x50]; /* 0x04 hit records */
} CNET_CSEARCH;
typedef struct CNET_B308 { u8 b[0x308]; } CNET_B308;
typedef struct CNET_B1004 { u8 b[0x1004]; } CNET_B1004;
typedef struct CNET_H1004 { s16 h[0x802]; } CNET_H1004;
#if LBNET_G
typedef struct CNET_W5D4 { s32 w[0x1C1]; } CNET_W5D4;   /* G: 0x704 bytes */
#else
typedef struct CNET_W5D4 { s32 w[MH2V(0x175, 0x391)]; } CNET_W5D4;
#endif
typedef struct CNET_T3 { u8 a, b, c; } CNET_T3;
typedef struct CNET_RULEENT {   /* one room rule (0x14A5 bytes) */
    u8 flags;           /* 0x00 which parts have been received */
    char head[0x41];    /* 0x01 head word */
    u8 perm;            /* 0x42 permission */
    u8 numof;           /* 0x43 number of choices */
    u8 now;             /* 0x44 current choice */
    u8 cflag[0x20];     /* 0x45 per-choice received flags */
    char names[0x820];  /* 0x65 choice names, 0x41 bytes each */
    u8 tcnt[0x20];      /* 0x885 number of values of each choice */
    CNET_T3 tri[32][32];/* 0x8A5 values of each choice, 3 bytes each */
} CNET_RULEENT;
typedef struct CNET_RULETBL {   /* room rule allocation table at CnetSys_w+0x6E48 */
    u8 name_perm;       /* 0x00 */
    u8 pw_perm;         /* 0x01 */
    u8 explain_perm;    /* 0x02 */
    u8 n;               /* 0x03 number of rules */
    CNET_RULEENT e[32]; /* 0x04 */
} CNET_RULETBL;
typedef struct CNET_CHAT {
    char from[8];       /* 0x00 sender */
    char x[0x14];       /* 0x08 */
    char msg[0x100];    /* 0x1C text */
    u8 a, b, c, d;      /* 0x11C */
} CNET_CHAT;

typedef struct CNET_FIRSTDATA { s16 h[18]; } CNET_FIRSTDATA;    /* 0x24 bytes, halfword copy loop */
typedef struct CNET_LOGIN {     /* 0x40 bytes, copied by value (word copy loop) */
    u8 x00[2];          /* 0x00 */
    char key[0xB];      /* 0x02 key encoded into the connection-pair packet */
    char pass[0x13];    /* 0x0D */
    s32 patch_buf;      /* 0x20 patch download buffer */
    u8 x24[8];          /* 0x24 */
    char tel[0x14];     /* 0x2C telephone number */
} CNET_LOGIN;
typedef struct CNET_BUF2000 { u8 b[0x2000]; } CNET_BUF2000;
typedef struct CNET_LUSER {     /* a user returned by the login server (0x5C bytes) */
    char id[8];         /* 0x00 */
    char handle[0x10];  /* 0x08 */
    u8 pad18[4];        /* 0x18 */
    u8 mini[MH2V(0x40, 0x100)]; /* 0x1C mini data */
} CNET_LUSER;

/* room rule block (0x16B bytes) */
typedef struct CNET_RULE {
    char name[0x41];    /* 0x00 room name */
    char pw[9];         /* 0x41 password */
    char explain[0x101];/* 0x4A explanation */
    u8 sel[0x20];       /* 0x14B chosen value per rule */
} CNET_RULE;

#if LBNET_G
typedef struct CNET_SYS {
    s32 active;  /* 0x000  */
    u8 _pad004[0x10];
    s8 x14;  /* 0x014  */
    u8 _pad015[0x3];
    CNET_BG bg[0x80];  /* 0x018 background request slots */
    CNET_BURST burst[15];  /* 0xE18 burst slots */
    u8 _pad1070[0x14];
    s32 sock;  /* 0x1084 socket handle */
    s32 rlen;  /* 0x1088 bytes read by the last select */
    s16 rcmd;  /* 0x108C command of the last packet */
    u16 rcat;  /* 0x108E category of the last packet */
    u16 rseq;  /* 0x1090 sequence of the last packet */
    u16 rseq2;  /* 0x1092  */
    s8 rres;  /* 0x1094 result byte */
    u8 _pad1095[0x1];
    u16 xfee;  /* 0x1096  */
    s32 xff0;  /* 0x1098  */
    s32 xff4;  /* 0x109C  */
    u8* xff8;  /* 0x10A0  */
    s32 patch_ptr;  /* 0x10A4  */
    s32 patch_cnt;  /* 0x10A8  */
    s16 x1004;  /* 0x10AC  */
    u16 patch_x;  /* 0x10AE  */
    s32 patch_ver;  /* 0x10B0 patch information version */
    s32 patch_size;  /* 0x10B4  */
    u8 _pad10B8[0x4];
    char patch_a[0x10];  /* 0x10BC patch information string */
    char patch_b[8];  /* 0x10CC patch information string 2 */
    u16 rcnt;  /* 0x10D4 receive counter */
    u16 echo_sum;  /* 0x10D6  */
    u8 echo_n;  /* 0x10D8  */
    u8 _pad10D9[0x3];
    CNET_LOGIN login;  /* 0x10DC login configuration (copied by value) */
    CNET_B5C acct;  /* 0x111C account being logged in */
    CNET_FIRSTDATA firstdata;  /* 0x1178 first data sent after login */
    u8 _pad119C[0x6];
    CNET_PDATA pdata;  /* 0x11A2 personal data being registered */
    CNET_RULE rule;  /* 0x1372 room rule being set */
    u8 _pad14DD[0x14F];
    u8 n_login_user;  /* 0x162C  */
    u8 _pad162D[0x2];
    CNET_LUSER login_users[4];  /* 0x162F users returned by the login server (entry 3 is the account being logged in) */
    char decide_id[8];  /* 0x179F decided user id */
    char decide_handle[0x10];  /* 0x17A7 decided user handle */
    u8 _pad17B7[0x44];
    CNET_B5C minidata;  /* 0x17FB mini data of a lobby member */
    CNET_B1004 topinfo;  /* 0x1857 top information */
    u8 _pad285B[0x1];
    CNET_H1004 warnmsg;  /* 0x285C login warning message */
    CNET_B5C leave_user;  /* 0x3860 user who left the room */
    u8 lobby_member[0x3C0];  /* 0x38BC  */
    u8 room_member[0x3C0];  /* 0x3C7C  */
    u8 annex_member[0x3C0];  /* 0x403C  */
    u8 extra_member[0x60];  /* 0x43FC extra member entry */
    u8 _pad445C[0x14];
    CNET_PIECE lobby[26];  /* 0x4470 lobby table */
    CNET_PIECE plaza[35];  /* 0x6898 plaza table (counts of plaza/lobby/room at 0x404E/0x4050/0x4052 just before) */
    CNET_PIECE room[8];  /* 0x9944 room table */
    CNET_RULETBL ruletbl;  /* 0xA464 room rule allocation table */
    u8 _pad33908[0x3];
    u8 n_lobby_member;  /* 0x3390B  */
    u8 n_room_member;  /* 0x3390C  */
    u8 _pad3390D[0x1];
    u8 n_annex_member;  /* 0x3390E  */
    u8 _pad3390F[0xD];
    u16 resttime;  /* 0x3391C room rest time */
    u16 last_id;  /* 0x3391E id of the last received plaza/lobby/room item */
    u8 gsaddr[4];  /* 0x33920 game server address bytes */
    u8 _pad33924[0x4];
    u8 gsport[2];  /* 0x33928 game server port bytes */
    u8 _pad3392A[0x6];
    CNET_W5D4 matchinfo;  /* 0x33930 match information */
    u8 _pad34034[0x2A6];
    CNET_CHAT chat;  /* 0x342DA chat message being received */
    CNET_B308 chatbin;  /* 0x343FA chat binary */
    char srvmsg[0x300];  /* 0x34702 server message */
    CNET_BUF2000 loginbuf;  /* 0x34A02  */
    u8 _pad36A02[0x10E];
    CNET_CSEARCH csearch;  /* 0x36B10 condition search result */
    u8 _pad387D4[0x730];
    u16 cs_slot;  /* 0x38F04 bg slot of the condition search in progress */
    u8 _pad38F06[0x177E];
    s16 curplace[3];  /* 0x3A684 current place (3 values) */
    u8 _pad3A68A[0x1E];
    CNET_BATRES batres;  /* 0x3A6A8 battle result being reported */
    u8 _pad3A6D0[0x10];
    u16 last_ja;  /* 0x3A6E0 joined users of the last item [G offset unknown] */
    u8 last_status;  /* 0x3A6E2 status of the last item [G offset unknown] */
    u8 last_pwinfo;  /* 0x3A6E3  [G offset unknown] */
    char last_name[0x42];  /* 0x3A6E4 name of the last item [G offset unknown] */
} CNET_SYS;
#elif defined(VERSION_MH2)
#include "cnet_mh2.h"
#else
typedef struct CNET_SYS {
    s32 active;  /* 0x000  */
    u8 _pad004[0x10];
    s8 x14;  /* 0x014  */
    u8 _pad015[0x3];
    CNET_BG bg[0x80];  /* 0x018 background request slots */
    CNET_BURST burst[12];  /* 0xE18 burst slots */
    u8 _padFC8[0x14];
    s32 sock;  /* 0xFDC socket handle */
    s32 rlen;  /* 0xFE0 bytes read by the last select */
    s16 rcmd;  /* 0xFE4 command of the last packet */
    u16 rcat;  /* 0xFE6 category of the last packet */
    u16 rseq;  /* 0xFE8 sequence of the last packet */
    u16 rseq2;  /* 0xFEA  */
    s8 rres;  /* 0xFEC result byte */
    u8 _padFED[0x1];
    u16 xfee;  /* 0xFEE  */
    s32 xff0;  /* 0xFF0  */
    s32 xff4;  /* 0xFF4  */
    u8* xff8;  /* 0xFF8  */
    s32 patch_ptr;  /* 0xFFC  */
    s32 patch_cnt;  /* 0x1000  */
    s16 x1004;  /* 0x1004  */
    u16 patch_x;  /* 0x1006  */
    s32 patch_ver;  /* 0x1008 patch information version */
    s32 patch_size;  /* 0x100C  */
    u8 _pad1010[0x4];
    char patch_a[0x10];  /* 0x1014 patch information string */
    char patch_b[8];  /* 0x1024 patch information string 2 */
    u16 rcnt;  /* 0x102C receive counter */
    u16 echo_sum;  /* 0x102E  */
    u8 echo_n;  /* 0x1030  */
    u8 _pad1031[0x3];
    CNET_LOGIN login;  /* 0x1034 login configuration (copied by value) */
    CNET_B5C acct;  /* 0x1074 account being logged in */
    CNET_FIRSTDATA firstdata;  /* 0x10D0 first data sent after login */
    u8 _pad10F4[0x6];
    CNET_PDATA pdata;  /* 0x10FA personal data being registered */
    CNET_RULE rule;  /* 0x12CA room rule being set */
    u8 _pad1435[0x1];
    CNET_BATRES batres;  /* 0x1436 battle result being reported */
    u8 n_login_user;  /* 0x145E  */
    u8 _pad145F[0x3];
    CNET_LUSER login_users[4];  /* 0x1462 users returned by the login server (entry 3 is the account being logged in) */
    char decide_id[8];  /* 0x15D2 decided user id */
    char decide_handle[0x10];  /* 0x15DA decided user handle */
    u8 _pad15EA[0x44];
    CNET_B5C minidata;  /* 0x162E mini data of a lobby member */
    CNET_B1004 topinfo;  /* 0x168A top information */
    CNET_H1004 warnmsg;  /* 0x268E login warning message */
    CNET_B5C leave_user;  /* 0x3692 user who left the room */
    u8 lobby_member[0x300];  /* 0x36EE  */
    u8 room_member[0x300];  /* 0x39EE  */
    u8 annex_member[0x300];  /* 0x3CEE  */
    u8 extra_member[0x60];  /* 0x3FEE extra member entry */
    u8 _pad404E[0x16];
    CNET_PIECE plaza[10];  /* 0x4064 plaza table (counts of plaza/lobby/room at 0x404E/0x4050/0x4052 just before) */
    CNET_PIECE lobby[14];  /* 0x4E4C lobby table */
    CNET_PIECE room[8];  /* 0x61C4 room table */
    u8 _pad6CE4[0x8];
    u16 last_id;  /* 0x6CEC id of the last received plaza/lobby/room item */
    u16 last_ja;  /* 0x6CEE joined users of the last item */
    u8 _pad6CF0[0x10];
    u8 last_status;  /* 0x6D00 status of the last item */
    u8 last_pwinfo;  /* 0x6D01  */
    char last_name[0x42];  /* 0x6D02 name of the last item */
    u8 _pad6D44[0x104];
    CNET_RULETBL ruletbl;  /* 0x6E48 room rule allocation table */
    u8 n_lobby_member;  /* 0x302EC  */
    u8 n_room_member;  /* 0x302ED  */
    u8 n_annex_member;  /* 0x302EE  */
    u8 _pad302EF[0xF];
    u16 resttime;  /* 0x302FE room rest time */
    u8 gsaddr[4];  /* 0x30300 game server address bytes */
    u8 _pad30304[0x4];
    u8 gsport[2];  /* 0x30308 game server port bytes */
    u8 _pad3030A[0x6];
    CNET_W5D4 matchinfo;  /* 0x30310 match information */
    u8 _pad308E4[0x2A6];
    CNET_CHAT chat;  /* 0x30B8A chat message being received */
    u8 _pad30CAA[0x690E];
    CNET_B308 chatbin;  /* 0x375B8 chat binary */
    char srvmsg[0x300];  /* 0x378C0 server message */
    CNET_BUF2000 loginbuf;  /* 0x37BC0  */
    u8 _pad39BC0[0x1CC];
    CNET_CSEARCH csearch;  /* 0x39D8C condition search result */
    u16 cs_slot;  /* 0x3BA50 bg slot of the condition search in progress */
    u8 _pad3BA52[0x6];
    s16 curplace[3];  /* 0x3BA58 current place (3 values) */
} CNET_SYS;
#endif
#if LBNET_G
/* G's CnetSys_w starts 0xA8 below the symbol file's CnetSys_w (0x006FA808): the PS2 G build names its own symbol
 * (PROVIDEd in config/mhg/g_names.txt); files that do not include this header keep the old symbol and old offsets */
#define CnetSys_w CnetSys_g
#endif
extern CNET_SYS CnetSys_w;

typedef long long s64;
typedef unsigned long long u64;
/* CNO(off): the offset of a CnetSys_w byte that is written as a MH1 offset in the source; G has a different layout
 * (config/mhg/lbnet_fields_g.txt). The zones are the MH1 offset ranges that moved together; a plaza / lobby / room
 * table entry is reached through the table's offset, so use CNO on the whole constant (CNO(0x61DE)). */
#if LBNET_G
#define CNO(o) ((o) + ((o) < 0xFDC ? 0 : (o) < 0x1436 ? 0xA8 : (o) < 0x145E ? 0x39272 : (o) < 0x1462 ? 0x1CE : \
    (o) < 0x268E ? 0x1CD : (o) < 0x39EE ? 0x1CE : (o) < 0x3CEE ? 0x28E : (o) < 0x3FEE ? 0x34E : \
    (o) < 0x404E ? 0x40E : (o) < 0x4052 ? 0x410 : (o) < 0x4054 ? 0x2F8B6 : (o) < 0x4064 ? 0x40E : \
    (o) < 0x4E4C ? 0x2834 : (o) < 0x61C4 ? -0x9DC : (o) < 0x6CE4 ? 0x3780 : (o) < 0x6E48 ? 0x2CC32 : \
    (o) < 0x302EC ? 0x361C : (o) < 0x302EE ? 0x361F : (o) < 0x302EF ? 0x3620 : (o) < 0x30300 ? 0x361E : \
    (o) < 0x308E4 ? 0x3620 : (o) < 0x375B8 ? 0x3750 : (o) < 0x39BC0 ? -0x31BE : (o) < 0x39D8C ? -0x31FA : \
    (o) < 0x3BA50 ? -0x327C : (o) < 0x3BA54 ? -0x2B4C : -0x13D4))
#elif !defined(VERSION_MH2)
#define CNO(o) (o)
#endif
#define CNWP(off) ((u8 *)&CnetSys_w + CNO(off))
/* the room count of the town one is in: G's 6401 answer (G 0x5BB490, the code of MH1's lobby count handler) and G's room
 * allocation (G 0x5BADB0..) keep it where MH1 keeps the lobby count (MH1 0x4050, G 0x6FEBC0); MH1: 0x4052 */
/* CNRR(MH1 row, value for the G PS2 build): a room rule send. The rows' codes (6601-6610) are MH1's in G too, but G's
 * table is in another order; the G PS2 build's GV() values follow the code G has at each split-named address (the
 * split put several of these names on the wrong one of G's senders), so the G PC online build maps MH1's row to the
 * G row of the same code instead (checked against the real G disc's requests: docs/network.md 3.12) */
#ifdef MHG_NET
#define CNRR(mh1, gps2) ((mh1) == 0x55 ? 0x93 : (mh1) == 0x57 ? 0x95 : (mh1) == 0x59 ? 0x99 : (mh1) == 0x5B ? 0x9B : \
    (mh1) == 0x5D ? 0x9D : (mh1) == 0x5F ? 0x9F : (mh1) == 0x61 ? 0xA1 : (mh1) == 0x63 ? 0xA3 : (mh1) == 0x65 ? 0xA5 : \
    (mh1) == 0x67 ? 0xA7 : (mh1) == 0x69 ? 0xA9 : (mh1) == 0x6B ? 0xAD : (mh1) == 0x6D ? 0xAF : (mh1) == 0x6F ? 0x97 : \
    (mh1) == 0x71 ? 0xAB : (mh1))
#else
#define CNRR(mh1, gps2) GV(mh1, gps2)
#endif
#if LBNET_G
#define CN_ROOM_COUNT 0x4050
#else
#define CN_ROOM_COUNT 0x4052
#endif

/* byte access at an offset of CnetSys_w for fields not named yet */
#define CNW(T, off) (*(T *)((u8 *)&CnetSys_w + CNO(off)))

/* send_work (0x006EA740, size 0x310): outgoing packet being built */
typedef struct SEND_WORK {
    u16 total;          /* 0x00 bytes after the header (written to the socket + 0xC) */
    u16 len;            /* 0x02 payload length */
    u8 magic;           /* 0x04 0x81 (0x82 for Mcs) */
    u8 cat;             /* 0x05 category */
    u8 cmd_h;           /* 0x06 */
    u8 cmd_l;           /* 0x07 */
    u8 len_h;           /* 0x08 */
    u8 len_l;           /* 0x09 */
    u8 seq_h;           /* 0x0A */
    u8 seq_l;           /* 0x0B */
    u8 x0C;             /* 0x0C */
    u8 x0D;             /* 0x0D */
    u8 x0E;             /* 0x0E */
    u8 x0F;             /* 0x0F */
    u8 data[0x300];     /* 0x10 */
} SEND_WORK;
extern SEND_WORK send_work;

#endif
