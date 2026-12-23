#ifndef TOWN_SCENE_OBJECT_SLOTS_H
#define TOWN_SCENE_OBJECT_SLOTS_H
#include "town/scene/slot_initializers.h"
#include "shared/town_object.h"

/* Scene object callbacks that register fixed scene slots. */
struct SpriteFrameState;

void initialize_scene_slot_1_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_fon_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_3(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_60_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_27(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_mother_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_59_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_31(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_68(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_mia_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_vivian_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_11_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_patty_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_fur_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_scene_slot_13(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_ghosh_sibling_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_ghosh_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_cellist_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

#include "town/scene/motion.h"

void initialize_scene_slot_16(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);



extern void **town_slot_1_animation_tables[];
extern PersonDescriptor town_slot_1_descriptor[];
extern TownStateHandler town_slot_1_state_handlers[];
extern TownIndexedHandler town_slot_1_indexed_handlers[];
extern void **fon_animation_lists[];
extern PersonDescriptor fon_descriptor[];
extern TownStateHandler fon_state_handlers[];
extern TownIndexedHandler fon_script_action_handlers[];
extern void **town_slot_3_animation_tables[];
extern PersonDescriptor town_slot_3_descriptor[];
extern TownStateHandler town_slot_3_state_handlers[];
extern TownIndexedHandler town_slot_3_indexed_handlers[];
extern void **town_slot_60_context_animation_tables[];
extern PersonDescriptor town_slot_60_context_descriptor[];
extern TownStateHandler town_slot_60_context_state_handlers[];
extern TownIndexedHandler town_slot_60_context_indexed_handlers[];
extern void **town_slot_27_animation_tables[];
extern PersonDescriptor town_slot_27_descriptor[];
extern TownStateHandler town_slot_27_state_handlers[];
extern TownIndexedHandler town_slot_27_indexed_handlers[];
extern void **mother_animation_lists[];
extern PersonDescriptor mother_descriptor[];
extern TownStateHandler mother_state_handlers[];
extern TownIndexedHandler mother_script_action_handlers[];
extern void **town_slot_68_animation_tables[];
extern PersonDescriptor town_slot_68_descriptor[];
extern TownStateHandler town_slot_68_state_handlers[];
extern TownIndexedHandler town_slot_68_indexed_handlers[];
extern void **town_scene_slot_16_animation_tables[];
extern PersonDescriptor town_scene_slot_16_descriptor[];
extern TownStateHandler town_scene_slot_16_state_handlers[];
extern TownIndexedHandler town_scene_slot_16_indexed_handlers[];
extern void **mia_pool_animation_lists[];
extern PersonDescriptor mia_pool_descriptor[];
extern TownStateHandler mia_pool_state_handlers[];
extern TownIndexedHandler mia_pool_script_action_handlers[];
extern void **vivian_pool_animation_tables[];
extern PersonDescriptor vivian_pool_descriptor[];
extern TownStateHandler vivian_pool_state_handlers[];
extern TownIndexedHandler vivian_pool_indexed_handlers[];
extern void **town_slot_11_animation_tables[];
extern PersonDescriptor town_slot_11_descriptor[];
extern TownStateHandler town_slot_11_state_handlers[];
extern TownIndexedHandler town_slot_11_indexed_handlers[];
extern void **patty_pool_animation_lists[];
extern PersonDescriptor patty_pool_descriptor[];
extern TownStateHandler patty_pool_state_handlers[];
extern TownIndexedHandler patty_pool_script_action_handlers[];
extern void **fur_pool_animation_lists[];
extern PersonDescriptor fur_pool_descriptor[];
extern TownStateHandler fur_pool_state_handlers[];
extern TownIndexedHandler fur_pool_script_action_handlers[];
extern void **town_slot_13_animation_tables[];
extern PersonDescriptor town_slot_13_descriptor[];
extern TownStateHandler town_slot_13_state_handlers[];
extern TownIndexedHandler town_slot_13_indexed_handlers[];
extern void **ghosh_sibling_pool_animation_lists[];
extern PersonDescriptor ghosh_sibling_pool_descriptor[];
extern TownStateHandler ghosh_sibling_pool_state_handlers[];
extern TownIndexedHandler ghosh_sibling_pool_script_action_handlers[];
extern void **ghosh_pool_animation_lists[];
extern PersonDescriptor ghosh_pool_descriptor[];
extern TownStateHandler ghosh_pool_state_handlers[];
extern TownIndexedHandler ghosh_pool_script_action_handlers[];
extern void **cellist_animation_lists[];
extern PersonDescriptor cellist_descriptor[];
extern TownStateHandler cellist_state_handlers[];
extern TownIndexedHandler cellist_script_action_handlers[];
#endif
