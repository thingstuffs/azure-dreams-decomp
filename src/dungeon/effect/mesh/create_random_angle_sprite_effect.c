#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "engine/node.h"
#include "sdk/libc.h"



/* Create an object and initialize its fields and randomized child state. */
void create_random_angle_sprite_effect(ObjectNodeHeader *object_value, u16 *spell_context)
{
    s32 random_value;
    SpriteFrameState *child;
    ObjectNodeHeader *object;
    FollowSeekSpriteBody *fields;

    object = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = D_80024050;
        fields = NODE_BODY(object);
        fields->phase = 0;
        fields->frames_left = 0;
        fields->updates = 0;
        fields->source_node = object_value;
        fields->target_node = &scene_object_list_anchor;
        fields->spell_context = spell_context;
        child = object->sprite;
        child->source = random_angle_sprite_sources[0];
        child->color.c.b = 0x40;
        child->color.c.g = 0x40;
        child->color.c.r = 0x40;
        child->scale_y = 0x1800;
        child->scale_x = 0x1800;
        random_value = rand();
        child->angle_z = random_value % 0x1000;
        child->clut = 0x7DCF;
        child->tpage_abr |= 0x20;
        child->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
    }
}
