#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/system.h"
#include "shared/object_node.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"




#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Waits for pending actions, shrinks and darkens the actor sprite, then detaches the actor and clears
   its map occupancy. */
void shrink_and_remove_defeated_actor(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 selectedValue;
    s16 countdown;
    s32 value1C;
    s32 value1E;
    s32 byte1Next;
    ObjectNodeHeader *owner;
    u8 tile_x;
    u8 tile_y;
    u8 byte2;
    u8 stateId;
    u8 byte0;
    u8 byte1;

    stateId = body->action_phase;
    switch (stateId) {
    case ACTOR_SHORT_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            break;
        }
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->color.word = COLOR_NEUTRAL;
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SHORT_DEFEAT_REMOVE:
        byte0 = (u8) sprite->color.word;
        sprite->color.c.r = (byte0 + ((0x20
            - byte0) / body->action_timer));
        byte1 = sprite->color.c.g;
        countdown = body->action_timer;
        byte1Next = byte1 + ((0x20 - byte1) / countdown);
        byte2 = sprite->color.c.b;
        sprite->color.c.g = byte1Next;
        sprite->color.c.b = (byte2 + ((0x20
            - byte2) / body->action_timer));
        value1C = sprite->scale_x;
        sprite->scale_x = value1C - (value1C / body->action_timer);
        value1E = sprite->scale_y;
        sprite->scale_y = value1E - (value1E / body->action_timer);
        body->action_timer--;
        if ((body->action_timer <= 0) || ((sprite->flags & SPRITE_OFFSCREEN) != 0)) {
            owner = g_dungeon_status.pending_display_owner;
            if (owner == NODE_HEADER(entity)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner);
            }
            detach_record_and_update_slot_state(entity);
            if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
                tile_x = sprite->tile_x;
                tile_y = sprite->tile_y;
                selectedValue = TILE_OTHER_SIDE_COUNT_MASK;
                if (entity->creature.state_flags & ACTOR_PLAYER_SIDE) {
                    selectedValue = TILE_PLAYER_SIDE_COUNT_MASK;
                }
                update_map_cell_flags_with_item_limit(tile_x, tile_y, selectedValue);
            }
            unlink_entity_node(entity);
            NODE_MARK_REMOVE(entity);
            decrement_bounded_counter();
        }
    }
}
