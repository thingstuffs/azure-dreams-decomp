#ifndef DUNGEON_PLAYER_H
#define DUNGEON_PLAYER_H

/* Function contracts owned by src/dungeon/player/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "records/Rec_func_8008D024_arg0.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_item_entries.h"
#include "records/Rec_func_8008ACDC_arg0.h"
/* Add four bytes per slot to the player base before applying this view.
 * Deployment stores the active actor and its inventory entry together. */
typedef struct FamiliarItemSlotView {
    u8 pad_00[0xAC];
    ActorRecord *familiar;
    u8 pad_B0[0x20];
    DungeonItemEntry *item;
} FamiliarItemSlotView;

/* get_lift_target_at_tile returns either an actor or a dropped item.
 * During a throw both bodies receive these flags, bytes and step count.
 * The player's link itself also holds unrelated objects in other actions. */
typedef struct CarriedThrowParameters {
    u8 pad_00[0x13];
    s8 species; /* Positive for a carried creature, -1 for a dropped item. */
    u8 pad_14[8];
    u32 state_flags;
    u8 pad_20[0x64];
    u8 unk_84;
    u8 unk_85;
    u8 pad_86[4];
    s16 travel_steps;
} CarriedThrowParameters;

s32 request_familiar_deployment_change(void *actor_arg, ObjectPosition *position, SpriteFrameState *display, DungeonItemEntry *item, s32 slot);
s16 get_clamped_adjusted_value(ActorRecord *actor);
void begin_actor_turn_toward_target(PlayerRecord *player, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *motion);
s32 begin_familiar_command_selection(PlayerRecord *player, ObjectPosition *context, SpriteFrameState *display, s32 target_index, s32 action_mode);
s32 begin_familiar_summoning(ActorRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite, DungeonItemEntry *item);
void apply_pending_byte_increase(void *unused_0, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *object);
void begin_player_damage_reaction(void *action, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor);
void begin_player_pickup_animation(ActorRecord *actor, ObjectPosition *target_position, SpriteFrameState *target, ActorRecord *source);
void begin_player_sleep_action(void *record, ObjectPosition *unused, SpriteFrameState *object, ActorRecord *entity);
void begin_player_wait_turn(ActorRecord *state, ObjectPosition *mode, SpriteFrameState *sprite, ActorRecord *entity);
s32 begin_selected_target_level_up(ActorRecord *actor_state, ObjectPosition *action_arg, SpriteFrameState *sprite, ActorRecord *target);
s32 begin_target_flagged_action(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *unused, ActorRecord *target);
void begin_wake_nearby_monsters(ActorRecord *state_ptr, ObjectPosition *unused_position, SpriteFrameState *target_ptr, ActorRecord *angle_ptr);
void begin_familiar_deployment_change(ActorRecord *obj, ObjectPosition *unused_position, SpriteFrameState *sprite, s32 mode, s16 variant);
void clear_player_linked_action_flags(void);
s32 dispatch_dungeon_category_action(ActorRecord *actor, void *action, s16 dispatch_mode, s32 handler_param);
s32 reject_forbidden_familiar_recall(s32 entry_index);
void select_player_motion_animation(void *entity, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *state);
void set_familiar_formation_offset(s32 entry_index, s8 value);
void set_linked_actor_code_and_mirror(s16 object_index, s16 value);
void set_linked_actor_pending_value(s32 entry_index, s32 value);
void update_player_height_step(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor);



void begin_player_push(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor,
    s16 move_state);
void process_dungeon_menu_selection(PlayerRecord *state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_hop_and_return(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_player_push(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *model);

void update_active_nodes_and_render_frame(void);
void queue_framebuffer_strip_quads(void);
void dispatch_object_renderers(void);


void begin_parameterized_actor_action(void *object, ObjectPosition *unused_1, void *unused_2, void *word_value, s32 halfword_value);

void begin_player_menu_action(ActorRecord *actor, ObjectPosition *unused_1, SpriteFrameState *unused_2, void *action_value);

void begin_player_trap_trigger(void *object, void *unused_1, SpriteFrameState *unused_2, void *shared_value);

void create_familiar_deployment_overlay(void *owner_body, ObjectPosition *source_pos, SpriteFrameState *owner);
void update_familiar_deployment_change(ActorRecord *actor, ObjectPosition *map, SpriteFrameState *entity, ActorRecord *context);
struct FamiliarDeploymentOverlayBody;
void update_familiar_deployment_overlay(struct FamiliarDeploymentOverlayBody *body, ObjectPosition *unused, SpriteFrameState *sprite_data);

void begin_player_jump(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct DungeonItemEntry;
void equip_item_and_update_status(ActorRecord *context, DungeonItemEntry *item);

void change_equipped_item_and_notify(ActorRecord *actor, struct DungeonItemEntry *requested_item);

void restore_player_control_callback(void *target, void *source);

s16 get_item_slot_number(DungeonItemEntry *item);

void resolve_familiar_deployment_request(void *player_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, struct DungeonItemEntry *selection_ptr);
struct SpriteFrameState;
s32 reveal_triggered_trap(PlayerRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *unused_target);
void store_recalled_familiar(s32 slot_table, ObjectPosition *unused_arg1, void *unused_arg2, ActorRecord *owner);


void update_familiar_command_selection(PlayerRecord *state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_floor_exit_transition(PlayerRecord *state, ObjectPosition *unused_position, SpriteFrameState *tile, ActorRecord *actor);

void advance_actor_death_transition(ActorRecord *context, ObjectPosition *unused, SpriteFrameState *input, ActorRecord *entity);

void advance_category_action_callback(ActorRecord *object, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *context);

void finish_player_action_animation(ActorRecord *target, ObjectPosition *unused, SpriteFrameState *flag_data, ActorRecord *source);

extern u8 D_80081471;
extern u8 dungeon_actor_exhausted_tail_message[17];
extern u8 dungeon_familiar_collar_holder_blocks_takeout_message[];
extern u8 dungeon_familiar_collar_lost_command_message[];
extern u8 dungeon_familiar_collar_lost_resolve_message[16];
extern u8 dungeon_familiar_fainted_cannot_take_out_tail_message[54];
extern u8 dungeon_familiar_lost_request_first_lead_message[19];
extern u8 dungeon_familiar_lost_request_first_tail_message[14];
extern u8 dungeon_familiar_lost_request_second_lead_message[19];
extern u8 dungeon_familiar_lost_request_second_tail_message[14];
extern u8 dungeon_familiar_lost_resolve_lead_message[16];
extern u8 dungeon_familiar_lost_resolve_tail_message[16];
extern u8 dungeon_familiar_no_place_lead_message[31];
extern u8 dungeon_familiar_no_place_period_message[3];
extern u8 dungeon_familiar_recall_floor_forbidden_tail_message[];
extern u8 dungeon_familiar_returned_to_bag_tail_message[26];
extern u8 dungeon_familiar_taken_out_tail_message[18];
extern u8 dungeon_map_item_used_infix_message[9];
extern u8 dungeon_map_item_used_period_message[9];
extern u8 dungeon_menu_give_equipped_item_refused_message[];
extern u8 dungeon_menu_give_no_familiar_message[];
extern u8 dungeon_menu_no_place_first_lead_message[32];
extern u8 dungeon_menu_no_place_first_period_message[3];
extern u8 dungeon_menu_no_place_second_lead_message[32];
extern u8 dungeon_menu_no_place_second_period_message[3];
extern u8 dungeon_player_eating_ate_infix_message[];
extern u8 dungeon_player_eating_period_message[];
extern u8 dungeon_wake_nearby_monsters_message;
extern u8 dungeon_wake_nearby_monsters_no_effect_message;
extern u8 player_wake_monsters_start_direction_frames[8];
extern u8 player_camera_reset_exit_direction_frames[8];
extern u8 player_push_move_direction_frames[];
extern u8 player_sleep_direction_frames;
extern u8 player_eating_direction_frames[];
extern u16 player_last_tile_x;
extern u16 player_last_tile_y;
extern u8 dungeon_carry_blocked_temporary_item_message[];
extern u8 dungeon_already_carrying_item_suffix_text[];

extern u8 player_wake_monsters_action_direction_frames[];
extern u8 player_jump_direction_frames[8];

#endif
