#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"

#include "dungeon/monster/baloon.h"

/* Copies a sprite template into a timed Baloon effect, selects anchored directional frames, and links it
 * to the origin. */
void create_anchored_directional_object(ActorRecord *unused_actor, ObjectPosition *source_motion,
                                        SpriteFrameState *source_sprite, ActorRecord *facing_source, s32 duration) {
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    AnchoredDirectionalObjectBody *body;

    (void)unused_actor;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        u8 *direction_table;

        body = NODE_BODY(object);
        body->remaining = duration;
        body->duration = duration;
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

        direction_table = baloon_anchored_frames;

        SELECT_VIEW_FRAMES(sprite, direction_table, facing_source->creature.facing);

        position = object->position;
        position->x.w.i = source_motion->x.w.i;
        position->y.w.i = source_motion->y.w.i;
        position->z.w.i =
            source_motion->z.w.i + source_motion->velocity_z.w.i;
    }
}
