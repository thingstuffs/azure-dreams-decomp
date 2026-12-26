#ifndef DUNGEON_ACTOR_ANIMATION_H
#define DUNGEON_ACTOR_ANIMATION_H

/* Prototypes of the functions defined in src/dungeon/actor/animation/. */
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_part_command.h"
void *reset_actor_animation_state(ActorRecord *body);
void finish_paralyzed_actor_action(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *context);


void update_trailing_effect_animation(ActorTrailWork *effect, ObjectPosition *transform, SpriteFrameState *sprite);

/* dungeon/actor/animation/initialize_actor_sprite_and_animation.c */
void initialize_actor_sprite_and_animation(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite, s32 init_flags);

extern u16 spawn_animation_vram_rows[];
extern SpritePartTexture linked_effect_direction_entries[];
extern SpritePartTexture trailing_effect_frame_limit[];

/* Body of the object that turns the colours of a floor picture and puts one crystal down when its delay has run out. */
typedef struct FloorAnimationBody {
    s16 unk_00;
    s16 row_ticks;   /* ticks until the next row of colours */
    s16 unk_04;
    s16 row;         /* row uploaded last, in steps of eight */
    s16 spawn_delay; /* zero: no crystal is due */
} FloorAnimationBody;

/* Active node update receives the body, motion record and sprite. */
void animate_and_schedule_dungeon_spawn(FloorAnimationBody *state, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite);

#endif
