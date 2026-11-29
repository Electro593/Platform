/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "util/intrin.h"
#include "wayland/protocol/wire.h"
#include "io.h"

wayland_method FillMethodV(wayland_object *Object, u16 Opcode, va_list Args);

wayland_message SerializeMethod(wayland_method Method);

wayland_method DeserializeMethod(wayland_message Message);
