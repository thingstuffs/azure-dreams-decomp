#include "shared/item_ids.h"
#include "dungeon/level/tile_flags.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/player/held_item_kind_data.h"
#include "common.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/actor/effect.h"
#include "dungeon/item.h"
#include "dungeon/globals.h"
#include "dungeon/player/object.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "dungeon/player.h"

/* Check clearance ahead for a familiar or find floor space for an item before starting and logging the put-down. */
void begin_put_down_if_space(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    u32 can_put_down;
    s16 place_x;
    s16 place_y;
    s16 place_height;
    s32 direction_index;

    can_put_down = 0;
    if (held_item_record.kind == ITEM_KIND_FAMILIAR) {
        s32 clearance = check_movement_clearance_and_height(actor->creature.facing, sprite, actor, HEIGHT_STEP);
        clearance <<= 16;
        can_put_down = clearance > 0;
    } else if (is_next_tile_blocked_or_without_floor(position->x.w.i, position->y.w.i, actor->creature.ground_height,
                                                     actor->creature.facing) == 0) {
        direction_index = FACING_DIRECTION(actor->creature.facing);
        if (find_valid_floor_item_position(sprite->tile_x + dir_step_x[direction_index],
                                           sprite->tile_y + dir_step_y[direction_index], actor->creature.ground_height,
                                           &place_x, &place_y, &place_height) != 0) {
            can_put_down = 1;
        }
    }
    if (can_put_down != 0) {
        body->action_id = PLAYER_STATE_PUT_DOWN;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        sprite->frameTable = player_put_down_frames;
        set_sprite_animation_frame(sprite, player_put_down_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        append_packed_action_record(actor, LOG_ACTION_PUT_DOWN, 0, 0);
    }
}
