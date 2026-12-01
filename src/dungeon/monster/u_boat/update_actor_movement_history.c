#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "dungeon/effect/shade.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

/* Updates movement, turning, position history, and timed stop states. */
/* Steers around obstacles while recording positions; stops on repeated positions, timeout, or the sprite
 * flag. */
void update_actor_movement_history(ActorRecord *motion, ObjectPosition *position, SpriteFrameState *record, ActorRecord *object)
{
    u16 angle;
    u16 next_angle;
    u16 turn_phase;
    u16 old_angle;
    u16 next_phase;
    s32 state;
    s32 direction;
    s32 saved_angle;
    ObjectNodeHeader *history;
    UBoatAuraEffectBody *history_base;
    unsigned long history_load;
    ObjectNodeHeader *history_node;
    signed short history_x;
    s32 history_index;
    angle = object->facing;
    state = motion->unk_B0.parts.phase;
    direction = (angle >> 9) & 7;
    if (state == 0) {
    switch (motion->unk_B0.parts.step) {
    case 0:
        switch (motion->unk_B0.parts.substep) {
        case 0:
            if (record->flags & 0x8000) {
                motion->unk_B0.parts.phase = 2;
                break;
            }
            if (motion->unk_B4.parts.mode >= 7U) {
                if ((angle & 0x3FF) == 0) {
                    motion->unk_B0.parts.step = 1;
                    motion->unk_B0.parts.substep = 0;
                    motion->action_timer = 0;
                    break;
                }
            } else if ((angle & 0x3FF) == 0) {
                if (check_forward_collision_and_height(position, object) != 0) {
                    u16 next_state;

                    next_state = 0x1E;
                    motion->action_timer = next_state;
                    next_state = motion->unk_B0.parts.phase;
                    history = motion->unk_AC.address;
                    motion->unk_B0.parts.substep = 0;
                    motion->unk_B0.parts.step = 0;
                    next_state++;
                    motion->unk_B0.parts.phase = next_state;
                    if (history != 0) {
                        u16 position_y;

                        history_base = NODE_BODY(history);
                        history_base->history[0].x = (((u16)(position->x.w.i)));
                        position_y = (((u16)(position->y.w.i)));
                        history_base->history[1].y = 0;
                        history_base->history[1].x = 0;
                        history_base->history[0].y = position_y;
                    }
                    break;
                }
            }
            motion->unk_B0.parts.substep = 2;
            break;

        case 1:
        {
            u16 timer = motion->action_timer;

            motion->action_timer = timer - 1;
            if ((timer << 16) <= 0) {
                motion->unk_B0.parts.substep = 0;
            }
            break;
        }

        case 2:
            next_angle = angle + 0x200;
            object->facing = next_angle;
            if (((signed short)(next_angle)) >= 0x1000) {
                object->facing = 0;
            }
            motion->unk_B0.parts.substep = 1;
            motion->action_timer = 1;
            motion->unk_B4.parts.mode++;
            break;

        default:
            break;
        }
        break;

    case 1:
        switch (motion->unk_B0.parts.substep) {
        case 0:
            if (record->flags & 0x8000) {
                motion->unk_B0.parts.phase = 2;
                break;
            }
            if (check_forward_collision_and_height(position, object) != 0) {
                motion->action_timer = 0x1E;
                motion->unk_B0.parts.substep = 0;
                motion->unk_B0.parts.step = 0;
                motion->unk_B0.parts.phase++;
                break;
            }
            motion->action_timer = 3;
            motion->unk_B0.parts.substep++;
                                    /* fall through */

        case 1:
        {
            u16 timer = motion->action_timer;

            motion->action_timer = timer - 1;
            if ((timer << 16) <= 0) {
                motion->unk_B0.parts.substep = 0;
            }
            (position->x.w.i) = actor_direction_step_pairs[direction].x * 16 + (((u16)(position->x.w.i)));
            (position->y.w.i) = actor_direction_step_pairs[direction].y * 16 + (((u16)(position->y.w.i)));
            break;
        }

        default:
            break;
        }
        break;

    default:
        break;
    }
    state = motion->unk_B0.parts.phase;
    }

    if (state == 1) {
        if (record->flags & 0x8000) {
            motion->unk_B0.parts.phase = 2;
        } else {
            {
                u16 elapsed_ticks = motion->unk_A8;

                motion->unk_A8 = elapsed_ticks + 1;
                if ((signed short)elapsed_ticks >= 300) {
                    motion->unk_B0.parts.phase = 3;
                    motion->unk_B0.parts.step = 0;
                    goto state3_test;
                }
            }

            {
                ObjectNodeHeader *history_check = motion->unk_AC.address;

                if (history_check != 0) {
                    history_base = NODE_BODY(history_check);
                    if ((history_base->history[1].x != 0 ||
                         history_base->history[1].y != 0) &&
                        history_base->history[0].x == position->x.w.i &&
                        history_base->history[0].y == position->y.w.i) {
                        motion->unk_B0.parts.phase = 3;
                        motion->unk_B0.parts.step = 0;
                        goto state3_test;
                    }

                    {
                        history_load = (unsigned long)motion->unk_AC.address;

                        if (history_load != 0) {
                            history_node = (ObjectNodeHeader *)history_load;

                            history_base = NODE_BODY(history_node);
                            history_x = history_base->history[1].x;
                            if (history_x != 0 ||
                                (history_load = history_base->history[1].y) != 0) {
                                history_index = 2;
                                history_base = NODE_BODY(history_node);
                                do {
                                    /* BYTES: Keep the second coordinate lookup on its separately formed byte address. */
                                    if (history_x == history_base->history[history_index].x &&
                                        history_base->history[1].y ==
                                        ((UBoatMoveSample *)((u8 *)history_base->history + (history_index << 2)))->y) {
                                        motion->unk_B0.parts.phase = 3;
                                        motion->unk_B0.parts.step = 0;
                                        goto state3_test;
                                    }
                                    history_index++;
                                } while (history_index < 6);
                            }
                        }
                    }
                }
            }

            switch (motion->unk_B0.parts.step) {
            case 0:
state1_call:
                if (check_forward_collision_and_height(position, object) == 0) {
                    motion->unk_B0.parts.step = 2;
                    motion->unk_B0.parts.substep = 0;
                    goto state1_case2;
                }
                motion->unk_B0.parts.step = 1;
                motion->unk_B0.parts.substep = 0;
                                /* fall through */

            case 1:
                switch (motion->unk_B0.parts.substep) {
                case 0:
                    next_angle = object->facing + 0x200;
                    object->facing = next_angle;
                    if (((signed short)(next_angle)) >= 0x1000) {
                        object->facing = 0;
                    }
                    next_phase = motion->unk_B0.parts.substep;
                    motion->action_timer = 0;
                    motion->unk_B0.parts.substep = next_phase + 1;
                    break;

                case 1:
                {
                    u16 timer = motion->action_timer;

                    motion->action_timer = timer - 1;
                    if ((timer << 16) > 0) {
                        break;
                    }
                    if ((object->facing & 0x3FF) != 0) {
                        motion->unk_B0.parts.substep = 0;
                        next_angle = object->facing + 0x200;
                        object->facing = next_angle;
                        if (((signed short)(next_angle)) >= 0x1000) {
                            object->facing = 0;
                        }
                        next_phase = motion->unk_B0.parts.substep;
                        motion->action_timer = 0;
                        motion->unk_B0.parts.substep = next_phase + 1;
                        break;
                    }
                    motion->unk_B0.parts.step = 0;
                    motion->unk_B0.parts.substep = 0;
                    goto state1_call;
                }

                default:
                    break;
                }
                break;

            case 2:
state1_case2:
                turn_phase = motion->unk_B0.parts.substep;
                switch (turn_phase) {
                case 0:
                    motion->unk_B0.parts.substep = (turn_phase == 0);
                    motion->action_timer = 3;
                                            /* fall through */

                case 1:
                {
                    u16 timer;

                    (position->x.w.i) = actor_direction_step_pairs[direction].x * 16 + (((u16)(position->x.w.i)));
                    (position->y.w.i) = actor_direction_step_pairs[direction].y * 16 + (((u16)(position->y.w.i)));

                    timer = motion->action_timer;
                    motion->action_timer = timer - 1;
                    if ((timer << 16) > 0) {
                        break;
                    }

                    {
                        ObjectNodeHeader *history_copy = motion->unk_AC.address;

                        if (history_copy != 0) {
                            history_base = NODE_BODY(history_copy);
                            for (history_index = 5; history_index >= 2; history_index--) {
                                history_base->history[history_index].x =
                                    history_base->history[history_index - 1].x;
                                history_base->history[history_index].y =
                                    history_base->history[history_index - 1].y;
                            }
                            history_base->history[1].x = (((u16)(position->x.w.i)));
                            history_base->history[1].y = (((u16)(position->y.w.i)));
                        }
                    }

                    saved_angle = (u16)(object->facing);
                    next_angle = saved_angle - 0x400;
                    object->facing = next_angle;
                    if ((next_angle << 16) < 0) {
                        object->facing = saved_angle + 0xC00;
                    }
                    if (check_forward_collision_and_height(position, object) != 0) {
                        motion->unk_B0.parts.substep = 0;
                        motion->unk_B0.parts.step = 0;
                        object->facing = saved_angle;
                        break;
                    }
                    motion->unk_B0.parts.step = 3;
                    motion->unk_B0.parts.substep = 0;
                    object->facing = saved_angle;
                    break;
                }

                default:
                    break;
                }
                break;

            case 3:
                switch (motion->unk_B0.parts.substep) {
                case 0:
state1_minus_angle:
                    old_angle = object->facing;
                    next_angle = old_angle - 0x200;
                    object->facing = next_angle;
                    if ((next_angle << 16) < 0) {
                        object->facing = old_angle + 0xE00;
                    }
                    next_phase = motion->unk_B0.parts.substep;
                    motion->action_timer = 0;
                    motion->unk_B0.parts.substep = next_phase + 1;
                    break;

                case 1:
                {
                    u16 timer = motion->action_timer;

                    motion->action_timer = timer - 1;
                    if ((timer << 16) > 0) {
                        break;
                    }
                    if ((object->facing & 0x3FF) != 0) {
                        motion->unk_B0.parts.substep = 0;
                        goto state1_minus_angle;
                    }
                    motion->unk_B0.parts.step = 2;
                    motion->unk_B0.parts.substep = 0;
                    goto state1_case2;
                }

                default:
                    break;
                }
                break;

            default:
                break;
            }
        }
        state = motion->unk_B0.parts.phase;
    }
    if (state == 2) {
        object->facing = (object->facing & (0xFC00));
        motion->action_phase++;
        record->flags |= 0x80;
        motion->unk_90.parts.high = 0;
        motion->unk_B0.parts.step = 0;
        motion->action_timer = 0;
        motion->unk_A0.parts.high = 0;
        pack_and_submit_cell_height_levels();
        dungeon_floor_flags |= FLOOR_MAP_VIEW_HOLD;
        play_sound_if_enabled(0x80F);
    }
state3_test:
    if (motion->unk_B0.parts.phase == 3) {
        state = motion->unk_B0.parts.step;
        switch (state) {

        case 0:
        {
            u16 next_state = motion->unk_B0.parts.step;

            motion->action_timer = 10;
            motion->unk_B0.parts.step = next_state + 1;
        }

        case 1:
        {
            u16 timer = motion->action_timer;

            motion->action_timer = timer - 1;
            if ((timer << 16) > 0) {
                break;
            }
        }
            motion->unk_B0.parts.step++;
            break;

        case 2:
            record->flags |= 0x80;
            motion->action_timer = 20;
            motion->unk_B0.parts.step++;
            break;

        case 3:
        {
            u16 timer = motion->action_timer;

            motion->action_timer = timer - 1;
            if ((timer << 16) > 0) {
                break;
            }
        }

            motion->action_timer = 20;
            motion->unk_B0.parts.step++;
            break;

        case 4:
        {
            u16 timer = motion->action_timer;

            motion->action_timer = timer - 1;
            if ((timer << 16) > 0) {
                break;
            }
        }
            object->facing = (object->facing & (0xFC00));
            motion->action_phase++;
            record->flags |= 0x80;
            motion->unk_90.parts.high = 0;
            motion->unk_B0.parts.step = 0;
            motion->action_timer = 0;
            motion->unk_A0.parts.high = 0;
            pack_and_submit_cell_height_levels();
            dungeon_floor_flags |= FLOOR_MAP_VIEW_HOLD;
            play_sound_if_enabled(0x80F);

        }

    }
    object->ground_height = sample_terrain_surface_height(
        position->x.unsigned_parts.integer, (((u16)(position->y.w.i))),
        (signed short)((((u16)(position->z.w.i))) - 0x20));
}
