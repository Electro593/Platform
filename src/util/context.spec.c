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

static thread_local context * nonnull G_InitialContext;
static thread_local context			  G_ContextBase;

static void
BeforeEach()
{
	if (!G_InitialContext) G_InitialContext = AssertNonnull(G_Context);
	PushContext(&G_ContextBase);
}

static void
AfterEach()
{ G_Context = G_InitialContext; }

#undef BEFORE_EACH
#define BEFORE_EACH BeforeEach
#undef AFTER_EACH
#define AFTER_EACH AfterEach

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

TEST(TMP, SetsAllocatorToTemp)
{
	const context *C0 = GetContext();
	TMP Assert(GetContext()->Allocator.Proc == C0->TempAllocator.Proc);
	TMP { Assert(GetContext()->Allocator.Data == C0->TempAllocator.Data); }
	Assert(C0->Allocator.Proc != C0->TempAllocator.Proc);
}

TEST(NOTMP, SetsTempToAllocator)
{
	const context *C0 = GetContext();
	NOTMP
	Assert(C0->Allocator.Proc == GetContext()->TempAllocator.Proc);
	NOTMP { Assert(C0->Allocator.Data == GetContext()->TempAllocator.Data); }
	Assert(C0->Allocator.Proc != C0->TempAllocator.Proc);
}

TEST(GetContextExtension, GetsTheValueInTheSlot)
{
	G_Context->Extensions[1] = (void *) 0x1234;
	Assert(GetContextExtension(1) == (void *) 0x1234);
}

TEST(SetContextExtension, ReplacesTheValueInTheSlot)
{
	G_Context->Extensions[1] = (void *) 0x1234;

	auto Prev = SetContextExtension(1, (void *) 0x2345);
	Assert(Prev == (void *) 0x1234);
	Assert(GetContextExtension(1) == (void *) 0x2345);
}
