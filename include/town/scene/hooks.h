#ifndef TOWN_SCENE_HOOKS_H
#define TOWN_SCENE_HOOKS_H
struct ObjectPosition;
struct SpriteFrameState;
struct CatalogDisplay;
struct SceneObjectSet;
/* Scene callbacks for choice handling, shared responses, map changes and shop operations. */

#include "common.h"

/* clear_script_flag_db3.c */
void clear_script_flag_db3(void);

/* forward_context_value_options.c */
void update_resident_flags_node(void *unused_body, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite);

/* forward_context_value_to_handler.c */
s32 forward_choice_flag_if_entry_flagged_general_store_f(struct SceneObjectSet *first_arg, s32 second_arg);

/* forward_choice_flag_if_entry_flagged_general_store_b.c */
s32 forward_choice_flag_if_entry_flagged_general_store_b(struct SceneObjectSet *input_a, s32 input_b);

/* forward_choice_flag_if_entry_flagged_f.c */
s32 forward_choice_flag_if_entry_flagged_f(struct SceneObjectSet *first_value, s32 second_value);

/* forward_choice_flag_if_entry_flagged_g.c */
s32 forward_choice_flag_if_entry_flagged_g(struct SceneObjectSet *set, s32 entry_index);

/* forward_choice_flag_if_entry_flagged_j.c */
s32 forward_choice_flag_if_entry_flagged_j(struct SceneObjectSet *first_input, s32 second_input);

/* forward_unblocked_choice_h.c */
s32 forward_unblocked_choice_h(struct SceneObjectSet *set, s32 entry_index);

/* forward_unblocked_choice_i.c */
s32 forward_unblocked_choice_i(struct SceneObjectSet *set, s32 entry_index);

/* forward_choice_flag_if_entry_flagged_weapon_shop.c */
s32 forward_choice_flag_if_entry_flagged_weapon_shop(struct SceneObjectSet *set, s32 entry_index);

/* forward_choice_flag_if_entry_flagged_carpenter.c */
s32 forward_choice_flag_if_entry_flagged_carpenter(struct SceneObjectSet *set, s32 entry_index);

/* forward_choice_flag_if_entry_flagged_houses.c */
s32 forward_choice_flag_if_entry_flagged_houses(struct SceneObjectSet *set, s32 entry_index);

/* check_object_set_in_chosen_building.c */
s32 check_object_set_in_chosen_building(struct SceneObjectSet *set);

/* get_response_from_local_entry_pair.c */
u8 *get_response_from_local_entry_pair(struct SceneObjectSet *request, s32 unused, s32 selection);

/* dispatch_scene_alt_tables.c */
u8 *dispatch_scene_alt_tables(struct SceneObjectSet *request, s32 unused, s32 selection);

/* forward_unblocked_choice_j.c */
s32 forward_unblocked_choice_j(struct SceneObjectSet *set, s32 entry_index);

/* change_to_selected_home_map.c */
void change_to_selected_home_map(void);

/* buy_selected_weapon_shop_items.c */
void buy_selected_weapon_shop_items(void);

/* get_shared_entry_buffer_aa.c */
u8 *get_scene_shared_buffer_aa(void);

/* get_scene_shared_buffer_ab.c */
u8 *get_scene_shared_buffer_ab(void);

/* get_shared_entry_buffer_l.c */
u8 *get_shared_entry_buffer_l(void);

/* get_shared_entry_buffer_y.c */
u8 *get_shared_entry_buffer_y(void);

/* get_scene_shop_price_total.c */
s32 get_scene_shop_price_total(void);

/* has_carried_item.c */
s32 has_carried_item(s32 item_kind, s32 item_id);

/* no_op_callback.c */
void noop_script_callback(void);

/* install_clinic_object_sets.c */
void install_clinic_object_sets(void);

/* install_object_set_table.c */
void install_object_set_table(void);

/* process_goods_and_charge_price.c */
void process_goods_and_charge_price(void);

/* open_weapon_shop.c */
struct ObjectNodeHeader *open_weapon_shop(void);

/* request_entry_rescan.c */
void request_entry_rescan(void);

/* return_argument.c */
s32 return_argument(s32 value);

/* return_argument_b.c */
s32 return_argument_b(s32 value);

/* return_zero_fn.c */
s32 return_zero_fn(void);

/* return_zero_fn_p.c */
s32 return_zero_fn_p(void);

/* open_shared_town_door.c */
void open_shared_town_door(void);

/* set_global_entry_pair.c */
void set_global_entry_pair(struct SceneObjectSet *row, s32 entry_index);

/* install_scene_capture_object_sets.c */
void install_scene_capture_object_sets(void);

/* set_script_flag_db3.c */
void set_script_flag_db3(void);

/* shared_script_no_op.c */
void noop_shared_script_call(void);

void set_saved_choice_entry_flag(void);

u8 *get_response_from_local_rows_and_flags(struct SceneObjectSet *request, s32 unused, s32 selection);

struct InputRecord;

extern s16 scene_template_required_flags[];
extern u8 scene_shared_buffer_l[];

#endif
