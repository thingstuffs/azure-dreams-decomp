#ifndef DUNGEON_ACTOR_STATE_H
#define DUNGEON_ACTOR_STATE_H
struct ActorRecord;
struct ObjectPosition;

/* Actor action transitions, status checks and related callbacks. */
#include "common.h"
#include "shared/entity.h"

void update_actor_status_and_mp(ActorRecord *entity);

struct SpriteFrameState;
struct ActorRecord;
void create_circular_segment_object(s16 package_index);
void begin_salaman_defeat(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

struct ObjectPosition;
void update_actor_floor_trap(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                             ActorRecord *actor);

s32 check_grounded_and_enable_hover(struct ActorRecord *body, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite, struct ActorRecord *actor);

void roll_actor_flag_once(ActorRecord *body, s32 divisor);

void begin_player_item_target_state(struct ActorRecord *body, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor);

void begin_player_frog_landing_state(ActorRecord *body, ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor);

struct ObjectPosition;
struct SpriteFrameState;

void refresh_actor_proximity_state(struct ActorRecord *actor);

s32 try_apply_confusion_status(struct ActorRecord *actor, s32 threshold_input, s32 duration);

struct ActorRecord *merge_creature_abilities_and_state(struct ActorRecord *first, struct ActorRecord *second,
                                                       struct ActorRecord *destination);
s32 try_apply_poison_effect(struct ActorRecord *target, s16 chance, s16 duration);

s32 is_actor_abduct_proof(ActorRecord *actor);

#include "shared/sprite_frame_state.h"
s16 choose_creature_action_unless_blocked(ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity,
                                          s16 near_range, s16 far_range, s8 *route_room);
s32 try_begin_actor_sleep(ActorRecord *actor, struct ObjectPosition *unused_position, SpriteFrameState *sprite,
                          u8 *direction_frames);

s32 draw_visible_sprite_chain(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);

u32 try_toggle_brainwash_status(ActorRecord *attacker, ActorRecord *target);

/* Body of a render effect that retires itself once the status byte it points at is set. */
typedef struct StatusLinkedRenderBody {
    u8 *status;
    u8 pad_04[4];
    s16 vertex_y_offset;
} StatusLinkedRenderBody;

void retire_effect_when_status_set(StatusLinkedRenderBody *body);

extern const u8 brainwash_applied_message[];
extern const u8 brainwash_blocked_message[];
extern const u8 brainwash_period[];
extern const u8 brainwash_player_side_prefix_text[];
extern const u8 brainwash_protected_message[];
extern u8 confused_message[];
extern u8 poison_failed_message[];
extern u8 poisoned_message[];
extern u8 species_default_ability[];
extern s8 loaded_resource_package_index;

void *build_actor_talent_name_list(struct ActorRecord *actor, u8 *list_dst);

extern s8 loaded_resource_package_index;

/* Roll cutoffs for threshold_input in try_apply_confusion_status. */
enum ConfusionThreshold {
    CONFUSION_SPELL_THRESHOLD = 0x10, /* Test the ordinary LaBlind or LeBlind roll against this cutoff */
    CONFUSION_MANDARA_THRESHOLD = 0x28, /* Use the Mandara spin cutoff */
    CONFUSION_ALWAYS = 0xFF, /* Allow the confusion attempt regardless of the roll for the special variant */
    CONFUSION_LIGHT_THRESHOLD = 0x100, /* Use the Malicious Light tile cutoff */
};

/* The chance in try_apply_poison_effect and the trap limit both feed roll_poison_effect. */
enum PoisonChance {
    POISON_AREA_THRESHOLD = 0x10, /* Use the normal Neapoison and Noapoison threshold for the area roll */
    POISON_SPIRAL_THRESHOLD = 0x20, /* Use the higher threshold for the spiral attack */
    POISON_BYPASS_LUCK = 0xFF, /* Poison whatever the target's luck */
};

#endif
