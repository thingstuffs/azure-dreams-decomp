#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/ghosh.h"
extern u8 ghosh_action_resume_address[];

typedef struct DungeonState {
    u8 pad0[10];
    s16 field_A;
    u8 pad_C[4];
    s32 field_10;
} DungeonState;


/* Advances the object's counter and switches its script when the dungeon is ready. */
void resume_ghosh_action_when_idle(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    u8 previous_count;
    u8 count;

    previous_count = object->action_phase;
    count = previous_count + 1;
    object->action_phase = count;

    if (count == 1) {
        s32 state_code = ((s32)g_dungeon_status.pending_display_owner);

        if (state_code == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = state_code & 0x7FFFFFFF;
            return;
        }
    } else if (count >= 5) {

        object->action_phase = previous_count;
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) {
            create_scene_brighten_effect();
            object->unk_B4.parts.mode = 1;
            g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count + 1;
            object->action_phase = 0;
            object->unk_8C.byte_ptr = ghosh_action_resume_address;
        }
    }
}
