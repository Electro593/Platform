/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <util/context.h>

static thread_local context			  G_ContextBase;
static thread_local context * nonnull G_Context;

constructor void
InitContext()
{
	G_ContextBase.Parent = nullptr;
	G_Context			 = &G_ContextBase;
}

context * nonnull
GetContext()
{ return G_Context; }

void
PushContext(context * restrict nonnull Context)
{
#if defined(_DEBUG)
	context *Parent = G_Context;
	while (Parent) {
		Assert(Parent != Context);
		Parent = Parent->Parent;
	}
#endif

	*Context		= *G_Context;
	Context->Parent = G_Context;
	G_Context		= Context;
}

void
PopContext(context * restrict nonnull Context)
{
#if defined(_DEBUG)
	context *Parent = G_Context;
	while (Parent != Context) {
		Assert(Parent);
		Parent = Parent->Parent;
	}
#endif

	G_Context = AssertNonnull(Context->Parent);
}
