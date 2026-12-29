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

DEFINE_SECTION(test, test_def)

static void
RunTest(test_def Test)
{
	auto InitialContext = GetContext();
	auto Ctx			= *InitialContext;

	// TODO: Split description into words
	string Name = FStringL(
		"In %s, %s%s",
		LocationToString(Test.Location),
		Test.TestName,
		Test.Description
	);

	if (Test.Before) Test.Before();

	switch (Test.Type) {
		case TEST_UNIT: {
			FPrintL("%s...\n", Name);
			Test.Unit.Test();
		} break;

		case TEST_DATA: {
			auto Data = Test.Data;
			for (usize I = 0, O = 0; O < Data.Size; I++, O += Data.Stride) {
				FPrintL("%s #%zu...\n", Name, I + 1);
				Data.Test((u08 *) Data.Data + O);
			};
		} break;
	}

	if (Test.After) Test.After();

	Assert(GetContext() == InitialContext);
	Assert(!MemCmpT(GetContext(), &Ctx));
}

exported void
Test()
{
	const test_def *Defn = SECTION_START(test);
	while (Defn < SECTION_END(test)) RunTest(*Defn++);
}
