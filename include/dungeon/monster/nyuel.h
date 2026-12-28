#ifndef DUNGEON_MONSTER_NYUEL_H
#define DUNGEON_MONSTER_NYUEL_H

/* Prototypes of the functions defined in src/dungeon/monster/nyuel/. */
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/callback.h"
/* The spawner stands once in each load slot. */
ActorRecord *spawn_nyuel(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
s16 try_begin_monster_front_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void try_begin_monster_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_monster_move_reaiming_while_pending(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);





void move_actor_with_vertical_arc(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void wait_nyuel_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);



void advance_nyuel_attack_lunge(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void func_80171B58(void *action, s32 context, SpriteFrameState *sprite, void *state);

/* Body of the 16 cylinder segment nodes create_cylindrical_effect allocates and of the node
 * fade_effect_and_spawn_textured_objects updates: a colour fade over the lifetime, and in every tick four textured
 * children that take the corner X and Y and stack up in bands 16 high. */
typedef struct NyuelEffectBody {
    u8 pad_00[4];
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_07[0xF];
    s16 phase;
    u8 pad_18[2];
    s16 lifetime;
    u16 source_action_timer;
    s16 grid_offset;
    u16 age;
    u8 pad_22[0x42];
    s16 corners[4][3];
} NyuelEffectBody;

void fade_effect_and_spawn_textured_objects(NyuelEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void create_cylindrical_effect(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite);

void update_nyuel_behavior(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_facing_and_contact(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);

void walk_monster_to_tile_at_lower_cost(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_arg);

extern u8 nyuel_frame_set[];


extern ActorActionHandler nyuel_callbacks[];

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of try_begin_monster_front_attack. */
s16 func_80174BCC(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 nyuel_fade_object_sprite_source_template[12];

#endif
