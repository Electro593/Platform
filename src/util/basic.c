/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include <shared.h>
#include <util/alloc.h>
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

string
FormatAssert(location Location, string Expression, string Message, va_list Args)
{
	// TODO: String builder
	string Result;
	TMP {
		Result = FStringL("Assertion failed at %s", LocationToString(Location));
		if (Message.Text)
			Result = FStringL("%s: %s", Result, FVString(Message, Args));

		if (Expression.Text) {
			auto Carets = AllocTemp(String_GetCount(&Expression));
			MemSet(AssertNonnull(Carets.Data), '^', Carets.Size);
			Result = FStringL(
				"%s\n\n\t%s\n\t%s\n",
				Result,
				Expression,
				STRB(Carets)
			);
		}
	}

	return FStringL("%s\n", Result);
}

void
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
DispatchAssert(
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
