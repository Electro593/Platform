/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "context.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/string.h>

static context G_ContextBase;
static char G_Extensions[CONTEXT_EXTENSION_LIMIT][CONTEXT_EXTENSION_NAME_LIMIT];

thread_local context * nullable G_Context;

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

constructor static void
Init()
{
	PushContext(&G_ContextBase);
	G_Context->Assert		 = HandleDefaultAssert;
	G_Context->TempAllocator = CreateBumpAllocator(1 * 1024 * 1024, 0);
	G_Context->Allocator	 = CreateBlockAllocator(64 * 1024 * 1024, 0);
}

destructor static void
Fini()
{
	Assert(GetContext() == &G_ContextBase);
	AllocDestroy(G_Context->Allocator);
	AllocDestroy(G_Context->TempAllocator);
	PopContext(G_Context);
}

pure context * nonnull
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
RegisterContextExtension(string Key)
{
	char Empty[sizeof(G_Extensions[0])] = {};

	Require(
		Key.Length <= sizeof(G_Extensions[0]),
		"context extension key '%s' must be at most %zu bytes",
		Key,
		sizeof(G_Extensions[0])
	);

	for (usize I = 0; I < ARRAY_COUNT(G_Extensions); I++) {
		Require(
			MemCmp(G_Extensions[I], AssertNonnullConst(Key.Data), Key.Length),
			"context extension key '%s' is already registered",
			Key
		);

		if (!MemCmpT(G_Extensions[I], Empty)) {
			MemCpy(G_Extensions[I], AssertNonnullConst(Key.Data), Key.Length);
			return I;
		}
	}

	// TODO: Proper LogFatal
	Require(
		false,
		"cannot register more than %zu context extensions",
		ARRAY_COUNT(G_Extensions)
	);
	return 0;
}
