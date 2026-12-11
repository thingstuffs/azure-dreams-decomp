#include "slus/jtbl_80052CE0.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Rodata owner: the row's switch emits its jump table(s) into this object's .rodata,
 * placed at the retail address by config/slus_modules.json (assets/800.bin carve). */

#include "engine/effect.h"
#include "engine/effect/cd_sequence.h"
#include "engine/graphics.h"

/* Moves a sprite with a shaded line, copies sixteen VRAM rows, then returns and hides the sprite. */
void update_shaded_line_effect(ShadedLineEffectBody *line, ObjectPosition *position, SpriteFrameState *entity)
{
    RECT source_rect;
    s16 row_offset;
    s32 state_index;

    line->timer++;
    state_index = line->state;
    switch (state_index) {
    case 0:
        if (line->activation_state == 1) {
            line->timer = 0;
            line->activation_state = 2;
            line->state++;
            entity->flags &= 0xFF7F;
            position->x.v = line->x << 16;
            position->y.v = line->y << 16;
            draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        }
        break;
    case 1:
        line->line_x += 6;
        if (line->timer >= 16) {
            line->timer = 0;
            line->state++;
        }
        draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        break;
    case 2:
        line->line_x += 6;
        line->x += 8;
        if (line->timer >= 0x30) {
            line->timer = 0;
            line->state++;
        }
        position->x.v = line->x << 16;
        draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        break;
    case 3:
        if (line->timer >= 0x50) {
            line->timer = 0;
            line->state++;
        }
        draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        break;
    case 4:
        line->timer++;
        if (line->timer >= 2) {
            line->timer = 0;
            line->rows_moved++;
            source_rect.x = 0x3C0;
            source_rect.y = (line->slot + 1) * 16 - line->rows_moved;
            source_rect.w = 0x3F;
            source_rect.h = 1;
            MoveImage(&source_rect, 0x380, (line->slot + 1) * 16 - line->rows_moved);
            if (line->rows_moved < 16) {
                row_offset = line->rows_moved - 15;
                draw_shaded_horizontal_line(line->line_x, line->y - row_offset, line->line_width,
                              line->timer + line->rows_moved * 2);
            } else {
                line->timer = 0;
                line->rows_moved = 0;
                line->state++;
            }
        } else {
            row_offset = line->rows_moved - 15;
            draw_shaded_horizontal_line(line->line_x, line->y - row_offset, line->line_width,
                          line->timer + line->rows_moved * 2);
        }
        break;
    case 5:
        if (line->timer >= 0x50) {
            line->timer = 0;
            line->state++;
        }
        break;
    case 6:
        line->x -= 8;
        if (line->timer >= 0x30) {
            line->timer = 0;
            line->state++;
        }
        position->x.v = line->x << 16;
        break;
    case 7:
        entity->flags |= 0x80;
        line->state = 0;
        line->timer = 0;
        line->rows_moved = 0;
        line->activation_state = 0;
        line->x = 0;
        line->y = 0;
        line->line_width = 0;
        line->line_x = 0;
        break;
    }
}
