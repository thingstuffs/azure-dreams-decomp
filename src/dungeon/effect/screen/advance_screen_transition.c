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
#include "engine/resource.h"
#include "slus.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/sprite/linked_object_chain.h"
#include "dungeon/data.h"

   /* arg0 in advance_screen_transition */


typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rect;

typedef struct {
    SpellEffectHeader spell;
    void *child;
    u8 pad_10[0xA];
    s16 timer_1A;
    s16 timer_1C;
    u8 pad_1E[2];
    s16 phase_20;
    s16 timer_22;
} State;

#include "dungeon/effect/sprite_effect_count_data.h"

/* Advances the screen transition, updates fade timers, and releases completed state. */
void advance_screen_transition(State *ctx)
{
    GameWork *screen = &g_game_work;
    s32 rect_words[2];
    s32 phase;
    s32 fade_duration;
    void *parent;
    ActorRecord *object;
    void *child;
    s16 previous_state;
    switch (ctx->spell.phase) {
    case 0:

    rect_words[0] = 0x010003A0;
    rect_words[1] = 0x00400020;
    decode_and_upload_image(screen_transition_compressed_image, (Rect *)rect_words);
    upload_vram_row_and_cache(screen_transition_pixels, 0x7AC0, 1, 2);
    linked_effect_chain_updated[0] = 1;
    linked_effect_chain_attack_option = ctx->spell.variant;
    linked_effect_chain_attack_event[0] = ctx->spell.caster;

    object = primary_actor_record;
    ((PlayerRecord *)object)->trail_sprite_source = screen_effect_sprite_entries;
    object->action_timer = 0x14;
    (*(u8 *)&object->unk_A8) = ctx->spell.spell_id;
    ((PlayerRecord *)primary_actor_record)->special_attack = 1;

    ctx->spell.phase++;
case 1:
    if ((*ctx->spell.context & 0x80) == 0) {
        break;
    }

    parent = ctx->spell.caster;
    child = create_screen_ellipse_effect(NODE_HEADER(parent)->position, (s32)parent);
    ctx->child = child;
    if (child == 0) {
        break;
    }

    fade_duration = 0x20;
    {
        previous_state = ctx->spell.phase;
    }
    phase = -1;
    ctx->timer_1A = fade_duration;
    ctx->phase_20 = phase;
    ctx->timer_22 = fade_duration;
    ctx->spell.phase = previous_state + 1;
    break;

    case 2:
        if (((ScreenTransitionEffectBody *)(ctx->child))->phase != 1) {
            break;
        }
        ctx->timer_1C = 0x18;
        ctx->spell.phase++;
    case 3:
        ctx->timer_1C--;
        if (ctx->timer_1C >= 0xB) {
            break;
        }
        (*(u16 *)((u8 *)&primary_actor_record->unk_A4.value + 2))--;
        play_sound_if_enabled(read_sound_mode_blocking_status(4) != 2 ? 0x300 : 0x4300);
        ctx->spell.phase++;
        break;

    case 4:
        if (linked_effect_chain_updated[0] != 0) {
            break;
        }
        ctx->timer_1A = 0x20;
        ctx->phase_20 = 0;
        ctx->spell.phase++;
        break;

    case 5:
        screen->view.tint.parts.tint_g += (0x80 - screen->view.tint.parts.tint_g) / ctx->timer_1A;
        screen->view.tint.parts.tint_b += (0x80 - screen->view.tint.parts.tint_b) / ctx->timer_1A;
        ctx->timer_1A--;
        if (ctx->timer_1A > 0) {
            break;
        }
        screen->view.tint.parts.tint_g = 0x80;
        screen->view.tint.parts.tint_b = 0x80;
        ctx->spell.phase++;
        break;

    case 6:
        if (sprite_effect_update_count != 0) {
            break;
        } else {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        NODE_HEADER(ctx)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;

    default:
        break;
    }

    if (ctx->phase_20 < 0) {
        screen->view.tint.parts.tint_g += (0x20 - screen->view.tint.parts.tint_g) / ctx->timer_22;
        screen->view.tint.parts.tint_b += (0x20 - screen->view.tint.parts.tint_b) / ctx->timer_22;
        ctx->timer_22--;
        if (ctx->timer_22 <= 0) {
            ctx->phase_20 = 0;
        }
    }
    sprite_effect_update_count = 0;
}
