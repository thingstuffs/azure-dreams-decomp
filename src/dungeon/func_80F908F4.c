/* Relink of matched dungeon/func_80F8A8F4; every changed retail word is a paired relocation. */
#define zu_roar_direction_frames zu_slot_f_roar_direction_frames
#include "dungeon/actor/hit_reaction_slot_f.h"
#include "modules/dungeon_ovl_fa7000.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/hit_reaction_slot_f.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"




#include "dungeon/player/object/action_state.h"
#include "dungeon/system.h"

extern const u8 zu_slot_f_roar_suffix_text[20];
#include "dungeon/data.h"

/* Start the actor's action with the roar frames, then post its name followed by the roar suffix text. */
void begin_actor_hit_reaction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 flags;
    void *call_arg;
    void *pass_result;
    void *raw_result;
    void *result;
    s32 field_60;
    u8 *table_base;

    actor->movement_queue_state = (u8)(actor->movement_queue_state & 0x7F);
    if (!(g_dungeon_status.flags & 0x2000) && ((has_pending_dungeon_activity(actor) << 0x10) == 0)) {
        body->unk_8C.word = 0;
        body->action_id = 0x17;
        body->action_phase = 0;
        if (actor->flags1C & 0x400) {
            flags = actor->flags14;
            if (!(flags & 0x80000000)) {
                flags |= 0x80000000;
                actor->flags14 = (s32)flags;
                actor->facing = (u16)(((u16)actor->facing) + ((generate_random_value() & 7) << 9));
            }
        }
        field_60 = func_800A04F0(actor, sprite->tile_x, sprite->tile_y,
            (s16)((u16)actor->facing));
        table_base = zu_slot_f_roar_direction_frames;
        actor->target = field_60;
        sprite->frameTable = table_base;
        select_sprite_entry(sprite, table_base[((s32)(g_game_work.view.camera_rotation.parts.viewAngle + (s16)((u16)actor->facing) + 0x100)
            >> 9) & 7], 0);
        actor->pending_turn_updates = (u8)(((u8)actor->pending_turn_updates) - 1);
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16)(g_dungeon_status.activity_counts.parts.pending_action_count + 1);
        raw_result = get_unused_text_buffer();
        call_arg = actor;
        pass_result = raw_result;
        result = pass_result;
        raw_result = append_entity_display_text(call_arg, pass_result);
        clear_byte_and_advance(expand_text_control_codes(zu_slot_f_roar_suffix_text, raw_result));
        display_text_with_fullwidth_adjustment(result);
    }
}

