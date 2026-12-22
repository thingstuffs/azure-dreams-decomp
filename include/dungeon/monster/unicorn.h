#ifndef DUNGEON_MONSTER_UNICORN_H
#define DUNGEON_MONSTER_UNICORN_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void update_unicorn_spell_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void *spawn_unicorn(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Frame tables the spawn factory installs: the default set, and the set used
 * when it starts the monster asleep. */
extern u8 unicorn_frame_set[];
extern u8 unicorn_sleep_direction_frames[];
/* Action continuation installed in ActorRecord.action_callback by the spawn and move handlers. */
void unicorn_action_continuation_address(ActorRecord *body, ObjectPosition *position,
                                         SpriteFrameState *sprite, ActorRecord *actor);

void D_80170A50(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
struct MonsterTintTransition;
s32 D_80173F68(struct MonsterTintTransition *effect, ObjectPosition *position, SpriteFrameState *sprite, s32 unused);
void D_801745D8(struct MonsterTintTransition *effect, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 unicorn_spell_recovery_direction_frames[];
extern u8 unicorn_spell_cast_direction_frames[];
extern u32 unicorn_image_commands[];
extern s32 unicorn_effect_sprite_record_offsets[];
extern s16 unicorn_sprite_vertex_y_offset;
extern void *unicorn_transition_sprite_source[];

#endif
