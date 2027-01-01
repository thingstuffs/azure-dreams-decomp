#include "engine/scene.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "dungeon/actor/animation.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor.h"
#include "dungeon/actor/alternating_shade.h"
#include "dungeon/actor/object.h"
#include "shared/monster_ids.h"

/* Creates six linked effects at an offset from the origin and initializes their points. */
ObjectNodeHeader *create_six_trailing_effects_for_target(ObjectPosition *origin, ObjectPosition *target_pos,
                                                         ActorRecord *actor, SpriteFrameState *source_sprite) {
    SVECTOR offset;
    void (*callback)(ActorTrailWork *, ObjectPosition *, SpriteFrameState *);
    SpritePartTexture *effect_entry;
    s32 effect_index;
    s32 point_index;
    u16 coord_xz;
    u16 coord_y;
    SpriteFrameState *render_data;
    ObjectPosition *effect_pos;
    ActorTrailWork *effect_data;
    ObjectNodeHeader *effect;
    ObjectNodeHeader *chain_head;

    chain_head = NULL;
    offset.vx = offset.vy = 0;
    if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &offset, 0) == NULL) {
        offset.vz = (0 - entity_height_offsets[MONSTER_PLAYER]) + 16;
    }
    effect_index = 0;
    callback = update_trailing_effect_animation;
    effect_entry = linked_effect_direction_entries;
    while (effect_index < 6) {
        effect = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
        if (effect != NULL) {
            effect->update_callback = callback;
            register_node(effect, draw_linked_segment_aligned_quads);
            effect_pos = effect->position;
            coord_xz = origin->x.w.i + offset.vx;
            effect_pos->x.w.i = coord_xz;
            effect_pos->velocity_x.w.i = coord_xz;
            point_index = 0;
            coord_y = origin->y.w.i + offset.vy;
            effect_pos->y.w.i = coord_y;
            effect_pos->velocity_y.w.i = coord_y;
            effect_data = NODE_BODY(effect);
            coord_xz = origin->z.w.i + offset.vz;
            effect_pos->z.w.i = coord_xz;
            effect_pos->velocity_z.w.i = coord_xz;
            render_data = effect->sprite;
            render_data->source = effect_entry;
            render_data->scale_x = render_data->scale_y = ONE;
            render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect_data->target = (FixedVector3 *)target_pos;
            effect_data->owner = actor;
            effect_data->timer = 32;
            effect_data->shade_offset = effect_index;
            do {
                effect_data->history[point_index].x = effect_pos->x.w.i;
                effect_data->history[point_index].y = effect_pos->y.w.i;
                effect_data->history[point_index].z = effect_pos->z.w.i;
                point_index += 1;
            } while (point_index < 8);
            effect_data->follow = chain_head;
            chain_head = effect;
        }
        effect_index += 1;
        effect_entry += 1;
    }
    create_alternating_shade_sprite(origin->x.w.i + offset.vx,
                                    origin->y.w.i + offset.vy,
                                    origin->z.w.i + offset.vz, 0x800);
    create_offset_sprite_object_with_z(target_pos->x.w.i, target_pos->y.w.i,
                                       target_pos->z.w.i, actor);
    return effect;
}
