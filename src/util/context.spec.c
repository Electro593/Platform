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
	PopContext();
	Assert(GetContext() == C0);
}

TEST(PopContext, HandlesNesting)
{
	InitContext(nullptr);
	context *C0, C1, C2, C3;
	C0 = GetContext();
	PushContext(&C1);
	PushContext(&C2);
	PopContext();
	Assert(GetContext() == &C1);
	PushContext(&C3);
	Assert(C3.Parent == &C1);
	PopContext();
	PopContext();
	Assert(GetContext() == C0);
}
