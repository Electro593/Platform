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

	string ModuleDir = Location.Module, ModuleName = EString();
	while (!ModuleName.Length && ModuleDir.Text)
		ModuleName = String_SplitRightByCodepoint(&ModuleDir, '/');

	if (ModuleName.Length) {
		// TODO: General SplitLeft
		Assert(Location.File.Encoding == Location.Module.Encoding);
		if (String_BeginsWith(Location.File, Location.Module)) {
			String_BumpBytes(&Result, Location.Module.Length);
			while (String_PeekCodepoint(&Result) == '/')
				String_NextCodepoint(&Result);
		}

		TEMP Result = FStringL("%s:%s", ModuleName, Result);
	}

	if (Location.Line) TEMP Result = FStringL("%s:%zu", Result, Location.Line);
	if (Result.Length) return FStringL("%s", Result);
	return FStringL("<null location>");
}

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

	va_list Args;
	VA_Start(Args, Message);
	Handler(ExitCode, Location, Expression, Message, Args);
	VA_End(Args);
}
