#ifndef TOWN_SCENE_OBJECT_SLOTS_H
#define TOWN_SCENE_OBJECT_SLOTS_H
#include "town/scene/slot_initializers.h"
#include "shared/town_object.h"

/* Scene object callbacks that register fixed scene slots. */
struct SpriteFrameState;

void initialize_scene_slot_1_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_fon_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_3(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_60_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_27(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_mother_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_59_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_31(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_68(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_mia_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_vivian_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_11_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_patty_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_fur_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_13(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_ghosh_sibling_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_ghosh_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_cellist_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);

#include "town/scene/motion.h"

void initialize_scene_slot_16(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);



extern u8 town_slot_1_animation_tables[];
extern u8 town_slot_1_descriptor[];
extern u8 town_slot_1_state_handlers[];
extern u8 town_slot_1_indexed_handlers[];
extern u8 fon_animation_lists[];
extern u8 fon_descriptor[];
extern u8 fon_state_handlers[];
extern u8 fon_script_action_handlers[];
extern u8 town_slot_3_animation_tables[];
extern u8 town_slot_3_descriptor[];
extern u8 town_slot_3_state_handlers[];
extern u8 town_slot_3_indexed_handlers[];
extern u8 town_slot_60_context_animation_tables[];
extern u8 town_slot_60_context_descriptor[];
extern u8 town_slot_60_context_state_handlers[];
extern u8 town_slot_60_context_indexed_handlers[];
extern u8 town_slot_27_animation_tables[];
extern u8 town_slot_27_descriptor[];
extern u8 town_slot_27_state_handlers[];
extern u8 town_slot_27_indexed_handlers[];
extern u8 mother_animation_lists[];
extern u8 mother_descriptor[];
extern u8 mother_state_handlers[];
extern u8 mother_script_action_handlers[];
extern u8 D_800D63BC[];
extern u8 D_800D63C4[];
extern u8 D_800D63EC[];
extern u8 D_800D63F0[];
extern u8 town_slot_68_animation_tables[];
extern u8 town_slot_68_descriptor[];
extern u8 town_slot_68_state_handlers[];
extern u8 town_slot_68_indexed_handlers[];
extern u8 town_scene_slot_16_animation_tables[];
extern u8 town_scene_slot_16_descriptor[];
extern u8 town_scene_slot_16_state_handlers[];
extern u8 town_scene_slot_16_indexed_handlers[];
extern u8 mia_pool_animation_lists[];
extern u8 mia_pool_descriptor[];
extern u8 mia_pool_state_handlers[];
extern u8 mia_pool_script_action_handlers[];
extern u8 vivian_pool_animation_tables[];
extern u8 vivian_pool_descriptor[];
extern u8 vivian_pool_state_handlers[];
extern u8 vivian_pool_indexed_handlers[];
extern u8 town_slot_11_animation_tables[];
extern u8 town_slot_11_descriptor[];
extern u8 town_slot_11_state_handlers[];
extern u8 town_slot_11_indexed_handlers[];
extern u8 patty_pool_animation_lists[];
extern u8 patty_pool_descriptor[];
extern u8 patty_pool_state_handlers[];
extern u8 patty_pool_script_action_handlers[];
extern u8 fur_pool_animation_lists[];
extern u8 fur_pool_descriptor[];
extern u8 fur_pool_state_handlers[];
extern u8 fur_pool_script_action_handlers[];
extern u8 town_slot_13_animation_tables[];
extern u8 town_slot_13_descriptor[];
extern u8 town_slot_13_state_handlers[];
extern u8 town_slot_13_indexed_handlers[];
extern u8 ghosh_sibling_pool_animation_lists[];
extern u8 ghosh_sibling_pool_descriptor[];
extern u8 ghosh_sibling_pool_state_handlers[];
extern u8 ghosh_sibling_pool_script_action_handlers[];
extern u8 ghosh_pool_animation_lists[];
extern u8 ghosh_pool_descriptor[];
extern u8 ghosh_pool_state_handlers[];
extern u8 ghosh_pool_script_action_handlers[];
extern u8 cellist_animation_lists[];
extern u8 cellist_descriptor[];
extern u8 cellist_state_handlers[];
extern u8 cellist_script_action_handlers[];
#endif
