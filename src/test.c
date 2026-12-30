/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os.h>
#include <platform/platform.h>
#include <shared.h>
#include <test.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/string.h>

DEFINE_SECTION(test, test_def)

REGISTER_EXTENSION(test_result * nonnull, TestResults);

static void
HandleAssert(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	va_list	 Args
)
{
	Location.Module			 = nullstr;
	*GetContextTestResults() = (test_result){
		ExitCode,
		FormatAssert(Location, Expression, Message, Args)
	};
	Platform_WriteError(GetContextTestResults()->FormattedAssert, ExitCode);
	if (ExitCode) ExitOsThread(ExitCode);
}

static void
RunTest(test_def Test, usize I)
{
	// TODO: Split description into words
	auto Location	   = Test.Location;
	Location.Module	   = nullstr;
	string Description = FStringL(
		"Testing %s, %s%s",
		LocationToString(Location),
		Test.TestName,
		Test.Description
	);
	if (Test.Type == TEST_DATA) FPrintL("%s #%zu...\n", Description, I + 1);
	else FPrintL("%s...\n", Description);

	SetContextTestResults(&Test.Results[I]);

	if (Test.Before) Test.Before();

	switch (Test.Type) {
		case TEST_UNIT: Test.Unit.Test(); break;
		case TEST_DATA:
			Test.Data.Test((u08 *) Test.Data.Data + Test.Data.Stride * I);
			break;
	}

	if (Test.After) Test.After();
}

exported void
Test()
{
	for (auto Test = SECTION_START(test); Test < SECTION_END(test); Test++) {
		CTX (Ctx, Ctx.Assert = HandleAssert) {
			// TODO: Multithreaded, 5s timeout

			switch (Test->Type) {
				case TEST_UNIT: RunTest(*Test, 0); break;
				case TEST_DATA:
					for (usize I = 0; I < Test->Data.Count; I++)
						RunTest(*Test, I);
					break;
			}

			Assert(GetContext() == &Ctx);
		}
	}

	for (auto Test = SECTION_START(test); Test < SECTION_END(test); Test++) {
		CTX (Ctx, Ctx.Assert = HandleAssert) {
			// TODO: Multithreaded, 5s timeout

			switch (Test->Type) {
				case TEST_UNIT: RunTest(*Test, 0); break;
				case TEST_DATA:
					for (usize I = 0; I < Test->Data.Count; I++)
						RunTest(*Test, I);
					break;
			}

			Assert(GetContext() == &Ctx);
		}
	}
}
