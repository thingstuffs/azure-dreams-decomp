#ifndef TOWN_MINIGAME_OBJECT_H
#define TOWN_MINIGAME_OBJECT_H
#include "town/minigame/phases.h"
#include "shared/sprite_part_command.h"
#include "engine/text/glyph_body.h"
/* Prototypes of the functions defined in src/town/minigame/object/. */

#include "common.h"
#include "town/map/variant_data.h"
#include "town/scene/collision.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collection.h"

struct MenuLineBody;
struct GymScoreObject;
struct GymState;

/* A gym mesh node stores its owning minigame in the first body word. */
typedef struct GymMeshWork {
    struct GymState *parent;
} GymMeshWork;

struct IndicatorChild;

/* Body of the mole minigame's controller node: create_mole_minigame allocates it and installs
 * update_mole_game_controller, which spawns the moles; each mole (MoleActorBody.controller) counts its
 * hits and emergences here, and the counter and fade elements read its flags. */
typedef struct MoleGameController {
    /* 0x00 */ s16 state; /* enum MoleGameState */
    /* 0x02 */ s16 timer;
    /* 0x04 */ u16 hole_index; /* hole of the last mole (0-3), moved on by one before each spawn */
    /* 0x06 */ s16 score; /* moles hit; compared with and stored as the best score */
    /* 0x08 */ s16 moles_surfaced; /* moles that emerged; shortens the spawn interval */
    /* 0x0A */ s16 spawns_left; /* moles left to spawn */
    /* 0x0C */ u16 flags; /* enum MoleGameFlag */
} MoleGameController;

/* MoleGameController.spawns_left starts with the regular round quota. */
#define MOLE_ROUND_SIZE 0x1E /* Set the number of moles to spawn before survival play can begin */

/* Body of a mole node: update_mole_game_controller allocates it, stores its hole and the controller and
 * installs update_actor_movement_animation_collision, which runs it through its phases. Only the members
 * the two routines use are named; the node is a scene list node (init_scene_script_collider). */
typedef struct MoleActorBody {
    SceneCollider scene;
    u8 pad_18[0x30];
    const u8 *interaction_script; /* set when the mole reaches the surface and becomes hittable */
    u8 pad4C[0x68 - 0x4C];
    s16 phase; /* enum MolePhase */
    u8 pad6A[0x98 - 0x6A];
    TownSpawnEntry *spawn_entry; /* its active byte is cleared on retirement when set (the same slot as TownObjectRecord.spawn_entry) */
    u8 pad9C[0xA0 - 0x9C];
    s16 hole; /* hole index 0-3 (the controller's hole_index at spawn): bit 0 selects the horizontal frames */
    s16 ticks; /* counts down each update; a phase ends when it reaches zero, and a hit sets it anew */
    u16 flags; /* MOLE_CAN_BE_HIT: set when the rising mole is high enough, cleared when it is hit or its time in MOLE_UP ends */
    s16 duration; /* the length chosen in MOLE_BEGIN, reused to time later phases */
    u8 padA8[0xAC - 0xA8];
    MoleGameController *controller;
} MoleActorBody;

/* MoleActorBody.hole chooses the side of the tunnel and the direction of its last leg. */
enum MolePath {
    MOLE_PATH_LEFT_VERTICAL = 0, /* Move toward negative X in the middle leg and finish along negative Y */
    MOLE_PATH_LEFT_HORIZONTAL = 1, /* Continue toward negative X on the last leg and on escape */
    MOLE_FIRST_RIGHT_PATH = 2, /* The first path that runs to the right */
    MOLE_PATH_RIGHT_HORIZONTAL = 3, /* Move toward positive X on both the middle and final tunnel legs */
};

/* Body of a mesh that one interaction turns and the next turns back: update_turning_mesh_and_move_player and
 * update_turning_mesh_and_swap_picture count the phases. */
typedef struct TurningMeshBody {
    /* 0x00 */ SceneCollider scene;
    /* 0x18 */ u8 pad_18[0x30];
    /* 0x48 */ const u8 *interaction_script;
    /* 0x4C */ u8 pad_4C[0x1C];
    /* 0x68 */ s16 phase;
    /* 0x6A */ u8 pad_6A[2];
    /* 0x6C */ s16 countdown;
} TurningMeshBody;

/* Values of TurningMeshBody.phase. */
enum TurningMeshPhase {
    /* Wait for the first nearby interaction, refreshing the picture in the variant that has one */
    TURNING_MESH_REFRESH_AND_WAIT = 0,
    /* Subtract 32 from the angle for 32 ticks and push the player toward the Y limit by four units per tick */
    TURNING_MESH_TURN_NEGATIVE = 1,
    TURNING_MESH_WAIT_RELEASE = 2, /* Wait for the first interaction to end before accepting a return turn */
    TURNING_MESH_WAIT_RETURN = 3, /* Wait for another nearby interaction to start turning the mesh back */
    TURNING_MESH_TURN_POSITIVE = 4, /* Turn the mesh back by 32 units per tick for 32 ticks */
    TURNING_MESH_WAIT_RESET = 5, /* Wait for the return interaction to end and wrap to the first wait */
    TURNING_MESH_PHASES = 6, /* The six phases cover two interactions, each with a wait, a turn and a release */
};

/* Body of the object advanced through bounded horizontal and vertical phases. */
typedef struct BoundedMovementObject {
    /* PAD: Bytes 0x00-0x67, 0x6A-0x9F keep the body layout. Nothing uses them after the node is cleared. */
    /* 0x00 */ u8 pad_00[0x68];
    /* 0x68 */ s16 movement_state;
    /* 0x6A */ u8 pad_6A[0x36];
    /* 0xA0 */ struct TownObjectRecord *linked_object;
} BoundedMovementObject;

/* advance_object_bounded_movement_phases.c */
void update_object_bounded_movement_phases(BoundedMovementObject *object, ObjectPosition *position);

/* update_mole_game_controller.c */
void update_mole_game_controller(MoleGameController *controller);

struct MenuLineBody;
void raise_object_flag_when_timer_expires(struct MenuLineBody *line);

/* update_slot_pay_line_indicator_sprite.c */
void update_slot_pay_line_indicator_sprite(struct IndicatorChild *indicator, ObjectPosition *position,
                                           SpriteFrameState *sprite);

/* create_gym_mesh_object.c */
void create_gym_mesh_object(ObjectPosition *position, s32 mesh_index,
                            void (*update)(GymMeshWork *, ObjectPosition *, LitMeshSprite *),
                            struct GymState *parent);

/* create_text_sprite_object.c */
void create_text_sprite_object(TownCollectionTextUpdate update_callback, TextGlyphBody *init_data);

/* create_menu_line_object.c */
void create_menu_line_object(TownCollectionPanelUpdate update, const struct MenuLineBody *template_tile);

/* refresh_mogura_counter_text.c */
void refresh_mogura_counter_text(TextGlyphBody *counter_text);

/* fade_keima_panel_when_menu_closes.c */
void fade_keima_panel_when_menu_closes(struct MenuLineBody *fade);

/* remove_gym_text_when_gym_state_clears.c */
void remove_gym_text_when_gym_state_clears(TextGlyphBody *sprite_object);

/* update_gym_score_object.c */
void update_gym_score_object(struct GymScoreObject *obj, ObjectPosition *motion);

/* update_tako_shot.c */
struct TakoProjectileBody;
void update_tako_shot(struct TakoProjectileBody *projectile, struct ObjectPosition *position,
                      struct SpriteFrameState *sprite);

extern SpritePartCommand proximity_reaction_negative_y_sprite_source[];
extern SpritePartCommand proximity_reaction_positive_y_sprite_source[];
extern u8 spawn_controller_actor_frames[];

extern u8 spawn_survival_label[];
void update_actor_movement_animation_collision(MoleActorBody *, ObjectPosition *, SpriteFrameState *);
struct TakoHitSparkBody;
void drift_and_shrink_reaction_effect(struct TakoHitSparkBody *effect, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

/* Masks on hole_index and hole select the route and its final axis. */
enum MolePathMask {
    MOLE_PATH_ENDS_ALONG_X = 1, /* Odd holes use horizontal frames and finish the tunnel along X */
    MOLE_PATH_INDEX_MASK = 3, /* One of the four holes */
};

/* The mole game uses the same panel color for both timed round notices. */
#define MOLE_NOTICE_BACKGROUND 0x00101010 /* Shade the panel behind the finish or survival message */

#endif
