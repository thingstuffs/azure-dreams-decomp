#ifndef DUNGEON_MONSTER_UNICORN_H
#define DUNGEON_MONSTER_UNICORN_H

#include "engine/scene/command_words.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void update_unicorn_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

struct ActorRecord *spawn_unicorn(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Frame tables the spawn factory installs: the default set, and the set used
 * when it starts the monster asleep. */
extern u8 unicorn_direction_frames[];
extern u8 unicorn_sleep_direction_frames[];
#include "dungeon/monster/turn_dispatch.h"

extern u8 unicorn_spell_recovery_direction_frames[];
extern u8 unicorn_spell_cast_direction_frames[];
extern CdReadCommand unicorn_image_commands;
extern s32 unicorn_effect_sprite_record_offsets[];
extern s16 unicorn_sprite_vertex_y_offset;
extern struct SpritePartCommand *unicorn_transition_sprite_source[];

#endif
