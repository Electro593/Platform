/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "context.h"

#include <platform.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/alloc/bump.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/os/mem.h>
#include <util/string.h>

static context					G_ContextBase;
thread_local context * nullable G_Context;

static usize G_ExtensionCount;
static char G_Extensions[CONTEXT_EXTENSION_LIMIT][CONTEXT_EXTENSION_NAME_LIMIT];

static void
HandleDefaultAssert(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	va_list	 Args
)
{
	Platform_WriteError(
		FormatAssert(Location, Expression, Message, Args),
		ExitCode
	);
}

constructor(101) static void
Init()
{
	PushContext(&G_ContextBase);
	G_Context->Assert		 = HandleDefaultAssert;
	G_Context->TempAllocator = CreateBumpAllocator(GetOsAllocator(), 0, 0);
	// TODO: Replace with a better allocator
	G_Context->Allocator	 = GetOsAllocator();
}

destructor(101) static void
Fini()
{
	Assert(GetContext() == &G_ContextBase);
	AllocDestroy(G_Context->Allocator);
	AllocDestroy(G_Context->TempAllocator);
	PopContext(G_Context);
}

context * nonnull
GetContext()
{ return AssertNonnull(G_Context); }

void
PushContext(context * restrict nonnull Context)
{
#ifdef _DEBUG
	context *Parent = G_Context;
	while (Parent) {
		Assert(Parent != Context);
		Parent = Parent->Parent;
	}
#endif

	if (G_Context) *Context = *G_Context;
	Context->Parent = G_Context;
	G_Context		= Context;
}

void
PopContext(const context * restrict nonnull Context)
{
#ifdef _DEBUG
	context *Parent = G_Context;
	while (Parent != Context) {
		Assert(Parent);
		Assert(Parent->Parent != Parent);
		Parent = Parent->Parent;
	}
#endif

	G_Context = Context->Parent;
}

usize
RegisterContextExtension(string Name)
{
	if (!Name.Length && G_ExtensionCount < CONTEXT_EXTENSION_LIMIT)
		return G_ExtensionCount++;

	char Empty[CONTEXT_EXTENSION_NAME_LIMIT] = {};
	char Key[CONTEXT_EXTENSION_NAME_LIMIT]	 = {};

	Assert(
		Name.Length <= sizeof(G_Extensions[0]),
		"context extension key '%s' must be at most %zu bytes",
		Name,
		sizeof(G_Extensions[0])
	);

	MemCpy(Key, AssertNonnullConst(Name.Data), MIN(Name.Length, sizeof(Key)));

	for (usize I = 0; I < G_ExtensionCount; I++)
		if (!MemCmp(G_Extensions[I], Key, sizeof(Key))) return I;

	for (usize I = G_ExtensionCount; I < CONTEXT_EXTENSION_LIMIT; I++) {
		if (!MemCmp(G_Extensions[I], Empty, sizeof(Empty))) {
			MemCpy(G_Extensions[I], Key, sizeof(Key));
			G_ExtensionCount++;
			return I;
		}
	}

	Panic(
		"cannot register more than %zu context extensions",
		CONTEXT_EXTENSION_LIMIT
	);
}
