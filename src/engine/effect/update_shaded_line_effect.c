#include "engine/effect/update_shaded_line_effect.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/effect.h"
#include "engine/effect/cd_sequence.h"
#include "engine/graphics.h"

/* Moves a sprite with a shaded line, copies sixteen VRAM rows, then returns and hides the sprite. */
void update_shaded_line_effect(ShadedLineEffectBody *line, ObjectPosition *position, SpriteFrameState *sprite) {
    RECT source_rect;
    s16 row_offset;

    line->timer++;
    switch (line->state) {
    case CUE_LINE_WAIT:
        if (line->activation_state == CUE_LINE_REQUESTED) {
            line->timer = 0;
            line->activation_state = CUE_LINE_RUNNING;
            line->state++;
            sprite->flags &= ~SPRITE_HIDDEN;
            position->x.v = line->x << 16;
            position->y.v = line->y << 16;
            draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        }
        break;
    case CUE_LINE_LEAD_IN:
        line->line_x += 6;
        if (line->timer >= 16) {
            line->timer = 0;
            line->state++;
        }
        draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        break;
    case CUE_LINE_SLIDE_IN:
        line->line_x += 6;
        line->x += 8;
        if (line->timer >= 48) {
            line->timer = 0;
            line->state++;
        }
        position->x.v = line->x << 16;
        draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        break;
    case CUE_LINE_HOLD:
        if (line->timer >= 80) {
            line->timer = 0;
            line->state++;
        }
        draw_shaded_horizontal_line(line->line_x, line->y + 15, line->line_width, 0);
        break;
    case SHADED_LINE_COPY_ROWS:
        line->timer++;
        if (line->timer >= 2) {
            line->timer = 0;
            line->rows_moved++;
            source_rect.x = CUE_TEXT_RIGHT_X;
            source_rect.y = (line->slot + 1) * CUE_TEXT_ROWS - line->rows_moved;
            source_rect.w = 63;
            source_rect.h = 1;
            MoveImage(&source_rect, CUE_TEXT_LEFT_X, (line->slot + 1) * CUE_TEXT_ROWS - line->rows_moved);
            if (line->rows_moved < CUE_TEXT_ROWS) {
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
    case CUE_LINE_HOLD_REVEALED:
        if (line->timer >= 80) {
            line->timer = 0;
            line->state++;
        }
        break;
    case CUE_LINE_SLIDE_OUT:
        line->x -= 8;
        if (line->timer >= 48) {
            line->timer = 0;
            line->state++;
        }
        position->x.v = line->x << 16;
        break;
    case CUE_LINE_HIDE:
        sprite->flags |= SPRITE_HIDDEN;
        line->state = CUE_LINE_WAIT;
        line->timer = 0;
        line->rows_moved = 0;
        line->activation_state = CUE_LINE_IDLE;
        line->x = 0;
        line->y = 0;
        line->line_width = 0;
        line->line_x = 0;
        break;
    }
}
