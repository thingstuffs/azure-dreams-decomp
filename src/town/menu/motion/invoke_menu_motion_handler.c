#include "town/menu/motion.h"
/* Call the update routine that the body starts with. */
void invoke_menu_motion_handler(MenuMotionBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite)
{
    body->update(body, position, sprite);
}
