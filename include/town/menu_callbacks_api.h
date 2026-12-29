#ifndef TOWN_MENU_CALLBACKS_API_H
#define TOWN_MENU_CALLBACKS_API_H
#include "common.h"
#include "town/menu/fading_triangle_effect.h"

/* Draw a flickering triangle using the spawner's view settings until its lifetime expires. */
void draw_fading_flickering_triangle(FadingTriangleEffectBody *effect);

#endif
