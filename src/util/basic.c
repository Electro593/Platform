/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/string.h>

string
LocationToString(location Location)
{
	// TODO: String builder
	string Result = Location.File;

	TMP {
		string ModuleDir = Location.Module, ModuleName = EString();
		while (!ModuleName.Length && ModuleDir.Text)
			ModuleName = String_SplitRightByCodepoint(&ModuleDir, '/');

		if (ModuleName.Length) {
			// TODO: General SplitLeft
			if (String_BeginsWith(Location.File, Location.Module)) {
				String_BumpCodepoints(
					&Result,
					String_GetCount(&Location.Module)
				);
				while (String_PeekCodepoint(&Result) == '/')
					String_NextCodepoint(&Result);
			}

			if (Result.Length) Result = FStringL("%s:%s", ModuleName, Result);
			else Result = ModuleName;
		}

		if (Location.Line) {
			if (Result.Length)
				Result = FStringL("%s:%zu", Result, Location.Line);
			else Result = FStringL("%zu", Location.Line);
		}
	}

	return FStringL("%s", Result);
}

static void
HandleNestedAssert(
	unused s32		ExitCode,
	unused location Location,
	unused string	Expression,
	unused string	Message,
	unused va_list	Args
)
{ IntrinBreakpoint(); }

void
HandleAssert(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	...
)
{
	auto Handler = GetContext()->Assert;
	if (!Handler) return;

	CTX (Ctx, Ctx.Assert = HandleNestedAssert) {
		va_list Args;
		VA_Start(Args, Message);
		Handler(ExitCode, Location, Expression, Message, Args);
		VA_End(Args);
	}
}
