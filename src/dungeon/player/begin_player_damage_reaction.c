#include "shared/actor_status_ids.h"
#include "shared/actor_status.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "engine/entity.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"


/* Initialize directional animation and reset the actor action state. */
void begin_player_damage_reaction(void *action, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 mode_mask;
    u8 *direction_entry;
    s32 mode_mask_2;
    u8 *direction_table;
    ActorRecord *record;
    ((PlayerRecord *)action)->damage_reaction_flags &= 0xFFFE;
    mode_mask = 0x20000000;
    if (actor->flags1C & mode_mask) {
        direction_table = player_damage_frames_2;
    } else {
        direction_table = player_damage_frames;
    }
    sprite->frameTable = direction_table;
    direction_entry = direction_table + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7);
    set_sprite_animation_frame(sprite, *direction_entry, 0, 1);
    record = action;
    record->action_id = 7;
    record->action_phase = 0;
    record->unk_8C.handler = 0;
    clear_player_linked_action_flags();
    if (!(generate_random_value() & 1)) {
        clear_slots_of_type(actor, STATUS_SLEEP);
        clear_slots_of_type(actor, STATUS_PARALYSIS);
        clear_slots_of_type(actor, STATUS_CONFUSION);
    }
    mode_mask_2 = 0x20000000;
    if (actor->flags1C & mode_mask_2) {
        record->action_timer = pending_player_damage_kind;
    }
}
