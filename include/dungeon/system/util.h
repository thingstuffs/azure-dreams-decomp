#ifndef DUNGEON_ENGINE_DUNGEON_UTIL_H
#define DUNGEON_ENGINE_DUNGEON_UTIL_H
#include "common.h"
#include "dungeon/level/floor_label.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "modules/dungeon_engine_dungeon_util_fragment_c05e4.h"
#include "modules/dungeon_engine_dungeon_util_fragment_c1094.h"
#include "dungeon/item/message/text.h"
#include "dungeon/menu/textured_quad_batches.h"
#include "slus/display_commands.h"
enum EllipsePulsePhase { ELLIPSE_PULSE_BRIGHTEN = 0, ELLIPSE_PULSE_FADE = 1 };

/* Cleared object work for create_textured_ellipse_effect and its pulsing
 * callback. The constructor stores the linked actor at +4 and seeds a
 * four-tick brightening phase; the callback then fades over sixteen ticks. */
typedef struct PulsingEffectWork {
    /* PAD: Bytes 0x00-0x03, 0x08-0x63 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[4];
    ActorRecord *target;
    u8 pad_08[0x5C];
    s16 phase;
    s16 timer;
    s16 tick;
    s16 brightness;
} PulsingEffectWork;

void update_pulsing_effect_brightness(PulsingEffectWork *effect, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);

/* After 16 ticks, finish one pending action and remove the timer node. */
typedef struct TimedStatusObjectBody {
    s16 tick_count;
} TimedStatusObjectBody;

void finish_pending_action_after_delay(TimedStatusObjectBody *counter);

/* Text glyphs and the two lists read by transform_linked_quad_batches. */
typedef struct SinePulseBody {
    QuadBatch batch;
    s32 phase;
    SpritePartTexture glyphs[12];
    SpriteColor glyph_color;
    u8 pad_A4[0x2C];
    CommandSlot *command_list[2];
} SinePulseBody;

typedef struct SinePulseNode {
    ObjectNodeHeader header;
    SinePulseBody body;
} SinePulseNode;

void update_sine_pulse_color(SinePulseBody *, ObjectPosition *, SpriteFrameState *);

struct DungeonParameters;
extern struct DungeonParameters pulsing_effect_ellipse_parameters; /* create_textured_ellipse_effect gives it to draw_textured_ellipse */

#endif
