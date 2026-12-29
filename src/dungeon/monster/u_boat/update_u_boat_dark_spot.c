#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/u_boat_frames.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/monster/u_boat.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/entity.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/actor_property_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/direction.h"


/* Turns the dark spot that marks the submerged U-Boat and keeps it at the actor. It fades out when the actor
 * surfaces, is recalled, held or removed, and goes at once when the actor is a frog. */
void update_u_boat_dark_spot(UBoatDarkSpotBody *effect, ObjectPosition *position, SpriteFrameState *visual) {
    ActorRecord *entity;
    ActorRecord *entity_saved;
    ObjectPosition *source_position;
    ObjectNodeHeader *owner_header;
    SpriteFrameState *owner_sprite;
    u16 old_angle;
    u16 new_angle;
    u16 depth_bias;
    s16 state;
    u16 state_bits;
    void *frame_table;

    entity = effect->owner;
    source_position = effect->source;
    old_angle = visual->angle_z;
    owner_header = NODE_HEADER(entity);
    owner_sprite = owner_header->sprite;
    depth_bias = owner_sprite->depth_bias;
    new_angle = old_angle + 0x190;
    entity_saved = entity;
    visual->angle_z = new_angle;
    visual->depth_bias = depth_bias;
    if (new_angle > ANGLE_FULL_TURN) {
        visual->angle_z = old_angle + 0x190 - ANGLE_FULL_TURN;
    }

    state = effect->phase;
    state_bits = effect->phase;
    switch (state) {
    case U_BOAT_SPOT_APPEAR:
    {
        u16 fade_step;
        s32 intensity;

        fade_step = effect->ticks + 1;
        intensity = ((s16)fade_step << 7) / effect->duration;
        effect->ticks = fade_step;
        visual->color.c.r = intensity;
        visual->color.c.g = intensity;
        visual->color.c.b = intensity;
        if (effect->ticks >= 5) {
            effect->phase++;
        }
    }
        break;
    case U_BOAT_SPOT_STAY:
        if ((entity_saved->action_id == U_BOAT_STATE_SURFACE) ||
            (entity_saved->tail.scratch.u_boat.submerged == 0)) {
            effect->phase = state_bits + 1;
            effect->duration = 0x14;
            effect->ticks = 0x14;
        }
        if (entity->action_id == ACTOR_STATE_RECALL) {
            effect->phase = U_BOAT_SPOT_FADE_TO_SIZE;
            effect->duration = 0x14;
            effect->ticks = 0x14;
        }
        if ((entity_saved->creature.property_flags & ACTOR_MOTION_HELD) &&
            (dungeon_player_actor->action_id != PLAYER_STATE_FUSE_FAMILIARS)) {
            effect->phase = U_BOAT_SPOT_FADE_TO_SIZE;
            effect->duration = 0x14;
            effect->ticks = 0x14;
        }
        if (owner_header->flags & NODE_REMOVE) {
            effect->phase = U_BOAT_SPOT_FADE_TO_SIZE;
            effect->duration = 0x14;
            effect->ticks = 0x14;
        }
        frame_table = owner_sprite->frameTable;
        if ((frame_table == uboat_hurt_direction_frames) || (frame_table == uboat_effect_end_frames)) {
            effect->phase = U_BOAT_SPOT_FADE_TO_SIZE;
            effect->duration = 0x14;
            effect->ticks = 0x14;
        }
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        break;
    case U_BOAT_SPOT_FADE_TO_SIZE:
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        visual->scale_x = owner_sprite->scale_x;
        visual->scale_y = owner_sprite->scale_y;
    /* fallthrough */
    case U_BOAT_SPOT_FADE:
    {
        u16 fade_step;
        s32 intensity;

        fade_step = effect->ticks - 1;
        intensity = ((s16)fade_step << 7) / effect->duration;
        effect->ticks = fade_step;
        visual->color.c.r = intensity;
        visual->color.c.g = intensity;
        visual->color.c.b = intensity;
        if (effect->ticks <= 0) {
            NODE_MARK_REMOVE(effect);
            return;
        }
    }
        break;
    }

    if (get_entity_effect_value(&entity_saved->creature, STATUS_FROG) == 0) {
        return;
    }

    NODE_MARK_REMOVE(effect);
}
