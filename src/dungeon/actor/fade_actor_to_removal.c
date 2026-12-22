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

/* Fade the entity to dark gray, then remove it and update its tile flags. */
s32 fade_actor_to_removal(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *visual, ActorRecord *entity) {

    s16 fade_frames;
    s32 tile_flags;
    s16 frames_left;
    s32 entity_ref;
    u8 blue;
    u8 phase;
    u8 red;
    u8 green;
    u8 tile_x;
    u8 tile_y;

    phase = state->action_phase;
    switch (phase) {
    case 0:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return 0;
        }
        visual->tpage_abr = 0x20;
        visual->clut = (u16) (visual->clut - 0x80);
        visual->flags = (u16) (visual->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        entity->flags1C = (entity->flags1C | 0x10000000);
        play_sound_if_enabled(0x805);
        visual->color.word = 0x808080;
        state->action_timer = 0x10;
        state->action_phase = (u8) (state->action_phase + 1);
    /* fallthrough */
    case 1:
        break;
    default:
        return 0;
    }
    red = visual->color.c.r;
    fade_frames = (state->action_timer);
    visual->color.c.r = (u8) (red + ((s32) (0x20 - red) / fade_frames));
    green = visual->color.c.g;
    blue = visual->color.c.b;
    fade_frames = (state->action_timer);
    visual->color.c.g = (u8) (green + ((s32) (0x20 - green) / fade_frames));
    visual->color.c.b = (u8) (blue + ((s32) (0x20 - blue) / state->action_timer));
    frames_left = state->action_timer - 1;
    state->action_timer = frames_left;
    if (!(((frames_left << 0x10) > 0) && ((visual->flags & SPRITE_OFFSCREEN) == 0))) {
        entity_ref = ((s32)g_dungeon_status.pending_display_owner);
        if (entity_ref == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = (s32) (entity_ref & 0x7FFFFFFF);
        }
        detach_record_and_update_slot_state(entity);
        if ((get_entity_effect_value(entity, STATUS_NO_TILE_OCCUPANCY) << 0x10) == 0) {
            tile_x = visual->tile_x;
            tile_y = visual->tile_y;
            tile_flags = 0x3000;
            if (entity->flags1C & ACTOR_PLAYER_SIDE) {
                tile_flags = 0x300;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_flags);
        }
        unlink_entity_node(entity);
        NODE_HEADER(entity)->flags = (u16) (NODE_HEADER(entity)->flags | NODE_REMOVE);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return 1;
    }
    return 0;
}
