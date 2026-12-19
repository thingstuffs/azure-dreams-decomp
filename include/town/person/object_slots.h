#ifndef TOWN_PERSON_OBJECT_SLOTS_H
#define TOWN_PERSON_OBJECT_SLOTS_H
#include "town/person/slot_callbacks.h"
#include "shared/town_object.h"
struct TownObjectRecord;

/* Scene object callbacks that register fixed scene slots. */
struct SpriteFrameState;


/* Tables passed to register_object_slot_with_tables, grouped by the registering slot. */
extern u8 D_800D69B8[];
extern u8 D_800D69BC[];
extern u8 D_800D6988[];
extern u8 D_800D6990[];

extern u8 D_800D71F4[];
extern u8 D_800D71F8[];
extern u8 D_800D71C4[];
extern u8 D_800D71CC[];

extern u8 D_800D60C0[];
extern u8 D_800D60C4[];
extern u8 D_800D6090[];
extern u8 D_800D6098[];

extern u8 D_800D6718[];
extern u8 D_800D671C[];
extern u8 D_800D66E8[];
extern u8 D_800D66F0[];

extern u8 D_800D57A4[];
extern u8 D_800D57A8[];
extern u8 D_800D5774[];
extern u8 D_800D577C[];

extern u8 D_800D6C7C[];
extern u8 D_800D6C80[];
extern u8 D_800D6C4C[];
extern u8 D_800D6C54[];

extern u8 town_actor_slot_16_animation_tables[];
extern u8 town_actor_slot_16_descriptor[];
extern u8 town_actor_slot_16_state_handlers[];
extern u8 town_actor_slot_16_indexed_handlers[];
extern u8 okami_descriptor[];
extern u8 okami_state_handlers[];
extern u8 okami_script_action_handlers[];
extern u8 town_slot_60_animation_tables[];
extern u8 town_slot_60_descriptor[];
extern u8 town_slot_60_state_handlers[];
extern u8 town_slot_60_indexed_handlers[];
extern u8 town_slot_59_animation_tables[];
extern u8 town_slot_59_descriptor[];
extern u8 town_slot_59_state_handlers[];
extern u8 town_slot_59_indexed_handlers[];
extern u8 town_slot_58_animation_tables[];
extern u8 town_slot_58_descriptor[];
extern u8 town_slot_58_state_handlers[];
extern u8 town_slot_58_indexed_handlers[];
extern u8 town_slot_48_animation_tables[];
extern u8 town_slot_48_descriptor[];
extern u8 town_slot_48_state_handlers[];
extern u8 town_slot_48_indexed_handlers[];
extern u8 town_slot_47_animation_tables[];
extern u8 town_slot_47_descriptor[];
extern u8 town_slot_47_state_handlers[];
extern u8 town_slot_47_indexed_handlers[];
extern u8 town_slot_52_animation_tables[];
extern u8 town_slot_52_descriptor[];
extern u8 town_slot_52_state_handlers[];
extern u8 town_slot_52_indexed_handlers[];
extern u8 etto_animation_lists[];
extern u8 etto_descriptor[];
extern u8 etto_script_action_handlers[];
extern u8 etto_state_handlers[];
extern u8 granny_animation_lists[];
extern u8 granny_descriptor[];
extern u8 granny_script_action_handlers[];
extern u8 granny_state_handlers[];
extern u8 jorda_animation_lists[];
extern u8 jorda_descriptor[];
extern u8 jorda_script_action_handlers[];
extern u8 jorda_state_handlers[];
extern u8 okami_animation_lists[];
extern u8 weedy_animation_lists[];
extern u8 weedy_descriptor[];
extern u8 weedy_script_action_handlers[];
extern u8 weedy_state_handlers[];
extern u8 town_actor_slots_70_to_73_shared_animation_tables[];
extern u8 town_actor_slots_70_to_73_shared_descriptor[];
extern u8 town_actor_slots_70_to_73_shared_state_handlers[];
extern u8 town_actor_slots_70_to_73_shared_indexed_handlers[];

extern s32 town_actor_response_animation_tables[];
extern PersonDescriptor town_actor_response_descriptor;
extern s32 town_actor_response_state_handlers[];
extern TownIndexedHandler town_actor_response_indexed_handlers[];

#endif
