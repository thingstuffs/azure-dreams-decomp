#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/radial_effect_segment.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade.h"

#include "dungeon/monster/baloon/teleport_ring_and_rising_points.h"

#define EXPIRING_RING_SEGMENTS 8

/* Creates eight radial effect segments using the source position and render data. */
void create_radial_effect_segments(ActorRecord *unused_body, ObjectPosition *origin, SpriteFrameState *source_sprite,
                                   ActorRecord *actor) {
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    RadialEffectSegmentBody *body;
    SpriteFrameState *sprite;
    s32 segment;
    s32 radius = 3;

    for (segment = 0; segment < EXPIRING_RING_SEGMENTS; segment++) {
        effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        body = NODE_BODY(effect);
        if (effect != NULL) {
            body->ticks_remaining = 30;
            body->total_ticks = 30;
            body->origin_position = origin;
            body->segment_index = segment;
            sprite = effect->sprite;
            effect->update_callback = update_radial_effect_segment;
            *sprite = *source_sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            register_node(effect, draw_linked_effect_quads);
            position = effect->position;
            position->x.w.i = origin->x.w.i;
            position->y.w.i = origin->y.w.i;
            position->z.w.i = origin->z.w.i + 40;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xFA;
            body->x[0] = body->x[2] = (radius * rcos(segment << DIRECTION_SHIFT)) >> 12;
            body->x[1] = body->x[3] = (radius * rcos((segment + 1) << DIRECTION_SHIFT)) >> 12;
            body->y[0] = body->y[2] = (radius * rsin(segment << DIRECTION_SHIFT)) >> 12;
            body->y[1] = body->y[3] = (radius * rsin((segment + 1) << DIRECTION_SHIFT)) >> 12;
            body->z[0] = body->z[1] = body->z[2] = body->z[3] = 0;
            position->velocity_z.w.i = 0;
            SELECT_VIEW_FRAMES(sprite, radial_effect_frames, actor->creature.facing);
        }
    }
}
