#ifndef DUNGEON_MONSTER_NYUEL_H
#define DUNGEON_MONSTER_NYUEL_H

/* Prototypes of the functions defined in src/dungeon/monster/nyuel/. */
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/callback.h"
s32 check_movement_and_initialize_action(ActorRecord *action_state, ObjectPosition *action_ctx, SpriteFrameState *sprite, ActorRecord *actor);
void start_directional_animation_if_allowed(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_movement_and_tile_position(ActorRecord *object, ObjectPosition *entry_context, SpriteFrameState *tile, ActorRecord *actor);





void move_actor_with_vertical_arc(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_state_and_directional_effect(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor);



void advance_nyuel_attack_lunge(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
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

void fade_effect_and_spawn_textured_objects(NyuelEffectBody *state, ObjectPosition *position, SpriteFrameState *sprite);
void create_cylindrical_effect(ActorRecord *source, ObjectPosition *origin);

void update_nyuel_behavior(ActorRecord *entity, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
void update_monster_facing_and_contact(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);

void finish_nyuel_tile_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *value_arg, ActorRecord *actor_arg);

extern u8 nyuel_frame_set[];
extern u8 func_80174ED8[];
extern u8 func_80174F00[];
void nyuel_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

s32 D_801740B4(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct FlameStripPiece;
void D_80174108(struct FlameStripPiece *effect);

extern ActorActionHandler nyuel_callbacks[];

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of check_movement_and_initialize_action. */
s32 func_80174BCC(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 nyuel_fade_object_sprite_source_template[12];

#endif
