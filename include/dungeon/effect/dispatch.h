#ifndef DUNGEON_ENGINE_EFFECT_DISPATCH_H
#define DUNGEON_ENGINE_EFFECT_DISPATCH_H
#include "shared/sprite_part_command.h"
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_scratch.h"

/* Scratchpad layout transform_mesh_and_append_draw_packets works in. */
typedef struct MeshTransformScratch {
    u8 pad_00[0x20];
    u32 *ordering_table; /* the current draw context's depth buckets */
    u8 pad_24[0x4];
    SVECTOR origin;
    VECTOR scale;
    u8 pad_40[0x10];
    MATRIX local_matrix; /* RotMatrix and ScaleMatrix output; its translation takes the mesh position */
    RotatedCorner vertices[3];
    u8 pad_88[0x38];
    s32 vertex_depth[3];
    s32 origin_depth;
    MATRIX composed_matrix; /* CompMatrix of the caller's matrix and local_matrix; loaded with SetRotMatrix/SetTransMatrix */
    s32 origin_screen;
    u8 pad_F4[0x20];
    s32 normal_clip;
} MeshTransformScratch;

/* Room-collapse work in the static node floor_collapse_node: create_record_with_effect_callback clears its 0x10 words and
 * installs update_floor_collapse as the update callback, which works on the fields below as halfwords. */
typedef struct FloorCollapseWork {
    s16 phase; /* 0: count down and show the three warnings, then pick the room; 1: lower it; 2: leave the floor */
    s16 unk_02; /* set to 0x20 when the room is chosen; not read here */
    s16 lower_passes; /* number of the lowering pass, from 1: a pass takes up to this many columns from the first and takes (1..8) * (this - 1 - column index) off the height_offset of their tiles; past x1 + 16 phase 1 ends */
    s16 room_index; /* dungeon_rooms index of the collapsing room, or -1 for the whole floor */
    s16 x0; /* first tile column of the collapsing rectangle (room x - 1) */
    s16 y0; /* first tile row (room y - 1) */
    s16 x1; /* tile column past the rectangle (room x + w + 1) */
    s16 y1; /* tile row past the rectangle (room y + h + 1) */
    s16 lower_delay; /* frames until the next lowering pass */
    s16 player_in_room; /* set when the player stood in the room and was teleported; phase 1 then goes on to 2 (leave the floor) */
    s16 message_step; /* warnings given, not reset after a collapse: 1 shows the first, 2 the second, 3 or more the third, which starts the collapse */
    s16 message_delay; /* player turns left before the next warning message */
} FloorCollapseWork;

/* The static node of the room collapse: a node header and 0x20 bytes for its body. */
typedef struct FloorCollapseNode {
    ObjectNodeHeader header;
    FloorCollapseWork work;
    u8 pad_38[8];
} FloorCollapseNode;

/* Lifetime and activity index for the vertical particle burst update. */
typedef struct VerticalParticleBurstBody {
    /* PAD: Bytes 0x00-0x0B, 0x0E-0x0F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0xC];
    s16 effect_index;
    u8 pad_0E[0x2];
    s16 remaining_ticks;
} VerticalParticleBurstBody;

/* The randomized burst creator installs damp_effect_motion_and_fade on each particle. */
typedef struct DampedParticleBurstBody {
    /* PAD: Bytes 0x00-0x0B, 0x0E-0x0F, 0x12-0x1B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0xC];
    s16 effect_index;
    u8 pad_0E[0x2];
    s16 remaining_ticks;
    u8 pad_12[0xA];
    s16 skip_action_release;
} DampedParticleBurstBody;

enum TileItemPulseChannels {
    TILE_PULSE_CHANNEL_RED = 0x1,
    TILE_PULSE_CHANNEL_GREEN = 0x2,
    TILE_PULSE_CHANNEL_BLUE = 0x4,
    TILE_PULSE_RGB = 0x7,
    TILE_PULSE_SUBTRACT_RGB = -1
};

/* Body of the central tile effect and of the eleven sprites around it. The central node uses the tile, the mode, the
 * countdown and the slot; a child uses its parent, its part and the fade members. */
typedef struct CentralChildEffectState {
    ObjectNodeHeader *parent; /* the central node; a child fades out once this node is marked for removal */
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here); the creator sets v0 from the phase */
    s16 tile_x;
    s16 tile_y;
    s16 state; /* 0 grow, 1 wait for the parent, 2 fade out */
    u16 fade_ticks;
    s16 channels; /* The low bits select RGB. A negative value sets subtractive blending on the children. */
    s16 phase;
    s16 tile_flag_mode; /* 1: the holy beam flag of the tile is updated at the end, else flag 0x10 */
    s16 ticks_left;
    s16 slot_index; /* the floor trap slot the item callers got for the central node */
} CentralChildEffectState;

/* CentralChildEffectState.part.v0 uses the same texture row mask at creation and during scrolling. */
#define TILE_CHILD_V_MASK 0xBF /* Clear bit six of the texture row when starting and scrolling the child sprite */

ObjectNodeHeader *create_central_and_child_effects(s16 tile_x, s16 tile_y, s16 z, s16 channels, s16 tile_flag_mode);

void update_falling_fading_effect(VerticalParticleBurstBody *effect_data,
                                  ObjectPosition *position,
                                  SpriteFrameState *sprite);

#include "engine/scene.h"
extern SpritePartCommand central_effect_image[];
#endif
