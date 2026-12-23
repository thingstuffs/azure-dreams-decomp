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
extern void set_linked_object_and_global_flags(void);


/* Update motion, spawn particles, and flash then restore the palette. */
void update_motion_spawn_particles(EffectPhaseTimer16 *effect, ObjectPosition *motion, SpriteFrameState *sprite_data)
{
    u16 colors[16];
    s32 index;
    s32 red;
    s32 green;
    s32 blue;
    s32 gravity;
    s16 timer;
    u16 color;
    u16 *source_color;
    u16 *original_palette;
    ObjectNodeHeader *particle;
    SpriteFrameState *sprite;

    gravity = 0x38000;
    effect->timer--;
    motion->x.v += motion->velocity_x.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += gravity;

    switch (effect->state) {
    case 0:
        if (effect->timer > 0) {
            break;
        }

        SD_Call(0x519);
        for (index = 15; index >= 0; index--) {
            particle = allocate_flagged_object_node(0x136);
            if (particle != 0) {
                particle->update_callback = set_linked_object_and_global_flags;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                particle->position->x.v = motion->x.v + ((rand() & 0x1FF) - 0x100) * 0x2000;
                particle->position->y.v = motion->y.v + ((rand() & 0x1FF) - 0x100) * 0x2000;
                particle->position->z.v = motion->z.v;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                select_record_entry_and_value(sprite, map_animation_sprite_entries, 0);
                sprite->color.word = 0x606060;
            }
        }
        effect->timer = 8;
        effect->state++;
        break;

    case 1:
        if (effect->timer > 0) {
            break;
        }
        sprite_data->flags |= SPRITE_HIDDEN;
        effect->timer = 0x40;
        effect->state++;
        break;

    case 2:
    {
        u16 *output_color;
        s32 channel_max;
        s32 color_bias;

        StoreImage(pool_palette_rect, colors);
        DrawSync(0);

        index = 15;
        channel_max = 0x1F;
        color_bias = -0x8000;
        output_color = &colors[15];
        while (index >= 0) {
            color = *output_color;
            timer = effect->timer;
            red = channel_max - (((channel_max - (color & 0x1F)) * timer) >> 6);
            green = channel_max - (((channel_max - ((s16)color >> 5 & 0x1F)) * timer) >> 6);
            blue = channel_max - (((channel_max - ((s16)color >> 10 & 0x1F)) * timer) >> 6);
            *output_color = (blue << 10) + ((green << 5) + color_bias) + red;
            index--;
            output_color--;
        }

        if (effect->timer < 0x30) {
            index = 0;
            while (index < 0x10 - (effect->timer >> 2)) {
                index++;
                red = (rand() % 3) * 8 + 0xF;
                green = (rand() % 3) * 8 + 0xF;
                blue = (rand() % 3) * 8 + 0xF;
                colors[rand() & 0xF] = (blue << 10) + ((green << 5) - 0x8000) + red;
            }
        }

        LoadImage(pool_palette_rect_2, colors);
        DrawSync(0);
        if (effect->timer <= 0) {
            effect->timer = 0x1E;
            effect->state++;
        }
        break;
    }

    case 3:
        for (index = 15; index >= 0; index--) {
            red = (rand() % 3) * 8 + 0xF;
            green = (rand() % 3) * 8 + 0xF;
            blue = (rand() % 3) * 8 + 0xF;
            colors[index] = (blue << 10) + ((green << 5) - 0x8000) + red;
        }
        LoadImage(pool_palette_rect_2, colors);
        DrawSync(0);
        if (effect->timer <= 0) {
            effect->timer = 0x20;
            effect->state++;
        }
        break;

    case 4:
    {
        u16 *output_color;
        s32 channel_max;
        s32 color_bias;

        index = 15;
        channel_max = 0x1F;
        color_bias = -0x8000;
        output_color = &colors[15];
        original_palette = pool_palette_backup;
        source_color = original_palette + 15;
        do {
            color = *source_color;
            timer = effect->timer;
            red = color & 0x1F;
            green = (color >> 5) & 0x1F;
            blue = (color >> 10) & 0x1F;
            red += ((channel_max - red) * timer) >> 5;
            green += ((channel_max - green) * timer) >> 5;
            blue += ((channel_max - blue) * timer) >> 5;
            *output_color = (blue << 10) + ((green << 5) + color_bias) + red;
            source_color--;
            output_color--;
            index--;
        } while (index >= 0);
        LoadImage(pool_palette_rect_2, colors);
        DrawSync(0);
        if (effect->timer <= 0) {
            effect->state++;
        }
        break;
    }

    case 5:
        LoadImage(pool_palette_rect_2, pool_palette_backup);
        DrawSync(0);
        NODE_MARK_REMOVE(effect);
    }
}
