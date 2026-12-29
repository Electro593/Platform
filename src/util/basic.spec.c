/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <test.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/string.h>

TEST(LocationToString, HandlesCurrentLocation)
{
	string Result = LocationToString(CurrentLocation());
	Assert(!String_Cmp(Result, STR("util:basic.spec.c:19")));
}

TEST(LocationToString, FormatsLocationAsString)
{
	location Location =
		{STR("/foo/bar/module"), STR("/foo/bar/module/fizz/file.c"), 123};
	string Result = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("module:fizz/file.c:123")));
}

TEST(LocationToString, HandlesNoLine)
{
	location Location =
		{STR("/foo/bar/module"), STR("/foo/bar/module/file.c"), 0};
	string Result = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("module:file.c")));
}

TEST(LocationToString, HandlesNoFile)
{
	location Location = {STR("/foo/bar/module"), nullstr, 123};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("module:123")));
}

TEST(LocationToString, HandlesNoFileAndNoLine)
{
	location Location = {STR("/foo/bar/module"), nullstr, 0};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("module")));
}

TEST(LocationToString, HandlesNoModule)
{
	location Location = {nullstr, STR("/foo/bar/module/file.c"), 123};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("/foo/bar/module/file.c:123")));
}

TEST(LocationToString, HandlesNoModuleAndNoLine)
{
	location Location = {nullstr, STR("/foo/bar/module/file.c"), 0};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("/foo/bar/module/file.c")));
}

TEST(LocationToString, HandlesNoModuleAndNoFile)
{
	location Location = {nullstr, nullstr, 123};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("123")));
}

TEST(LocationToString, HandlesNoModuleAndNoFileAndNoLine)
{
	location Location = {nullstr, nullstr, 0};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("")));
}

TEST(LocationToString, HandlesExternalFile)
{
	location Location =
		{STR("/foo/bar/module"), STR("/foo/bar/buzz/file.c"), 123};
	string Result = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("module:/foo/bar/buzz/file.c:123")));
}

TEST(LocationToString, HandlesTrailingSlashes)
{
	location Location = {STR("/foo/bar/module///"), STR("buzz/file.c"), 123};
	string	 Result	  = LocationToString(Location);
	Assert(!String_Cmp(Result, STR("module:buzz/file.c:123")));
}

TEST(DispatchAssert, HandlesNoAssert)
{
	CTX (Ctx, Ctx.Assert = nullptr)
		DispatchAssert(0, CurrentLocation(), nullstr, nullstr);
}

// TODO: Improve this by redefining Assert to not create a breakpoint
static void
MockAssert(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	va_list	 Args
)
{
	CTX (Ctx, Ctx.Assert = Ctx.Parent->Parent->Assert) {
		Assert(!ExitCode);
		Assert(String_BeginsWith(
			LocationToString(Location),
			STR("util:basic.spec.c:")
		));
		Assert(!String_Cmp(Expression, STR("0 != 1 - 1")));
		Assert(!String_Cmp(FVString(Message, Args), STR("Test assert: 1 2")));
	}
}

TEST(DispatchAssert, CallsAssertWithArgs)
{
	CTX (Ctx, Ctx.Assert = MockAssert)
		DispatchAssert(
			0,
			CurrentLocation(),
			STR8("0 != 1 - 1"),
			STR8("Test assert: %d %d"),
			1,
			2
		);
}
