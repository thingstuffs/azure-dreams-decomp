#ifndef TOWN_MINIGAME_OBJECT_H
#define TOWN_MINIGAME_OBJECT_H
#include "shared/sprite_part_command.h"
/* Prototypes of the functions defined in src/town/minigame/object/. */

#include "common.h"
#include "town/map/variant_data.h"
#include "town/scene/collision.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collection.h"

struct SceneTileObject;
struct GymScoreObject;
struct GymState;

/* A gym mesh node stores its owning minigame in the first body word. */
typedef struct GymMeshWork {
    struct GymState *parent;
} GymMeshWork;

struct IndicatorChild;

/* Body of the mole minigame's controller node: initialize_mole_minigame allocates it and installs
 * update_spawn_controller, which spawns the moles; each mole (MoleActorBody.controller) counts its
 * hits and emergences here, and the counter and fade elements read its flags. */
typedef struct MoleGameController {
    /* 0x00 */ s16 state;
    /* 0x02 */ s16 timer;
    /* 0x04 */ u16 phase; /* hole of the next mole (0-3) */
    /* 0x06 */ s16 score; /* moles hit; compared with and stored as the best score */
    /* 0x08 */ s16 rate; /* moles that emerged; shortens the spawn interval */
    /* 0x0A */ s16 countdown; /* moles left to spawn */
    /* 0x0C */ u16 flags;
} MoleGameController;

/* Body of a mole node: update_spawn_controller allocates it, stores its hole and the controller and
 * installs update_actor_movement_animation_collision, which runs it through its phases. Only the members
 * the two routines use are named; the node is a scene list node (init_scene_node_mode_1). */
typedef struct MoleActorBody {
    SceneCollider scene;
    u8 pad_18[0x30];
    const u8 *interaction_script; /* set when the mole reaches the surface and becomes hittable */
    u8 pad4C[0x68 - 0x4C];
    s16 phase; /* the switch in update_actor_movement_animation_collision: 0 starts the rise, 8 retires the node */
    u8 pad6A[0x98 - 0x6A];
    TownSpawnEntry *spawn_entry; /* its active byte is cleared on retirement when set (the same slot as TownObjectRecord.spawn_entry) */
    u8 pad9C[0xA0 - 0x9C];
    s16 hole; /* hole index 0-3 (the controller's phase at spawn): bit 0 selects the horizontal frames */
    s16 ticks; /* counts down each update; a phase ends when it reaches zero */
    u16 flags; /* bit 1: surfaced (interaction_script stored) */
    s16 duration; /* the phase length the rise chose, reused by later phases */
    u8 padA8[0xAC - 0xA8];
    MoleGameController *controller;
} MoleActorBody;

/* Body for the minigame target routine's phase, countdown and interaction script. */
typedef struct ObjectStatePositionObject {
    /* 0x00 */ SceneCollider scene;
    /* 0x18 */ u8 pad_18[0x30];
    /* 0x48 */ const u8 *interaction_script;
    /* 0x4C */ u8 pad_4C[0x1C];
    /* 0x68 */ s16 phase;
    /* 0x6A */ u8 pad_6A[2];
    /* 0x6C */ s16 countdown;
} ObjectStatePositionObject;

struct TownEffect;

/* Body of a casino payout digit node: initialize_casino_minigame allocates three, stores each in
 * the display root (TownEffect.digit_nodes) and installs update_minigame_transition. */
typedef struct MinigameTransitionObject {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ struct TownEffect *owner; /* the display root */
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 index; /* selects the digit's mesh and screen column */
} MinigameTransitionObject;

/* Body for the minigame text value and its initialized display fields. */
typedef struct MinigameTextValueObject {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ char *text;
    /* 0x08 */ u8 pad_08[8];
    /* 0x10 */ s32 color;
    /* 0x14 */ s16 x;
    /* 0x16 */ s16 y;
    /* 0x18 */ s16 scale_y;
    /* 0x1A */ s16 scale_x;
} MinigameTextValueObject;

/* Body of the object advanced through bounded horizontal and vertical phases. */
typedef struct BoundedMovementObject {
    /* PAD: Bytes 0x00-0x67, 0x6A-0x9F keep the body layout. Nothing uses them after the node is cleared. */
    /* 0x00 */ u8 pad_00[0x68];
    /* 0x68 */ s16 movement_state;
    /* 0x6A */ u8 pad_6A[0x36];
    /* 0xA0 */ void *linked_object;
} BoundedMovementObject;

/* Body for timed text displays with overlapping coordinate and timer views. */
typedef struct SpawnDisplayObject {
    /* 0x00 */ u8 pad_00[2];
    /* 0x02 */ s16 timer;
    /* 0x04 */ void *unk_04;
    /* 0x08 */ s32 tile_color;
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ s16 unk_0E;
    /* 0x10 */ union {
        struct { s32 v; } at00;
        struct { s16 v; } at00u;
        struct { u8 pad[2]; s16 v; } at02;
    } unk_10;
    /* 0x14 */ s16 text_x;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ u8 pad_18[2];
    /* 0x1A */ s16 text_clut;
    /* 0x1C */ s16 unk_1C;
    /* 0x1E */ s16 unk_1E;
} SpawnDisplayObject;

/* Both score rows and the finish banner are retired when the gym controller
 * returns to state zero. Only the score rows use the value pointer. */
typedef struct GymSpriteObject {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ char *text;
    /* 0x08 */ s16 *value;
    /* 0x0C */ struct GymState *controller;
    /* 0x10 */ s32 color;
    /* 0x14 */ s16 x;
    /* 0x16 */ s16 y;
    /* 0x18 */ s16 blend_mode;
    /* 0x1A */ s16 clut;
    /* 0x1C */ u8 pad_1C[0x34];
    /* 0x50 */ s16 field_50;
    /* 0x52 */ s16 field_52;
    /* 0x54 */ s16 field_54;
} GymSpriteObject;

/* advance_object_bounded_movement_phases.c */
void advance_object_bounded_movement_phases(BoundedMovementObject *object, ObjectPosition *position);

/* advance_object_spawning_displays_high.c */
void update_spawn_controller(MoleGameController *controller);

/* apply_minigame_object_tint.c */
void apply_minigame_object_tint(struct IndicatorChild *indicator, ObjectPosition *position, SpriteFrameState *render_state);

/* create_gym_mesh_object.c */
void create_gym_mesh_object(ObjectPosition *position, s32 mesh_index, void *update, struct GymState *parent);

/* The 48-byte block create_text_sprite_object copies into a new text sprite object: its two update
 * callers (the snowball scoreboard and the collection cutscene's round score) fill one on the stack. */
typedef struct TownTextSpriteInit {
    s16 state;
    s16 delay;
    void *text;
    s16 *value_source;
    void *owner;
    u32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
    s16 flags;
    s16 unk_1E;
    u8 pad_20[0x10];
} TownTextSpriteInit;

/* create_scene_object_with_byte_payload.c */
void create_text_sprite_object(TownCollectionTextUpdate update_callback, TownTextSpriteInit *init_data);

/* create_menu_line_object.c */
void create_menu_line_object(TownCollectionPanelUpdate update, const struct SceneTileObject *template_tile);

/* refresh_mogura_counter_text.c */
void refresh_mogura_counter_text(TownTextSpriteInit *counter_text);

/* fade_linked_object_color.c */
void fade_linked_object_color(struct SceneTileObject *fade);

/* retire_node_when_value_clears.c */
void retire_node_when_value_clears(GymSpriteObject *sprite_object);

/* update_gym_score_object.c */
void update_gym_score_object(struct GymScoreObject *obj, ObjectPosition *motion);

/* update_object_movement_proximity_reactions.c */
struct TakoProjectileBody;
void update_object_movement_proximity_reactions(struct TakoProjectileBody *projectile, struct ObjectPosition *position, struct SpriteFrameState *sprite);

extern SpritePartCommand proximity_reaction_negative_y_sprite_source[];
extern SpritePartCommand proximity_reaction_positive_y_sprite_source[];
extern u8 spawn_controller_actor_frames[];

void minigame_display_callback_a(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 spawn_survival_label[];
void update_actor_movement_animation_collision(MoleActorBody *, ObjectPosition *, SpriteFrameState *);
struct TakoHitSparkBody;
void drift_and_shrink_reaction_effect(struct TakoHitSparkBody *effect, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

#endif
