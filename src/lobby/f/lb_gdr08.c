/* lb_gdr08 - browser tags/tables/http 0x005D9560-0x005D961C: HttpTaskInitialize. Whole file in lb_dr2.c. */
#include "g_alias.h"
#include "lobby_f.h"
extern u8 *bsw;
extern u8 BFontSizeN[];
extern u8 BFontSizeH[];


extern u8 HttpWork[];
extern void (*http_test_proc_jmp_178[])(u8 *);
extern BSSYS *bsSys;
extern u8 *bsCur;
extern s16 BsTimer1;





extern s32 ContentType_encoded;
extern s32 ContentLength_0;
extern s32 CacheControl_nocache;
extern s32 Pragma_nocache;
extern char verisign_root_ca[];
typedef struct CAINFO { char *data; int size; } CAINFO;
void CpInetHttpInitialize();
void BsMemAllocInitialize();
int BsMemAlloc();
int BsMemRealloc();
int BsMemFree();
void sceHTTPSetMallocFunction();
void sceHTTPSetReallocFunction();
void sceHTTPSetFreeFunction();
#ifdef MHG_PS2
/* G's symbol map is one function off here: G's sceHTTPSetMalloc/Realloc/FreeFunction are at nethttp 0xA13BB8/0xA13BE0/0xA13C08,
 * which it names nethttp_func_00A13BB8 / sceHTTPSetMallocFunction / sceHTTPSetReallocFunction */
void nethttp_func_00A13BB8();
#endif
int sceHTTPInit();
int get_CA_size();
int sceHTTPSInitCertFromMemory();


extern u8 Hn_Size[8];
extern char lit_155_006676E0[];
char *strstr(const char *, const char *);
void font_data_clear();
void tagoutprintf4();
void font_data_set();




extern int strlen();
void tagoutprintf3();


void font_data_clear();
void font_data_set();



void stockTableOutline(int x, int y, int x2, int y2, int t0, int t1, int t2, int t3, u8 *p);


extern u8 pal[];
void BsGameSideFontPalInit();
void flfntSetPalData(int, int, int, int, int);


extern char *BadHeaderList[2];
extern char BsCacheTmpUrlstr[];
void BsUrlCopy_SS();
void _my_tolower();
int strncmp(const char *, const char *, int);


extern BSNODE BcRequest_head;


extern char *bsCsv;
extern char *bsUrl;
extern s8 bsIsOnRequesting;
extern char lit_429_00667370[];
extern char lit_430_00667378[];
int BsRequestPostAdd();
void BsRequestHtmlPost();
int strcmp(const char *, const char *);


extern u8 BsLbsErrNum;
void To_ReqCancelWait();
void To_QuitMain_Init();


extern char lit_444_00667798[];
extern char *special_character_tbl[5];
extern char change_character_tbl[5];
char *strstr(const char *, const char *);


extern u8 INTCTYPE_MAP_006535E0[];


extern u8 *bsOW[500];




void init_td_data();
int SetTableData();
void set_TH_TD_data_1st();
int check_rowspan_sub();





extern u8 INTCTYPE_MAP_006535E0[];


/* set up the http library: clear the task table and header strings, hook the allocator, load the root certificate */
#ifdef VERSION_MH2
#include "mh2_lb.h"
void CpInetHttpResolvCacheInitialize();
int HttpTaskInitialize(void) {
    CAINFO ca[2];
    memset(HttpWork, 0, 0x720);
    CpInetHttpInitialize();
    CpInetHttpResolvCacheInitialize();
    BsMemAllocInitialize();
    sceHTTPSetMallocFunction(BsMemAlloc);
    sceHTTPSetReallocFunction(BsMemRealloc);
    sceHTTPSetFreeFunction(BsMemFree);
    if (sceHTTPInit() < 0) {
        return -1;
    }
    ca[0].data = (char *)BW32(0x1C2A8);
    ca[0].size = get_CA_size(0);
    ca[1].data = (char *)BW32(0x1C2AC);
    ca[1].size = get_CA_size(1);
    if (sceHTTPSInitCertFromMemory(0, 2, ca, 0, 0) < 0) {
        return -1;
    }
    *(s32 *)0x249A78 = 1;
    return 0;
}
#else
int HttpTaskInitialize(void) {
    CAINFO ca;
    Pragma_nocache = 0;
    CacheControl_nocache = 0;
    ContentType_encoded = 0;
    ContentLength_0 = 0;
    memset(HttpWork, 0, 0xC0);
    CpInetHttpInitialize();
    BsMemAllocInitialize();
    GV(sceHTTPSetMallocFunction, nethttp_func_00A13BB8)(BsMemAlloc);
    GV(sceHTTPSetReallocFunction, sceHTTPSetMallocFunction)(BsMemRealloc);
    GV(sceHTTPSetFreeFunction, sceHTTPSetReallocFunction)(BsMemFree);
    if (sceHTTPInit() < 0) {
        return -1;
    }
    ca.data = verisign_root_ca;
    ca.size = get_CA_size();
    return -(sceHTTPSInitCertFromMemory(0, 1, &ca, 0, 0) < 0);
}
#endif
