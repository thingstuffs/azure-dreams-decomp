#ifndef TOWN_MENU_STATE_H
#define TOWN_MENU_STATE_H
#include "town/menu/object.h"
/* Prototypes of the functions defined in src/town/menu/state/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/item_menu.h"

struct SpriteFrameState;
struct CatalogDisplay;
struct LitMeshSprite;
void turn_door_mesh_by_negated_heading(DoorDisplayBody *door, ObjectPosition *unused_position,
                                       struct LitMeshSprite *mesh);
struct TownObject;

/* initialize_item_menu_state.c */
void init_item_menu_state(ItemMenuObject *object, ObjectNodeHeader *owner);

struct DoorTransitionEffect;

/* The door quad constructor stores its effect and a child index in the body of
 * each flag-0x136 node. Its first update selects the orbit and color table rows. */
typedef struct DoorProjectionChild {
    void (*update)(struct DoorProjectionChild *, struct ObjectPosition *, struct SpriteFrameState *);
    u8 pad_04[12];
    struct DoorTransitionEffect *parent;
    u8 pad_14[12];
    s16 index;
    s16 use_second_matrix;
    s32 x, y, z;
    u8 pad_30[12];
    u32 color_flags; /* Low three bytes select full intensity for red, green and blue. */
} DoorProjectionChild;

void init_door_projection_sprite(DoorProjectionChild *object, ObjectPosition *unused_position,
                                 struct SpriteFrameState *sprite);

/* Catalog setup and per-child angle, color and matrix tables for the door effect. */
struct CatalogDisplay;
void init_catalog_state(struct CatalogDisplay *display);

extern s16 door_projection_initial_angles[];
extern s32 door_projection_color_flags[];
extern u16 door_projection_matrix_indices[];

#endif
