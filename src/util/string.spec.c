/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "string.h"

#include <shared.h>
#include <util/intrin.h>
#include <util/scalar.h>
#include <util/string.h>

fstring_format_status
FString_UpdateParamReferences(fstring_format_list *FormatList, ...)
{
	va_list Args;
	VA_Start(Args, FormatList);

	fstring_format_status Result =
		FVString_UpdateParamReferences(FormatList, Args);

	VA_End(Args);
	return Result;
}

// clang-format off
#define STRING_TESTS                                                                                        \
	TEST(FString_ParseFormatInt, ReportsNotPresentOnNonDigit, (                                             \
	    fstring_format_status Result = FString_ParseFormatInt(NULL, NULL);                                  \
		Assert(Result == FSTRING_FORMAT_INT_NOT_PRESENT);                                                   \
		s32 Int = -92;                                                                                      \
	    Result = FString_ParseFormatInt(NULL, &Int);                                                        \
		Assert(Result == FSTRING_FORMAT_INT_NOT_PRESENT);                                                   \
		Assert(Int == -92);                                                                                 \
		string Cursor = CStringL("-23");                                                                    \
	    Result = FString_ParseFormatInt(&Cursor, &Int);                                                     \
		Assert(Result == FSTRING_FORMAT_INT_NOT_PRESENT);                                                   \
		Assert(String_Cmp(Cursor, CStringL("-23")) == 0);                                                   \
		Assert(Int == -92);                                                                                 \
		Cursor = CStringL("-23");                                                                           \
	    Result = FString_ParseFormatInt(&Cursor, NULL);                                                     \
		Assert(Result == FSTRING_FORMAT_INT_NOT_PRESENT);                                                   \
		Assert(String_Cmp(Cursor, CStringL("-23")) == 0);                                                   \
	))                                                                                                      \
	TEST(FString_ParseFormatInt, ReportsNotPresentOnZero, (                                                 \
		s32 Int = -92;                                                                                      \
		string Cursor = CStringL("02");                                                                     \
	    fstring_format_status Result = FString_ParseFormatInt(&Cursor, &Int);                               \
		Assert(Result == FSTRING_FORMAT_INT_NOT_PRESENT);                                                   \
		Assert(String_Cmp(Cursor, CStringL("02")) == 0);                                                    \
		Assert(Int == -92);                                                                                 \
		Cursor = CStringL("02");                                                                            \
	    Result = FString_ParseFormatInt(&Cursor, NULL);                                                     \
		Assert(Result == FSTRING_FORMAT_INT_NOT_PRESENT);                                                   \
		Assert(String_Cmp(Cursor, CStringL("02")) == 0);                                                    \
	))                                                                                                      \
	TEST(FString_ParseFormatInt, ReportsIntOverflowOnTooLarge, (                                            \
		s32 Int = -92;                                                                                      \
		string Cursor = CStringL("2147483648");                                                             \
	    fstring_format_status Result = FString_ParseFormatInt(&Cursor, &Int);                               \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8")) == 0);                                                     \
		Assert(Int == -92);                                                                                 \
		Cursor = CStringL("2147483648");                                                                    \
	    Result = FString_ParseFormatInt(&Cursor, NULL);                                                     \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8")) == 0);                                                     \
	))                                                                                                      \
	TEST(FString_ParseFormatInt, ReturnsValidOnSuccesssfulParse, (                                          \
		s32 Int = -92;                                                                                      \
		string Cursor = CStringL("2147483647");                                                             \
	    fstring_format_status Result = FString_ParseFormatInt(&Cursor, &Int);                               \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Int == 2147483647);                                                                          \
		Cursor = CStringL("1");                                                                             \
	    Result = FString_ParseFormatInt(&Cursor, &Int);                                                     \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Int == 1);                                                                                   \
		Cursor = CStringL("1");                                                                             \
	    Result = FString_ParseFormatInt(&Cursor, NULL);                                                     \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, PropagatesIndexOverflow, (                                               \
		s32 Index = -92;                                                                                    \
		b08 UseIndexes = 2;                                                                                 \
		string Cursor = CStringL("2147483648");                                                             \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, TRUE);        \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8")) == 0);                                                     \
		Assert(UseIndexes == 2);                                                                            \
		Assert(Index == -92);                                                                               \
		Cursor = CStringL("2147483648");                                                                    \
	    Result = FString_ParseFormatIndex(&Cursor, NULL, &UseIndexes, TRUE);                                \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8")) == 0);                                                     \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, ReportsInconsistentIfIndexNotPresentAndExpected, (                       \
		b08 UseIndexes = TRUE;                                                                              \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("-2$");                                                                    \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, FALSE);       \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(String_Cmp(Cursor, CStringL("-2$")) == 0);                                                   \
		Assert(UseIndexes == TRUE);                                                                         \
		Assert(Index == -92);                                                                               \
	    Result = FString_ParseFormatIndex(NULL, NULL, &UseIndexes, FALSE);                                  \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(UseIndexes == TRUE);                                                                         \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, ReturnsValidIfIndexNotPresentAndProhibited, (                            \
		b08 UseIndexes = FALSE;                                                                             \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("-2$");                                                                    \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, FALSE);       \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("-2$")) == 0);                                                   \
		Assert(UseIndexes == FALSE);                                                                        \
		Assert(Index == -92);                                                                               \
	    Result = FString_ParseFormatIndex(NULL, NULL, &UseIndexes, FALSE);                                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("-2$")) == 0);                                                   \
		Assert(UseIndexes == FALSE);                                                                        \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, UpdatesUseIndexesIfIndexNotPresentAndUseIndexesUndefined, (              \
		b08 UseIndexes = 2;                                                                                 \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("-2$");                                                                    \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, TRUE);        \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("-2$")) == 0);                                                   \
		Assert(UseIndexes == FALSE);                                                                        \
		Assert(Index == -92);                                                                               \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, ReportsInconsistentIfIndexPresentAndProhibited, (                        \
		b08 UseIndexes = FALSE;                                                                             \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("2$");                                                                     \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, FALSE);       \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(String_Cmp(Cursor, CStringL("$")) == 0);                                                     \
		Assert(UseIndexes == FALSE);                                                                        \
		Assert(Index == 2);                                                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, ReturnsValidIfIndexIsValid, (                                            \
		b08 UseIndexes = TRUE;                                                                              \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("2$");                                                                     \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, FALSE);       \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == TRUE);                                                                         \
		Assert(Index == 2);                                                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, UpdatesUseIndexesIfIndexValidAndUseIndexesUndefined, (                   \
		b08 UseIndexes = FALSE;                                                                             \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("2$");                                                                     \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, TRUE);        \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == TRUE);                                                                         \
		Assert(Index == 2);                                                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatIndex, ReportsNotPresentIfNoDollarSignFollows, (                                \
		b08 UseIndexes = 2;                                                                                 \
		s32 Index = -92;                                                                                    \
		string Cursor = CStringL("2");                                                                      \
	    fstring_format_status Result = FString_ParseFormatIndex(&Cursor, &Index, &UseIndexes, TRUE);        \
		Assert(Result == FSTRING_FORMAT_INDEX_NOT_PRESENT);                                                 \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == 2);                                                                            \
		Assert(Index == 2);                                                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, ReturnsValidAndKeepsExistingDataInOutput, (                              \
		fstring_format_type Flags = 29;                                                                     \
		string Cursor = CStringL("...");                                                                    \
	    fstring_format_status Result = FString_ParseFormatFlags(&Cursor, &Flags);                           \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("...")) == 0);                                                   \
		Assert(Flags == 29);                                                                                \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, HyphenIsLeftJustify, (                                                   \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL("-");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_LEFT_JUSTIFY);                                                  \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, PlusIsPrefixSign, (                                                      \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL("+");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_PREFIX_SIGN);                                                   \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, SpaceIsPrefixSpace, (                                                    \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL(" ");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_PREFIX_SPACE);                                                  \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, HashIsSpecifyRadix, (                                                    \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL("#");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_SPECIFY_RADIX);                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, ApostropheIsSeparateGroups, (                                            \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL("'");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_SEPARATE_GROUPS);                                               \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, ZeroIsPadWithZero, (                                                     \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL("0");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_PAD_WITH_ZERO);                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, UnderscoreIsNoWrite, (                                                   \
		fstring_format_type Flags = 0;                                                                      \
		string Cursor = CStringL("_");                                                                      \
	    FString_ParseFormatFlags(&Cursor, &Flags);                                                          \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == FSTRING_FORMAT_FLAG_NO_WRITE);                                                      \
	))                                                                                                      \
	TEST(FString_ParseFormatFlags, IgnoresDuplicates, (                                                     \
		fstring_format_type Flags = FSTRING_FORMAT_TYPE_MASK;                                               \
		string Cursor = CStringL("-+++00-");                                                                \
	    fstring_format_status Result = FString_ParseFormatFlags(&Cursor, &Flags);                           \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Flags == (FSTRING_FORMAT_TYPE_MASK | FSTRING_FORMAT_FLAG_LEFT_JUSTIFY                        \
			| FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO));                        \
	    Result = FString_ParseFormatFlags(NULL, NULL);                                                      \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	))                                                                                                      \
	TEST(FString_ParseFormatType, ReportsInvalidOnInvalidChars, (                                           \
		fstring_format_type Type = -92;                                                                     \
		string Cursor = CStringL("hhc");                                                                    \
	    fstring_format_status Result = FString_ParseFormatType(&Cursor, &Type);                             \
		Assert(Result == FSTRING_FORMAT_TYPE_INVALID);                                                      \
		Assert(String_Cmp(Cursor, CStringL("c")) == 0);                                                     \
		Assert(Type == -92);                                                                                \
	    Result = FString_ParseFormatType(NULL, NULL);                                                       \
		Assert(Result == FSTRING_FORMAT_TYPE_INVALID);                                                      \
	))                                                                                                      \
	TEST(FString_ParseFormatType, KeepsExistingDataInType, (                                                \
		fstring_format_type Type = ~FSTRING_FORMAT_TYPE_MASK;                                               \
		string Cursor = CStringL("d");                                                                      \
	    fstring_format_status Result = FString_ParseFormatType(&Cursor, &Type);                             \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Type == (~FSTRING_FORMAT_TYPE_MASK | FSTRING_FORMAT_TYPE_S32));                              \
		Cursor = CStringL("d");                                                                             \
	    Result = FString_ParseFormatType(&Cursor, NULL);                                                    \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	))                                                                                                      \
	TEST(FString_ParseFormatType, ParsesFullType, (                                                         \
		fstring_format_type Type = 0;                                                                       \
		string Cursor = CStringL("wf64x");                                                                  \
	    fstring_format_status Result = FString_ParseFormatType(&Cursor, &Type);                             \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(Type == (FSTRING_FORMAT_TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX));                            \
	))                                                                                                      \
	TEST(FString_ParseFormatType, FlagsUppercaseForRespectiveTypes, (                                       \
		fstring_format_type Type = 0;                                                                       \
		string Cursor = CStringL("BXFEGACSTZdLd");                                                          \
	    FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_U32 | FSTRING_FORMAT_FLAG_INT_BIN                               \
			| FSTRING_FORMAT_FLAG_UPPERCASE));                                                              \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_U32 | FSTRING_FORMAT_FLAG_INT_HEX                               \
			| FSTRING_FORMAT_FLAG_UPPERCASE));                                                              \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_R64 | FSTRING_FORMAT_FLAG_UPPERCASE));                          \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_EXP                             \
			| FSTRING_FORMAT_FLAG_UPPERCASE));                                                              \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_FIT                             \
			| FSTRING_FORMAT_FLAG_UPPERCASE));                                                              \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_HEX                             \
			| FSTRING_FORMAT_FLAG_UPPERCASE));                                                              \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_CHR | FSTRING_FORMAT_FLAG_CHR_WIDE));                           \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == (FSTRING_FORMAT_TYPE_STR));                                                          \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == FSTRING_FORMAT_TYPE_B08);                                                            \
		Type = 0;                                                                                           \
	    FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == FSTRING_FORMAT_TYPE_SSIZE);                                                          \
		Type = 0;                                                                                           \
		FString_ParseFormatType(&Cursor, &Type);                                                            \
		Assert(Type == FSTRING_FORMAT_TYPE_S64);                                                            \
	))                                                                                                      \
	TEST(FString_ParseFormat, MustContainAtLeastAType, (                                                    \
		b08 UseIndexes = 2;                                                                                 \
		string Cursor = CStringL("%d");                                                                     \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);            \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == FALSE);                                                                        \
		Assert(Format.Type == FSTRING_FORMAT_TYPE_S32);                                                     \
		Assert(Format.ValueIndex == 0);                                                                     \
		Assert(Format.Width == 0);                                                                          \
		Assert(Format.Precision == -1);                                                                     \
		Assert(String_Cmp(Format.SpecifierString, CStringL("%d")) == 0);                                    \
		Assert(Format.ActualWidth == 0);                                                                    \
		Cursor = CStringL("%d");                                                                            \
	    Result = FString_ParseFormat(&Cursor, NULL, &UseIndexes, FALSE);                                    \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	))                                                                                                      \
	TEST(FString_ParseFormat, ReportsIndexInconsistentWhenIndexPresentAndProhibited, (                      \
		b08 UseIndexes = FALSE;                                                                             \
		string Cursor = CStringL("%1$d");                                                                   \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, FALSE);           \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(String_Cmp(Cursor, CStringL("$d")) == 0);                                                    \
		Assert(UseIndexes == FALSE);                                                                        \
	))                                                                                                      \
	TEST(FString_ParseFormat, ReportsIndexInconsistentWhenIndexNotPresentAndExpected, (                     \
		b08 UseIndexes = TRUE;                                                                              \
		string Cursor = CStringL("%d");                                                                     \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, FALSE);           \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(String_Cmp(Cursor, CStringL("d")) == 0);                                                     \
		Assert(UseIndexes == TRUE);                                                                         \
	))                                                                                                      \
	TEST(FString_ParseFormat, MaximalCaseWithExplicitNumbers, (                                             \
		b08 UseIndexes = TRUE;                                                                              \
		string FormatStr = CStringL("%--++  ''##002147483647.2147483647wf64d");                             \
		string Cursor = FormatStr;                                                                          \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);            \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == FALSE);                                                                        \
		Assert(Format.Type == (FSTRING_FORMAT_TYPE_S64 | FSTRING_FORMAT_FLAG_LEFT_JUSTIFY                   \
			| FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE                            \
			| FSTRING_FORMAT_FLAG_SPECIFY_RADIX | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS                       \
			| FSTRING_FORMAT_FLAG_PAD_WITH_ZERO));                                                          \
		Assert(Format.ValueIndex == 0);                                                                     \
		Assert(Format.Width == 2147483647);                                                                 \
		Assert(Format.Precision == 2147483647);                                                             \
		Assert(String_Cmp(Format.SpecifierString, FormatStr) == 0);                                         \
		Assert(Format.ActualWidth == 0);                                                                    \
	))                                                                                                      \
	TEST(FString_ParseFormat, MaximalCaseWithParamNumbers, (                                                \
		b08 UseIndexes = TRUE;                                                                              \
		string FormatStr = CStringL("%--++  ''##00*.*wf64d");                                               \
		string Cursor = FormatStr;                                                                          \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);            \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == FALSE);                                                                        \
		Assert(Format.Type == (FSTRING_FORMAT_TYPE_S64 | FSTRING_FORMAT_FLAG_LEFT_JUSTIFY                   \
			| FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE                            \
			| FSTRING_FORMAT_FLAG_SPECIFY_RADIX | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS                       \
			| FSTRING_FORMAT_FLAG_PAD_WITH_ZERO | FSTRING_FORMAT_FLAG_PARAM_WIDTH                           \
		    | FSTRING_FORMAT_FLAG_PARAM_PRECISION));                                                        \
		Assert(Format.ValueIndex == 0);                                                                     \
		Assert(Format.Width == 0);                                                                          \
		Assert(Format.Precision == -1);                                                                     \
		Assert(String_Cmp(Format.SpecifierString, FormatStr) == 0);                                         \
	))                                                                                                      \
	TEST(FString_ParseFormat, MaximalCaseWithParamIndexes, (                                                \
		b08 UseIndexes = FALSE;                                                                             \
		string FormatStr = CStringL("%2147483647$--++  ''##00*2147483647$.*2147483647$wf64d");              \
		string Cursor = FormatStr;                                                                          \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);            \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, CStringL("")) == 0);                                                      \
		Assert(UseIndexes == TRUE);                                                                         \
		Assert(Format.Type == (FSTRING_FORMAT_TYPE_S64 | FSTRING_FORMAT_FLAG_LEFT_JUSTIFY                   \
			| FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE                            \
			| FSTRING_FORMAT_FLAG_SPECIFY_RADIX | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS                       \
			| FSTRING_FORMAT_FLAG_PAD_WITH_ZERO | FSTRING_FORMAT_FLAG_PARAM_WIDTH                           \
		    | FSTRING_FORMAT_FLAG_PARAM_PRECISION));                                                        \
		Assert(Format.ValueIndex == 2147483647);                                                            \
		Assert(Format.Width == 2147483647);                                                                 \
		Assert(Format.Precision == 2147483647);                                                             \
		Assert(String_Cmp(Format.SpecifierString, FormatStr) == 0);                                         \
	))                                                                                                      \
	TEST(FString_ParseFormat, ImplicitPrecisionIsZero, (                                                    \
		b08 UseIndexes = FALSE;                                                                             \
		string FormatStr = CStringL("%.d");                                                                 \
		string Cursor = FormatStr;                                                                          \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, FALSE);           \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(Format.Precision == 0);                                                                      \
	))                                                                                                      \
	TEST(FString_ParseFormat, PropagatesIntOverflow, (                                                      \
		b08 UseIndexes = TRUE;                                                                              \
		string Cursor = CStringL("%2147483648$d");                                                          \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);            \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8$d")) == 0);                                                   \
		Cursor = CStringL("%2147483648d");                                                                  \
	    Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);                                  \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8d")) == 0);                                                    \
		Cursor = CStringL("%*2147483648$d");                                                                \
	    Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);                                  \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8$d")) == 0);                                                   \
		Cursor = CStringL("%.2147483648d");                                                                 \
	    Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);                                  \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8d")) == 0);                                                    \
		Cursor = CStringL("%.*2147483648$d");                                                               \
	    Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);                                  \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("8$d")) == 0);                                                   \
	))                                                                                                      \
	TEST(FString_ParseFormat, PropagatesInvalidType, (                                                      \
		b08 UseIndexes = FALSE;                                                                             \
		string Cursor = CStringL("%hhc");                                                                   \
		fstring_format Format;                                                                              \
	    fstring_format_status Result = FString_ParseFormat(&Cursor, &Format, &UseIndexes, TRUE);            \
		Assert(Result == FSTRING_FORMAT_TYPE_INVALID);                                                      \
		Assert(String_Cmp(Cursor, CStringL("c")) == 0);                                                     \
	))                                                                                                      \
	TEST(FString_ParseFormatString, AllowsNullArgumentsButWhy, (                                            \
	    fstring_format_status Result = FString_ParseFormatString(NULL, NULL);                               \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		string Cursor = CStringL("...%d...");                                                               \
	    Result = FString_ParseFormatString(&Cursor, NULL);                                                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	))                                                                                                      \
	TEST(FString_ParseFormatString, IgnoresEscapedPercentSigns, (                                           \
		usize StackCursor = (usize) Stack_GetCursor();                                                      \
		string FormatStr = CStringL("%d%%%s");                                                              \
		string Cursor = FormatStr;                                                                          \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, FormatStr) == 0);                                                         \
		Assert(String_Cmp(FormatList.FormatString, FormatStr) == 0);                                        \
		Assert(FormatList.FormatCount == 2);                                                                \
		Assert(FormatList.ParamCount == 2);                                                                 \
		Assert(FormatList.Formats != NULL);                                                                 \
		Assert(FormatList.ExtraDataSize == sizeof(string));                                                 \
		Assert(FormatList.ExtraData != NULL);                                                               \
		Assert(FormatList.TotalTextSize == 0);                                                              \
		Assert(FormatList.Formats[0].Type == FSTRING_FORMAT_TYPE_S32);                                      \
		Assert(FormatList.Formats[0].ValueIndex == 1);                                                      \
		Assert(FormatList.Formats[1].Type == FSTRING_FORMAT_TYPE_STR);                                      \
		Assert(FormatList.Formats[1].ValueIndex == 2);                                                      \
	))                                                                                                      \
	TEST(FString_ParseFormatString, NoAllocationIfNoFormats, (                                              \
		usize StackCursor = (usize) Stack_GetCursor();                                                      \
		string FormatStr = CStringL("%%d%%%%s");                                                            \
		string Cursor = FormatStr;                                                                          \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Cursor, FormatStr) == 0);                                                         \
		Assert(String_Cmp(FormatList.FormatString, FormatStr) == 0);                                        \
		Assert(FormatList.FormatCount == 0);                                                                \
		Assert(FormatList.ParamCount == 0);                                                                 \
		Assert(FormatList.Formats == NULL);                                                                 \
		Assert(FormatList.ExtraDataSize == 0);                                                              \
		Assert(FormatList.ExtraData == NULL);                                                               \
	))                                                                                                      \
	TEST(FString_ParseFormatString, ExplicitParamIndexesAreCorrect, (                                       \
		string Cursor = CStringL("%2$d%1$s%4$*3$.*3$f");                                                    \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(FormatList.FormatCount == 3);                                                                \
		Assert(FormatList.ParamCount == 4);                                                                 \
		Assert(FormatList.Formats[0].ValueIndex == 2);                                                      \
		Assert(FormatList.Formats[1].ValueIndex == 1);                                                      \
		Assert(FormatList.Formats[2].ValueIndex == 4);                                                      \
		Assert(FormatList.Formats[2].WidthIndex == 3);                                                      \
		Assert(FormatList.Formats[2].PrecisionIndex == 3);                                                  \
		Assert(String_Cmp(FormatList.Formats[0].SpecifierString, CStringL("%2$d")) == 0);                   \
		Assert(String_Cmp(FormatList.Formats[1].SpecifierString, CStringL("%1$s")) == 0);                   \
		Assert(String_Cmp(FormatList.Formats[2].SpecifierString, CStringL("%4$*3$.*3$f")) == 0);            \
	))                                                                                                      \
	TEST(FString_ParseFormatString, ImplicitParamIndexesAreCorrect, (                                       \
		string Cursor = CStringL("%d %*s %.*f %*.*x");                                                      \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(FormatList.FormatCount == 4);                                                                \
		Assert(FormatList.ParamCount == 8);                                                                 \
		Assert(FormatList.Formats[0].ValueIndex == 1);                                                      \
		Assert(FormatList.Formats[1].ValueIndex == 2);                                                      \
		Assert(FormatList.Formats[1].WidthIndex == 3);                                                      \
		Assert(FormatList.Formats[2].ValueIndex == 4);                                                      \
		Assert(FormatList.Formats[2].PrecisionIndex == 5);                                                  \
		Assert(FormatList.Formats[3].ValueIndex == 6);                                                      \
		Assert(FormatList.Formats[3].WidthIndex == 7);                                                      \
		Assert(FormatList.Formats[3].PrecisionIndex == 8);                                                  \
		Assert(String_Cmp(FormatList.Formats[0].SpecifierString, CStringL("%d")) == 0);                     \
		Assert(String_Cmp(FormatList.Formats[1].SpecifierString, CStringL("%*s")) == 0);                    \
		Assert(String_Cmp(FormatList.Formats[2].SpecifierString, CStringL("%.*f")) == 0);                   \
		Assert(String_Cmp(FormatList.Formats[3].SpecifierString, CStringL("%*.*x")) == 0);                  \
	))                                                                                                      \
	TEST(FString_ParseFormatString, ReportsInconsistentIndexes, (                                           \
		string FormatStr = CStringL("%2$d %s %3$f");                                                        \
		string Cursor = FormatStr;                                                                          \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(String_Cmp(Cursor, CStringL("s %3$f")) == 0);                                                \
		Cursor = CStringL("%d %1$s %f");                                                                    \
	    Result = FString_ParseFormatString(&Cursor, &FormatList);                                           \
		Assert(Result == FSTRING_FORMAT_INDEX_INCONSISTENT);                                                \
		Assert(String_Cmp(Cursor, CStringL("$s %f")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatString, PropagatesIntOverflow, (                                                \
		string Cursor = CStringL("%d %3000000000s %f");                                                     \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(Cursor, CStringL("0s %f")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_ParseFormatString, PropagatesInvalidType, (                                                \
		string Cursor = CStringL("%d %y %f");                                                               \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&Cursor, &FormatList);                     \
		Assert(Result == FSTRING_FORMAT_TYPE_INVALID);                                                      \
		Assert(String_Cmp(Cursor, CStringL("y %f")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_UpdateParamReferences, ReportsRedefinedParamsWithinSpecifier, (                            \
		string FormatStr = CStringL("%2$d %1$.*1$f %%");                                                    \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&FormatStr, &FormatList);                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		usize Cursor = (usize) Stack_GetCursor();                                                           \
	    Result = FString_UpdateParamReferences(&FormatList, 1.2f, 23);                                      \
		Assert(Result == FSTRING_FORMAT_PARAM_REDEFINED);                                                   \
		Assert(String_Cmp(FormatList.FormatString, CStringL("%1$.*1$f")) == 0);                             \
		Assert(FormatList.FormatCount == 1);                                                                \
	))                                                                                                      \
	TEST(FString_UpdateParamReferences, ReportsRedefinedParamsBetweenSpecifiers, (                          \
		string FormatStr = CStringL("%2$d %2$.*1$f %%");                                                    \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&FormatStr, &FormatList);                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	    Result = FString_UpdateParamReferences(&FormatList, 23, 1.2f);                                      \
		Assert(Result == FSTRING_FORMAT_PARAM_REDEFINED);                                                   \
		Assert(String_Cmp(FormatList.FormatString, CStringL("%2$.*1$f")) == 0);                             \
		Assert(FormatList.FormatCount == 1);                                                                \
	))                                                                                                      \
	TEST(FString_UpdateParamReferences, ReportsSkippedParams, (                                             \
		string FormatStr = CStringL("%3$d %1$f");                                                           \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&FormatStr, &FormatList);                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	    usize Cursor = (usize) Stack_GetCursor();                                                           \
	    Result = FString_UpdateParamReferences(&FormatList, 23, 1.2f);                                      \
		Assert(Result == FSTRING_FORMAT_INDEX_NOT_PRESENT);                                                 \
		Assert(String_Cmp(FormatList.FormatString, FormatStr) == 0);                                        \
		Assert(FormatList.FormatCount == 2);                                                                \
	))                                                                                                      \
	TEST(FString_UpdateParamReferences, UpdatesValuesAndReturnsValid, (                                     \
		string FormatStr = CStringL("%*d %s");                                                              \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&FormatStr, &FormatList);                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	    usize Cursor = (usize) Stack_GetCursor();                                                           \
	    Result = FString_UpdateParamReferences(&FormatList, 23, 2, CStringL("Hi!"));                        \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(FormatList.FormatString, FormatStr) == 0);                                        \
		Assert(FormatList.Formats[0].Value.Signed == 23);                                                   \
		Assert(FormatList.Formats[0].Width == 2);                                                           \
		Assert(FormatList.Formats[1].Value.String == FormatList.ExtraData);                                 \
		Assert(FormatList.ExtraData = FormatList.Formats[1].Value.String + 1);                              \
		Assert(String_Cmp(*FormatList.Formats[1].Value.String, CStringL("Hi!")) == 0);                      \
		Assert(FormatList.FormatCount == 2);                                                                \
	))                                                                                                      \
	TEST(FString_UpdateParamReferences, ReportsOverflowedWidthParam, (                                      \
		string FormatStr = CStringL("%*d %s");                                                              \
		fstring_format_list FormatList;                                                                     \
	    fstring_format_status Result = FString_ParseFormatString(&FormatStr, &FormatList);                  \
		Assert(Result == FSTRING_FORMAT_VALID);                                                             \
	    usize Cursor = (usize) Stack_GetCursor();                                                           \
	    Result = FString_UpdateParamReferences(&FormatList, 23, S32_MIN, CStringL("Hi!"));                  \
		Assert(Result == FSTRING_FORMAT_INT_OVERFLOW);                                                      \
		Assert(String_Cmp(FormatList.FormatString, CStringL("%*d")) == 0);                                  \
		Assert(FormatList.Formats[0].Value.Signed == 23);                                                   \
		Assert(FormatList.Formats[0].Width == S32_MIN);                                                     \
		Assert(FormatList.FormatCount == 0);                                                                \
	))                                                                                                      \
	TEST(FString_WriteString, UpdatesLengthAndReturnsWithEmptyBuffer, (                                     \
		string String = CStringL("Hello!");                                                                 \
		fstring_format Format = { .Width = 8, .Value = { .String = &String } };                             \
		fstring_format_status Status = FString_WriteString(&Format, EString());                             \
		Assert(Status == FSTRING_FORMAT_BUFFER_TOO_SMALL);                                                  \
		Assert(Format.ActualWidth == 8);                                                                    \
		Format = (fstring_format){ .Width = 4, .Value = { .String = &String } };                            \
		Status = FString_WriteString(&Format, EString());                                                   \
		Assert(Status == FSTRING_FORMAT_BUFFER_TOO_SMALL);                                                  \
		Assert(Format.ActualWidth == 6);                                                                    \
	))                                                                                                      \
	TEST(FString_WriteString, RespectsSourceEncoding, (                                                     \
		string String = CStringL_UTF32("Hi!");                                                              \
		string Buffer = LString(8);                                                                         \
		Buffer.Encoding = STRING_ENCODING_UTF8;                                                             \
		fstring_format Format = { .Width = 8, .Value = { .String = &String } };                             \
		fstring_format_status Status = FString_WriteString(&Format, Buffer);                                \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("     Hi!")) == 0);                                              \
		String = CStringL_UTF16("Hi!");                                                                     \
		Format = (fstring_format){ .Width = 8, .Value = { .String = &String } };                            \
		Status = FString_WriteString(&Format, Buffer);                                                      \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("     Hi!")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteString, RespectsDestEncoding, (                                                       \
		string String = CStringL_UTF8("Hi!");                                                               \
		string Buffer = LString(16);                                                                        \
		Buffer.Encoding = STRING_ENCODING_UTF32;                                                            \
		fstring_format Format = { .Width = 4, .Value = { .String = &String } };                             \
		fstring_format_status Status = FString_WriteString(&Format, Buffer);                                \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL_UTF32(" Hi!")) == 0);                                            \
		Buffer.Encoding = STRING_ENCODING_UTF16;                                                            \
		Buffer.Length = 8;                                                                                  \
		Format = (fstring_format){ .Width = 4, .Value = { .String = &String } };                            \
		Status = FString_WriteString(&Format, Buffer);                                                      \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL_UTF16(" Hi!")) == 0);                                            \
	))                                                                                                      \
	TEST(FString_WriteString, HandlesLeftAlign, (                                                           \
		string String = CStringL("Hi!");                                                                    \
		string Buffer = LString(8);                                                                         \
		fstring_format Format = { .Width = 8, .Value = { .String = &String } };                             \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                     \
		fstring_format_status Status = FString_WriteString(&Format, Buffer);                                \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("Hi!     ")) == 0);                                              \
		String = CStringL("");                                                                              \
		Format = (fstring_format){ .Width = 8, .Value = { .String = &String } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                     \
		Status = FString_WriteString(&Format, Buffer);                                                      \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("        ")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteChar, RespectsWideFlag, (                                                             \
		string Buffer = LString(4);                                                                         \
		Buffer.Encoding = STRING_ENCODING_UTF8;                                                             \
		fstring_format Format = { .Type = FSTRING_FORMAT_FLAG_CHR_WIDE,                                     \
			.Value = { .Char = U'\U0010FFFF' } };                                                           \
		fstring_format_status Status = FString_WriteChar(&Format, Buffer);                                  \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL_UTF8("\U0010FFFF")) == 0);                                       \
		Format = (fstring_format){ .Value = { .Char = U'\U0010FFFF' } };                                    \
		Mem_Set(Buffer.Text, 0, Buffer.Length);                                                             \
		Status = FString_WriteChar(&Format, Buffer);                                                        \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(Buffer.Text[0] == 0xC3);                                                                     \
		Assert(Buffer.Text[1] == 0xBF);                                                                     \
		Assert(Buffer.Text[2] == 0);                                                                        \
		Assert(Buffer.Text[3] == 0);                                                                        \
	))                                                                                                      \
	TEST(FString_WriteChar, HandlesLeftAlignAndPadding, (                                                   \
		string Buffer = LString(8);                                                                         \
		fstring_format Format = { .Width = 8, .Value = { .Char = 'T' } };                                   \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                     \
		fstring_format_status Status = FString_WriteChar(&Format, Buffer);                                  \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("T       ")) == 0);                                              \
		Buffer.Length = 3;                                                                                  \
		Format = (fstring_format){ .Width = 3, .Value = { .Char = '?' } };                                  \
		Status = FString_WriteChar(&Format, Buffer);                                                        \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("  ?")) == 0);                                                   \
	))                                                                                                      \
	TEST(FString_WriteBool, WorksAndHandlesLeftAlignAndPadding, (                                           \
		string Buffer = LString(8);                                                                         \
		fstring_format Format = { .Width = 8, .Value = { .Bool = TRUE } };                                  \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                     \
		fstring_format_status Status = FString_WriteBool(&Format, Buffer);                                  \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("true    ")) == 0);                                              \
		Buffer.Length = 6;                                                                                  \
		Format = (fstring_format){ .Width = 6, .Value = { .Bool = FALSE } };                                \
		Status = FString_WriteBool(&Format, Buffer);                                                        \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL(" false")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsDecimal, (                                                            \
		string Buffer = LString(1);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 0 } };                            \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0")) == 0);                                                     \
		Format = (fstring_format){ .Precision = -1, .Value = { .Unsigned = U64_MAX } };                     \
		Buffer = LString(20);                                                                               \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("18446744073709551615")) == 0);                                  \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsOctal, (                                                              \
		string Buffer = LString(1);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 0 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_INT_OCT;                                                          \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0")) == 0);                                                     \
		Format = (fstring_format){ .Precision = -1, .Value = { .Unsigned = U64_MAX } };                     \
		Format.Type = FSTRING_FORMAT_FLAG_INT_OCT;                                                          \
		Buffer = LString(22);                                                                               \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("1777777777777777777777")) == 0);                                \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsHexadecimal, (                                                        \
		string Buffer = LString(1);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 0 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_INT_HEX;                                                          \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0")) == 0);                                                     \
		Format = (fstring_format){ .Precision = -1, .Value = { .Unsigned = U64_MAX } };                     \
		Format.Type = FSTRING_FORMAT_FLAG_INT_HEX;                                                          \
		Buffer = LString(16);                                                                               \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("ffffffffffffffff")) == 0);                                      \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsBinary, (                                                             \
		string Buffer = LString(1);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 0 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_INT_BIN;                                                          \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0")) == 0);                                                     \
		Format = (fstring_format){ .Precision = -1, .Value = { .Unsigned = U64_MAX } };                     \
		Format.Type = FSTRING_FORMAT_FLAG_INT_BIN;                                                          \
		Buffer = LString(64);                                                                               \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		string TestStr = CStringL("1111111111111111111111111111111111111111111111111111111111111111");      \
		Assert(String_Cmp(Buffer, TestStr) == 0);                                                           \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsDecimalGroups, (                                                      \
		string Buffer = LString(20);                                                                        \
		fstring_format Format = { .Value = { .Unsigned = 0x1DEADBEEF } };                                   \
		Format.Type = FSTRING_FORMAT_FLAG_INT_DEC | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                    \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("8,030,895,855")) == 0);                                         \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsOctalGroups, (                                                        \
		string Buffer = LString(20);                                                                        \
		fstring_format Format = { .Value = { .Unsigned = 0x1DEADBEEF } };                                   \
		Format.Type = FSTRING_FORMAT_FLAG_INT_OCT | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                    \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("73_653_337_357")) == 0);                                        \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsHexadecimalGroups, (                                                  \
		string Buffer = LString(20);                                                                        \
		fstring_format Format = { .Value = { .Unsigned = 0x1DEADBEEF } };                                   \
		Format.Type = FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                    \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("1_dead_beef")) == 0);                                           \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsBinaryGroups, (                                                       \
		string Buffer = LString(40);                                                                        \
		fstring_format Format = { .Value = { .Unsigned = 0x1DEADBEEF } };                                   \
		Format.Type = FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                    \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("1_11011110_10101101_10111110_11101111")) == 0);                 \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsOctalPrefix, (                                                        \
		string Buffer = LString(4);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 255 } };                          \
		Format.Type = FSTRING_FORMAT_FLAG_INT_OCT;                                                          \
		Format.Type |= FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                   \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0377")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsBinaryPrefix, (                                                       \
		string Buffer = LString(8);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 42 } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_INT_BIN;                                                          \
		Format.Type |= FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                   \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0b101010")) == 0);                                              \
		Format.ActualWidth = 0;                                                                             \
		Format.Type |= FSTRING_FORMAT_FLAG_UPPERCASE;                                                       \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0B101010")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsHexadecimalPrefix, (                                                  \
		string Buffer = LString(8);                                                                         \
		fstring_format Format = { .Precision = -1, .Value = { .Unsigned = 42 } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_INT_HEX;                                                          \
		Format.Type |= FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                   \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x2a")) == 0);                                                  \
		Format.ActualWidth = 0;                                                                             \
		Format.Type |= FSTRING_FORMAT_FLAG_UPPERCASE;                                                       \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0X2A")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, HandlesAlignmentAndPadding, (                                               \
		string Buffer = LString(13);                                                                        \
		fstring_format Format = { .Width = 12, .Precision = -1, .Value = { .Unsigned = 0x2CDEBA } };        \
		Format.Type = FSTRING_FORMAT_FLAG_INT_HEX;                                                          \
		Format.Type |= FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                   \
		Format.Type |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                                                 \
		Format.Type |= FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                    \
		Format.Type |= FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                                                   \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x2c_deba   ")) == 0);                                          \
		Format.ActualWidth = 0;                                                                             \
		Format.Type &= ~FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                   \
		Buffer.Length = 13;                                                                                 \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x0_002c_deba")) == 0);                                         \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, HandlesPrecision, (                                                         \
		string Buffer = LString(12);                                                                        \
		fstring_format Format = { .Width = 12, .Precision = 8, .Value = { .Unsigned = 192832 } };           \
		Format.Type = FSTRING_FORMAT_FLAG_INT_DEC;                                                          \
		Format.Type |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                                                 \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("  00,192,832")) == 0);                                          \
		Format.Value.Unsigned = 0;                                                                          \
		Format.Precision = 0;                                                                               \
		Format.ActualWidth = 0;                                                                             \
		Format.Type &= ~FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                   \
		Status = FString_WriteUnsigned(&Format, Buffer);                                                    \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("            ")) == 0);                                          \
	))                                                                                                      \
	TEST(FString_WriteUnsigned, PrintsMax, (                                                                \
		string Buffer = LString(30);                                                                        \
		fstring_format Format = { .Value = { .Unsigned = U64_MAX } };                                       \
		fstring_format_status Status = FString_WriteUnsigned(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("18446744073709551615")) == 0);                                  \
	))                                                                                                      \
	TEST(FString_WritePointer, OnlyAcceptsLeftJustify, (                                                    \
		string Buffer = LString(10);                                                                        \
		fstring_format Format = { .Width = 10, .Precision = 8, .Value = { .Pointer = (vptr) 0xABCD } };     \
		Format.Type = FSTRING_FORMAT_FLAG_INT_BIN;                                                          \
		Format.Type |= FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                   \
		Format.Type |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                                                 \
		Format.Type |= FSTRING_FORMAT_FLAG_UPPERCASE;                                                       \
		Format.Type |= FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                                                   \
		fstring_format_status Status = FString_WritePointer(&Format, Buffer);                               \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("    0xabcd")) == 0);                                            \
		Format.Precision = 0;                                                                               \
		Format.ActualWidth = 0;                                                                             \
		Format.Type |= FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                    \
		Status = FString_WritePointer(&Format, Buffer);                                                     \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0xabcd    ")) == 0);                                            \
	))                                                                                                      \
	TEST(FString_WritePointer, PrintsNilForNull, (                                                          \
		string Buffer = LString(10);                                                                        \
		fstring_format Format = { .Value = { .Pointer = NULL } };                                           \
		fstring_format_status Status = FString_WritePointer(&Format, Buffer);                               \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("(nil)")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteSigned, HandlesAlignmentAndPadding, (                                                 \
		string Buffer = LString(10);                                                                        \
		fstring_format Format = { .Width = 9, .Precision = -1, .Value = { .Signed = -92831 } };             \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SIGN;                                                      \
		Format.Type |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                                                 \
		Format.Type |= FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                    \
		Format.Type |= FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                                                   \
		fstring_format_status Status = FString_WriteSigned(&Format, Buffer);                                \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("-92,831  ")) == 0);                                             \
		Format.ActualWidth = 0;                                                                             \
		Format.Type &= ~FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                   \
		Buffer.Length = 12;                                                                                 \
		Status = FString_WriteSigned(&Format, Buffer);                                                      \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("-0,092,831")) == 0);                                            \
	))                                                                                                      \
	TEST(FString_WriteSigned, HandlesPrecision, (                                                           \
		string Buffer = LString(12);                                                                        \
		fstring_format Format = { .Width = 12, .Precision = 8, .Value = { .Signed = 192832 } };             \
		Format.Type = FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                                                  \
		fstring_format_status Status = FString_WriteSigned(&Format, Buffer);                                \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("  00,192,832")) == 0);                                          \
		Format.Value.Signed = 0;                                                                            \
		Format.Precision = 0;                                                                               \
		Format.ActualWidth = 0;                                                                             \
		Format.Type &= ~FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                   \
		Status = FString_WriteSigned(&Format, Buffer);                                                      \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("            ")) == 0);                                          \
	))                                                                                                      \
	TEST(FString_WriteSigned, HandlesPrefixSpace, (                                                         \
		string Buffer = LString(12);                                                                        \
		fstring_format Format = { .Value = { .Signed = 192832 } };                                          \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SPACE;                                                     \
		fstring_format_status Status = FString_WriteSigned(&Format, Buffer);                                \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL(" 192832")) == 0);                                               \
		Format.ActualWidth = 0;                                                                             \
		Format.Type |= FSTRING_FORMAT_FLAG_PREFIX_SIGN;                                                     \
		Buffer.Length = 12;                                                                                 \
		Status = FString_WriteSigned(&Format, Buffer);                                                      \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("+192832")) == 0);                                               \
	))                                                                                                      \
	TEST(FString_WriteSigned, PrintsMax, (                                                                  \
		string Buffer = LString(30);                                                                        \
		fstring_format Format = { .Value = { .Signed = S64_MAX } };                                         \
		fstring_format_status Status = FString_WriteSigned(&Format, Buffer);                                \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("9223372036854775807")) == 0);                                   \
	))                                                                                                      \
	TEST(FString_WriteSigned, PrintsMin, (                                                                  \
		string Buffer = LString(30);                                                                        \
		fstring_format Format = { .Value = { .Signed = S64_MIN } };                                         \
		fstring_format_status Status = FString_WriteSigned(&Format, Buffer);                                \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("-9223372036854775808")) == 0);                                  \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, PrintsSignExpAndMantissa, (                                                 \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(1, 1023, 0x8F1D29138CD2Full) } };          \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("-0x1.8f1d29138cd2fp+1023")) == 0);                              \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesUppercase, (                                                         \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(1, 0, 0x123456789ABCDull) } };             \
		Format.Type = FSTRING_FORMAT_FLAG_UPPERCASE;                                                        \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("-0X1.123456789ABCDP+0")) == 0);                                 \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesPrefixSpace, (                                                       \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(0, 0, 0x123456789ABCDull) } };             \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SPACE;                                                     \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL(" 0x1.123456789abcdp+0")) == 0);                                 \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesPrefixSign, (                                                        \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(0, 0, 0x123456789ABCDull) } };             \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE;                   \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("+0x1.123456789abcdp+0")) == 0);                                 \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesDenormal, (                                                          \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(0, -1023, 0x8F1D29138CD00ull) } };         \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x0.8f1d29138cdp-1022")) == 0);                                 \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, PrecisionExtends, (                                                         \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Precision = 4, .Value = { .Float = R64_CREATE(0, 2, 0) } };              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1.0000p+2")) == 0);                                           \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, PrecisionTruncates, (                                                       \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(0, 2, 0x123456789ABCD) } };                \
		Format.Precision = 4;                                                                               \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1.1234p+2")) == 0);                                           \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, PrecisionCanRoundUp, (                                                      \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 1.96875 } };                          \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x2.0p+0")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, PrecisionCanRoundDown, (                                                    \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 1.46875 } };                          \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1.8p+0")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, NoDecimalIfPrecisionZero, (                                                 \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Precision = 0, .Value = { .Float = R64_CREATE(0, 2, 1) } };              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1p+2")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, NoDecimalIfPrecisionDefaultAndMantissaEmpty, (                              \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Precision = -1, .Value = { .Float = R64_CREATE(0, 2, 0) } };             \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1p+2")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesSpecifyRadix, (                                                      \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Precision = -1, .Value = { .Float = R64_CREATE(0, 2, 0) } };             \
		Format.Type = FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                    \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1.p+2")) == 0);                                               \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesWidth, (                                                             \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(1, 1023, 0x123456789ABCDull) } };          \
		Format.Width = 26;                                                                                  \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("  -0x1.123456789abcdp+1023")) == 0);                            \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesPadZero, (                                                           \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(0, 1023, 0x123456789ABCDull) } };          \
		Format.Type = FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                                                    \
		Format.Width = 26;                                                                                  \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x0001.123456789abcdp+1023")) == 0);                            \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesLeftJustify, (                                                       \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Value = { .Float = R64_CREATE(0, 1023, 0x123456789ABCDull) } };          \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                 \
		Format.Width = 26;                                                                                  \
		Format.Precision = -1;                                                                              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1.123456789abcdp+1023   ")) == 0);                            \
	))                                                                                                      \
	TEST(FString_WriteHexFloat, HandlesSpecifyGroups, (                                                     \
		string		   Buffer = LString(30);                                                                \
		fstring_format Format = { .Precision = -1, .Width = 12, .Value = { .Float = 1.5  } };               \
		Format.Type = FSTRING_FORMAT_FLAG_SEPARATE_GROUPS | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;              \
		fstring_format_status Status = FString_WriteHexFloat(&Format, Buffer);                              \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x0_0001.8p+0")) == 0);                                         \
	))                                                                                                      \
	TEST(FString_WriteFloat, HandlesInfinity, (                                                             \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 10, .Value = { .Float = R64_INF } };                             \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("       inf")) == 0);                                            \
		Format = (fstring_format){ .Width = 10, .Value = { .Float = R64_NINF } };                           \
		Status = FString_WriteFloat(&Format, Buffer);                                                       \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("      -inf")) == 0);                                            \
		Format = (fstring_format){ .Width = 10, .Value = { .Float = R64_INF } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE;                   \
		Status = FString_WriteFloat(&Format, Buffer);                                                       \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("      +inf")) == 0);                                            \
		Format = (fstring_format){ .Width = 10, .Value = { .Float = R64_INF } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SPACE | FSTRING_FORMAT_FLAG_UPPERCASE                      \
			| FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                                                             \
		Status = FString_WriteFloat(&Format, Buffer);                                                       \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL(" INF      ")) == 0);                                            \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesNan, (                                                           \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NAN(1) } };                           \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("   nan")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesInf, (                                                           \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NAN(0) } };                           \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("   inf")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesUppercaseNan, (                                                  \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NAN(1) } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_UPPERCASE;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("   NAN")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesUppercaseInf, (                                                  \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NAN(0) } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_UPPERCASE;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("   INF")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesNegative, (                                                      \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NNAN(1) } };                          \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE;                   \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("  -nan")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesPrefixSign, (                                                    \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NAN(0) } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE;                   \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("  +inf")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesPrefixSpace, (                                                   \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Value = { .Float = R64_NAN(1) } };                                       \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SPACE;                                                     \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL(" nan")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, SpecialHandlesLeftJustify, (                                                   \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 6, .Value = { .Float = R64_NAN(0) } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SPACE | FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;                  \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL(" inf  ")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, CallsPrintHexFloat, (                                                          \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = -1, .Value = { .Float = 2.5 } };                             \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_HEX;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0x1.4p+1")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesZeroAndDefaultPrecision, (                                           \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 10, .Precision = -1, .Value = { .Float = 0 } };                  \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("  0.000000")) == 0);                                             \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesNoDecimalPointIfPrecisionZero, (                                     \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 4, .Precision = 0, .Value = { .Float = 0 } };                    \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("   0")) == 0);                                                   \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesWholeNumbers, (                                                      \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 2, .Value = { .Float = 123 } };                              \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123.00")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesNumbersWithoutWholePart, (                                           \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 4, .Value = { .Float = 0.625 } };                            \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("0.6250")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesNumbersWithBothParts, (                                              \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 4, .Value = { .Float = 123.625 } };                          \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123.6250")) == 0);                                               \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesRoundingFractionalPart, (                                            \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 2, .Value = { .Float = 123.6875 } };                         \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123.69")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesRoundingAcrossDecimalPoint, (                                        \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 2, .Value = { .Float = 123.999 } };                          \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("124.00")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesRoundedExtraDigit, (                                                 \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 2, .Value = { .Float = 999.999 } };                          \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1000.00")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesLargeExponent, (                                                     \
		string		   Buffer = LString(320);                                                               \
		r64 Float = R64_CREATE(1, R64_EXPONENT_MAX-1, R64_MANTISSA_MASK);                                   \
		fstring_format Format = { .Width = 319, .Precision = -1, .Value = { .Float = Float } };             \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		c08 *Expected = "  -179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368.000000"; \
		Assert(String_Cmp(Buffer, CString(Expected)) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesSmallExponent, (                                                     \
		string		   Buffer = LString(1080);                                                              \
		r64 Float = R64_CREATE(0, R64_EXPONENT_MIN, 1);                                                     \
		fstring_format Format = { .Width = 1080, .Precision = 1076, .Value = { .Float = Float } };          \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		c08 *Expected = "  0.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000494065645841246544176568792868221372365059802614324764425585682500675507270208751865299836361635992379796564695445717730926656710355939796398774796010781878126300713190311404527845817167848982103688718636056998730723050006387409153564984387312473397273169615140031715385398074126238565591171026658556686768187039560310624931945271591492455329305456544401127480129709999541931989409080416563324524757147869014726780159355238611550134803526493472019379026810710749170333222684475333572083243193609238289345836806010601150616980975307834227731832924790498252473077637592724787465608477820373446969953364701797267771758512566055119913150489110145103786273816725095583738973359899366480994116420570263709027924276754456522908753868250641971826553344726562500"; \
		Assert(String_Cmp(Buffer, CString(Expected)) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesSpecifyRadix, (                                                      \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 0, .Value = { .Float = 99.5 } };                             \
		Format.Type = FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                                                    \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("100.")) == 0);                                                   \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesPrefixSign, (                                                        \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 123.5 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SIGN | FSTRING_FORMAT_FLAG_PREFIX_SPACE;                   \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("+123.5")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesPrefixSpace, (                                                       \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 123.5 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_PREFIX_SPACE;                                                     \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString(" 123.5")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesGroups, (                                                            \
		string		   Buffer = LString(12);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 1234567 } };                          \
		Format.Type = FSTRING_FORMAT_FLAG_SEPARATE_GROUPS;                                                  \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1,234,567.0")) == 0);                                            \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesPadZero, (                                                           \
		string		   Buffer = LString(12);                                                                \
		fstring_format Format = { .Width = 11, .Precision = 1, .Value = { .Float = -123.5 } };              \
		Format.Type = FSTRING_FORMAT_FLAG_SEPARATE_GROUPS | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;              \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("-0,000,123.5")) == 0);                                           \
	))                                                                                                      \
	TEST(FString_WriteFloat, StdHandlesLeftJustify, (                                                       \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Width = 10, .Precision = 1, .Value = { .Float = 123 } };                 \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                 \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123.0     ")) == 0);                                             \
	))                                                                                                      \
	TEST(FString_WriteFloat, ReportsBufferTooSmall, (                                                       \
		string		   Buffer = LString(9);                                                                 \
		fstring_format Format = { .Width = 10, .Precision = 1, .Value = { .Float = 123 } };                 \
		Format.Type = FSTRING_FORMAT_FLAG_LEFT_JUSTIFY | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;                 \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_BUFFER_TOO_SMALL);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesZero, (                                                              \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 0 } };                                \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("0.0e+00")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesDefaultPrecision, (                                                  \
		string		   Buffer = LString(12);                                                                \
		fstring_format Format = { .Precision = -1, .Value = { .Float = 0.000732421875 } };                  \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("7.324219e-04")) == 0);                                           \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesPrecisionZero, (                                                     \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 0, .Value = { .Float = 100 } };                              \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1e+02")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesUppercase, (                                                         \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 2, .Value = { .Float = 123.5 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP | FSTRING_FORMAT_FLAG_UPPERCASE;                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1.24E+02")) == 0);                                               \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesRoundedExtraDigit, (                                                 \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 4, .Value = { .Float = 999.999 } };                          \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1.0000e+03")) == 0);                                             \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesLargeExponent, (                                                     \
		string		   Buffer = LString(330);                                                               \
		fstring_format Format = { .Precision = 308, .Value = { .Float = -1.7976931348623157e308 } };        \
		Format.Width = 319;                                                                                 \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP;                                                        \
		Format.Type |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;             \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		c08 *Expected = "-0,001.79769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881250404026184124858368e+308"; \
		Assert(String_Cmp(Buffer, CString(Expected)) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, ExpHandlesSmallExponent, (                                                     \
		string		   Buffer = LString(770);                                                               \
		fstring_format Format = { .Value = { .Float = R64_CREATE(1, R64_EXPONENT_MIN, 1) } };               \
		Format.Precision = 752;                                                                             \
		Format.Width = 763;                                                                                 \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_EXP;                                                        \
		Format.Type |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS | FSTRING_FORMAT_FLAG_PAD_WITH_ZERO;             \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		c08 *Expected = "-0,004.94065645841246544176568792868221372365059802614324764425585682500675507270208751865299836361635992379796564695445717730926656710355939796398774796010781878126300713190311404527845817167848982103688718636056998730723050006387409153564984387312473397273169615140031715385398074126238565591171026658556686768187039560310624931945271591492455329305456544401127480129709999541931989409080416563324524757147869014726780159355238611550134803526493472019379026810710749170333222684475333572083243193609238289345836806010601150616980975307834227731832924790498252473077637592724787465608477820373446969953364701797267771758512566055119913150489110145103786273816725095583738973359899366480994116420570263709027924276754456522908753868250641971826553344726562500e-324"; \
		Assert(String_Cmp(Buffer, CString(Expected)) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsExpPastPrecisionAndRounds, (                                         \
		string		   Buffer = LString(20);                                                                \
		fstring_format Format = { .Precision = 6, .Value = { .Float = 1234567.5 } };                        \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1.23457e+06")) == 0);                                            \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitHandlesZero, (                                                              \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 1, .Value = { .Float = 0 } };                                \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("0")) == 0);                                                      \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitDefaultsPrecisionToOne, (                                                   \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = -1, .Value = { .Float = 10 } };                              \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1e+01")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitTreatsZeroPrecisionAsOne, (                                                 \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 0, .Value = { .Float = 10 } };                               \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1e+01")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsExpPastPrecisionAndTrimsTrailingZeroes, (                            \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 6, .Value = { .Float = 1000000 } };                          \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1e+06")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsStdUnderPrecision, (                                                 \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 6, .Value = { .Float = 123450 } };                           \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123450")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsStdUnderPrecisionAndTrimsTrailingZeroes, (                           \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Precision = 6, .Value = { .Float = 123.5 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123.5")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsExpUnderENegativeFourAndTrimsTrailingZeroes, (                       \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Value = { .Float = 0.00009 } };                                          \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("9e-05")) == 0);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsFitOverENegativeFourAndTrimsTrailingZeroes, (                        \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Value = { .Float = 0.0001 } };                                           \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("0.0001")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitSelectsStdUnderENegativeFourIfItRoundsUp, (                                 \
		string		   Buffer = LString(10);                                                                \
		fstring_format Format = { .Value = { .Float = 0.000099999 } };                                      \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT;                                                        \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("0.0001")) == 0);                                                 \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitHandlesSpecifyRadixForStd, (                                                \
		string		   Buffer = LString(20);                                                                \
		fstring_format Format = { .Precision = 6, .Value = { .Float = 123.5 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT | FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                    \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("123.500")) == 0);                                                \
	))                                                                                                      \
	TEST(FString_WriteFloat, FitHandlesSpecifyRadixForExp, (                                                \
		string		   Buffer = LString(20);                                                                \
		fstring_format Format = { .Precision = 3, .Value = { .Float = 10000 } };                            \
		Format.Type = FSTRING_FORMAT_FLAG_FLOAT_FIT | FSTRING_FORMAT_FLAG_SPECIFY_RADIX;                    \
		fstring_format_status Status = FString_WriteFloat(&Format, Buffer);                                 \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CString("1.00e+04")) == 0);                                               \
	))                                                                                                      \
	TEST(FString_WriteFormat, DelegatesByType, (                                                            \
		string Buffer = LString(10);                                                                        \
		fstring_format Format = { .Value = { .Unsigned = 0xABCD } };                                        \
		Format.Type = FSTRING_FORMAT_TYPE_U16;                                                              \
		fstring_format_status Status = FString_WriteFormat(&Format, Buffer);                                \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("43981")) == 0);                                                 \
		Buffer.Length = 10;                                                                                 \
		Format.ActualWidth = 0;                                                                             \
		Format.Type = FSTRING_FORMAT_TYPE_PTR;                                                              \
		Status = FString_WriteFormat(&Format, Buffer);                                                      \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("0xabcd")) == 0);                                                \
		Buffer.Length = 10;                                                                                 \
		Format.ActualWidth = 0;                                                                             \
		Format.Type = FSTRING_FORMAT_TYPE_CHR;                                                              \
		Buffer.Encoding = STRING_ENCODING_UTF8;                                                             \
		Status = FString_WriteFormat(&Format, Buffer);                                                      \
		Buffer.Length = Format.ActualWidth;                                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(String_Cmp(Buffer, CStringL("\xc3\x8d")) == 0);                                              \
	))                                                                                                      \
	TEST(FString_WriteFormat, HandlesNoWrite, (                                                             \
		string Buffer = EString();                                                                          \
		fstring_format Format = { .Value = { .Unsigned = 0xABCD } };                                        \
		Format.Type = FSTRING_FORMAT_TYPE_U16 | FSTRING_FORMAT_FLAG_NO_WRITE;                               \
		fstring_format_status Status = FString_WriteFormat(&Format, Buffer);                                \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
		Assert(Format.ActualWidth == 0);                                                                    \
	))                                                                                                      \
	TEST(FString_WriteFormat, PropagatesError, (                                                            \
		string Buffer = LString(0);                                                                         \
		fstring_format Format = { .Value = { .Unsigned = 0xABCD } };                                        \
		Format.Type = FSTRING_FORMAT_TYPE_U16;                                                              \
		fstring_format_status Status = FString_WriteFormat(&Format, Buffer);                                \
		Assert(Status == FSTRING_FORMAT_BUFFER_TOO_SMALL);                                                  \
	))                                                                                                      \
	TEST(FString_WriteFormat, ReportsInvalidType, (                                                         \
		string Buffer = LString(60);                                                                        \
		fstring_format Format = { 0 };                                                                      \
		fstring_format_status Status = FString_WriteFormat(&Format, Buffer);                                \
		Assert(Status == FSTRING_FORMAT_TYPE_INVALID);                                                      \
	))                                                                                                      \
	TEST(FString_WriteFormats, WritesMultipleFormats, (                                                     \
		s32 Num = -1;                                                                                       \
		string Str = CStringL("Jimmy");                                                                     \
		string Format = CStringL("Hello, %s! Your lucky number today%n is %d%%!");                          \
		fstring_format Formats[3] = {                                                                       \
			{ .Value = { .String = &Str }, .SpecifierString = { .Text = Format.Text + 7, .Length = 2 } },   \
			{ .Value = { .Pointer = &Num }, .SpecifierString = { .Text = Format.Text + 34, .Length = 2 } }, \
			{ .Value = { .Signed = -192 }, .SpecifierString = { .Text = Format.Text + 40, .Length = 2 } }   \
		};                                                                                                  \
		Formats[0].Type = FSTRING_FORMAT_TYPE_STR;                                                          \
		Formats[1].Type = FSTRING_FORMAT_TYPE_QUERY32;                                                      \
		Formats[2].Type = FSTRING_FORMAT_TYPE_S32;                                                          \
		string Buffer = EString();                                                                          \
		fstring_format_list FormatList = { .FormatString = Format, .FormatCount = 3, .Formats = Formats };  \
		fstring_format_status Status = FString_WriteFormats(&FormatList, Buffer);                           \
		Assert(Status == FSTRING_FORMAT_BUFFER_TOO_SMALL);                                                  \
		Assert(Num == 37);                                                                                  \
		Assert(FormatList.TotalTextSize == 47);                                                             \
		Buffer = LString(60);                                                                               \
		Status = FString_WriteFormats(&FormatList, Buffer);                                                 \
		Assert(Status == FSTRING_FORMAT_VALID);                                                             \
	))                                                                                                      \
	TEST(FString_WriteFormats, PropagatesTypeError, (                                                       \
		string Format = CStringL("Hello, %s!");                                                             \
		fstring_format Formats[1] = { { .SpecifierString = { .Text = Format.Text + 7, .Length = 2 } } };    \
		string Buffer = LString(10);                                                                        \
		fstring_format_list FormatList = { .FormatString = Format, .FormatCount = 1, .Formats = Formats };  \
		fstring_format_status Status = FString_WriteFormats(&FormatList, Buffer);                           \
		Assert(Status == FSTRING_FORMAT_TYPE_INVALID);                                                      \
		Assert(FormatList.TotalTextSize == 7);                                                              \
	))                                                                                                      \
	TEST(FString, TiesEverythingTogether, (                                                                 \
		s32 Query = -1, Num = -192;                                                                         \
		string Name = CStringL("Jimmy");                                                                    \
		string Format = CStringL("Hello, %s! Your lucky number today%n is %d%%!");                          \
		string Result = FString(Format, Name, &Query, Num);                                                 \
		Assert(String_Cmp(Result, CStringL("Hello, Jimmy! Your lucky number today is -192%!")) == 0);       \
		Assert(Query == 37);                                                                                \
	))                                                                                                      \
	TEST(FString, HandlesEncodedFormatString, (                                                             \
		s32 Query = -1, Num = -192;                                                                         \
		string Name = CStringL("Jimmy");                                                                    \
		string Format = CStringL_UTF32("Hello, %s! Your lucky number today%n is %d%%!");                    \
		string Expected = CStringL_UTF32("Hello, Jimmy! Your lucky number today is -192%!");                \
		string Result = FString(Format, Name, &Query, Num);                                                 \
		Assert(Result.Encoding == STRING_ENCODING_UTF32);                                                   \
		Assert(String_Cmp(Result, Expected) == 0);                                                          \
		Assert(Query == 148);                                                                               \
	))                                                                                                      \
	TEST(FString, HandlesNullTerminator, (                                                                  \
		string Format = CNStringL("%d");                                                                    \
		string Result = FString(Format, 1);                                                                 \
		Assert(String_Cmp(Result, CNStringL("1")) == 0);                                                    \
	))                                                                                                      \
	TEST(FString, HandlesNoFormats, (                                                                       \
		string Format = CStringL("Hello! Your have no lucky number today. :(");                             \
		string Result = FString(Format);                                                                    \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Assert(Format.Text != Result.Text);                                                                 \
	))                                                                                                      \
	TEST(FString, HandlesEmptyString, (                                                                     \
		string Result = FString(EString());                                                                 \
		Assert(String_Cmp(Result, EString()) == 0);                                                         \
	))                                                                                                      \
	/*TEST(FString, HandlesInvalidStrings, (                                                                  \
		string Format = CStringL("Hello, %-y! Today's temperature is %d.");                                 \
		string Result = FString(Format, CStringL("Jimmy"), 35);                                             \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Format = CStringL("Hello, %");                                                                      \
		Result = FString(Format, CStringL("Jimmy"), 35);                                                    \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Format = CStringL("Hello, %-s! Today's temperature is %2147483648$d.");                             \
		Result = FString(Format, CStringL("Jimmy"), 35);                                                    \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Format = CStringL("Hello, %1$s! Today's temperature is %#d.");                                      \
		Result = FString(Format, CStringL("Jimmy"), 35);                                                    \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Format = CStringL("Hello, %1$s! Today's temperature is %1$d.");                                     \
		Result = FString(Format, CStringL("Jimmy"), 35);                                                    \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Format = CStringL("Hello, %1$s! Today's temperature is %3$d %4$c.");                                \
		Result = FString(Format, CStringL("Jimmy"), 35, 'c');                                               \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
		Format = CStringL("Hello, %ls!");                                                                   \
		Result = FString(Format, CStringL("Jimmy"));                                                        \
		Assert(String_Cmp(Result, Format) == 0);                                                            \
	))*/                                                                                                      \
	//
// clang-format on
