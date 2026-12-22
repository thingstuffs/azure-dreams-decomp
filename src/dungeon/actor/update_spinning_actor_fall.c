#include "dungeon/actor/effect.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "shared/object_node.h"




#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

/* Advance the object's timed animation and perform its final cleanup. */
s32 update_spinning_actor_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 force;
    u8 tile_x;
    u8 tile_y;
    s32 finished;

    switch (body->action_phase) {
    case 0:
        actor->movement_facing = actor->facing & 0xFFF;
        body->action_phase++;
                /* fall through */
    case 1:
        actor->facing += 0x200;
        position->velocity_z.v -= 0x10000;

        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return 0;
        }

        position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_timer = 0x10;

        if (!(actor->flags14 & ACTOR_PARTY_MEMBER)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);
            NODE_MARK_REMOVE(actor);
        } else {
            actor->ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                tile_center(sprite->tile_y),
                -0x400);
            body->action_state_flags &= 0xFFF7;
            actor->flags1C &= 0xFFFEFFFF;
            body->action_timer = 0x10;
            body->action_phase++;
        }
        break;
    case 2:
        actor->facing += 0x200;
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return 0;
        }

        body->height_offset.value = 0;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            force = 0x300;
        } else {
            force = 0x3000;
        }
        cycle_map_cell_flags(tile_x, tile_y, force);
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        finished = 1;
        actor->facing = actor->movement_facing;
        return finished;
    }
    return 0;
}
