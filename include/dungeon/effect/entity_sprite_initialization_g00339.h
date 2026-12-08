#ifndef DUNGEON_EFFECT_ENTITY_SPRITE_INITIALIZATION_G00339_H
#define DUNGEON_EFFECT_ENTITY_SPRITE_INITIALIZATION_G00339_H
#include "dungeon/level.h"


struct ObjectNodeHeader;
struct SpriteFrameState;
/* Entity sprite initialization shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:dungeon/func_800ACB90. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"

typedef s32 M2C_UNK;

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
extern void insert_node_before_primary_actor(struct ObjectNodeHeader *);
#include "dungeon/effect/tracked_sprite.h"
/* (void *)reg_s3 in create_actor_node_at_tile */
extern ObjectNodeHeader *allocate_list_node(s32, void *);
extern void register_node(void *, void *);



/* Functions defined in this translation unit. */
void initialize_entity_sprite_effect(ObjectNodeHeader *node, ObjectPosition *position,struct SpriteFrameState *sprite, s16 unused);

#endif
