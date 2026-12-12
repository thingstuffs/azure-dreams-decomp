#ifndef DUNGEON_OVL_7F43F800_P06_H
#define DUNGEON_OVL_7F43F800_P06_H
#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"

#include "dungeon/monster/noise/attack_particle.h"

typedef struct NoiseAttackSteps {
    Resource10DirectionOffset entries[8];
} __attribute__((packed)) NoiseAttackSteps;

typedef struct NoiseProjectionWork {
    s32 screen_xy;
    s32 pad_04;
    NoiseAttackSteps steps;
} NoiseProjectionWork;

extern s32 resolve_record_orientation_or_fallback();
extern void select_sprite_entry(void *object, s16 table_index, s16 entry_index);

#include "modules/dungeon_ovl_7f43f800_p01.h"
extern NoiseAttackSteps noise_attack_direction_steps;
extern u8 noise_frame_set_1[];
extern u8 noise_particle_frames;
void advance_action_and_spawn_random_effects(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_noise_behavior(ActorRecord *motion, ObjectPosition *render_ctx, SpriteFrameState *map_entity, ActorRecord *actor);
#endif
