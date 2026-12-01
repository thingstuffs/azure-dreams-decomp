/* Configure actor slot e.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - PD:town/engine:800D7238, PD:town/engine:800D7240, PD:town/engine:800D7268, PD:town/engine:800D726C.
 */
#include "town/person/slot_callbacks.h"
#include "town/person/configure_actor_slot_e_g01193.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/*
 * Calls func_800C3050 with actor, 0x22, scene_slot_e_data_a, scene_slot_e_data_b,
 * scene_slot_e_data_c, scene_slot_e_data_d.
 */
void configure_actor_slot_34(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0x22, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Calls func_800C3050 with actor, 0xE, scene_slot_e_data_a, scene_slot_e_data_b,
 * scene_slot_e_data_c, scene_slot_e_data_d.
 */
void configure_actor_slot_14(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0xE, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Calls func_800C3050 with actor, 0x14, scene_slot_e_data_a, scene_slot_e_data_b,
 * scene_slot_e_data_c, scene_slot_e_data_d.
 */
void configure_actor_slot_20(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0x14, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Calls func_800C3050 with actor, 0x3A, scene_slot_e_data_a, scene_slot_e_data_b,
 * scene_slot_e_data_c, scene_slot_e_data_d.
 */
void configure_actor_slot_58(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0x3A, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Calls func_800C3050 with actor, 0x2B, scene_slot_e_data_a, scene_slot_e_data_b,
 * scene_slot_e_data_c, scene_slot_e_data_d.
 */
void configure_actor_slot_43(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0x2B, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Calls func_800C3050 with actor, 0x50, scene_slot_e_data_a, scene_slot_e_data_b,
 * scene_slot_e_data_c, scene_slot_e_data_d.
 */
void configure_actor_slot_80(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, 0x50, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}
