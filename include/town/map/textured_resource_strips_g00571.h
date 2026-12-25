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

extern s32 func_80065610();
extern void AddPrim();


extern s32 town_strip_display_sources[];

extern u16 town_display_offset_y;

/* Functions defined in this file. */
struct MenuAnimationPhaseObject;
struct ObjectPosition;
struct SpriteFrameState;

#endif
