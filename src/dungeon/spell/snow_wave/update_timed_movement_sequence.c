#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "shared/direction.h"

enum {
    LINE_SPIN_PLAYER = 0,
    LINE_ADVANCE_ORIGIN = 1,
    LINE_HOLD_AT_END = 2,
    LINE_WAIT_REMOVAL = 3,
    LINE_REMOVE = 4
};

/* Runs a spell line: turns the player for 8 updates, moves the line's origin for 12, then removes it shortly after. */
void update_timed_movement_sequence(InterpolatedLineBody *line) {
    s32 state;

    line->spell->child_updates++;
    state = line->phase;
    line->elapsed_ticks++;
    switch (state) {
    case LINE_SPIN_PLAYER:
        func_800257B8();
        func_800257B8();
        primary_actor_record->creature.facing -= ANGLE_STEP;
        if (line->elapsed_ticks < 8) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_ADVANCE_ORIGIN:
        func_800257B8();
        func_800257B8();
        line->origin.x.v += line->step_x;
        line->origin.y.v += line->step_y;
        line->origin.z.v += line->step_z;
        if (line->elapsed_ticks < 12) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_HOLD_AT_END:
        func_800257B8();
        func_800257B8();
        if (line->elapsed_ticks < 4) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_WAIT_REMOVAL:
        if (line->elapsed_ticks < 8) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_REMOVE:
        NODE_MARK_REMOVE(line);
        break;
    }
}
