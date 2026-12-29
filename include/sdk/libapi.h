/* Stand-in declarations for the Psy-Q kernel event and memory card entry points. */
#ifndef SDK_LIBAPI_H
#define SDK_LIBAPI_H

#include "common.h"

s32 EnableEvent(u32 event);
s32 _card_info(s32 channel);

s32 open(char *path, s32 flags);
s32 close(s32 file);
u32 lseek(s32 file, u32 offset, s32 origin);
s32 read(s32 file, void *buffer, s32 size);
s32 write(s32 file, char *buffer, s32 size);

/* Functions and data declared for other files. */
s32 CloseEvent(s32);
s32 GetRCnt(u32);
s32 InitPAD(u8 *, s32, u8 *, s32);
s32 Krom2RawAdd(u32);
/* OpenEvent: class, kind and mode of an event */
#define HwCARD 0xF0000011
#define SwCARD 0xF4000001
#define RCntCNT2 0xF2000002 /* root counter 2 */
#define EvSpINT 0x0002      /* interrupt */
#define EvSpIOE 0x0004      /* end of input or output */
#define EvSpTIMOUT 0x0100
#define EvSpNEW 0x2000 /* a new card */
#define EvSpERROR 0x8000
#define EvMdINTR 0x1000 /* calls the routine */
#define EvMdNOINTR 0x2000

s32 OpenEvent(u32, s32, s32, s32 (*)());
s32 ResetRCnt(u32);
s32 SetRCnt(u32, u16, s32);
s32 StartPAD(void);
s32 StartRCnt(u32);
s32 StopRCnt(u32);
s32 TestEvent(s32);
s32 EnterCriticalSection(void);
void ExitCriticalSection(void);
void InitCARD(s32);
s32 StartCARD(void);
void _bu_init(void);
void ChangeClearPAD(s32);

s32 DisableEvent(s32 event);

s32 erase(char *);

s32 _card_load(s32 channel);
s32 _card_status(s32 port);
s32 _card_clear(s32 channel);

/* The status byte in an InitPAD port buffer indicates whether its reply can be used. */
enum PadReplyStatus {
    PAD_REPLY_OK = 0, /* Check the controller ID and read buttons only for a successful reply */
};

/* Krom2RawAdd returns a font address or a failure sentinel. */
enum KromLookupResult {
    KROM_GLYPH_MISSING = -1, /* Report that the font has no glyph at the requested code */
};

#endif
