/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "shared.h"
#include "platform/linux/linux.h"
#include "wayland/protocol/wire.h"
#include "wayland/connection.h"
#include "wayland/object.h"

typedef struct message {
	object *Object;
	u16		Opcode;

	u32 MessageSize;
	u32 ControlSize;

	u32			*MessageData;
	sys_cmsghdr *ControlData;
} message;

// TODO: These can call the user's error handler
[[gnu::format(printf, 2, 3)]] [[noreturn]] void
ConnectionError(connection *Connection, c08 *Message, ...);
[[gnu::format(printf, 2, 3)]] void
ObjectWarning(object *Object, c08 *Message, ...);
[[gnu::format(printf, 2, 3)]] [[noreturn]] void
ObjectError(object *Object, c08 *Message, ...);
[[gnu::format(printf, 3, 4)]] [[noreturn]] void
RequestError(object *Object, u16 Opcode, c08 *Message, ...);
[[gnu::format(printf, 4, 5)]] [[noreturn]] void
RequestArgError(object *Object, u16 Opcode, u16 ArgIndex, c08 *Message, ...);

message CreateMessage(object *Object, u16 Opcode, u32 WordCount, u32 FileCount);

u32		NextWord(message *Message);
u32	   *NextSpan(message *Message, u32 Size);
wl_file NextFile(message *Message);

void WriteWord(message *Message, u32 Word);
void WriteSpan(message *Message, u32 Size, u32 *Words);
void WriteFile(message *Message, wl_file File);
