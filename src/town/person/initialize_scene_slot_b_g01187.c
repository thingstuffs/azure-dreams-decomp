/* Initialize scene slot b. */
#include "town/person/slot_callbacks.h"
#include "town/person/initialize_scene_slot_b_g01187.h"
#include "shared/sprite_frame_state.h"

/* Registers the object in scene slot 46 using the four local setup tables. */
void initialize_scene_slot_46(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 46, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 38 using the four local setup tables. */
void initialize_scene_slot_38(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 38, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 30 using the four local setup tables. */
void initialize_scene_slot_30(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 30, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 57 using the four local setup tables. */
void initialize_scene_slot_57_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 57, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 62 using the four local setup tables. */
void initialize_scene_slot_62_context(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 62, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/* Registers the object in scene slot 24 using the four local setup tables. */
void initialize_scene_slot_24(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 24, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}

/*
 * Registers the object in scene slot 25 with shared tables, sets the sprite palette to 0x240 and
 * clears SPRITE_OWN_CLUT.
 */
void configure_actor_slot_25_and_render_state(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, 0x19, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c,
                  scene_slot_b_value_80);
    sprite->clut = CLUT_ROWS(9);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}

/* Registers the object in scene slot 69 using the four local setup tables. */
void initialize_scene_slot_69(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 69, scene_slot_b_value_58, scene_slot_b_value_5c, scene_slot_b_value_7c, scene_slot_b_value_80);
}
