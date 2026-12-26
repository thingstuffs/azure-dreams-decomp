#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/node.h"
#include "dungeon/monster/glacier/projected_depth.h"

/* Initialize object rendering and copy the three supplied parameter fields. */
void initialize_depth_sprite_object(ObjectNodeHeader *object, ActorRecord *owner, ObjectPosition *origin)
{
    SpriteFrameState *render_state;
    ObjectPosition *dest_params;
    GlacierProjectedDepthBody *body = NODE_BODY(object);

    body->reference_position = (ObjectPosition *)owner; /* the one caller stores the position it wants here right after the call */
    register_node(object, project_sprite_chain);
    render_state = object->sprite;
    render_state->tpage_abr = BLEND_ADD;
    render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    dest_params = object->position;
    dest_params->x.w.i = origin->x.w.i;
    dest_params->y.w.i = origin->y.w.i;
    dest_params->z.w.i = origin->z.w.i;
    render_state = object->sprite;
    render_state->scale_x = render_state->scale_y = ONE;
    render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
}
