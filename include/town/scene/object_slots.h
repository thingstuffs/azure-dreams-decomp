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



extern u8 D_800D51C8[];
extern u8 D_800D51D0[];
extern u8 D_800D51F8[];
extern u8 D_800D51FC[];
extern u8 fon_animation_lists[];
extern u8 fon_descriptor[];
extern u8 fon_state_handlers[];
extern u8 fon_script_action_handlers[];
extern u8 D_800D5D18[];
extern u8 D_800D5D20[];
extern u8 D_800D5D48[];
extern u8 D_800D5D4C[];
extern u8 D_800D5E80[];
extern u8 D_800D5E88[];
extern u8 D_800D5EB0[];
extern u8 D_800D5EB4[];
extern u8 D_800D5F68[];
extern u8 D_800D5F70[];
extern u8 D_800D5F98[];
extern u8 D_800D5F9C[];
extern u8 mother_animation_lists[];
extern u8 mother_descriptor[];
extern u8 mother_state_handlers[];
extern u8 mother_script_action_handlers[];
extern u8 D_800D63BC[];
extern u8 D_800D63C4[];
extern u8 D_800D63EC[];
extern u8 D_800D63F0[];
extern u8 D_800D6490[];
extern u8 D_800D6498[];
extern u8 D_800D64C0[];
extern u8 D_800D64C4[];
extern u8 D_800D77C0[];
extern u8 D_800D77C8[];
extern u8 D_800D77F0[];
extern u8 D_800D77F4[];
extern u8 mia_pool_animation_lists[];
extern u8 mia_pool_descriptor[];
extern u8 mia_pool_state_handlers[];
extern u8 mia_pool_script_action_handlers[];
extern u8 D_800D793C[];
extern u8 D_800D7944[];
extern u8 D_800D796C[];
extern u8 D_800D7970[];
extern u8 D_800D79B0[];
extern u8 D_800D79B8[];
extern u8 D_800D79E0[];
extern u8 D_800D79E4[];
extern u8 patty_pool_animation_lists[];
extern u8 patty_pool_descriptor[];
extern u8 patty_pool_state_handlers[];
extern u8 patty_pool_script_action_handlers[];
extern u8 fur_pool_animation_lists[];
extern u8 fur_pool_descriptor[];
extern u8 fur_pool_state_handlers[];
extern u8 fur_pool_script_action_handlers[];
extern u8 D_800D7B0C[];
extern u8 D_800D7B14[];
extern u8 D_800D7B3C[];
extern u8 D_800D7B40[];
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
