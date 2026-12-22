#ifndef TOWN_SCENE_EFFECT_H
#define TOWN_SCENE_EFFECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/movie_list.h"


struct RisingScoreChild;

/* advance_effect_and_reduce_scale.c */
void advance_effect_and_reduce_scale(struct RisingScoreChild *effect, ObjectPosition *motion, SpriteFrameState *sprite);

struct TownObjectRecord;
void create_map_particle_effect(struct TownObjectRecord *parent, ObjectPosition *position, SpriteFrameState *unused_sprite);

/* Callback entry points. */
struct RisingScoreFade;
void fade_effect_color_until_done(struct RisingScoreFade *effect);

/* Functions and data declared for other files. */
struct ObjectPosition;
void spawn_offset_seed_effect(struct ObjectPosition *source_motion);
void spawn_scattered_seed_effect(struct ObjectPosition *source_motion);

extern u8 shop_display_counter_text_template[];
extern u8 shop_display_panel_resource[];
extern u8 shop_display_panel_collision_bounds[];

extern u8 offset_seed_effect_frames[];
extern void *offset_seed_effect_frames_source_alias[];
struct RisingScorePanel;
void D_8052EA14(struct RisingScorePanel *, struct ObjectPosition *, struct SpriteFrameState *);
struct TownScoreCounterBody;
void D_8052EDB8(struct TownScoreCounterBody *);
void D_8052FA64(void *, ObjectPosition *, SpriteFrameState *);
struct RisingScoreTextDisplay;
void D_8052FD0C(struct RisingScoreTextDisplay *);
struct RisingScoreTextDisplay;
void D_8052FD60(struct RisingScoreTextDisplay *);

extern MovieListNode town_scene_movie_callback_node;

struct BouncingScoreBody;
struct ObjectPosition;
void create_bouncing_score_sprite(struct BouncingScoreBody *source_data, struct ObjectPosition *source_motion);

#endif
