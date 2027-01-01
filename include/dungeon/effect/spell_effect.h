#ifndef DUNGEON_EFFECT_SPELL_EFFECT_H
#define DUNGEON_EFFECT_SPELL_EFFECT_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

#define SPELL_HALF_TILE_STEPS { { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 } }

/* Common prefix initialized by create_actor_spell_effect.
 * Callback sets use separate bodies after this prefix, as in TrackingEffect. */
typedef struct SpellEffectHeader {
    ActorRecord *caster;
    u16 *context;
    u8 spell_id;
    u8 variant;
    s16 phase;
} SpellEffectHeader;

/* A spell that outlives its parts: every part sets this bit in the spell's flags at each update and the spell clears it,
 * so the spell is removed only after an update in which no part has set it. */
#define SPELL_PART_ALIVE 0x8000

/* Body of the spells that time their phases with one countdown and wait for the sprites, trails and particles that
 * they start: each of these sets bit 0x8000 in the spell on every update, and the spell clears it and looks again. */
typedef struct TimedSpellBody {
    /* PAD: Bytes 0x0C-0x4F keep the body layout. Nothing uses them after the node is cleared: traces show it for the
     * ground trail and two spells with a delayed attack, the source alone for the others. */
    SpellEffectHeader effect;
    u8 reserved_0c[0x44];
    s16 ticks_left; /* ticks left in the phase; some spells pass it on as the flight time of a sprite or trail */
    s16 particle_flags; /* bit 0x8000: a child was updated since the spell last cleared it */
} TimedSpellBody;

/* Body of the spells whose projectiles fade, and of Thunder Wave: one countdown for every phase, and a flag that
 * each child effect sets on its update, so that the spell can wait for the last one. */
typedef struct FadingProjectileSpellBody {
    /* PAD: Bytes 0x0C-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    u8 pad_0C[0x44];
    s16 wait_ticks; /* ticks left in the phase */
    u16 flags; /* bit 0x8000: a child was updated since the spell last cleared it; one spell counts flashes in the low bits */
} FadingProjectileSpellBody;

/* Body of the bolt and strip spells that travel to a target tile and pulse in flight. */
typedef struct TravelingSpellBody {
    SpellEffectHeader effect;
    u8 reserved_0c[0x6C];
    s16 target_height;
    u8 flags;
    s8 flight_ticks;
    u8 reserved_7c[2];
    s16 direction;
    u8 reserved_80[2];
    u16 timer;
    u8 reserved_84[4];
    s16 initial_ticks;
    s16 ticks_squared;
    u8 reserved_8c[4];
    s16 shrinking;
    s16 pulse_ticks;
    s16 pulse_half_period;
    u16 pulse_step;
    u8 reserved_98[4];
    s16 burst_done;
    u8 reserved_9e[4];
    SpritePartTexture part;
    u8 reserved_ae[0xC];
    s8 next_tile_x;
    s8 next_tile_y;
} TravelingSpellBody;

/* Body of the palette and particle transition spell (its module entry is the update): positions, a countdown and the
 * player's facing. */
typedef struct PaletteTransitionSpellBody {
    SpellEffectHeader spell;
    s16 current_x, current_y, current_z;
    s16 previous_x, previous_y, previous_z;
    s16 midpoint_x, midpoint_y, midpoint_z;
    s16 reserved_1E;
    s16 countdown;
    u8 reserved_22[4];
    u16 facing;
    s16 reserved_28, ticks;
    u8 reserved_2C[0x38];
    /* Only read here: no routine stores them. TintParticleSequence has its two images at the same place. */
    struct PackedSpriteEffectBody *clearing_display, *overlay_display;
} PaletteTransitionSpellBody;

/* Body of the burst left on the target when the bolt arrives. */
typedef struct BoltBurst {
    s16 initialized;
    s16 ticks_left;
    u8 reserved_04[6];
    s16 restore_camera;
    u8 reserved_0c[0xE];
    SpritePartTexture part;
    u8 reserved_26[2];
    ActorRecord *caster;
    ActorRecord *target;
    TravelingSpellBody *spell;
    u8 reserved_34[4];
    s16 amplitude;
    s16 angle;
    s16 angle_step;
    u8 reserved_3e[2];
    s32 base_height;
    ObjectPosition position_snapshot;
} BoltBurst;

enum BoltCameraReturn { BOLT_KEEP_CAMERA = 0, BOLT_RESTORE_REFERENCE = 9 };

/* Body of the sprites the directional spell leaves along its path: the spell, a delay before the sprite is
 * drawn, the phase and the animation interval. */
typedef struct DelayedSpellSprite {
    TimedSpellBody *owner;
    u8 reserved_04[0x44];
    s16 delay;
    s16 reserved_4a;
    s16 phase;
    s16 interval;
} DelayedSpellSprite;

/* DelayedSpellSprite.phase controls when a Sled spark appears and animates. */
enum SledSpritePhase {
    SLED_SPRITE_WAIT = 0, /* Count down the delay before registering the sprite for drawing */
    SLED_SPRITE_ANIMATE = 1, /* Advance at the chosen interval and remove the sprite at the end of the animation */
};

void update_sled_spell(struct TimedSpellBody *spell, ObjectPosition *position, SpriteFrameState *sprite);

/* Body of the spell node: a pulsing sprite that flies from the caster to the caster's target. */
typedef struct PulsingOrbSpell {
    SpellEffectHeader effect;
    u8 reserved_0c[0x6C];
    s16 target_height;
    u8 flags;
    s8 flight_ticks;
    u8 reserved_7c[2];
    s16 direction;
    u8 reserved_80[2];
    s16 timer;
    u8 reserved_84[4];
    s16 initial_ticks;
    s16 ticks_squared;
    u8 reserved_8c[4];
    s16 shrinking;
    s16 pulse_ticks;
    s16 pulse_half_period;
    u16 pulse_step;
    u8 reserved_98[4];
    s16 flash_done;
    u8 reserved_9e[4];
    SpritePartTexture part;
    u8 reserved_ae[0xC];
    s8 next_tile_x;
    s8 next_tile_y;
} PulsingOrbSpell;
/* Body of the three child effects update_lasleep_spell creates on the target: each is allocated with
 * flags 0x212 (body 0xC8 bytes) and filled through one local of this type, and each updater reads part of it:
 * the value ramp (update_timed_value_ramp_effect), the rectangle (update_timed_rectangle_effect) and the
 * grayscale fade sparks (update_grayscale_fade_effect). */
typedef struct OrbChildEffect {
    s16 state; /* rectangle: 0 on its first update (which clears sprite flag 0x80), 1 while it draws, 2 when done */
    s16 ticks; /* ramp: lifetime 120, counted down, removed at 0; fade spark: lifetime 20, compared with age;
                * rectangle: frames drawn, counted up to 100 */
    s16 age; /* fade spark: updates so far, compared with ticks to end it; the creator zeroes it */
    u8 reserved_06[4];
    s16 interval; /* fade spark: fade-in length 10 (brightness rises over it, falls over the rest of ticks);
                   * ramp: counts updates 0, 1, then one more value starts rising; the creator sets 0 for the ramp and the rectangle */
    s16 row_count; /* ramp: how many of row_amplitudes rise, one more every second update, at most 32; zeroed by the creator
                * for the ramp and the rectangle; the rectangle does not read it */
    u8 reserved_0e[0x10];
    s16 frame; /* fade spark and ramp: animation cell 0..7 of a four by two sheet; each step moves the texture
                * origin of parts[0] */
    SpritePartTexture parts[2]; /* the texture parts the child's sprite draws (its source points here) */
    ActorRecord *caster; /* rectangle: the caster */
    ActorRecord *target; /* rectangle: the caster's target */
    PulsingOrbSpell *spell; /* rectangle: the orb spell; its flash_done is set when the rectangle ends */
    struct OrbChildEffect *reserved_44;
    struct OrbChildEffect *ramp; /* rectangle: the ramp child's body, handed to the clipped draw */
    u8 reserved_4c[4];
    u8 row_amplitudes[60]; /* ramp: cleared by the creator; the first row_count values rise by 2 per update */
    s16 wave_phase; /* ramp: phase of the first row's sideways wave; the updater adds 200 per update */
    s16 row_phase_step; /* ramp: 200 from the creator; not read by these updaters */
} OrbChildEffect;

/* OrbChildEffect.frame selects a cell in two rows of four animation frames. */
enum OrbCell {
    ORB_CELL_TOP_LEFT = 0, /* From the top left cell, move right */
    ORB_CELL_TOP_INNER_LEFT = 1, /* From the top inner left cell, move right */
    ORB_CELL_TOP_INNER_RIGHT = 2, /* From the top inner right cell, move right */
    ORB_CELL_TOP_RIGHT = 3, /* From the top right cell, move to the lower left */
    ORB_CELL_LOWER_LEFT = 4, /* From the lower left cell, move right */
    ORB_CELL_LOWER_INNER_LEFT = 5, /* From the lower inner left cell, move right */
    ORB_CELL_LOWER_INNER_RIGHT = 6, /* From the lower inner right cell, move right */
    ORB_CELL_LOWER_RIGHT = 7, /* From the lower right cell, wrap to the top left */
};

/* Body of the two wave spells. Each looks for an actor up to eight tiles ahead of the player and else takes the
 * last free tile: Snow Wave draws a line there, Heat Wave sends emitters with circling sprites. A hit tints the
 * actor. */
typedef struct PlacedEffectSpellBody {
    SpellEffectHeader spell;
    u8 pad0C[2];
    u16 angle; /* facing of the player, for the hit */
    u16 counter; /* updates since the first phase; not read */
    u8 pad12[2];
    ActorRecord *target; /* the actor found, or null */
    s16 timer; /* ticks left in the phase */
    s16 child_updates; /* updates of lines, emitters and sprites since the spell last cleared it; 0: none is left */
} PlacedEffectSpellBody;

void update_snow_wave_spell(PlacedEffectSpellBody *spell, ObjectPosition *position, SpriteFrameState *sprite);

/* Body of the spell that lifts and shades a seven-by-seven tile area: it creates the brightening effect at the
 * caster, waits, plays a sound and retires when the effect and the tile animation have ended. */
typedef struct SevenBySevenTileSpellBody {
    SpellEffectHeader spell;
    struct BrighteningFadeBody *brightening_effect;
    u8 pad_10[0xC];
    s16 delay;
} SevenBySevenTileSpellBody;

/* Body of the screen transition spell: it uploads the transition image, waits for its ellipse child to reach its
 * second phase, then fades the screen tint back and retires. */
typedef struct ScreenTransitionSpellBody {
    SpellEffectHeader spell;
    struct ScreenTransitionEffectBody *child;
    u8 pad_10[0xA];
    s16 tint_restore_ticks;
    s16 audio_cue_countdown;
    u8 pad_1E[2];
    s16 tint_dimming;
    s16 tint_dim_ticks;
} ScreenTransitionSpellBody;

/* SpellEffectHeader.phase of the shots that can miss. */
enum BlockableSpellPhase {
    BLOCKABLE_SPELL_BEGIN = 0, /* begin */
    BLOCKABLE_SPELL_AIM = 1, /* aim at the target */
    BLOCKABLE_SPELL_TRAVEL = 2, /* travel */
    BLOCKABLE_SPELL_IMPACT = 3, /* impact */
    BLOCKABLE_SPELL_APPLY = 4, /* apply the status */
    BLOCKABLE_SPELL_MISS = 0x10, /* the way was blocked or the range used up */
    BLOCKABLE_SPELL_END = 0x11, /* remove */
};

/* SpellEffectHeader.phase of the pulsing shots. */
enum PulsingSpellPhase {
    PULSING_SPELL_BEGIN = 0, /* begin */
    PULSING_SPELL_AIM = 1, /* aim */
    PULSING_SPELL_TRAVEL = 2, /* travel */
    PULSING_SPELL_IMPACT_DELAY = 3, /* count four frames at the target, in one routine then create the effect of the impact */
    PULSING_SPELL_APPLY = 4, /* apply the status */
    LEDOWN_PHASE_SPIN = 4, /* LeDown spins and dims its sprite before it waits for the burst */
    PULSING_SPELL_WAIT_BURST = 5, /* wait until the burst of the bolt (burst_done) or the rectangle of the orb (flash_done) is over */
    PULSING_SPELL_DELAY = 6, /* wait 11 ticks */
    PULSING_SPELL_END = 8, /* remove */
};

/* Scratch of a spell that is launched at an actor or, without a target, at the last tile that it can reach along
 * the facing of the caster. */
typedef struct ReachableTileWork {
    ObjectPosition destination; /* end of the flight when there is no target */
    SVECTOR offset; /* where the sprite starts, then the distances to the target that give the flight time */
} ReachableTileWork;

/* Body of the healing spells that fly to the selected actor, or straight ahead when there is none. They heal only
 * an actor that they reach, and wait at the end until no child sprite is updated any more. */
typedef struct FacingTravelSpell {
    SpellEffectHeader spell;
    u8 pad_0C[2];
    s16 direction; /* facing of the caster, for the search of the last free tile */
    s16 timer; /* ticks since the phase began */
    s16 duration; /* ticks of the flight, also given to the child sprites */
    s16 child_updates; /* updates of child sprites since the spell last cleared it; 0: none is left */
    u8 pad_16[2];
    ActorRecord *target; /* the selected actor, or null */
} FacingTravelSpell;

void update_deforth_spell(FacingTravelSpell *spell, ObjectPosition *position, SpriteFrameState *sprite);

/* Body of the blade spells: an arc starts at the caster and waits for the release bit in the context of the spell,
 * then the target flashes (Thunder Blade) or darkens (Burning Blade) and gets its color back. */
typedef struct TargetTintWork {
    SpellEffectHeader spell;
    u8 pad_0C[8];
    u16 facing; /* facing of the player at the release; only Burning Blade uses it */
    u16 elapsed; /* updates of the spell; not read */
    s16 timer; /* ticks left in the phase */
} TargetTintWork;

/* Spells without a target use these limits to choose a reachable endpoint ahead of the caster. */
enum SpellAstrayLimit {
    SPELL_ASTRAY_TILE_LIMIT = 8, /* Tiles that a spell without a target flies */
    /* Allow this much rise above the caster as smaller height coordinates mean higher ground */
    SPELL_ASTRAY_MAX_RISE = 63,
};

/* The shrinking field of pulsing spell bodies selects the scale change for this half cycle. */
enum PulseDirection {
    PULSE_EXPAND = 0, /* Increase both scales during the growing half of the pulse */
    PULSE_SHRINK = 1, /* Toggle this bit each half period. While set, both sprite scales decrease */
};

/* The flags byte of a pulsing projectile records registration of its sprite. */
#define PULSING_SPRITE_REGISTERED 4 /* Set after registering the sprite to prevent a second registration */

/* Summoned walls use the same limits for creature.hp and creature.max_hp. */
enum SpellWallHpLimit {
    SPELL_WALL_HP_MAX = 255, /* Store at most this many hit points in either field */
    SPELL_WALL_HP_OVERFLOW = 256, /* Clamp a computed total at or above this threshold to the maximum */
};

#endif
