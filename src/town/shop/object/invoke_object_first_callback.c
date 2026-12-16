#include "common.h"
#include "town/shop/object.h"
/* Call the object's first virtual method. */
void invoke_object_first_callback(ShopFirstCallbackObject *obj)
{
    obj->first_callback(obj);
}
