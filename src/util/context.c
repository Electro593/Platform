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
#include <util/basic.h>
#include <util/context.h>

thread_local context * nullable G_Context;

pure const context * nonnull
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
