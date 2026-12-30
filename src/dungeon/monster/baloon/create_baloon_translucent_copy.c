#include "dungeon/monster/baloon.h"
#include "dungeon/effect/sprite.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "engine/node.h"

/* Creates a translucent copy of Baloon's sprite that follows it for four updates. */
void create_baloon_translucent_copy(void *unused, ObjectPosition *source_motion,
                                    SpriteFrameState *source_sprite, ActorRecord *actor) {
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    AnchoredDirectionalObjectBody *body;
    ObjectPosition *position;

    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        u8 *frames;

        body = NODE_BODY(object);
        body->remaining = 4;
        body->duration = 4;
        object->update_callback = follow_source_and_animate_timed_effect;
        body->source_position = source_motion;
        sprite = object->sprite;
        *sprite = *source_sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->depth_bias = -6;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(object, project_sprite_chain);
        frames = baloon_translucent_effect_direction_frames;
        SELECT_VIEW_FRAMES(sprite, frames, actor->creature.facing);
        position = object->position;
        position->x.w.i = source_motion->x.w.i;
        position->y.w.i = source_motion->y.w.i;
        position->z.w.i = source_motion->z.w.i + source_motion->velocity_z.w.i;
    }
}
