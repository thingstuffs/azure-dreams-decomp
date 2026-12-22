#include "dungeon/actor/attachment_frames.h"
#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "engine/scene.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"

/* Initialize movement from the source object, set vertical speed, and advance the tile. */
void begin_actor_throw_from_attachment(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *entity) {
    SVECTOR height_adjustment;
    SpriteFrameState *source_object;
    ActorRecord *entity_data;
    DropSpriteFrames **resource;
    DropFrameSelection *selection;
    DropFrame *resource_entry;
    u32 target_offset;
    s16 travel_steps;
    s32 target_height;
    s16 travel_duration;
    u16 initial_direction;

    state->action_id = 12;
    state->action_phase = 0;
    state->unk_8C.handler = 0;
    initial_direction = entity->target->facing;
    entity->flags1C &= ACTOR_LIFTED_CLEAR_MASK;
    entity->movement_facing = initial_direction;
    state->action_timer = 2;

    entity_data = entity->target;
    source_object = NODE_HEADER(entity_data)->sprite;
    resource = *(DropSpriteFrames ***)&source_object->animation_resource;
    selection = source_object->frameTable;
    resource_entry = (*resource)->frames[selection->index];
    if (resolve_record_orientation_or_fallback(resource_entry->attachments, source_object, &height_adjustment, 0) == 0) {
        height_adjustment.vz = -0x60;
    }

    entity_data = entity->target;
    motion->z.w.i = NODE_HEADER(entity_data)->position->z.w.i + height_adjustment.vz;
    tile->tile_x = source_object->tile_x;
    tile->tile_y = source_object->tile_y;
    set_record_integer_tile_center(motion, tile->tile_x, tile->tile_y);

    travel_steps = entity->unk_8A;
    if (travel_steps != 0) {
        target_offset = (u16)entity->movement_facing;
        target_offset >>= 8;
        target_offset &= 0xE;
        target_height = (s16)sample_terrain_surface_height(
            ((tile->tile_x + dir_step_x[target_offset >> 1] * travel_steps) << 6) + 0x20 & 0xFFE0,
            ((tile->tile_y + dir_step_y[target_offset >> 1] * travel_steps) << 6) + 0x20 & 0xFFE0,
            motion->z.w.i);
        travel_duration = entity->unk_8A + 2;
        entity->unk_8A = travel_duration;
        if (target_height < 0x200) {
            motion->velocity_z.v = -((motion->z.w.i - target_height) << 15) / travel_duration;
        } else {
            motion->velocity_z.v = -((motion->z.w.i - entity->target->ground_height) << 15) / travel_duration;
        }
        entity->unk_8A = entity->unk_8A - 2;
    }

    tile->tile_x += dir_step_x[(entity->movement_facing >> 9) & 7];
    tile->tile_y += dir_step_y[(entity->movement_facing >> 9) & 7];
}
