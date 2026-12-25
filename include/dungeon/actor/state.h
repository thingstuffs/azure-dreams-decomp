#ifndef DUNGEON_ACTOR_STATE_H
#define DUNGEON_ACTOR_STATE_H
struct ActorRecord;
struct ObjectPosition;

/* Prototypes of the functions defined in src/dungeon/actor/state/. */
#include "common.h"
#include "shared/entity.h"

void update_actor_status_and_mp(ActorRecord *entity);

struct SpriteFrameState;
struct ActorRecord;
void create_circular_segment_object(s16 new_state);
void set_actor_action_state_eight(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

struct ObjectPosition;
void set_default_action_after_floor_trap(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);

s32 propagate_actor_action_flag(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *actor);


void roll_actor_flag_once(ActorRecord *body, s32 divisor);

void begin_player_item_target_state(struct ActorRecord *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor);

void begin_player_frog_landing_state(ActorRecord *state, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor);

struct ObjectPosition;
struct SpriteFrameState;

void refresh_actor_proximity_state(struct ActorRecord *actor);

/* Functions and data declared for other files. */
s32 try_apply_confusion_status(struct ActorRecord *actor, s32 threshold_input, s32 kind_input);

struct ActorRecord *merge_creature_abilities_and_state(struct ActorRecord *first, struct ActorRecord *second, struct ActorRecord *destination);
s32 try_apply_status_effect(struct ActorRecord *target, s16 chance, s16 duration);

s32 is_actor_abduct_proof(ActorRecord *actor);

#include "shared/sprite_frame_state.h"
s16 relink_entity_and_clear_high_flag(ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity, s16 near_range, s16 far_range, s8 *state_out_addr);
s32 reset_actor_action_state(ActorRecord *actor, struct ObjectPosition *unused_position, SpriteFrameState *sprite, u8 *direction_frames);

s32 render_actor_part_chain(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);

u32 try_toggle_brainwash_status(ActorRecord *attacker, ActorRecord *target);

/* Body of a render effect that retires itself once the status byte it points at is set. */
typedef struct StatusLinkedRenderBody {
    u8 *status; /* byte whose nonzero value retires the effect */
    u8 pad_04[4];
    s16 initial_state;
} StatusLinkedRenderBody;

void retire_effect_when_status_set(StatusLinkedRenderBody *body);

extern s32 brainwash_applied_message[];
extern s32 brainwash_blocked_message[];
extern s32 brainwash_period[];
extern s32 brainwash_player_side_prefix_text[];
extern s32 brainwash_protected_message[];
extern u8 confused_message[];
extern u8 poison_failed_message[];
extern u8 poisoned_message[];
extern u8 species_default_ability[];
extern s8 loaded_resource_package_index;

void *build_status_effect_name_list(struct ActorRecord *actor, u8 *fallback);

extern s8 loaded_resource_package_index;

#endif
