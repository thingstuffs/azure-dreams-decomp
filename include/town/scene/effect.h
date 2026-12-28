#ifndef TOWN_SCENE_EFFECT_H
#define TOWN_SCENE_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/movie_list.h"


struct RisingScoreChild;

/* old_tako_drift_and_shrink_effect.c */
void old_tako_drift_and_shrink_effect(struct RisingScoreChild *effect, ObjectPosition *motion, SpriteFrameState *sprite);

struct TownObjectRecord;
void create_spinning_mesh_and_sprite_group(struct TownObjectRecord *parent, ObjectPosition *position, SpriteFrameState *unused_sprite);

/* Callback entry points. */
struct MenuLineBody;
void old_tako_fade_tile_on_exit(struct MenuLineBody *effect);

/* Functions and data declared for other files. */
struct ObjectPosition;
void old_tako_create_trail_particle(struct ObjectPosition *source_motion);
void old_tako_create_brief_particle(struct ObjectPosition *source_motion);

extern u8 old_tako_counter_text_template[];
extern const u8 old_tako_empty_interaction_script[];
extern u8 old_tako_target_bounds[];

extern u8 offset_seed_effect_frames[];
extern void *offset_seed_effect_frames_source_alias[];
struct RisingScorePanel;
struct TownScoreCounterBody;
void old_tako_move_particle_until_animation_ends(void *, ObjectPosition *, SpriteFrameState *);
struct TextGlyphBody;

extern MovieListNode reload_town_files_and_reserve_character_3_callback;

struct BettingCoin;
struct ObjectPosition;
void old_wheel_create_bouncing_pickup(struct BettingCoin *source_data, struct ObjectPosition *source_motion);

#endif
