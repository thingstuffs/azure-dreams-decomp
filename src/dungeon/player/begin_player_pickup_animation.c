#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/actor/effect.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#ifndef NULL
#define NULL 0
#endif

extern u8 player_carry_frames[8];
#include "dungeon/data.h"

/* Create an effect at the target and initialize its state and sound. */
void begin_player_pickup_animation(ActorRecord *actor, s32 effect_arg, u8 *target, ActorRecord *source) {
    PlayerRecord *player = (PlayerRecord *)actor;
    u16 flags;
    s32 direction;
    HeldItemAttachmentNode *effect;
    ObjectPosition *transform;
    HeldItemAttachment *effect_state;
    s32 sound_id;

    actor->action_id = 0x23;
    actor->action_phase = 0;
    actor->unk_8C.address = NULL;

    flags = actor->unk_A0.parts.high;
    actor->unk_A0.parts.high = flags & 0xFF7F;

    *(u8 **)(target + 0x2C) = &player_carry_frames[0];

    direction = ((g_game_work.view.camera_rotation.parts.viewAngle + source->facing + 0x100) >> 9) & 7;
    set_sprite_animation_frame(target, player_carry_frames[direction], 0, 1);

    effect = create_item_render_object(NODE_HEADER(actor), player->held_item, 0, 0, 0);
    *(void **)(((u8 *)actor) + 0x124) = effect;
    if (effect != NULL) {
        effect->header.update_callback = player_item_render_update_address;
        transform = effect->header.position;
        transform->x.w.i = (s16)((target[0x24] << 6) + 0x20);
        transform->y.w.i = (s16)((target[0x25] << 6) + 0x20);
        effect_state = &effect->attachment;
        transform->z.w.i = source->ground_height;
        effect_state->visibility = 1;
        effect_state->lifetime = 0x1E;
        effect_state->source_sprite = (struct TileObject *)target;
        effect_state->target_position = (ObjectPosition *)(unsigned long)(u32)effect_arg;
        effect_state->item = (DungeonItemEntry *)&effect_state->item_copy;

        sound_id = 0x505;
        if (player->held_item->kind == 0xE) {
            sound_id = 0x516;
        }
        play_sound_if_enabled(sound_id);

        effect_state->pulse = (s16)(source->action_flags == 1);
        actor->action_flags = 0;
        return;
    }
    actor->unk_8C.address = handle_player_input;
}
