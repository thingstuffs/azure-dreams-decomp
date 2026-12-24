#ifndef DUNGEON_MONSTER_NYUEL_H
#define DUNGEON_MONSTER_NYUEL_H

/* Prototypes of the functions defined in src/dungeon/monster/nyuel/. */
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/callback.h"
/* The spawner stands once in each load slot. */
ActorRecord *spawn_nyuel_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
ActorRecord *spawn_nyuel_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
ActorRecord *spawn_nyuel_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
ActorRecord *spawn_nyuel_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
ActorRecord *spawn_nyuel_slot_g(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
s16 check_movement_and_initialize_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void start_directional_animation_if_allowed(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_movement_and_tile_position(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);





void move_actor_with_vertical_arc(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_state_and_directional_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);



void advance_nyuel_attack_lunge(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void func_80171B58(void *action, s32 context, SpriteFrameState *sprite, void *state);

/* Body of the 16 cylinder segment nodes create_cylindrical_effect allocates and of the node
 * fade_effect_and_spawn_textured_objects updates: a colour fade over the lifetime, then four
 * textured children per tick that copy the four corner points. */
typedef struct NyuelEffectBody {
    u8 pad_00[4];
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_07[0xF];
    s16 phase;
    u8 pad_18[2];
    s16 lifetime;
    u16 timer;
    s16 grid_offset;
    u16 spawn_count;
    u8 pad_22[0x42];
    s16 corners[4][3];
} NyuelEffectBody;

void fade_effect_and_spawn_textured_objects(NyuelEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void create_cylindrical_effect(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite);

void update_nyuel_behavior(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_facing_and_contact(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);

void walk_monster_to_tile_at_lower_cost(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_arg);

extern u8 nyuel_frame_set[];
extern u8 func_80174ED8[];
extern u8 func_80174F00[];


extern ActorActionHandler nyuel_callbacks[];

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of check_movement_and_initialize_action. */
s16 func_80174BCC(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 nyuel_fade_object_sprite_source_template[12];

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum NyuelState {
    NYUEL_STATE_REPLACEMENT = 0x17, /* replaced by another monster */
};

#endif
