#include "dungeon/effect/spell_effect.h"
#include "shared/dungeon_effect_status.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "engine/graphics.h"
#include "sdk/libgpu_types.h"
#include "engine/resource.h"
#include "slus.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/sprite/linked_object_chain.h"
#include "dungeon/data.h"

#include "dungeon/effect/sprite_effect_count_data.h"
#include "shared/audio_commands.h"

/* spell.phase of the spell with the screen ellipse. */
enum ScreenTransitionPhase {
    SCREEN_TRANSITION_BEGIN = 0, /* load the image */
    SCREEN_TRANSITION_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the ellipse and start to darken green and blue */
    SCREEN_TRANSITION_WAIT_ELLIPSE = 2, /* wait until the ellipse is in its phase 1 */
    SCREEN_TRANSITION_PLAY_CUE = 3, /* wait 14 ticks, then play the CD cue or resume the paused stream */
    SCREEN_TRANSITION_WAIT_CHAIN = 4, /* wait until the linked effects end */
    SCREEN_TRANSITION_RESTORE = 5, /* bring the green and blue of the view back */
    SCREEN_TRANSITION_FINISH = 6, /* wait until no part was updated, then remove */
};

/* Dim green and blue as Fire Shoot's ellipse appears, play the cue and restore the view after the linked attack.
 * Finish when the parts stop updating. */
void update_fire_shoot_spell(ScreenTransitionSpellBody *body, ObjectPosition *unused_position,
                             SpriteFrameState *unused_sprite) {
    GameWork *screen = &g_game_work;
    GpuRectBuffer upload_rect;
    s32 phase;
    s32 fade_duration;
    ActorRecord *parent;
    PlayerRecord *primary_actor;
    ScreenTransitionEffectBody *child;
    s16 previous_state;
    switch (body->spell.phase) {
    case SCREEN_TRANSITION_BEGIN:

        /* Packed VRAM rectangle at (928, 256), 32 by 64. */
        upload_rect.words[0] = RECT_WORD(928, 256);
        upload_rect.words[1] = RECT_WORD(32, 64);
        decode_and_upload_image(screen_transition_compressed_image, &upload_rect.rect);
        upload_vram_row_and_cache(screen_transition_pixels, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
        linked_effect_chain_updated[0] = LINKED_CHAIN_PENDING;
        linked_effect_chain_attack_option = body->spell.variant;
        linked_effect_chain_caster[0] = body->spell.caster;

        primary_actor = (PlayerRecord *)primary_actor_record;
        primary_actor->trail_sprite_source = screen_effect_sprite_entries;
        primary_actor->actor.action_timer = 20;
        primary_actor->actor.tail.player.attack_spell_id = body->spell.spell_id;
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;

        body->spell.phase++;
    /* fallthrough */
    case SCREEN_TRANSITION_WAIT_RELEASE:
        if ((*body->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }

        parent = body->spell.caster;
        child = create_screen_ellipse_effect(NODE_HEADER(parent)->position, parent);
        body->child = child;
        if (child == NULL) {
            break;
        }

        fade_duration = 32;
        previous_state = body->spell.phase;
        phase = -1;
        body->timer_1A = fade_duration;
        body->phase_20 = phase;
        body->timer_22 = fade_duration;
        body->spell.phase = previous_state + 1;
        break;

    case SCREEN_TRANSITION_WAIT_ELLIPSE:
        if (body->child->phase != 1) {
            break;
        }
        body->timer_1C = 24;
        body->spell.phase++;
    /* fallthrough */
    case SCREEN_TRANSITION_PLAY_CUE:
        body->timer_1C--;
        if (body->timer_1C >= 11) {
            break;
        }
        primary_actor_record->action_data.halves.high--;
        play_sound_if_enabled(read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED
                                  ? AUDIO_PLAY_CD_CUE
                                  : AUDIO_RESUME_CD);
        body->spell.phase++;
        break;

    case SCREEN_TRANSITION_WAIT_CHAIN:
        if (linked_effect_chain_updated[0] != LINKED_CHAIN_FINISHED) {
            break;
        }
        body->timer_1A = 32;
        body->phase_20 = 0;
        body->spell.phase++;
        break;

    case SCREEN_TRANSITION_RESTORE:
        screen->view.tint.parts.g += (COLOR_NEUTRAL_LEVEL - screen->view.tint.parts.g) / body->timer_1A;
        screen->view.tint.parts.b += (COLOR_NEUTRAL_LEVEL - screen->view.tint.parts.b) / body->timer_1A;
        body->timer_1A--;
        if (body->timer_1A > 0) {
            break;
        }
        screen->view.tint.parts.g = COLOR_NEUTRAL_LEVEL;
        screen->view.tint.parts.b = COLOR_NEUTRAL_LEVEL;
        body->spell.phase++;
        break;

    case SCREEN_TRANSITION_FINISH:
        if (sprite_effect_update_count != 0) {
            break;
        } else {
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        NODE_MARK_REMOVE(body);
        break;

    default:
        break;
    }

    if (body->phase_20 < 0) {
        screen->view.tint.parts.g += (0x20 - screen->view.tint.parts.g) / body->timer_22;
        screen->view.tint.parts.b += (0x20 - screen->view.tint.parts.b) / body->timer_22;
        body->timer_22--;
        if (body->timer_22 <= 0) {
            body->phase_20 = 0;
        }
    }
    sprite_effect_update_count = 0;
}
