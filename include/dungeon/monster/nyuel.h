#ifndef DUNGEON_MONSTER_NYUEL_H
#define DUNGEON_MONSTER_NYUEL_H

/* Prototypes of the functions defined in src/dungeon/monster/nyuel/. */
#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/callback.h"
/* The spawner stands once in each load slot. */
ActorRecord *spawn_nyuel(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
s16 try_begin_monster_front_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);
void begin_monster_attack_at_normal_accuracy(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                             ActorRecord *actor);
void choose_monster_move_reaiming_while_pending(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                                ActorRecord *actor);

void update_nyuel_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void wait_nyuel_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_nyuel_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void func_80171B58(void *action, s32 context, SpriteFrameState *sprite, void *state);

struct RingSegmentBody;

void fade_effect_and_spawn_textured_objects(struct RingSegmentBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite);
void create_cylindrical_effect(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite);

void update_nyuel_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_motion_and_facing_with_facing_first(ActorRecord *body, ObjectPosition *position,
                                                        SpriteFrameState *sprite);

void walk_monster_to_tile_at_lower_cost(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);

extern u8 nyuel_defeat_direction_frames[];

extern ActorActionHandler nyuel_callbacks[];

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

extern SpritePartTexture nyuel_fade_object_sprite_source_template;

#endif
