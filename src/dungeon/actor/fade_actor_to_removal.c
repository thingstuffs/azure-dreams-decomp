#include "engine/entity.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/object.h"




#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Once no action is pending, fade the actor to dark gray and remove it. Return 1 when removed, else 0. */
s32 fade_actor_to_removal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *visual, ActorRecord *entity) {

    s16 fade_frames;
    s32 tile_flags;
    ObjectNodeHeader *owner;
    u8 blue;
    u8 red;
    u8 green;
    u8 tile_x;
    u8 tile_y;

    switch (body->action_phase) {
    case ACTOR_SHORT_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return 0;
        }
        visual->tpage_abr = BLEND_ADD;
        visual->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        visual->flags = visual->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        play_sound_if_enabled(AUDIO_DEFEAT);
        visual->color.word = COLOR_NEUTRAL;
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SHORT_DEFEAT_REMOVE:
        break;
    default:
        return 0;
    }
    red = visual->color.c.r;
    fade_frames = body->action_timer;
    visual->color.c.r = red + ((0x20 - red) / fade_frames);
    green = visual->color.c.g;
    blue = visual->color.c.b;
    fade_frames = body->action_timer;
    visual->color.c.g = green + ((0x20 - green) / fade_frames);
    visual->color.c.b = blue + ((0x20 - blue) / body->action_timer);
    body->action_timer--;
    if (!((body->action_timer > 0) && ((visual->flags & SPRITE_OFFSCREEN) == 0))) {
        owner = g_dungeon_status.pending_display_owner;
        if (owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner);
        }
        detach_record_and_update_slot_state(entity);
        if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            tile_x = visual->tile_x;
            tile_y = visual->tile_y;
            tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
            if (entity->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_flags);
        }
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        return 1;
    }
    return 0;
}
