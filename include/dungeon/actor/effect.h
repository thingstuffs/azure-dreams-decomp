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

struct Rec_D_800287A4;

/* The spell caster joins the actor list for the active phase of the pulse. */
typedef struct OwnerLinkedPulseBody {
    u8 pad_00[8];
    u8 spell_id;
    u8 variant;
    u8 pad_0A[9];
    u8 species;
    s32 property_flags;
    u8 pad_18[4];
    s32 state_flags;
    u8 pad_20[0xA];
    s16 facing;
    u8 pad_2C[0x2C];
    ObjectNodeHeader *previous_actor_header;
    ObjectNodeHeader *next_actor_header;
    struct Rec_D_800287A4 *owner;
    u8 pad_64[0xE];
    u8 owner_tile_x;
    u8 owner_tile_y;
    u8 pad_74[0x14];
    u16 ground_height;
    s16 height_offset;
    u8 pad_8C[4];
    UFixed1616 start_z;
    u16 brightness;
    u16 scale_ticks;
    u16 action_flags;
    u8 phase;
    u8 pad_9B[2];
    u8 pulse_tick;
} OwnerLinkedPulseBody;

struct Rec_D_800287A4;
void *create_owner_linked_pulsing_effect(ObjectPosition *spawn_pos, ActorRecord *source_state, struct Rec_D_800287A4 *owner);




void advance_damage_effect_and_particles(ActorRecord *effect, ObjectPosition *context, SpriteFrameState *record, ActorRecord *actor);



/* Body created by create_dropped_item_object (flags 0x110) and consumed by
 * update_dropped_object_motion. The creator borrows its source actor's
 * position and sprite from the actor's node header. */
typedef struct DroppedObjectMotionBody {
    u8 pad_00[0x13];
    u8 species;
    s32 property_flags;
    u8 pad_18[4];
    s32 state_flags;
    u8 pad_20[0xA];
    s16 facing;
    u8 pad_2C[0x2C];
    ObjectNodeHeader *previous_actor_header; /* live actor list links, the same words as ActorRecord's: the creator joins the list through insert_node_before_primary_actor */
    ObjectNodeHeader *next_actor_header;
    ActorRecord *source_actor;
    u8 pad_64[6];
    s16 movement_facing;
    u8 pad_6C[0x1C];
    s16 ground_height;
    s16 travel_steps;
    ObjectPosition *source_position;
    SpriteFrameState *source_sprite;
    u8 pad_94[4];
    s32 item_copy;
    DungeonItemEntry *item;
    s16 state;
    s16 carried;
    s16 step_ticks;
    u8 pad_A6[0x16];
} DroppedObjectMotionBody;

ObjectNodeHeader *create_dropped_item_object(void *owner, ObjectPosition *source_coords, SpriteFrameState *unused,
                                 ActorRecord *source_data, DungeonItemEntry *init_data, s16 tile_id);
void update_dropped_object_motion(DroppedObjectMotionBody *object, register ObjectPosition *motion, SpriteFrameState *tile);


/* Callback entry points. */
/* The function that creates the offset sprite sets the source body and starts the pulse timer. */
typedef struct OffsetSpritePulseBody {
    u8 pad_00[4];
    void *source_body;
    u8 pad_08[0x5C];
    s16 phase;
    u16 ticks_left;
    u16 frame;
    s16 brightness;
} OffsetSpritePulseBody;

void advance_effect_fade_scale_and_pulse(OffsetSpritePulseBody *effect, ObjectPosition *unused,
                                        SpriteFrameState *output);

/* The two endpoints move by the full step and half the step respectively. */
typedef struct AngularSegmentBody {
    u8 pad_00[0xC];
    s32 step_x;
    s32 step_y;
    s32 step_z;
    u8 pad_18[0x4E];
    s16 fade_ticks;
    u8 pad_68[0xC];
    u16 facing;
} AngularSegmentBody;

void advance_effect_positions_and_fade(AngularSegmentBody *effect, ObjectPosition *positions, SpriteFrameState *color);

void unmark_selected_item(void *selection);
/* Functions and data declared for other files. */
s32 place_item_at_valid_floor_position(s32 x, s32 y, s32 z, void *sprite_source, DungeonItemEntry *object_data);

s32 try_apply_paralysis_effect(struct ActorRecord *actor, s32 chance, s32 action);
#include "dungeon/actor/effect/create_item_render_object_api.h"
s32 find_floor_item_at_world_position(s32 input_x, s32 input_y, s32 input_z);

s16 find_valid_floor_item_position(s16 x, s16 y, s16 z, s16 *out_x, s16 *out_y, s16 *out_distance);

void mark_category_items(s32 group_bit);

struct ObjectNodeHeader;
struct State;
void *create_source_linked_fading_effect(struct ObjectNodeHeader *source, s16 copy_position);
void *get_item_sprite_source(DungeonItemEntry *item_data);
void snapshot_item_flag_bitmap(u16 unused_saved_setting);
s32 roll_paralysis_effect(struct ActorRecord *state, s16 value, s16 flag);
s32 roll_poison_effect(struct ActorRecord *state_ptr, s16 limit_input, s16 byte_input);
s32 roll_blind_effect(struct ActorRecord *state_ptr, s16 limit_input, s16 byte_input);
s32 try_apply_blind_effect(struct ActorRecord *entity, s16 chance, s16 effect_value);

void compact_item_entry_table(s32 entry_index);


s32 render_floor_items(s32 unused_value, ObjectPosition *unused_position, SpriteFrameState *render_params);

void remove_floor_items_at_tile(s16 target_x, s16 target_y);

struct SourceLinkedFadeEffectBody;
void fade_effect_primitive(struct SourceLinkedFadeEffectBody *effect, ObjectPosition *unused, SpriteFrameState *primitive);
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
struct StatusLinkedRenderBody;
s32 render_actor_sprite_chain(struct StatusLinkedRenderBody *initial_state, ObjectPosition *context, SpriteFrameState *entry);
void update_owner_linked_pulsing_effect(OwnerLinkedPulseBody *effect, ObjectPosition *position, SpriteFrameState *appearance);

extern u8 blind_failed_message[];
extern u8 blinded_message[];
extern s32 item_lost_message;
extern u8 paralysis_failed_message[];
extern u8 paralyzed_message[];
void * create_tile_centered_item_effect(s32 tile_x, s32 tile_y, s32 height, DungeonItemEntry *payload_ptr, s32 field_aa, s32 field_ac, s32 field_ae);
s32 select_random_eligible_item_entry(ActorRecord *actor);


extern SpriteSourceEntry source_linked_fading_effect_sprite_sources[];

ObjectNodeHeader *create_timed_effect_at_tile(s32 tile_x, s32 tile_y, s32 z, DungeonItemEntry *init_data);

typedef struct BouncingItemBody {
    u8 pad_00[0x98];
    s32 item_descriptor;
    u8 pad_9C[4];
    u16 state;
    u16 pad_a2;
    u16 counter;
    u16 remaining;
} BouncingItemBody;

void update_effect_bounce_and_fade(BouncingItemBody *effect, ObjectPosition *motion, SpriteFrameState *visual);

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

void update_floor_object_motion(ThrownItemBody *obj, ObjectPosition *pos, SpriteFrameState *target);

s16 find_nearest_floor_item_in_room(SpriteFrameState *sprite, s32 filter, s16 *out_x, s16 *out_y);

#endif
