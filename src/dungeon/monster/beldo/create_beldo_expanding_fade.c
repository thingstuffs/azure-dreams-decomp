#include "dungeon/effect/particle/display_copy_records.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "engine/node/registration.h"
#include "common.h"
#include "dungeon/monster/beldo/expanding_fade.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "engine/node.h"
#include "dungeon/data.h"

/* Creates an effect using the supplied sprite data, transform, and facing. */
void create_beldo_expanding_fade(ActorRecord *unused_body, ObjectPosition *source_transform,
                                 SpriteFrameState *sprite_template, ActorRecord *actor) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    BeldoExpandingFadeBody *effect_state;
    ObjectPosition *transform;

    effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 7;
        effect_state->duration = 7;
        effect->update_callback = expand_fade_effect_and_expire;
        effect_state->source_position = source_transform;
        sprite = effect->sprite;
        *sprite = *sprite_template;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x50;
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->offset_y = -15;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(effect, project_sprite_chain);
        SELECT_VIEW_FRAMES(sprite, beldo_glow_direction_frames, actor->creature.facing);
        transform = effect->position;
        transform->x.w.i = source_transform->x.w.i;
        transform->y.w.i = source_transform->y.w.i;
        transform->z.w.i = source_transform->z.w.i;
    }
}
