#include "slus.h"
#include "shared/entity.h"

struct ObjectPosition;
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "slus/imports.h"
#include "dungeon/monster/ghosh.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/system.h"

extern void func_80170CE0(void);

/* Delays an effect, then moves and fades its sprite before finishing. */
void update_encounter_retreat_fade(void) {
    ActorRecord *effect;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *direction_data;
    ObjectNodeHeader *node;
    s32 intensity;
    u16 elapsed;
    s32 state;
    s32 duration;

    node = ghosh_pulunpa_node;
    effect = NODE_BODY(node);
    position = node->position;
    state = effect->action_id;
    sprite = node->sprite;
    direction_data = effect;

    switch (state) {
    case 0:
        effect->action_id = 1;
        effect->action_timer = 0;

    case 1:
        elapsed = effect->action_timer++;
        if ((s16)elapsed >= 0x24) {
            effect->action_timer = 0x14;
            effect->unk_9E = 0x14;
            effect->action_id++;
            initialize_timed_motion_step(6, 12);
            create_fixed_offset_effect_sprite(effect, position, sprite);
            play_sound_if_enabled(0x601);
            position->velocity_x.v = -0x200000;
            sprite->tpage_abr = 0x20;
            sprite->frameTable = ghosh_retreat_fade_direction_frames;
            sprite->flags |= 0xC;
            select_sprite_entry(sprite, ghosh_retreat_fade_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + direction_data->facing + 0x100) >> 9) & 7],
                0);
        }
        break;

    case 2:
        position->x.v += position->velocity_x.v;
        position->velocity_x.v /= 2;
        duration = effect->unk_9E;
        intensity = ((s32)(s16)(effect->action_timer - 1) << 7) / duration;
        effect->action_timer--;
        sprite->color.c.b = (s8)intensity;
        sprite->color.c.g = (s8)intensity;
        sprite->color.c.r = (s8)intensity;
        if ((s16)effect->action_timer <= 0) {
            func_80170CE0();
        }
    }

    advance_sprite_animation_and_textures(sprite);
}
