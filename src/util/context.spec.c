/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <test.h>
#include <util/context.h>

constructor void InitContext(context * nullable Template);

TEST(InitContext, InitializeThreadContext)
{
	context *Ctx = GetContext();
	Assert(!Ctx->Parent);
	Assert(Ctx->Allocator.Data);
}

TEST(GetContext, IsIdempotent)
{
	InitContext(nullptr);
	context *Ctx = GetContext();
	Assert(GetContext() == Ctx);
}

TEST(GetContext, ReturnsTheCurrentContext)
{
	InitContext(nullptr);
	context Ctx;
	PushContext(&Ctx);
	Assert(GetContext() == &Ctx);
}

TEST(PushContext, CopiesExceptParent)
{
	InitContext(nullptr);
	context *C0, C1;
	C0 = GetContext();
	PushContext(&C1);
	context P = *C0;
	P.Parent  = C1.Parent;
	Assert(!MemCmp(&P, &C1, sizeof(C1)));
}

TEST(PushContext, HandlesNesting)
{
	InitContext(nullptr);
	context *C0, C1, C2, C3;
	C0 = GetContext();
	PushContext(&C1);
	PushContext(&C2);
	PushContext(&C3);
	Assert(C3.Parent == &C2);
	Assert(C2.Parent == &C1);
	Assert(C1.Parent == C0);
}

TEST(PopContext, PopsToParent)
{
	InitContext(nullptr);
	context *C0, C1;
	C0 = GetContext();
	PushContext(&C1);
	PopContext(&C1);
	Assert(GetContext() == C0);
}

TEST(PopContext, HandlesNesting)
{
	InitContext(nullptr);
	context *C0, C1, C2, C3;
	C0 = GetContext();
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
	InitContext(nullptr);
	context *C0, C1, C2, C3, C4;
	C0 = GetContext();
	PushContext(&C1);
	PushContext(&C2);
	PushContext(&C3);
	PopContext(&C2);
	Assert(GetContext() == &C1);
	PushContext(&C4);
	Assert(C4.Parent == &C1);
	PopContext(C0);
	Assert(GetContext() == C0);
}

TEST(CTX, PushesAndPops)
{
	InitContext(nullptr);
	context *C0;
	C0 = GetContext();
	CTX (Ctx) {
		Assert(GetContext() == &Ctx);
		Assert(Ctx.Parent == C0);
	}
	Assert(GetContext() == C0);
}

TEST(CTX, AllowsConfiguration)
{
	InitContext(nullptr);
	context *C0;
	C0 = GetContext();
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
	InitContext(nullptr);
	context *C0;
	C0 = GetContext();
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
	InitContext(nullptr);
	context *C0;
	C0 = GetContext();
	TEMP Assert(GetContext()->Allocator.Proc == C0->TempAllocator.Proc);
	TEMP { Assert(GetContext()->Allocator.Data == C0->TempAllocator.Data); }
	Assert(C0->Allocator.Proc != C0->TempAllocator.Proc);
}

TEST(TEMP, ReturnsValues)
{
	InitContext(nullptr);
	context *C0;
	C0 = GetContext();
	void *Data;
	TEMP  Data = C0->Allocator.Data;
	Assert(Data == C0->TempAllocator.Data);
}

TEST(NOTEMP, SetsTempToAllocator)
{
	InitContext(nullptr);
	context *C0;
	C0 = GetContext();
	NOTEMP Assert(C0->Allocator.Proc == GetContext()->TempAllocator.Proc);
	NOTEMP { Assert(C0->Allocator.Data == GetContext()->TempAllocator.Data); }
	Assert(C0->Allocator.Proc != C0->TempAllocator.Proc);
}
