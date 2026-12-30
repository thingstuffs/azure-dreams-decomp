#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/tyrant/actions.h"
#include "dungeon/monster/tyrant/begin_tyrant_go_wild.h"
#include "dungeon/level/tile.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "dungeon/item.h"

/* Starts Tyrant's rage once no activity is pending, and shows its message. */
void begin_tyrant_go_wild(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor) {
    s32 tile_mask;
    void *msg;
    void *msg_actor;
    void *message_start;
    u8 queue_state;
    u8 tile_x;
    u8 tile_y;
    s32 player_side;
    ActorRecord *body_alias;
    ActorRecord *raw_body;
    SpriteFrameState *sprite_alias;

    queue_state = actor->creature.movement_queue_state;
    raw_body = body;
    body_alias = raw_body;
    actor->creature.movement_queue_state = queue_state & PATH_LENGTH_MASK;
    sprite_alias = sprite;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body_alias->action_callback.handler = NULL;
        body_alias->action_id = TYRANT_STATE_GO_WILD;
        body_alias->action_phase = 0;
        body_alias->action_timer = 0;
        if (!(body_alias->action_state_flags & TYRANT_WILD)) {
            body_alias->action_data.halves.high = sprite_alias->clut;
            body_alias->tail.scratch.tyrant.element = actor->creature.property_flags & ACTOR_ELEMENT_MASK;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->creature.pending_turn_updates--;
        player_side = actor->creature.state_flags & ACTOR_PLAYER_SIDE;
        tile_x = sprite_alias->tile_x;
        tile_y = sprite_alias->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (player_side) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
        set_tile_flags_or_count_occupant(sprite_alias->tile_x, sprite_alias->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
        SELECT_VIEW_FRAMES(sprite_alias, tyrant_go_wild_direction_frames, actor->creature.facing);
        msg = get_unused_text_buffer();
        msg_actor = actor;
        message_start = msg;
        msg = append_entity_display_text(msg_actor, message_start);
        clear_byte_and_advance(expand_text_control_codes(tyrant_go_wild_suffix_text, msg));
        display_text_with_fullwidth_adjustment(message_start);
    }
}
