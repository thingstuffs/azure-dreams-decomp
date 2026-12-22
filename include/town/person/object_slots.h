#ifndef TOWN_PERSON_OBJECT_SLOTS_H
#define TOWN_PERSON_OBJECT_SLOTS_H
#include "town/person/slot_callbacks.h"
#include "shared/town_object.h"
struct TownObjectRecord;

/* Scene object callbacks that register fixed scene slots. */
struct SpriteFrameState;


/* Tables passed to register_object_slot_with_tables, grouped by the registering slot. */
extern TownStateHandler town_slot_8_state_handlers[];
extern TownIndexedHandler town_slot_8_indexed_handlers[];
extern s32 *town_slot_8_animation_tables[];
extern PersonDescriptor town_slot_8_descriptor[];

extern TownStateHandler town_slot_50_shared_state_handlers[];
extern TownIndexedHandler town_slot_50_shared_indexed_handlers[];
extern s32 *town_slot_50_shared_animation_tables[];
extern PersonDescriptor town_slot_50_shared_descriptor[];

extern TownStateHandler town_slot_4_state_handlers[];
extern TownIndexedHandler town_slot_4_indexed_handlers[];
extern s32 *town_slot_4_animation_tables[];
extern PersonDescriptor town_slot_4_descriptor[];

extern TownStateHandler town_slot_45_shared_state_handlers[];
extern TownIndexedHandler town_slot_45_shared_indexed_handlers[];
extern s32 *town_slot_45_shared_animation_tables[];
extern PersonDescriptor town_slot_45_shared_descriptor[];

extern TownStateHandler town_slot_35_shared_state_handlers[];
extern TownIndexedHandler town_slot_35_shared_indexed_handlers[];
extern s32 *town_slot_35_shared_animation_tables[];
extern PersonDescriptor town_slot_35_shared_descriptor[];

extern TownStateHandler town_slot_33_shared_state_handlers[];
extern TownIndexedHandler town_slot_33_shared_indexed_handlers[];
extern s32 *town_slot_33_shared_animation_tables[];
extern PersonDescriptor town_slot_33_shared_descriptor[];

extern s32 *town_actor_slot_16_animation_tables[];
extern PersonDescriptor town_actor_slot_16_descriptor[];
extern TownStateHandler town_actor_slot_16_state_handlers[];
extern TownIndexedHandler town_actor_slot_16_indexed_handlers[];
extern PersonDescriptor okami_descriptor[];
extern TownStateHandler okami_state_handlers[];
extern TownIndexedHandler okami_script_action_handlers[];
extern s32 *town_slot_60_animation_tables[];
extern PersonDescriptor town_slot_60_descriptor[];
extern TownStateHandler town_slot_60_state_handlers[];
extern TownIndexedHandler town_slot_60_indexed_handlers[];
extern s32 *town_slot_59_animation_tables[];
extern PersonDescriptor town_slot_59_descriptor[];
extern TownStateHandler town_slot_59_state_handlers[];
extern TownIndexedHandler town_slot_59_indexed_handlers[];
extern s32 *town_slot_58_animation_tables[];
extern PersonDescriptor town_slot_58_descriptor[];
extern TownStateHandler town_slot_58_state_handlers[];
extern TownIndexedHandler town_slot_58_indexed_handlers[];
extern s32 *town_slot_48_animation_tables[];
extern PersonDescriptor town_slot_48_descriptor[];
extern TownStateHandler town_slot_48_state_handlers[];
extern TownIndexedHandler town_slot_48_indexed_handlers[];
extern s32 *town_slot_47_animation_tables[];
extern PersonDescriptor town_slot_47_descriptor[];
extern TownStateHandler town_slot_47_state_handlers[];
extern TownIndexedHandler town_slot_47_indexed_handlers[];
extern s32 *town_slot_52_animation_tables[];
extern PersonDescriptor town_slot_52_descriptor[];
extern TownStateHandler town_slot_52_state_handlers[];
extern TownIndexedHandler town_slot_52_indexed_handlers[];
extern s32 *etto_animation_lists[];
extern PersonDescriptor etto_descriptor[];
extern TownIndexedHandler etto_script_action_handlers[];
extern TownStateHandler etto_state_handlers[];
extern s32 *granny_animation_lists[];
extern PersonDescriptor granny_descriptor[];
extern TownIndexedHandler granny_script_action_handlers[];
extern TownStateHandler granny_state_handlers[];
extern s32 *jorda_animation_lists[];
extern PersonDescriptor jorda_descriptor[];
extern TownIndexedHandler jorda_script_action_handlers[];
extern TownStateHandler jorda_state_handlers[];
extern s32 *okami_animation_lists[];
extern s32 *weedy_animation_lists[];
extern PersonDescriptor weedy_descriptor[];
extern TownIndexedHandler weedy_script_action_handlers[];
extern TownStateHandler weedy_state_handlers[];
extern s32 *town_actor_slots_70_to_73_shared_animation_tables[];
extern PersonDescriptor town_actor_slots_70_to_73_shared_descriptor[];
extern TownStateHandler town_actor_slots_70_to_73_shared_state_handlers[];
extern TownIndexedHandler town_actor_slots_70_to_73_shared_indexed_handlers[];

extern s32 *town_actor_response_animation_tables[];
extern PersonDescriptor town_actor_response_descriptor;
extern TownStateHandler town_actor_response_state_handlers[];
extern TownIndexedHandler town_actor_response_indexed_handlers[];

#endif
