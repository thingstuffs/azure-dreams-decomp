#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_effect_views.h"
#include "shared/vector.h"

#include "engine/node.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "town/minigame.h"
#include "town/minigame/pool_palette_data.h"
#include "town/data.h"
#include "slus.h"

enum {
    POOL_CLEAN_BURST = 0,
    POOL_CLEAN_HIDE = 1,
    POOL_CLEAN_BRIGHTEN = 2,
    POOL_CLEAN_RANDOMIZE = 3,
    POOL_CLEAN_FADE_BACK = 4,
    POOL_CLEAN_RESTORE = 5
};
enum { POOL_CHANNEL_MASK = 0x1F };
enum { POOL_PARTICLE_GRAY = 0x606060 };
enum { POOL_PALETTE_INDEX_MASK = 0xF };


/* Runs the pool cleaning: the thrown object flies in an arc and bursts into up to 16 particles, then the pool's
 * palette brightens, flickers and returns to its backup. */
void update_pool_cleaning_effect(EffectPhaseTimer16 *effect, ObjectPosition *motion, SpriteFrameState *effect_sprite)
{
    u16 colors[PALETTE_COLORS];
    s32 index;
    s32 red;
    s32 green;
    s32 blue;
    s32 gravity;
    s16 timer;
    u16 color;
    u16 *original_palette;
    ObjectNodeHeader *particle;
    SpriteFrameState *sprite;

    gravity = 0x38000;
    effect->timer--;
    motion->x.v += motion->velocity_x.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += gravity;

    switch (effect->state) {
    case POOL_CLEAN_BURST:
        if (effect->timer > 0) {
            break;
        }

        SD_Call(AUDIO_TOWN_MOVEMENT);
        for (index = 15; index >= 0; index--) {
            particle = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (particle != 0) {
                particle->update_callback = retire_finished_town_sprite_effect;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                particle->position->x.v = motion->x.v + ((rand() & 0x1FF) - 0x100) * 0x2000;
                particle->position->y.v = motion->y.v + ((rand() & 0x1FF) - 0x100) * 0x2000;
                particle->position->z.v = motion->z.v;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                select_record_entry_and_value(sprite, map_animation_sprite_entries, 0);
                sprite->color.word = POOL_PARTICLE_GRAY;
            }
        }
        effect->timer = 8;
        effect->state++;
        break;

    case POOL_CLEAN_HIDE:
        if (effect->timer > 0) {
            break;
        }
        effect_sprite->flags |= SPRITE_HIDDEN;
        effect->timer = 0x40;
        effect->state++;
        break;

    case POOL_CLEAN_BRIGHTEN:
    {
        s32 channel_max;
        s32 palette_high_bit;

        StoreImage(&pool_palette_rect, (u32 *)colors);
        DrawSync(GPU_SYNC_WAIT);

        index = 15;
        channel_max = POOL_CHANNEL_MASK;
        palette_high_bit = -PALETTE_STP_BIT;
        while (index >= 0) {
            color = colors[index];
            timer = effect->timer;
            red = channel_max - (((channel_max - (color & POOL_CHANNEL_MASK)) * timer) >> 6);
            green = channel_max - (((channel_max - ((s16)color >> 5 & POOL_CHANNEL_MASK)) * timer) >> 6);
            blue = channel_max - (((channel_max - ((s16)color >> 10 & POOL_CHANNEL_MASK)) * timer) >> 6);
            colors[index] = (blue << 10) + ((green << 5) + palette_high_bit) + red;
            index--;
        }

        if (effect->timer < 0x30) {
            index = 0;
            while (index < 0x10 - (effect->timer >> 2)) {
                index++;
                red = (rand() % 3) * 8 + 0xF;
                green = (rand() % 3) * 8 + 0xF;
                blue = (rand() % 3) * 8 + 0xF;
                colors[rand() & POOL_PALETTE_INDEX_MASK] = (blue << 10) + ((green << 5) - PALETTE_STP_BIT) + red;
            }
        }

        LoadImage(&pool_palette_rect_2, (u32 *)colors);
        DrawSync(GPU_SYNC_WAIT);
        if (effect->timer <= 0) {
            effect->timer = 0x1E;
            effect->state++;
        }
        break;
    }

    case POOL_CLEAN_RANDOMIZE:
        for (index = 15; index >= 0; index--) {
            red = (rand() % 3) * 8 + 0xF;
            green = (rand() % 3) * 8 + 0xF;
            blue = (rand() % 3) * 8 + 0xF;
            colors[index] = (blue << 10) + ((green << 5) - PALETTE_STP_BIT) + red;
        }
        LoadImage(&pool_palette_rect_2, (u32 *)colors);
        DrawSync(GPU_SYNC_WAIT);
        if (effect->timer <= 0) {
            effect->timer = 0x20;
            effect->state++;
        }
        break;

    case POOL_CLEAN_FADE_BACK:
    {
        s32 channel_max;
        s32 palette_high_bit;

        index = 15;
        channel_max = POOL_CHANNEL_MASK;
        palette_high_bit = -PALETTE_STP_BIT;
        original_palette = pool_palette_backup;
        do {
            color = original_palette[index];
            timer = effect->timer;
            red = color & POOL_CHANNEL_MASK;
            green = (color >> 5) & POOL_CHANNEL_MASK;
            blue = (color >> 10) & POOL_CHANNEL_MASK;
            red += ((channel_max - red) * timer) >> 5;
            green += ((channel_max - green) * timer) >> 5;
            blue += ((channel_max - blue) * timer) >> 5;
            colors[index] = (blue << 10) + ((green << 5) + palette_high_bit) + red;
            index--;
        } while (index >= 0);
        LoadImage(&pool_palette_rect_2, (u32 *)colors);
        DrawSync(GPU_SYNC_WAIT);
        if (effect->timer <= 0) {
            effect->state++;
        }
        break;
    }

    case POOL_CLEAN_RESTORE:
        LoadImage(&pool_palette_rect_2, (u32 *)pool_palette_backup);
        DrawSync(GPU_SYNC_WAIT);
        NODE_MARK_REMOVE(effect);
    }
}
