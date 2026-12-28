#include "shared/entity.h"
#include "engine/graphics.h"
#include "common.h"
#include "dungeon/monster/ghosh/tracked_fade.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/ghosh.h"
#include "engine/node.h"


/* Create an effect linked to its owner and initialize its position and rendering. */
/* Creates a black Ghosh effect at the supplied position and links its owner and source position for later
 * updates. */
void create_tracked_fade_sprite(ActorRecord *owner, ObjectPosition *source_pos, SpriteFrameState *unused_sprite) {
    SpriteFrameState *render_flags;
    ObjectNodeHeader *effect;
    GhoshTrackedFadeBody *effect_state;
    ObjectPosition *effect_pos;

    effect = allocate_list_node(NODE_WITH_SPRITE, &NODE_HEADER(owner)->next);
    if (effect != 0) {
        owner->tail.scratch.common.unk_AC.address = effect;
        effect->update_callback = spin_and_fade_u_boat_effect;
        register_node(effect, draw_linked_sprites_clipped);
        effect_state = NODE_BODY(effect);
        effect_state->phase_duration = 5;
        effect_state->owner = owner;
        effect_state->source_position = source_pos;
        render_flags = effect->sprite;
        render_flags->tpage_abr = BLEND_SUBTRACT;
        render_flags->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
        render_flags = effect->sprite;
        render_flags->scale_x = render_flags->scale_y = ONE * 5 / 8;
        render_flags->color.c.r = render_flags->color.c.g = render_flags->color.c.b = 0;
        render_flags->source = ghosh_tracked_fade_sprite_source;
    }
}
