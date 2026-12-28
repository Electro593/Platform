/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "context.h"

#include <shared.h>
#include <test.h>
#include <util/alloc.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>

static context G_ContextBase;

constructor static void
Init()
{
	G_ContextBase.TempAllocator = CreateBumpAllocator(0xFFFF, 0);
	G_ContextBase.Allocator		= CreateBlockAllocator(0xFFFF, 0);
}

destructor static void
Fini()
{
	AllocDestroy(G_ContextBase.TempAllocator);
	AllocDestroy(G_ContextBase.Allocator);
}

static void
ResetContext()
{
	G_Context = nullptr;
	PushContext(&G_ContextBase);
}

#undef BEFORE_EACH
#define BEFORE_EACH ResetContext

TEST(GetContext, IsIdempotent)
{
	Assert(GetContext() == GetContext());
	Assert(GetContext() == GetContext());
}

TEST(GetContext, ReturnsTheCurrentContext)
{
	context C0;
	PushContext(&C0);
	Assert(GetContext() == &C0);
}

TEST(PushContext, CopiesExceptParent)
{
	context		   C1;
	const context *C0 = GetContext();
	PushContext(&C1);
	context P = *C0;
	P.Parent  = C1.Parent;
	Assert(!MemCmp(&P, &C1, sizeof(C1)));
}

TEST(PushContext, HandlesNesting)
{
	context		   C1, C2, C3;
	const context *C0 = GetContext();
	PushContext(&C1);
	PushContext(&C2);
	PushContext(&C3);
	Assert(C3.Parent == &C2);
	Assert(C2.Parent == &C1);
	Assert(C1.Parent == C0);
}

TEST(PopContext, PopsToParent)
{
	context		   C1;
	const context *C0 = GetContext();
	PushContext(&C1);
	PopContext(&C1);
	Assert(GetContext() == C0);
}

TEST(PopContext, HandlesNesting)
{
	context		   C1, C2, C3;
	const context *C0 = GetContext();
	PushContext(&C1);
	PushContext(&C2);
	PopContext(&C2);
	Assert(GetContext() == &C1);
	PushContext(&C3);
	Assert(C3.Parent == &C1);
	PopContext(&C3);
	PopContext(&C1);
	Assert(GetContext() == C0);
}

TEST(PopContext, PopsMultiple)
{
	context		   C1, C2, C3, C4;
	const context *C0 = GetContext();
	PushContext(&C1);
	PushContext(&C2);
	PushContext(&C3);
	PopContext(&C2);
	Assert(GetContext() == &C1);
	PushContext(&C4);
	Assert(C4.Parent == &C1);
	PopContext(&C1);
	Assert(GetContext() == C0);
}

TEST(CTX, PushesAndPops)
{
	const context *C0 = GetContext();
	CTX (Ctx) {
		Assert(GetContext() == &Ctx);
		Assert(Ctx.Parent == C0);
	}
	Assert(GetContext() == C0);
}

TEST(CTX, AllowsConfiguration)
{
	const context *C0 = GetContext();
	CTX (
		Ctx,
		Ctx.Allocator		   = Ctx.TempAllocator,
		Ctx.TempAllocator.Proc = nullptr
	)
	{
		Assert(Ctx.Allocator.Data == Ctx.TempAllocator.Data);
		Assert(!Ctx.TempAllocator.Proc);
	}
	Assert(GetContext() == C0);
}

TEST(CTX, AllowsBreakAndNesting)
{
	const context *C0 = GetContext();
	CTX (C1) {
		CTX (C2) {
			Assert(C2.Parent == &C1);
			Assert(C1.Parent == C0);
			break;
		}
		Assert(C1.Parent == C0);
		continue;
	}
	Assert(GetContext() == C0);
}

TEST(TEMP, SetsAllocatorToTemp)
{
	const context *C0 = GetContext();
	TEMP Assert(GetContext()->Allocator.Proc == C0->TempAllocator.Proc);
	TEMP { Assert(GetContext()->Allocator.Data == C0->TempAllocator.Data); }
	Assert(C0->Allocator.Proc != C0->TempAllocator.Proc);
}

TEST(NOTEMP, SetsTempToAllocator)
{
	const context *C0 = GetContext();
	NOTEMP Assert(C0->Allocator.Proc == GetContext()->TempAllocator.Proc);
	NOTEMP { Assert(C0->Allocator.Data == GetContext()->TempAllocator.Data); }
	Assert(C0->Allocator.Proc != C0->TempAllocator.Proc);
}
