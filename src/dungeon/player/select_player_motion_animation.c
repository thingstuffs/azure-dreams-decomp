#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/game_work.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/player/action_handlers_data.h"

/* Reset entity state and select its animation page and directional entry. */
void select_player_motion_animation(void *entity_data, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *entity = entity_data;

    if (!(entity->action_state_flags & 0xC)) {
        u8 *page;
        u8 *current_page;

        entity->action_id = PLAYER_STATE_LANDING;
        entity->action_phase = 0;
        entity->action_callback.handler = 0;
        entity->action_work.player.input_flags &= 0xFFFE;
        if (actor->flags1C & ACTOR_CARRYING) {
            u8 *alternate_page = player_alternate_motion_frames;
            current_page = sprite->frameTable;
            page = alternate_page;
        } else {
            current_page = sprite->frameTable;
            page = player_tile_motion_frames;
        }
        if (current_page != page) {
            entity_data = sprite;
            sprite->frameTable = page;
            set_sprite_animation_frame(entity_data, *(u8 *)(VIEW_DIRECTION(actor->facing) + (u32)page),
                0, 1);
        }
    }
}
