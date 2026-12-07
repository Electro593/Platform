/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "object.h"

#include <platform/linux/linux.h>
#include <shared.h>
#include <util/scalar.h>
#include <wayland.h>

#define MAX_REQUEST_SIZE  U16_MAX
#define MAX_REQUEST_WORDS (MAX_REQUEST_SIZE / sizeof(wl_uint))
#define MAX_REQUEST_FILES SYS_SCM_MAX_FD

typedef struct request {
	client		 *Client;
	const object *Object;
	u16			  Opcode;

	bool IsInitialized;
	bool IsDirect;
	bool IsTooLarge;

	u16 WordCount;
	u16 FileCount;

	wl_uint *Words;
	wl_file *Files;
} request;

void HandleRequest(const object *WlObject, u16 Opcode, ...);
void HandleDestroy(object *WlObject, u16 Opcode, ...);
