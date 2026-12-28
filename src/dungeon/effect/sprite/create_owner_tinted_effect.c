#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"






/* Creates a small spinning additive sprite at the origin that lasts for the owner's duration. Returns it, or NULL. */
void *create_timed_spinning_sprite(FacingTravelSpell *owner, ObjectPosition *origin)
{
    SpriteFrameState *render;
    ObjectNodeHeader *object;
    OwnerTintedEffectBody *state;
    ObjectPosition *object_data;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        void *call_obj;

        state = NODE_BODY(object);
        object->update_callback = update_timed_spinning_sprite;
        state->owner = owner;
        state->elapsed_ticks = 0;
        state->lifetime = owner->duration;
        render = object->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->clut = CLUT_ID(16, 504);
        render->source = tinted_sprite_entries;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= BLEND_ADD;
        render->flags |= SPRITE_OWN_CLUT;

        render->angle_z = rand() % 0x1000;
        call_obj = object;
        render->scale_x = render->scale_y = ONE / 4;
        register_node(call_obj, project_sprite_chain);
        object_data = object->position;
        *object_data = *origin;
        return object;
    }
    return 0;
}
