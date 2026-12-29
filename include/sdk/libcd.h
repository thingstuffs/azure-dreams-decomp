/* Stand-in declarations for the Psy-Q SDK library libcd. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBCD_H
#define SDK_LIBCD_H

#include "common.h"

/* A place on the disc, in BCD. */
typedef struct {
    u8 minute, second, sector, track;
} CdlLOC;

/* The header the streaming library finds at the start of every sector of a movie file. */
typedef struct {
    u16 id;
    u16 type;
    u16 secCount;   /* number of this sector in its frame */
    u16 nSectors;   /* sectors of the frame */
    u32 frameCount; /* number of the frame, from 1 */
    u32 frameSize;
    u16 width, height;
    u32 dummy1, dummy2;
    CdlLOC loc;
} StHEADER;

/* Drive modes: the first is for the streaming library, the others are bits of the drive's own mode byte. */
#define CdlModeStream 0x100
#define CdlModeSpeed 0x80 /* double speed */
#define CdlModeRT 0x40    /* plays the sound sectors */

#define CdlStatShellOpen 0x10 /* first result byte: the lid was opened */

s32 CdControl(u8, u8 *, u8 *);
s32 CdControlB(u8, u8 *, u8 *);
s32 CdControlF(u8, u8 *);
s32 CdInit(void);
void * CdIntToPos(s32, void *);
s32 CdPosToInt(void *);
s32 CdRead(s32, u32 *, s32);
s32 CdRead2(s32);
s32 CdReadSync(s32, u8 *);
s32 CdReset(s32);
s32 CdSync(s32, u8 *);
void (*CdDataCallback(void (*callback)(void)))(void);
void (*CdReadyCallback(void (*callback)(u8, u8 *)))(u8, u8 *);

void StSetRing(u32 *ring, u32 sectors);
void StUnSetRing(void);
void StSetStream(u32 mode, u32 start_frame, u32 end_frame, void (*on_end)(void), void (*on_error)(void));
u32 StGetNext(u32 **data, StHEADER **header); /* 0 when a frame is ready */
u32 StFreeRing(u32 *data);
void StCdInterrupt(void);
extern u32 StCdIntrFlag; /* a disc interrupt waits for StCdInterrupt */

/* Functions and data declared for other files. */
s32 CdMix(void *);

/* The mode byte sent to CdlSetmode and CdRead2 configures XA audio reads. */
enum CdReadMode {
    /* Play real-time XA audio at double speed with the file and channel filter enabled */
    CD_MODE_XA_FILTERED_DOUBLE = 0xC8,
};

/* These bits and masks test the first result byte returned by CdControl. */
enum CdDriveStatus {
    CD_STATUS_READ = 0x20, /* Advance a pending stream command once the drive reports reading */
    CD_STATUS_SEEK = 0x40, /* Keep the stream command pending while the drive seeks */
    CD_STATUS_PLAY = 0x80, /* Return the stream command to idle if the drive reports playback */
    CD_STATUS_EXCEPT_MOTOR = 0xFD, /* Accept a drive status of zero or the motor bit alone after a pause or seek */
};

/* The first argument to CdSync and CdReadSync selects how to wait. */
enum CdSyncMode {
    CD_SYNC_POLL = 1, /* Poll the drive without waiting for the operation to finish */
};

#endif
