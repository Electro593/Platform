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
#include <util/string.h>

DEFINE_SECTION(test, test_def)

static void
RunTest(test_def Defn)
{
	usize I		 = 0;
	usize Offset = 0;
	do {
		I++;
		if (Defn.Data) FPrintL("%s #%d...\n", Defn.Description, I);
		else FPrintL("%s...\n", Defn.Description);

		Defn.Test(Defn.Data ? (u08 *) Defn.Data + Offset : nullptr);
		Offset += Defn.Stride;
	} while (Offset < Defn.Size);
}

exported void
Test()
{
	const test_def *Defn = SECTION_START(test);
	while (Defn < SECTION_END(test)) RunTest(*Defn++);
}
