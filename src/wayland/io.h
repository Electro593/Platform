/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "connection.h"
#include "object.h"
#include "protocol/wire.h"

#include <platform/linux/linux.h>
#include <shared.h>

typedef struct message {
	object *Object;
	u16		Opcode;

	u32 MessageSize;
	u32 ControlSize;

	u32			*MessageData;
	sys_cmsghdr *ControlData;
} message;

// TODO: These can call the user's error handler
[[gnu::format(printf, 2, 3)]] void
ConnectionError(connection *Connection, const char *Message, ...);
[[gnu::format(printf, 2, 3)]] void
ObjectWarning(object *Object, const char *Message, ...);
[[gnu::format(printf, 2, 3)]] void
ObjectError(object *Object, const char *Message, ...);
[[gnu::format(printf, 3, 4)]] void
RequestError(object *Object, u16 Opcode, const char *Message, ...);
[[gnu::format(printf, 4, 5)]] void RequestArgError(
	object	   *Object,
	u16			Opcode,
	u16			ArgIndex,
	const char *Message,
	...
);

message CreateMessage(object *Object, u16 Opcode, u32 WordCount, u32 FileCount);

u32		NextWord(message *Message);
u32	   *NextSpan(message *Message, u32 Size);
wl_file NextFile(message *Message);

void WriteWord(message *Message, u32 Word);
void WriteSpan(message *Message, u32 Size, u32 *Words);
void WriteFile(message *Message, wl_file File);
