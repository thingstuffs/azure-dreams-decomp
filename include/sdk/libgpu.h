/* Stand-in declarations for the Psy-Q SDK library libgpu. The SDK is copyrighted and not distributed here; builders who own it can replace this file with the SDK header. */
#ifndef SDK_LIBGPU_H
#define SDK_LIBGPU_H

#include "sdk/line_primitives.h"
#include "common.h"
#include "sdk/libgpu_types.h"

/* Psy-Q record types (include/sdk/libgpu_types.h and libgpu_packets.h define them). */
struct RECT;
struct DR_MODE;
struct DR_MOVE;
struct DR_PRIO;
struct POLY_F4;
struct POLY_FT4;
struct POLY_G3;
struct POLY_G4;

/* Ordering-table links occupy the low 24 bits of the packet tag; the high byte is the command-word count.
 * Spelled as the Psy-Q libgpu.h packet macros (P_TAG there, GpuLinkTag here). */
#define setlen(packet, length) (((struct GpuLinkTag *)(packet))->len = (u8)(length))
#define getlen(packet) ((u8)((struct GpuLinkTag *)(packet))->len)
#define setaddr(packet, address) (((struct GpuLinkTag *)(packet))->addr = (unsigned long)(address))
#define getaddr(packet) ((u32)((struct GpuLinkTag *)(packet))->addr)
#define addPrim(ordering_table, primitive) \
    (setaddr((primitive), getaddr(ordering_table)), setaddr((ordering_table), (primitive)))

void AddPrim(void *, void *);
s32 ClearImage(struct RECT *, u8, u8, u8);
u32 * ClearOTagR(u32 *, s32);
void DrawOTag(void *);
void DrawPrim(void *);
s32 DrawSync(s32);
u16 GetClut(s32, s32);
u16 GetTPage(s32, s32, s32, s32);
s32 LoadImage(struct RECT *, u32 *);
s32 MoveImage(struct RECT *, s32, s32);
void * PutDispEnv(struct DISPENV *);
void * PutDrawEnv(struct DRAWENV *);
s32 ResetGraph(s32);
void * SetDefDispEnv(struct DISPENV *, s32, s32, s32, s32);
void * SetDefDrawEnv(struct DRAWENV *, s32, s32, s32, s32);
void SetDispMask(s32);
void SetDrawMove(struct DR_MOVE *, struct RECT *, s32, s32);
void SetDrawMode(struct DR_MODE *, s32, s32, s32, struct RECT *);
s32 SetGraphDebug(s32);
void SetPolyF4(struct POLY_F4 *);
void SetPolyFT4(struct POLY_FT4 *);
void SetPolyG4(struct POLY_G4 *);
void SetPriority(struct DR_PRIO *, s32, s32);
void SetSemiTrans(void *, s32);
void SetSprt(void *);
void SetTile(void *);
s32 StoreImage(struct RECT *, u32 *);
u16 LoadTPage(u32 *, s32, s32, s32, s32, s32, s32);
void SetShadeTex(void *, s32);
void SetPolyF3(void *);
void SetPolyG3(struct POLY_G3 *);
void SetPolyGT4(void *);
void SetDrawArea(void *, struct RECT *);

/* Functions and data declared for other files. */
void SetTexWindow(void *, struct RECT *);

/* Byte advances past the GPU commands stored at the packet cursor. */
enum DrawCommandBytes {
    DR_AREA_BYTES = 0xC, /* Advance past the tag and two drawing area commands written by SetDrawArea */
    DR_MODE_BYTES = 0xC, /* Advance past the draw mode packet written by SetDrawMode */
    DR_PRIO_BYTES = 0xC, /* Advance past the tag, mask command and padding written by SetPriority */
};

/* The third argument of SetDrawMode controls dithering. */
enum GpuDitherMode {
    GPU_DITHER_OFF = 0, /* Disable dithering for this draw mode */
    GPU_DITHER_ON = 1, /* Enable dithering for this draw mode */
};

/* The second argument of SetSemiTrans switches primitive blending on or off. */
enum GpuSemiTransparency {
    GPU_SEMITRANS_OFF = 0, /* Clear the primitive's semi-transparency bit */
    GPU_SEMITRANS_ON = 1, /* Set the primitive's semi-transparency bit so the texture page controls blending */
};

/* The DrawSync argument selects a blocking wait or a queue status check. */
enum GpuSyncMode {
    GPU_SYNC_WAIT = 0, /* Wait for queued GPU work to finish before continuing */
    GPU_SYNC_POLL = 1, /* Return the queue status immediately so the caller can poll until it clears */
};

/* Texture page bits select the VRAM origin added to texture coordinates for LoadImage. */
enum TexturePageVramMask {
    TPAGE_VRAM_Y_MASK = 0x100, /* Keep the page row in VRAM scan lines after shifting the page bits left */
    TPAGE_VRAM_X_MASK = 0x3C0, /* Keep the page column in VRAM word coordinates after shifting the page bits left */
};

#endif
