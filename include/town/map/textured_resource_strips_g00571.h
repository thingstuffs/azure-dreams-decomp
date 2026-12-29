#ifndef TOWN_MAP_TEXTURED_RESOURCE_STRIPS_G00571_H
#define TOWN_MAP_TEXTURED_RESOURCE_STRIPS_G00571_H
/* Textured resource strips shared declarations. */

#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node.h"
#include "shared/gpu_packets.h"
#include "town/menu/motion.h"
#include "sdk/libgte.h"
#include "shared/sprite_part_command.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/sprite_packet.h"
#include "town/map/display_offset_data.h"
#include "sdk/libgpu.h"


extern struct SpritePartCommand *town_strip_display_sources[];

extern u16 town_strip_display_offset_x;

struct MenuAnimationPhaseObject;
struct ObjectPosition;
struct SpriteFrameState;

#endif
