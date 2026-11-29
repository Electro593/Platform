/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "wayland/protocol/wire.h"
#include "wayland/io.h"

typedef enum wl_arg_type : u08 {
	WL_ARG_TYPE_INT,
	WL_ARG_TYPE_UINT,
	WL_ARG_TYPE_FIXED,
	WL_ARG_TYPE_FILE,
	WL_ARG_TYPE_STRING,
	WL_ARG_TYPE_ARRAY,
	WL_ARG_TYPE_NEW,
	WL_ARG_TYPE_OBJECT,
} wl_arg_type;

typedef struct wl_arg {
	wl_arg_type Type;

	b08 Nullable;
	b08 Destructor;

	union {
		wl_int		  Int;
		wl_uint		  Uint;
		wl_fixed	  Fixed;
		wl_file		  File;
		wl_string	  String;
		wl_array	  Array;
		wl_interface *Interface;
		wl_object	**New;
		wl_object	 *Object;
	};
} wl_arg;

typedef struct method {
	object *Object;
	u16		Opcode;

	wl_arg *Args;
	wl_method Method;
} method;

void SerializeRequestV(wire *Wire, object *Object, u16 Opcode, va_list Args);

method *DeserializeEvent(message Message);

message SerializeRequest(method *Method);

void DestroyMethod(method *Method);
