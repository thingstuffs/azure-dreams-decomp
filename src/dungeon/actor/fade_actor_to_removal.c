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

/* Once no action is pending, fade toward dark gray. Return 1 and remove the actor when the fade ends or the sprite is off screen, otherwise return 0. */
s32 fade_actor_to_removal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor) {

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
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->color.word = COLOR_NEUTRAL;
        body->action_timer = 16;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SHORT_DEFEAT_REMOVE:
        break;
    default:
        return 0;
    }
    red = sprite->color.c.r;
    fade_frames = body->action_timer;
    sprite->color.c.r = red + ((0x20 - red) / fade_frames);
    green = sprite->color.c.g;
    blue = sprite->color.c.b;
    fade_frames = body->action_timer;
    sprite->color.c.g = green + ((0x20 - green) / fade_frames);
    sprite->color.c.b = blue + ((0x20 - blue) / body->action_timer);
    body->action_timer--;
    if (body->action_timer <= 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
        owner = g_dungeon_status.pending_display_owner;
        if (owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner);
        }
        detach_record_and_update_slot_state(actor);
        if (get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_flags);
        }
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        return 1;
    }
    return 0;
}
