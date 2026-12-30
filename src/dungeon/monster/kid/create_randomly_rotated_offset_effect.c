#include "shared/sprite_frame_state.h"
#include "dungeon/monster/kid.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "shared/direction.h"

/* Channel levels stored in RandomlyRotatedOffsetEffectBody for the spinning ray. */
enum KidRayColor {
    KID_RAY_INITIAL_GREEN_BLUE = 0x10, /* Start green and blue below red and raise both toward it */
    KID_RAY_PEAK_RED = 0x70, /* Use red as the peak intensity and the target for green and blue */
};

/* Creates a randomly rotated Kid sprite 40 units above the source, with the supplied scale and a copied
 * texture entry. */
void create_randomly_rotated_offset_effect(ActorRecord *unused_actor, ObjectPosition *source_pos,
                                           SpriteFrameState *unused_sprite, s16 scale) {
    ObjectNodeHeader *node;
    RandomlyRotatedOffsetEffectBody *ray;
    SpriteFrameState *sprite;
    ObjectPosition *pos;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        ray = NODE_BODY(node);
        ray->lifetime = 65;
        node->update_callback = animate_effect_colors;
        register_node(node, project_sprite_chain);
        sprite = node->sprite;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        pos = node->position;
        pos->x.w.i = source_pos->x.w.i;
        pos->y.w.i = source_pos->y.w.i;
        pos->z.w.i = source_pos->z.w.i - 40;
        sprite = node->sprite;
        sprite->depth_bias = 6;
        sprite->scale_x = sprite->scale_y = scale;
        ray->red = KID_RAY_PEAK_RED;
        ray->green = KID_RAY_INITIAL_GREEN_BLUE;
        ray->blue = KID_RAY_INITIAL_GREEN_BLUE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->angle_z = rand() & ANGLE_MASK;
        __builtin_memcpy(ray->sprite_source, kid_ray_sprite_source, sizeof(ray->sprite_source));
        sprite->source = ray->sprite_source;
    }
}
