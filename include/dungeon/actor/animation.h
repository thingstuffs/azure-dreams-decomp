#ifndef DUNGEON_ACTOR_ANIMATION_H
#define DUNGEON_ACTOR_ANIMATION_H

/* Function contracts owned by src/dungeon/actor/animation/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_part_command.h"
void *reset_actor_animation_state(ActorRecord *body);
void finish_paralyzed_actor_action(ActorRecord *entity, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *context);


void update_trailing_effect_animation(ActorTrailWork *effect, ObjectPosition *transform, SpriteFrameState *render_data);

/* dungeon/actor/animation/initialize_actor_sprite_and_animation.c */
void initialize_actor_sprite_and_animation(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite, s32 init_flags);

void D_800D8728(ActorRecord *, ObjectPosition *, SpriteFrameState *);
extern u8 spawn_animation_vram_rows[];
extern SpritePartTexture linked_effect_direction_entries[];
extern SpritePartTexture trailing_effect_frame_limit[];

/* Active node update receives the body, motion record and sprite. */
void animate_and_schedule_dungeon_spawn(EntityRec *state, struct ObjectPosition *unused_1,
                                        struct SpriteFrameState *unused_2);

#endif
