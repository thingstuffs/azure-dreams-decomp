#include "common.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/player/familiar_frames.h"

/* Initializes object state and its directional display, then dispatches an action. */
void begin_familiar_deployment_change(ActorRecord *obj, ObjectPosition *unused_position, SpriteFrameState *sprite, s32 mode, s16 variant) {
    u8 *direction_table = familiar_summon_frames;
    s32 lookup_result;
    u16 saved_mode;

    obj->action_id = 0x26;
    obj->action_phase = 0;
    obj->unk_8C.word = 0;
    sprite->frameTable = direction_table;
    saved_mode = mode;
    set_sprite_animation_frame(
        sprite,
        direction_table[((g_game_work.view.camera_rotation.parts.viewAngle + obj->facing + 0x100) >> 9) & 7],
        0,
        1);

    obj->target_tile_x = saved_mode;
    obj->target_tile_y = variant;

    {
        s32 action_kind;
        register ActorRecord *action_obj;
        s32 field_value;
        register s32 action_arg;

        if (selected_item_record_alias.item != NULL) {
            lookup_result = get_item_slot_number(selected_item_record_alias.item);
            action_obj = obj;
            action_kind = 0x68;
            field_value = obj->unk_8A;
            action_arg = (s16)lookup_result;
        } else {
            action_kind = 0x88;
            action_obj = obj;
            field_value = action_obj->unk_8A;
            action_arg = 0;
        }
        append_packed_action_record(action_obj, action_kind, field_value, action_arg);
    }
}

