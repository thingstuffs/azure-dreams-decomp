#include "shared/sprite_frame_state.h"
#include "dungeon/monster/kid.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "engine/node.h"
#include "sdk/libc.h"

/* Creates an effect at an offset from the source position with a random rotation. */
/* Creates a randomly rotated Kid sprite 40 units above the source, with the supplied scale and a copied
 * texture entry. */
void create_randomly_rotated_offset_effect(ActorRecord *unused_actor, ObjectPosition *source_pos, SpriteFrameState *unused_sprite, s16 scale)
{
    ObjectNodeHeader * node;
    RandomlyRotatedOffsetEffectBody *part;
    SpriteFrameState *data;
    ObjectPosition *pos;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        part = NODE_BODY(node);
        part->lifetime = 65;
        node->update_callback = animate_effect_colors;
        register_node(node, project_sprite_chain);
        data = node->sprite;
        data->tpage_abr = BLEND_ADD_QUARTER;
        data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        pos = node->position;
        pos->x.w.i = source_pos->x.w.i;
        pos->y.w.i = source_pos->y.w.i;
        pos->z.w.i = source_pos->z.w.i - 0x28;
        data = node->sprite;
        data->depth_bias = 6;
        data->scale_x = data->scale_y = scale;
        part->red = 0x70;
        part->green = 0x10;
        part->blue = 0x10;
        data->color.c.r = data->color.c.g = data->color.c.b = 0;
        data->angle_z = rand() & 0xFFF;
        __builtin_memcpy(part->sprite_source, kid_ray_sprite_source, sizeof(part->sprite_source));
        data->source = part->sprite_source;
    }
}
