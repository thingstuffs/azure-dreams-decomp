#ifndef DUNGEON_EFFECT_PARTICLE_LANDING_SPARKS_H
#define DUNGEON_EFFECT_PARTICLE_LANDING_SPARKS_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/dungeon_particle_template.h"
#include "shared/sprite_frame_state.h"

/* Lifetime and color state installed by the short-lived particle creators. */
typedef struct ColoredLinearParticleBody {
    SpriteColor launch_color;
    SpriteColor current_color;
    s32 display_color;
    u8 pad_0C[8];
    s16 unk_14;
    u8 pad_16[0x1C];
    u16 ticks_remaining;
    s16 total_ticks;
    SpritePartTexture sprite_template;
    u16 origin_x;
    u16 origin_y;
    u16 origin_z;
} ColoredLinearParticleBody;

/* Phase, timer, and launch parameters shared by landing sparks. */
typedef struct ScatterLandingSparksOnGridBody {
    s32 launch_color;
    s32 launch_color_copy; /* copied, not read */
    s32 launch_color_copy_2; /* copied, not read */
    u8 pad_0C[0x8];
    s16 unk_14;
    u8 pad_16[0x1];
    u8 phase;
    u8 pad_18[0x1A];
    s16 ticks;
    s16 unk_34;
    SpritePartTexture sprite_template;
    u16 origin_x;
    u16 origin_y;
    u16 origin_z;
    u8 pad_48[0xC];
    s32 unk_54;
    u8 pad_58[0x8];
    s32 gravity;
} ScatterLandingSparksOnGridBody;

struct ObjectNodeHeader;
void scatter_landing_sparks_on_grid(struct ObjectNodeHeader *source);
void create_jittered_landing_spark(struct ObjectNodeHeader *source);

/* Landing spark colors set the starting levels for the fade. */
enum LandingSparkColor {
    LANDING_SPARK_GREEN_BLUE = 0x20, /* Start green and blue at this level and fade both from it */
    LANDING_SPARK_RED = 0xFF, /* Start red at full intensity and fade from that level */
};

#endif
