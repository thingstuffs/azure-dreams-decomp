#include "shared/sprite_part_command.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"

#include "shared/entity.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/mandara/spawn_api_slot_d.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/mandara.h"
#include "sdk/libgpu.h"



typedef void (*Callback)(void);
#include "sdk/libgpu_types.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"


/* Creates a Mandara actor, initializes status and tile placement, and prepares sprite image rectangles. */
void *spawn_mandara_in_slot_d(s16 flags, s16 kind_id, s16 tile_y, s16 spawn_height)
{
    s16 saved_flags;
    s16 saved_tile_x;
    s8 saved_tile_y;
    s16 saved_height;
    ObjectNodeHeader *created;
    ActorRecord *work = 0;
    ObjectPosition *position;
    SpriteFrameState *monster;
    ActorRecord *actor;
    s32 kind;
    RECT rect;

    saved_tile_x = kind_id;
    saved_height = spawn_height;
    saved_tile_y = tile_y;
    kind_id = 0x112;
    created = allocate_list_node(kind_id, &scene_object_list_anchor.next);
    saved_flags = (s32)flags;
    if (created != 0) {
        ObjectNodeHeader *init_arg0;
        s32 flags0;
        s32 flags1;
        s32 value;
        SpritePartCommand *entry;
        s32 i;
        s32 scale;

        work = NODE_BODY(created);
        (created ->update_callback) = D_8015EB40;
        work->species = MONSTER_MANDARA;
        register_node(created, project_sprite_chain);

        position = created ->position;
        position->z.w.i = saved_height;
        monster = created ->sprite;
        monster->tile_y = saved_tile_y;
        actor = work;
        monster->frameTable = mandara_slot_d_direction_frames;
        monster->tile_x = saved_tile_x;

        kind = (s32)flags & 3;
        if (kind == 1) {
            flags0 = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            flags1 = work->flags1C | 0x6000;
            work->flags14 = flags0;
            work->flags1C = flags1;
        } else if (kind >= 2) {
            flags0 = work->flags14 | ACTOR_CLASS_ENABLED;
            flags1 = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = flags0;
            work->flags1C = flags1;
        } else {
            if ((s16)((s32)flags & -4) == 0 &&
                !(work->flags14 & ACTOR_RESIST_SLEEP)) {
                value = generate_random_value();
                if (value & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    value = generate_random_value();
                    set_or_clear_actor_status_slot(work, 1, (value & 0x3F) | 0x20);
                    monster->frameTable = mandara_slot_d_sleep_direction_frames;
                }
            }
        }

        init_arg0 = created;
        initialize_actor_sprite_and_animation(init_arg0, position, monster, (s16)saved_flags);
        i = 0;
        value = monster->clut;
        actor->action_id = 0xFF;
        actor->route_room = -1;
        actor->unk_8C.handler = mandara_slot_d_action_resume_address;
        actor->tail.scratch.mandara.palette = value;

        entry = monster->source;
        while (1) {
            scale = i << 1;
            if (!(entry->flags & 0x20)) {
                break;
            }
            entry++;
            i++;
        }
        value = ((SpritePartCommand *)((u8 *)monster->source + ((scale + i) * 4)))->clut >> 6;
        rect.x = 0;
        rect.y = value;
        rect.w = 0x100;
        rect.h = 1;
        MoveImage(&rect, 0, value - 1);

        rect.w = 0x10;
        rect.x = 0x30;
        rect.y--;
        do {
            MoveImage(&rect, rect.x - 0x30, rect.y);
            rect.x += 0x40;
        } while (rect.x < 0x100);

        try_move_actor_to_valid_position(actor, position, monster, work);
    }
    return work;
}
