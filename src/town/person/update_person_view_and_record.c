#include "town/person/state_updates.h"
#include "engine/node/registration.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "records/Rec_D_80082E80.h"
#include "engine/script.h"
#include "town/person.h"

#include "town/system/person_idle_dispatch.h"

#include "shared/gpu_packets.h"
#include "town/system.h"
#include "engine/node.h"
#include "shared/pad_state.h"

/* Tracks idle time, runs the person's callback, and updates the sprite for its heading and mirror flag. */
void update_person_view_and_record(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *record) {
    GameWork *work = &g_game_work;
    Fixed1616 buf[6];
    s32 index;
    u16 flag_value;

    if (D_800834A8 == 0) {
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    load_position_history_entry(buf, 0);
    if (buf[0].w.i != view_reference_entity.x.w.i || buf[1].w.i != view_reference_entity.y.w.i ||
        buf[2].w.i != view_reference_entity.z.w.i || service_script_controller() != 0 ||
        (work->buttons & PAD_DIRECTIONS) != 0) {
        push_position_history();
        object->unk_90 = 0;
    } else {
        object->unk_90 = object->unk_90 + 1;
        if (object->unk_90 > 100) {
            object->unk_90 = 100;
        }
    }
    object->state_callback(object, position, record);
    if ((NODE_HEADER(object)->flags & NODE_REMOVE) != 0) {
        return;
    }

    index = quantize_heading_to_sector(object->heading, (s16)object->direction_count);
    if ((s16)object->direction_index != index) {
        clear_object_status_and_dispatch_target(object, record, object->direction_animations[index],
                      record->frame_index);
        object->direction_index = index;
    }

    if ((object->flip_inverted & 1) == 0) {
        if ((s16)check_heading_past_half_sector(object->heading,
                               (s16)object->direction_count) == 0) {
            flag_value = record->flags;
                         /* record->flags is read separately in each branch, to match the original. */
            flag_value = (u16)(flag_value - (flag_value & SPRITE_FLIP_X));
        } else {
            flag_value = record->flags | SPRITE_FLIP_X;
        }
    } else {
        if ((s16)check_heading_past_half_sector(object->heading,
                               (s16)object->direction_count) != 0) {
            flag_value = record->flags;

            flag_value &= ~SPRITE_FLIP_X;
        } else {
            flag_value = record->flags | SPRITE_FLIP_X;
        }
    }

         /* record->flags is stored once after the branches, to match the original. */
    record->flags = flag_value;
    advance_object_animation_when_idle(object, record, 0, 0);
}
