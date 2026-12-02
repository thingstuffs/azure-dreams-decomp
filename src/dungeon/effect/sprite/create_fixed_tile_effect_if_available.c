#include "shared/dungeon_height_query.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/runtime.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "engine/scene.h"

typedef s32 M2C_UNK;

#ifndef NULL
#define NULL 0
#endif

 /* overlays/dungeon/first_pass_matched/func_80D403A8.c */
extern M2C_UNK fixed_tile_effect_resource_desc;
extern M2C_UNK fixed_tile_effect_sprite_commands;

/* Conditionally creates and initializes a type 0x12 object. */
void create_fixed_tile_effect_if_available(void) {
    ObjectPosition *graphics;
    ObjectNodeHeader *object;
    SpriteFrameState *animation;

    if (test_resident_bit(0xA2) == 0) {
        file_load_com(&fixed_tile_effect_resource_desc);
        object = allocate_flagged_object_node(0x12);
        if (object != NULL) {
            object->update_callback = &update_pulsing_actor_color;
            register_node(object, draw_linked_sprites_clipped);
            graphics = object->position;
            graphics->x.w.i = 0x820;
            graphics->y.w.i = 0x820;
            graphics->z.w.i = (s16)get_surface_height_at_coordinates(((u16)(graphics->x.w.i)), 0x820);
            animation = object->sprite;
            animation->scale_y = 0x1000;
            animation->scale_x = 0x1000;
            animation->source = &fixed_tile_effect_sprite_commands;
            animation->tpage_abr = 0x20;
            animation->flags = 0xC;
            animation->depth_bias = 6;
        }
    }
}
