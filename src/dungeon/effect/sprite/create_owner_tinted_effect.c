#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"






/* Create a quarter-size additive sprite at the origin or return NULL. It spins until its elapsed ticks exceed the
 * owner's duration. */
void *create_timed_spinning_sprite(FacingTravelSpell *owner, ObjectPosition *origin)
{
    SpriteFrameState *render;
    ObjectNodeHeader *object;
    OwnerTintedEffectBody *body;
    ObjectPosition *position;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        ObjectNodeHeader *node;

        body = NODE_BODY(object);
        object->update_callback = update_timed_spinning_sprite;
        body->owner = owner;
        body->elapsed_ticks = 0;
        body->lifetime = owner->duration;
        render = object->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        render->source = tinted_sprite_entries;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= BLEND_ADD;
        render->flags |= SPRITE_OWN_CLUT;

        render->angle_z = rand() % 0x1000;
        node = object;
        render->scale_x = render->scale_y = ONE / 4;
        register_node(node, project_sprite_chain);
        position = object->position;
        *position = *origin;
        return object;
    }
    return 0;
}
