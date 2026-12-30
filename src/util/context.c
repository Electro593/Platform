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
