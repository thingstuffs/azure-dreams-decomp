#ifndef ENGINE_GRAPHICS_LINE_PACKET_H
#define ENGINE_GRAPHICS_LINE_PACKET_H
#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"

/* Projection writes each endpoint as a word. The horizontal lines and Return Magic set signed halves. */
typedef struct FlatLinePacket {
    GpuLinkTag tag;
    SpriteColor color;
    PackedScreenPoint first_xy;
    PackedScreenPoint second_xy;
} FlatLinePacket;
#endif
