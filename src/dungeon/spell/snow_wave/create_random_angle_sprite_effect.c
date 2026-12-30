#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/effect.h"



/* Creates an additive sprite with a random rotation for a spell, keeping the source object and the spell's context. */
void create_random_angle_sprite_effect(ObjectNodeHeader *source_node, u16 *spell_context)
{
    s32 random_value;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    FollowSeekSpriteBody *effect;

    object = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = follow_source_then_seek_target;
        effect = NODE_BODY(object);
        effect->phase = 0;
        effect->frames_left = 0;
        effect->updates = 0;
        effect->source_node = source_node;
        effect->target_node = &scene_object_list_anchor;
        effect->spell_context = spell_context;
        sprite = object->sprite;
        sprite->source = random_angle_sprite_sources[0];
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        random_value = rand();
        sprite->angle_z = random_value % 0x1000;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
    }
}
