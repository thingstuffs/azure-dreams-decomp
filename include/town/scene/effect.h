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
void create_map_particle_effect(struct TownObjectRecord *parent, ObjectPosition *position, SpriteFrameState *unused_sprite);

/* Callback entry points. */
struct MenuLineBody;
void old_tako_fade_tile_on_exit(struct MenuLineBody *effect);

/* Functions and data declared for other files. */
struct ObjectPosition;
void old_tako_create_trail_particle(struct ObjectPosition *source_motion);
void old_tako_create_brief_particle(struct ObjectPosition *source_motion);

extern u8 shop_display_counter_text_template[];
extern const u8 devkit_shop_panel_empty_interaction_script[];
extern u8 shop_display_panel_collision_bounds[];

extern u8 offset_seed_effect_frames[];
extern void *offset_seed_effect_frames_source_alias[];
struct RisingScorePanel;
struct TownScoreCounterBody;
void old_tako_move_particle_until_animation_ends(void *, ObjectPosition *, SpriteFrameState *);
struct TextGlyphBody;

extern MovieListNode town_scene_movie_callback_node;

struct BouncingScoreBody;
struct ObjectPosition;
void old_wheel_create_bouncing_pickup(struct BouncingScoreBody *source_data, struct ObjectPosition *source_motion);

#endif
