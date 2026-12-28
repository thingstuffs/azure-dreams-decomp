#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "engine/node.h"
#include "sdk/libc.h"



/* Creates an additive sprite with a random rotation for a spell, keeping the source object and the spell's context. */
void create_random_angle_sprite_effect(ObjectNodeHeader *object_value, u16 *spell_context)
{
    s32 random_value;
    SpriteFrameState *child;
    ObjectNodeHeader *object;
    FollowSeekSpriteBody *fields;

    object = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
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
        child->color.c.r = child->color.c.g = child->color.c.b = 0x40;
        child->scale_x = child->scale_y = ONE * 3 / 2;
        random_value = rand();
        child->angle_z = random_value % 0x1000;
        child->clut = CLUT_ID(240, 503);
        child->tpage_abr |= BLEND_ADD;
        child->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
    }
}
