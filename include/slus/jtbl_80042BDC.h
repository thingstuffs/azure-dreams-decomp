#ifndef SLUS_JTBL_80042BDC_H
#define SLUS_JTBL_80042BDC_H


struct ObjectNodeHeader;
/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "shared/entity.h"
#include "dungeon/item/actor_target.h"
#include "shared/record_ptrs.h"
extern int D_800814A0;
#include "shared/dungeon_status.h"




extern void *familiar_record_slots[32];

extern u8 status_end_action_1_text[];
extern u8 status_end_action_2_text[];
extern u8 status_end_action_3_text[];
extern u8 status_end_action_4_text[];
extern u8 status_end_action_5_text[];
extern u8 status_end_action_6_text[];
extern u8 status_end_action_7_text[];
extern u8 status_end_action_9_text[];
extern u8 status_end_action_10_text[];
extern u8 status_end_action_12_text[];
extern u8 status_end_action_32_text[];
extern u8 status_end_action_21_to_23_text[];
extern u8 status_end_action_18_text[];
extern u8 status_end_action_19_text[];
extern u8 status_end_action_20_text[];

typedef ActorRecord *(*Ctor_80042BDC)(int a0, int a1, int a2, int a3);

extern void          *get_unused_text_buffer(void);
#include "dungeon/item/message/text.h"
extern void           refresh_actor_proximity_state(ActorRecord *ent);
extern void           create_colored_effect_with_event(struct ObjectNodeHeader *p, int a1, int a2);
extern u8 *find_or_retain_sprite_resource_slot(int a0, s16 a1);
extern void           update_map_cell_flags_with_item_limit(int a0, int a1, int a2);
extern Ctor_80042BDC  load_monster_code_module(int a0, void *a1, int a2);
extern void           set_troll_spawn_variant_code(ActorRecord *ent);
extern void           copy_entity_record(void *obj, void *ent);
extern void           update_actor_status_and_mp(ActorRecord *obj);
extern void begin_actor_move_to_target_facing(ActorRecord *obj,void *a1, void *a2, ActorRecord *a3);
extern s32 update_actor_transform_from_parent(ActorRecord *obj, void *a1, void *a2,void *a3);
extern void           unlink_entity_node(void *ent);
extern void           cycle_map_cell_flags(int a0, int a1, int a2);
extern void apply_entity_effects(void *entity);

/* Dispatch entity actions, update flags, and create a replacement entity when requested. */

void end_status_effect_message(ActorRecord *ent, s16 action);

#endif
