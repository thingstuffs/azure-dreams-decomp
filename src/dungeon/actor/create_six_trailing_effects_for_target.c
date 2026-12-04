#include "engine/scene.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "dungeon/actor/animation.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor.h"
#include "dungeon/actor/alternating_shade.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct {
    s32 words[3];
} TableEntry;

extern void * create_offset_sprite_object_with_z();

extern TableEntry linked_effect_direction_entries[];

/* Creates six linked effects at an offset from the origin and initializes their points. */
void *create_six_trailing_effects_for_target(ObjectPosition *origin, ObjectPosition *target_pos, void *effect_param, SpriteFrameState *source)
{
    SVECTOR offset;
    void (*callback)(ActorTrailWork *, ObjectPosition *, SpriteFrameState *);
    TableEntry *effect_entry;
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
    if (resolve_record_orientation_or_fallback(source->source, source, &offset, 0) == 0) {
        offset.vz = (0 - entity_height_offsets[0]) + 0x10;
    }
    effect_index = 0;
    callback = update_trailing_effect_animation;
    effect_entry = linked_effect_direction_entries;
    do {
        effect = allocate_list_node(0x12, &scene_object_list_anchor.next);
        if (effect != NULL) {
            effect->update_callback = callback;
            register_node(effect, draw_linked_segment_aligned_quads);
            effect_pos = effect->position;
            coord_xz = origin->x.w.i + ((u16)offset.vx);
            effect_pos->x.w.i = coord_xz;
            effect_pos->velocity_x.w.i = coord_xz;
            point_index = 0;
            coord_y = origin->y.w.i + ((u16)offset.vy);
            effect_pos->y.w.i = coord_y;
            effect_pos->velocity_y.w.i = coord_y;
            effect_data = NODE_BODY(effect);
            coord_xz = origin->z.w.i + ((u16)offset.vz);
            effect_pos->z.w.i = coord_xz;
            effect_pos->velocity_z.w.i = coord_xz;
            render_data = effect->sprite;
            render_data->source = effect_entry;
            render_data->scale_y = 0x1000;
            render_data->scale_x = 0x1000;
            render_data->flags = render_data->flags | 0xC;
            effect_data->target = (TrailVector *)target_pos;
            effect_data->owner = (ActorRecord *)effect_param;
            effect_data->timer.s = 0x20;
            effect_data->shade_offset.s = effect_index;
            do {
                effect_data->history[point_index].x = ((u16)(effect_pos->x.w.i));
                effect_data->history[point_index].y = ((u16)(effect_pos->y.w.i));
                effect_data->history[point_index].z = ((u16)(effect_pos->z.w.i));
                point_index += 1;
            } while (point_index < 8);
            effect_data->follow = chain_head;
            chain_head = effect;
        }
        effect_index += 1;
        effect_entry += 1;
    } while (effect_index < 6);
    create_alternating_shade_sprite((s16)(origin->x.w.i + ((u16)offset.vx)),
                  (s16)(origin->y.w.i + ((u16)offset.vy)),
                  (s16)(origin->z.w.i + ((u16)offset.vz)), 0x800);
    create_offset_sprite_object_with_z(target_pos->x.w.i, target_pos->y.w.i,
                  target_pos->z.w.i, effect_param);
    return effect;
}
