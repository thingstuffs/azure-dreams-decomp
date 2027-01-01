#ifndef DUNGEON_ACTOR_EFFECT_H
#define DUNGEON_ACTOR_EFFECT_H

/* Prototypes of the functions defined in src/dungeon/actor/effect/. */
#include "dungeon/actor/lifecycle.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"

/* The reflected caster joins the actor list before growing and leaves it after the spell clears the active actor. */
typedef struct OwnerLinkedPulseBody {
    u8 pad_00[8];
    /* The pulse passes this copy of the active spell as the ability argument to create_actor_spell_effect. */
    ActorAbility ability;
    u8 pad_0B[8];
    u8 species;
    s32 property_flags;
    u8 pad_18[4];
    s32 state_flags;
    u8 pad_20[0xA];
    s16 facing;
    u8 pad_2C[0x2C];
    ObjectNodeHeader *previous_actor_header;
    ObjectNodeHeader *next_actor_header;
    ActorRecord *owner;
    u8 pad_64[0xE];
    u8 owner_tile_x;
    u8 owner_tile_y;
    u8 pad_74[0x14];
    u16 ground_height;
    s16 height_offset;
    u8 pad_8C[4];
    Fixed1616 start_z;
    s16 brightness;
    s16 scale_ticks;
    u16 action_flags;
    u8 phase;
    u8 pad_9B[2];
    u8 pulse_tick;
} OwnerLinkedPulseBody;

ObjectNodeHeader *create_reflected_spell_effect(ObjectPosition *spawn_pos, ActorRecord *source_state,
                                                ActorRecord *owner);

void update_salaman_dive_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

enum DroppedItemState {
    DROPPED_ITEM_AT_SOURCE = 0, /* wait for a lift, release or throw */
    DROPPED_ITEM_IN_FLIGHT = 1
};

enum {
    ITEM_THROW_TICKS_PER_TILE = 2,
    ITEM_THROW_DEFAULT_Z = -48,
    ITEM_CARRY_Z_OFFSET = 8
};

/* Body created by create_carryable_item_object (flags 0x110) and consumed by
 * update_thrown_or_dropped_item. The creator borrows its source actor's
 * position and sprite from the actor's node header. */
typedef struct DroppedObjectMotionBody {
    u8 pad_00[3];
    u8 luck;
    u8 pad_04[15];
    u8 species;
    s32 property_flags;
    s32 experience;
    s32 state_flags;
    s16 attack_power;
    u8 pad_22[4];
    u8 current_attack;
    u8 pad_27;
    u8 hp;
    u8 pad_29;
    s16 facing;
    u8 pad_2C[21];
    u8 pending_experience_high;
    u8 pending_experience_low;
    u8 pad_43[9];
    DungeonItemEntry *weapon;
    u8 pad_50[8];
    ObjectNodeHeader *previous_actor_header; /* live actor list links, the same words as ActorRecord's: the creator joins the list through insert_node_before_primary_actor */
    ObjectNodeHeader *next_actor_header;
    ActorRecord *carrier_or_attack_target;
    s16 hp_delta;
    u8 pad_66[4];
    s16 movement_facing;
    u8 turn_fraction;
    s8 pending_turn_updates;
    s16 turn_speed;
    u8 pad_70;
    u8 movement_queue_state;
    s8 target_tile_x;
    s8 target_tile_y;
    u8 pad_74[16];
    u8 accuracy;
    u8 attack_bonus;
    u8 pad_86[2];
    s16 ground_height;
    s16 travel_steps;
    ObjectPosition *source_position;
    SpriteFrameState *source_sprite;
    u8 pad_94[4];
    DungeonItemEntry item_copy; /* the item this object carries, copied from the entry it came from */
    DungeonItemEntry *item;
    s16 state;
    s16 carried;
    s16 step_ticks;
    u8 pad_A6[0x16];
} DroppedObjectMotionBody;

/* NODE_ANIMATION | NODE_POSITION leaves 0xBC bytes for the dropped item. */
typedef struct DroppedItemNode {
    ObjectNodeHeader header;
    DroppedObjectMotionBody body;
} DroppedItemNode;

DroppedItemNode *create_carryable_item_object(void *owner, ObjectPosition *source_coords,
                                              SpriteFrameState *unused_sprite, ActorRecord *actor,
                                              DungeonItemEntry *init_data, s16 item_slot);
void update_thrown_or_dropped_item(DroppedObjectMotionBody *body, register ObjectPosition *motion,
                                   SpriteFrameState *sprite);

/* Callback entry points. */
/* The function that creates the offset sprite sets the source body and starts the pulse timer. */
typedef struct OffsetSpritePulseBody {
    /* PAD: Bytes 0x00-0x03, 0x08-0x63 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[4];
    ActorRecord *source_body;
    u8 pad_08[0x5C];
    s16 phase;
    s16 ticks_left;
    u16 frame;
    s16 brightness;
} OffsetSpritePulseBody;

void update_effect_fade_scale_and_pulse(OffsetSpritePulseBody *effect, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite);

/* The two endpoints move by the full step and half the step respectively. */
typedef struct AngularSegmentBody {
    /* PAD: Bytes 0x00-0x0B, 0x18-0x65, 0x68-0x73 keep the body layout. No routine of this effect uses them after the
     * node is cleared. Observed from creation to removal. The trail routine update_position_history_and_shading can
     * read 0x2C-0x31 here through LinkedGraphicTrailBody.follow, when that still points at a node that was freed and
     * used again for this effect: those reads belong to the trail. */
    u8 pad_00[0xC];
    s32 step_x;
    s32 step_y;
    s32 step_z;
    u8 pad_18[0x4E];
    s16 fade_ticks;
    u8 pad_68[0xC];
    u16 facing;
} AngularSegmentBody;

void update_effect_positions_and_fade(AngularSegmentBody *effect, ObjectPosition *positions, SpriteFrameState *sprite);

void unmark_selected_item(void *selection);
s32 place_item_at_valid_floor_position(s16 x, s16 y, s16 z, struct SpritePartCommand *sprite_source,
                                       DungeonItemEntry *item);

s32 try_apply_paralysis_effect(struct ActorRecord *actor, s32 chance, s32 duration);
s32 try_apply_sleep_effect(struct ActorRecord *actor, s32 chance, s32 action);
#include "dungeon/actor/effect/create_item_render_object_api.h"
s16 find_floor_item_at_tile_and_height(s16 input_x, s16 input_y, s16 input_z);

s16 find_valid_floor_item_position(s16 x, s16 y, s16 z, s16 *out_x, s16 *out_y, s16 *out_height);

void mark_category_items(s32 group_bit);

struct ObjectNodeHeader;
struct State;
ObjectNodeHeader *create_source_linked_fading_effect(struct ObjectNodeHeader *source_node, s16 copy_position);
struct SpritePartCommand *get_item_sprite_source(DungeonItemEntry *item_data);
void snapshot_item_flag_bitmap(u16 unused_saved_setting);
s32 roll_paralysis_effect(struct ActorRecord *actor, s16 chance_limit, s16 duration);
s32 roll_poison_effect(struct ActorRecord *actor, s16 limit, s16 duration);
s32 roll_blind_effect(struct ActorRecord *actor, s16 limit, s16 duration);
s32 try_apply_blind_effect(struct ActorRecord *entity, s16 chance, s16 duration);

void compact_item_entry_table(s32 entry_index);

s32 draw_floor_items(s32 unused0, ObjectPosition *unused_position, SpriteFrameState *sprite);

void remove_floor_items_at_tile(s16 target_x, s16 target_y);

struct SourceLinkedFadeEffectBody;
void fade_effect_primitive(struct SourceLinkedFadeEffectBody *effect, ObjectPosition *unused_position,
                           SpriteFrameState *sprite);
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
struct StatusLinkedRenderBody;
s32 draw_status_linked_sprite_chain(struct StatusLinkedRenderBody *first_body, ObjectPosition *position,
                                    SpriteFrameState *sprite);
/* The first argument is the body whose node owns the sprite; the routine does not read it. */
void draw_actor_sprite_parts(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *sprite,
                             s16 depth_bias);
void update_owner_linked_pulsing_effect(OwnerLinkedPulseBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite);

extern u8 blind_failed_message[];
extern u8 blinded_message[];
extern const u8 item_lost_message[];
extern u8 paralysis_failed_message[];
extern u8 paralyzed_message[];
ObjectNodeHeader *create_item_flight_to_tile(s32 tile_x, s32 tile_y, s32 height, DungeonItemEntry *payload_ptr,
                                             s32 target_tile_x, s32 target_tile_y, s32 target_height);
s32 choose_water_medal_or_take_healing_herb(ActorRecord *actor);

extern SpriteSourceEntry source_linked_fading_effect_sprite_sources[];

ObjectNodeHeader *create_rising_fading_item(s32 tile_x, s32 tile_y, s32 z, DungeonItemEntry *init_data);

typedef struct BouncingItemBody {
    /* PAD: Bytes 0x00-0x97, 0x9C-0x9F, 0xA2-0xA3 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x98];
    s32 item_descriptor;
    u8 pad_9C[4];
    s16 state;
    u16 pad_a2;
    s16 squash_step;
    s16 remaining;
} BouncingItemBody;

void animate_item_squash_rise_and_fade(BouncingItemBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

typedef struct ThrownItemBody {
    /* PAD: Bytes 0x00-0x97, 0x9C-0x9F, 0xA2-0xA9 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad0[0x98];
    s32 item_descriptor;
    u8 pad9C[4];
    s16 remaining_steps;
    u8 padA2[8];
    s16 target_tile_x;
    s16 target_tile_y;
    s16 target_height;
} ThrownItemBody;

void move_item_to_floor_tile(ThrownItemBody *obj, ObjectPosition *position, SpriteFrameState *sprite);

s16 find_nearest_floor_item_in_room(SpriteFrameState *sprite, s32 filter, s16 *out_x, s16 *out_y);

/* Trap and item handlers pass a chance threshold to the actor status routines. */
enum StatusRollThreshold {
    STATUS_ROLL_SEAL = 0x20, /* Use the lower threshold for binding magic */
    STATUS_ROLL_NORMAL = 0x40, /* Ordinary chance of a status; sleep takes half of it */
    STATUS_ROLL_FORCED = 0x400, /* Use a threshold above the luck range. Protection and status limits still apply */
};

/* The chance in try_apply_sleep_effect and the sleep trap sets the threshold for roll_sleep_effect. */
enum SleepChance {
    SLEEP_CHANCE_SPELL = 16, /* Compare half the ordinary spell or hypnosis chance with the luck roll */
    SLEEP_CHANCE_MAGIC_BALL = 0xFF, /* Pass the luck check for a magic ball while still checking sleep protection */
};

#endif
