#ifndef DUNGEON_PLAYER_H
#define DUNGEON_PLAYER_H

/* Prototypes of the functions defined in src/dungeon/player/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_item_entries.h"

s16 check_familiar_deployment_placement(PlayerRecord *actor, ObjectPosition *unused_position,
                                        struct SpriteFrameState *sprite, s16 *out_x, s16 *out_y,
                                        DungeonItemEntry *item);
s32 request_familiar_deployment_change(PlayerRecord *actor_arg, ObjectPosition *position, SpriteFrameState *display,
                                       DungeonItemEntry *item, s32 slot);
s16 get_clamped_attack_bonus(ActorRecord *actor);
void begin_player_dodge(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                        ActorRecord *actor);
s32 begin_familiar_command_selection(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *display,
                                     s32 target_index, s32 action_mode);
s32 begin_familiar_summoning(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             DungeonItemEntry *item);
void apply_pending_byte_increase(void *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                 ActorRecord *actor);
void begin_player_damage_reaction(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
void begin_player_pickup_animation(PlayerRecord *player, ObjectPosition *target_position, SpriteFrameState *sprite,
                                   ActorRecord *actor);
void begin_player_sleep_action(PlayerRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *entity);
void begin_player_wait_turn(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor);
s32 begin_selected_target_level_up(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *target);
s32 begin_player_egg_hatch(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor);
void begin_wake_sleepers_by_room_index(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                       ActorRecord *actor);
void begin_familiar_deployment_change(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                      s32 target_x, s16 target_y);
void clear_player_linked_action_flags(void);
struct DroppedObjectMotionBody;
/* The animation slot of the player's own sprite. */
#define PLAYER_SPRITE_SLOT 1
/* These are the dispatch_mode values. A deferred item action calls its handler directly with mode 0. */
enum ItemActionMode {
    ITEM_ACTION_RESUMED = 0, /* Resume the pending player action with a tagged target */
    ITEM_ACTION_FROM_MENU = 3,
    ITEM_ACTION_THROW_HIT = 0xD,
    ITEM_ACTION_ON_FAMILIAR = 0x15
};
s32 dispatch_dungeon_category_action(ActorRecord *actor, DungeonItemEntry *item, s16 dispatch_mode,
                                     struct DroppedObjectMotionBody *thrown);
s32 reject_forbidden_familiar_recall(s32 entry_index);
void begin_player_landing(struct ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor);
void set_familiar_formation_offset(s32 entry_index, s8 approach_direction);
void set_familiar_ai_mode(s16 object_index, s16 ai_mode);
void set_linked_actor_pending_value(s32 entry_index, s32 value);
void update_player_height_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

void begin_player_push(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor,
                       s16 move_state);
void process_dungeon_menu_selection(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void update_actor_hop_and_return(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_player_push(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_active_nodes_and_render_frame(void);
void queue_framebuffer_strip_quads(void);
void dispatch_object_renderers(void);

void begin_player_directed_pose(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_2,
                                u8 *frames, s32 frame_index);

void begin_player_menu_action(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                              struct ObjectNodeHeader *(*open)(struct ObjectNodeHeader *owner, s32 argument));

void begin_player_trap_trigger(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                               ActorRecord *active_actor);

void create_familiar_deployment_overlay(ActorRecord *owner_body, ObjectPosition *source_pos,
                                        SpriteFrameState *source_sprite);
void update_familiar_deployment_change(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor);
struct FamiliarDeploymentOverlayBody;
void update_familiar_deployment_overlay(struct FamiliarDeploymentOverlayBody *body, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite);

void begin_player_jump(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                       ActorRecord *actor);

struct DungeonItemEntry;
void equip_or_remove_weapon(ActorRecord *actor, DungeonItemEntry *item);

void equip_or_remove_shield(ActorRecord *actor, struct DungeonItemEntry *requested_item);

void restore_player_control_callback(ActorRecord *body_arg, ActorRecord *actor);

s16 get_item_slot_number(DungeonItemEntry *item);

void begin_familiar_removal_if_aware(void *player_data, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite, struct DungeonItemEntry *selection);
struct SpriteFrameState;
s32 reveal_triggered_trap(PlayerRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite,
                          ActorRecord *unused_target);
void store_recalled_familiar(struct PlayerRecord *player, ObjectPosition *unused_position,
                             SpriteFrameState *unused_arg2, ActorRecord *owner);

void update_familiar_command_selection(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor);
void update_floor_exit_transition(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                  ActorRecord *actor);

void update_player_death_transition(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *entity);

void update_category_action(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                            ActorRecord *actor);

void finish_player_action_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *actor);

extern u8 dungeon_actor_exhausted_tail_message[17];
extern u8 dungeon_familiar_collar_holder_blocks_takeout_message[];
extern u8 dungeon_familiar_collar_lost_command_message[];
extern u8 dungeon_familiar_collar_lost_resolve_message[16];
extern u8 dungeon_familiar_fainted_cannot_take_out_tail_message[54];
extern u8 dungeon_familiar_lost_request_first_lead_message[19];
extern u8 dungeon_familiar_lost_request_first_tail_message[14];
extern u8 dungeon_familiar_lost_request_second_lead_message[19];
extern u8 dungeon_familiar_lost_request_second_tail_message[14];
extern u8 dungeon_familiar_blue_collar_label_message[16];
extern u8 dungeon_familiar_red_collar_label_message[15];
extern u8 dungeon_menu_item_bag_full_lead_text[];
extern u8 dungeon_menu_item_bag_full_tail_message[];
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
extern u8 player_idle_end_direction_frames[8];
extern u8 player_push_move_direction_frames[];
extern u8 player_sleep_direction_frames[];
extern u8 player_eating_direction_frames[];
extern u16 player_last_tile_x;
extern u16 player_last_tile_y;
extern u8 dungeon_carry_blocked_temporary_item_message[];
extern u8 dungeon_already_carrying_item_suffix_text[];

extern u8 player_wake_monsters_action_direction_frames[];
extern u8 player_jump_direction_frames[8];

extern s32 (*filtered_render_draw_callbacks[])(void *, struct ObjectPosition *, struct SpriteFrameState *);

struct PlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;
void update_player_and_actor_turns(struct PlayerRecord *player, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

/* The action_mode of begin_familiar_command_selection becomes familiar_command_from_menu. */
enum FamiliarCommandSource {
    /* Show the command buttons and hide the map when a shoulder button selects a familiar */
    FAMILIAR_COMMAND_FROM_PAD = 0,
    FAMILIAR_COMMAND_FROM_MENU = 1, /* Use the menu selection and skip the extra button display */
};

/* get_item_slot_number returns a one-based inventory slot or a special record code. */
enum ItemSlotNumber {
    ITEM_SLOT_UNMATCHED = 0, /* Report that the item belongs to neither the inventory nor the two special records */
    ITEM_SLOT_HELD = 0x15, /* Identify held_item_record and leave its linked action flags alone */
    ITEM_SLOT_TEMPORARY = 0x16, /* Identify temporary_item_record and clear the selected floor entry on use */
};

#endif
