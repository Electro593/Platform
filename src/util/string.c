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
#include <util/bigint.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>

/// @brief Status code for FString operations, such as parsing and indexing
/// errors.
typedef enum fstring_format_status {
	/// @brief The format was valid and parsed successfully.
	FSTRING_FORMAT_VALID,

	/// @brief A number wasn't found and thus couldn't be parsed. This will most
	/// likely be caused by
	/// a period without an asterisk or precision number following it.
	FSTRING_FORMAT_INT_NOT_PRESENT,

	/// @brief A number in the format, such as width, precision, or an index,
	/// was too large to fit
	/// within a U32. This will most likely be caused by the format extending
	/// past where it was
	/// intended to end.
	FSTRING_FORMAT_INT_OVERFLOW,

	/// @brief A param index wasn't found when it was expected to be. This
	/// occurs if the index
	/// number was present but it wasn't followed by '$'. Additionally, it can
	/// occur if not all
	/// index specifiers are used, such as if you reference 1$ and 3$ but never
	/// 2$.
	FSTRING_FORMAT_INDEX_NOT_PRESENT,

	/// @brief The usage of param indexes was inconsistent within the format
	/// string. Indexes are
	/// all-or-nothing, so either all values, variable widths, and variable
	/// precisions use
	/// them, or none do.
	FSTRING_FORMAT_INDEX_INCONSISTENT,

	/// @brief A format type didn't match a valid pattern, such as 'hhx' or
	/// 'Lc'. See
	/// `FString_ParseFormatType` for the regex of accepted types
	FSTRING_FORMAT_TYPE_INVALID,

	/// @brief An index was referenced with different types. This can occur, for
	/// example, if you use a param as both a width and a non-S32 value.
	FSTRING_FORMAT_PARAM_REDEFINED,

	/// @brief The provided output buffer was too small to contain the fully
	/// formatted output.
	FSTRING_FORMAT_BUFFER_TOO_SMALL,

	/// @brief The requested feature isn't yet implemented. Sorry!
	FSTRING_FORMAT_NOT_IMPLEMENTED,
} fstring_format_status;

/// @brief Data type and flags of a format specifier. Values
/// `FSTRING_FORMAT_SIZE_*` are used internally for the type parser state
/// machine; only `TYPE_*` and `FLAG_*` values are relevant beyond that case.
typedef enum fstring_format_type {
	FSTRING_FORMAT_NONE = 0,

	FSTRING_FORMAT_SIZE_INITIAL	  = 1,
	FSTRING_FORMAT_SIZE_HALFHALF  = 2,
	FSTRING_FORMAT_SIZE_HALF	  = 3,
	FSTRING_FORMAT_SIZE_LONG	  = 4,
	FSTRING_FORMAT_SIZE_LONGLONG  = 5,
	FSTRING_FORMAT_SIZE_EXTRALONG = 6,
	FSTRING_FORMAT_SIZE_SIZE	  = 7,
	FSTRING_FORMAT_SIZE_SPEC	  = 8,
	FSTRING_FORMAT_SIZE_FASTSPEC  = 9,
	FSTRING_FORMAT_SIZE_SPEC1	  = 10,
	FSTRING_FORMAT_SIZE_SPEC3	  = 11,
	FSTRING_FORMAT_SIZE_SPEC6	  = 12,
	FSTRING_FORMAT_SIZE_SPEC8	  = 13,
	FSTRING_FORMAT_SIZE_SPEC16	  = 14,
	FSTRING_FORMAT_SIZE_SPEC32	  = 15,
	FSTRING_FORMAT_SIZE_SPEC64	  = 16,

	/// @brief An easy barrier to check whether parsing is complete. All valid
	/// types are numbered above this, and all intermediate types are below.
	FSTRING_FORMAT_SIZE_DONE = 17,

	FSTRING_FORMAT_TYPE_S08		= 32,
	FSTRING_FORMAT_TYPE_U08		= 33,
	FSTRING_FORMAT_TYPE_S16		= 34,
	FSTRING_FORMAT_TYPE_U16		= 35,
	FSTRING_FORMAT_TYPE_S32		= 36,
	FSTRING_FORMAT_TYPE_U32		= 37,
	FSTRING_FORMAT_TYPE_S64		= 38,
	FSTRING_FORMAT_TYPE_U64		= 39,
	FSTRING_FORMAT_TYPE_SSIZE	= 40,
	FSTRING_FORMAT_TYPE_USIZE	= 41,
	FSTRING_FORMAT_TYPE_R64		= 42,
	FSTRING_FORMAT_TYPE_CHR		= 43,
	FSTRING_FORMAT_TYPE_STR		= 44,
	FSTRING_FORMAT_TYPE_PTR		= 45,
	FSTRING_FORMAT_TYPE_B08		= 46,
	FSTRING_FORMAT_TYPE_QUERY16 = 47,
	FSTRING_FORMAT_TYPE_QUERY32 = 48,
	FSTRING_FORMAT_TYPE_QUERY64 = 49,

	FSTRING_FORMAT_TYPE_MASK = 0x3F,

	FSTRING_FORMAT_FLAG_PARAM_WIDTH		= 0x40,
	FSTRING_FORMAT_FLAG_PARAM_PRECISION = 0x80,

	FSTRING_FORMAT_FLAG_INT_DEC = 0x0,
	FSTRING_FORMAT_FLAG_INT_BIN = 0x100,
	FSTRING_FORMAT_FLAG_INT_OCT = 0x200,
	FSTRING_FORMAT_FLAG_INT_HEX = 0x400,

	FSTRING_FORMAT_FLAG_FLOAT_STD = 0x0,
	FSTRING_FORMAT_FLAG_FLOAT_EXP = 0x100,
	FSTRING_FORMAT_FLAG_FLOAT_FIT = 0x200,
	FSTRING_FORMAT_FLAG_FLOAT_HEX = 0x400,

	FSTRING_FORMAT_FLAG_CHR_BYTE = 0x0,
	FSTRING_FORMAT_FLAG_CHR_WIDE = 0x100,

	FSTRING_FORMAT_FLAG_UPPERCASE		= 0x000800,
	FSTRING_FORMAT_FLAG_LEFT_JUSTIFY	= 0x001000,
	FSTRING_FORMAT_FLAG_PAD_WITH_ZERO	= 0x002000,
	FSTRING_FORMAT_FLAG_SEPARATE_GROUPS = 0x004000,
	FSTRING_FORMAT_FLAG_SPECIFY_RADIX	= 0x008000,
	FSTRING_FORMAT_FLAG_PREFIX_SIGN		= 0x010000,
	FSTRING_FORMAT_FLAG_PREFIX_SPACE	= 0x020000,
	FSTRING_FORMAT_FLAG_NO_WRITE		= 0x040000,
} fstring_format_type;

/// @brief Union representing a parameter passed into `FString`. Before the
/// variadic args are interpreted, this contains the expected type of the param.
/// Afterward, it contains the param's value.
typedef union fstring_param {
	fstring_format_type Type;

	b08		Bool;
	c32		Char;
	ssize	Signed;
	usize	Unsigned;
	r64		Float;
	vptr	Pointer;
	string *String;
} fstring_param;

/// @brief Structure containing the complete definition of a format specifier:
/// type, flags, width, precision, and optionally indexes.
typedef struct fstring_format {
	fstring_format_type Type;

	union {
		fstring_param Value;
		s32			  ValueIndex;
	};

	union {
		s32 Width;
		s32 WidthIndex;
	};

	union {
		s32 Precision;
		s32 PrecisionIndex;
	};

	string SpecifierString;
	usize  ActualWidth;
} fstring_format;

/// @brief Structure containing all formats found within a format string, as
/// well as an ordered list of parameters and, if necessary, their backing data.
/// Most fields are internal and should be ignored, but `FormatString` and
/// `TotalTextSize` can be read for error handling and buffer allocation
/// respectively.
typedef struct fstring_format_list {
	string FormatString;

	usize			FormatCount;
	usize			ParamCount;
	fstring_format *Formats;

	usize ExtraDataSize;
	vptr  ExtraData;

	/// @brief This field contains the total size of the formatted string being
	/// written.
	usize TotalTextSize;
} fstring_format_list;

/***************************************************************************\
|  SECTION: String Construction                                             |
|---------------------------------------------------------------------------|
|  Handles creating and allocating strings.                                 |
\***************************************************************************/

string
CLEString(vptr Text, usize Length, string_encoding Encoding)
{
	Assert(Encoding < STRING_ENCODING_COUNT);

	string String;
	String.Text		= Text;
	String.Encoding = Encoding;
	String.Length	= Length;

	String_Recount(&String);
	return String;
}

string
CString(c08 *Text)
{
	if (!Text) return EString();
	usize Length = Mem_BytesUntil((u08 *) Text, 0);
	return CLEString(Text, Length, STRING_ENCODING_ASCII);
}

string
CNString(c08 *Text)
{
	if (!Text) return EString();
	usize Length = Mem_BytesUntil((u08 *) Text, 0) + 1;
	return CLEString(Text, Length, STRING_ENCODING_ASCII);
}

string
HString(heap *Heap, c08 *Text)
{
	usize Length = Mem_BytesUntil((u08 *) Text, 0);
	c08	 *HText	 = Heap_AllocateA(Heap, Length + 1);
	return CLEString(HText, Length, STRING_ENCODING_ASCII);
}

string
LString(usize Length)
{
	c08 *Text = Stack_Allocate(Length);
	return CLEString(Text, Length, STRING_ENCODING_ASCII);
}

/***************************************************************************\
|  SECTION: String Operations                                               |
|---------------------------------------------------------------------------|
|  Handles parsing, combining, and modifying strings.                       |
\***************************************************************************/

string
String_TrimWhitespace(string Str)
{
	b08	   FoundStart = FALSE;
	string Start	  = Str;
	string End		  = Str;

	STRING_FOREACH (I, C, Cursor, Str) {
		if (C == ' ' || C == '\t' || C == '\v' || C == '\r' || C == '\n')
			continue;
		End = Cursor;

		if (!FoundStart) {
			FoundStart = TRUE;
			Start	   = Cursor;
		}
	}

	if (!FoundStart) return EString();

	String_NextCodepoint(&End);
	Start.Length -= End.Length;
	Start.Count	  = 0;
	return Start;
}

usize
String_FindCharFromLeft(string Str, c32 Target)
{
	STRING_FOREACH (I, C, Cursor, Str)
		if (C == Target) return (usize) (Cursor.Text - Str.Text);
	return (usize) -1;
}

string
String_SplitLeftByCodepoint(string *Str, c32 Codepoint)
{
	string Left = *Str;

	STRING_FOREACH (I, C, Cursor, Left) {
		if (C == Codepoint) {
			*Str = Cursor;
			String_NextCodepoint(Str);

			Left.Length = (usize) (Cursor.Text - Left.Text);
			Left.Count	= I;
			return Left;
		}
	}

	Str->Length = 0;
	Str->Count	= 0;
	Str->Text	= Left.Text + Left.Length;
	return Left;
}

b08
String_BeginsWith(string Str, string Target)
{
	while (Str.Length && Target.Length) {
		u32 A = String_NextCodepoint(&Str);
		u32 B = String_NextCodepoint(&Target);
		if (A != B) return FALSE;
	}

	return Str.Length >= Target.Length;
}

usize
String_Cpy(string Dest, string Src)
{
	usize Written = 0;
	while (Dest.Length && Src.Length) {
		u32	  Codepoint	 = String_NextCodepoint(&Src);
		usize Delta		 = String_WriteCodepoint(Dest, Codepoint);
		Written			+= String_BumpBytes(&Dest, Delta);
	}
	return Written;
}

usize
String_Fill(string Dest, u32 Codepoint, usize Count)
{
	usize Written = 0;
	for (usize I = 0; I < Count && Dest.Length; I++) {
		usize Delta	 = String_WriteCodepoint(Dest, Codepoint);
		Written		+= String_BumpBytes(&Dest, Delta);
	}
	return Written;
}

usize
String_Hash(string S)
{
	u32 Hash = 5381;
	for (usize I = 0; I < S.Length; I++) Hash = (Hash << 5) + Hash + S.Text[I];
	return Hash;
}

usize
String_HashPtr(string *S, vptr _)
{
	if (!S) return 5381;
	return String_Hash(*S);
}

s08
String_Cmp(string A, string B)
{
	usize L1 = A.Length, L2 = B.Length;
	usize L	  = L1 < L2 ? L1 : L2;
	s08	  Cmp = Mem_Cmp((u08 *) A.Text, (u08 *) B.Text, L);

	if (L1 == L2 || Cmp) return Cmp;
	if (L1 < L2) return -1;
	return 1;
}

s08
String_CmpPtr(string *A, string *B, vptr _)
{
	if (!A) {
		if (!B) return 0;
		return -1;
	} else if (!B) return 1;
	return String_Cmp(*A, *B);
}

b08
String_TryParseS32(string String, s32 *NumOut)
{
	if (!String.Text || !String.Length) return FALSE;

	s32 Total = 0;

	b08 Negative = String.Text[0] == '-';
	if (Negative && String.Length == 1) return FALSE;
	for (usize I = Negative; I < String.Length; I++)
		if (String.Text[I] < '0' || String.Text[I] > '9') return FALSE;

	if (Negative)
		for (usize I = Negative; I < String.Length; I++)
			Total = Total * 10 - (String.Text[I] - '0');
	else
		for (usize I = Negative; I < String.Length; I++)
			Total = Total * 10 + (String.Text[I] - '0');

	*NumOut = Total;
	return TRUE;
}

/***************************************************************************\
|  SECTION: Encoding Operations                                             |
|---------------------------------------------------------------------------|
|  Handles interpreting codepoints and transcoding.                         |
\***************************************************************************/

usize
String_BumpBytes(string *String, usize Amount)
{
	if (!String || !String->Text) return 0;
	if (String->Length < Amount) Amount = String->Length;
	String->Length -= Amount;
	String->Text   += Amount;
	String->Count	= 0;
	return Amount;
}

usize
String_BumpCodepoints(string *String, usize Amount)
{
	if (!String || !String->Text) return 0;
	usize I = 0;
	for (; I < Amount && String->Length; I++) String_NextCodepoint(String);
	return I;
}

u32
String_NextCodepoint(string *String)
{
	if (!String || !String->Text || !String->Length) return 0;

	u32 B1, B2, B3, B4;
	u32 Codepoint = 0xFFFD;
	u32 Delta	  = 1;

	switch (String->Encoding) {
		case STRING_ENCODING_ASCII:
			B1		  = (u08) String->Text[0];
			Codepoint = B1 & 0x7F;
			break;

		case STRING_ENCODING_UTF8:
			B1 = (u08) String->Text[0];
			B2 = String->Length < 2 ? 0 : (u08) String->Text[1];
			B3 = String->Length < 3 ? 0 : (u08) String->Text[2];
			B4 = String->Length < 4 ? 0 : (u08) String->Text[3];
			switch (B1) {
				case 0x00 ... 0x7F: Codepoint = B1; break;

				case 0xC2 ... 0xDF:
					if (B2 >= 0x80 && B2 <= 0xBF) {
						Delta	  = 2;
						Codepoint = ((B1 & 0x1F) << 6) | ((B2 & 0x3F) << 0);
					}
					break;

				case 0xE0 ... 0xEF:
					if ((B2 >= 0x80 && B2 <= 0xBF)
						&& (B1 != 0xE0 || B2 >= 0xA0)
						&& (B1 != 0xED || B2 <= 0x9F))
					{
						if (B3 < 0x80 || B3 > 0xBF) {
							Delta = 2;
						} else {
							Delta	  = 3;
							Codepoint = ((B1 & 0x0F) << 12)
									  | ((B2 & 0x3F) << 6)
									  | ((B3 & 0x3F) << 0);
						}
					}
					break;

				case 0xF0 ... 0xF4:
					if ((B2 >= 0x80 && B2 <= 0xBF)
						&& (B1 != 0xF0 || B2 >= 0x90)
						&& (B1 != 0xF4 || B2 <= 0x8F))
					{
						if (B3 < 0x80 || B3 > 0xBF) {
							Delta = 2;
						} else if (B4 < 0x80 || B4 > 0xBF) {
							Delta = 3;
						} else {
							Delta	  = 4;
							Codepoint = ((B1 & 0x07) << 18)
									  | ((B2 & 0x3F) << 12)
									  | ((B3 & 0x3F) << 6)
									  | ((B4 & 0x3F) << 0);
						}
					}
					break;
			}
			break;

		case STRING_ENCODING_UTF16:
			B1	  = String->Length < 2 ? 0 : (u16) String->Text16[0];
			B2	  = String->Length < 4 ? 0 : (u16) String->Text16[1];
			Delta = 2;
			if (String->Length < 2) Delta = String->Length;
			else if (B1 >= 0xD800 && B1 <= 0xDFFF) {
				if (B1 <= 0xDBFF && B2 >= 0xDC00 && B2 <= 0xDFFF) {
					Codepoint = 0x10000 + ((B1 - 0xD800) << 10) + (B2 - 0xDC00);
					Delta	  = 4;
				}
			} else {
				Codepoint = B1;
			}
			break;

		case STRING_ENCODING_UTF32:
			B1	  = String->Length < 4 ? 0 : (u32) String->Text32[0];
			Delta = 4;
			if (String->Length < 4) Delta = String->Length;
			else if (B1 <= 0x10FFFF && (B1 < 0xD800 || B1 > 0xDFFF))
				Codepoint = B1;
			break;

		default: Assert(FALSE, "Unknown encoding format"); return 0;
	}

	usize Count = String->Count > 0 ? String->Count - 1 : 0;
	String_BumpBytes(String, Delta);
	String->Count = Count;
	return Codepoint;
}

u32
String_PeekCodepoint(string *String)
{
	if (!String) return 0;
	string Dummy = *String;
	return String_NextCodepoint(&Dummy);
}

usize
String_WriteCodepoint(string String, u32 Codepoint)
{
	usize Length = String.Text ? String.Length : 0;
	if (Codepoint > 0x10FFFF || (Codepoint >= 0xD800 && Codepoint <= 0xDFFF))
		Codepoint = 0xFFFD;

	switch (String.Encoding) {
		case STRING_ENCODING_ASCII:
			if (Codepoint <= 0x7F) {
				if (Length >= 1) String.Text[0] = Codepoint;
				return 1;
			}
			return 0;

		case STRING_ENCODING_UTF8:
			if (Codepoint <= 0x7F) {
				if (Length >= 1) String.Text[0] = Codepoint & 0x7F;
				return 1;
			} else if (Codepoint <= 0x7FF) {
				if (Length >= 2) {
					String.Text[0] = 0xC0 | ((Codepoint >> 6) & 0x1F);
					String.Text[1] = 0x80 | (Codepoint & 0x3F);
				}
				return 2;
			} else if (Codepoint <= 0xFFFF) {
				if (Length >= 3) {
					String.Text[0] = 0xE0 | ((Codepoint >> 12) & 0x0F);
					String.Text[1] = 0x80 | ((Codepoint >> 6) & 0x3F);
					String.Text[2] = 0x80 | (Codepoint & 0x3F);
				}
				return 3;
			} else {
				if (Length >= 4) {
					String.Text[0] = 0xF0 | ((Codepoint >> 18) & 0x07);
					String.Text[1] = 0x80 | ((Codepoint >> 12) & 0x3F);
					String.Text[2] = 0x80 | ((Codepoint >> 6) & 0x3F);
					String.Text[3] = 0x80 | (Codepoint & 0x3F);
				}
				return 4;
			}

		case STRING_ENCODING_UTF16:
			if (Codepoint <= 0xFFFF) {
				if (Length >= 2) String.Text16[0] = Codepoint;
				return 2;
			} else {
				if (Length >= 4) {
					Codepoint		 -= 0x10000;
					String.Text16[0]  = 0xD800 | ((Codepoint >> 10) & 0x3FF);
					String.Text16[1]  = 0xDC00 | (Codepoint & 0x3FF);
				}
				return 4;
			}

		case STRING_ENCODING_UTF32:
			if (Length >= 4) String.Text32[0] = Codepoint;
			return 4;

		default: Assert(FALSE, "Unknown encoding format"); return 0;
	}
}

void
String_Recount(string *String)
{
	if (!String) return;
	if (!String->Text || !String->Length) {
		String->Count = 0;
		return;
	}
	if (String->Encoding == STRING_ENCODING_ASCII) {
		String->Count = String->Length;
		return;
	}

	String->Count = 0;
	string Cursor = *String;
	while (Cursor.Length) {
		String_NextCodepoint(&Cursor);
		String->Count++;
	}
}

usize
String_GetCount(string *String)
{
	if (!String) return 0;
	if (!String->Count) String_Recount(String);
	return String->Count;
}

usize
String_GetCodepointLength(u32 Codepoint, string_encoding Encoding)
{ return String_WriteCodepoint((string){.Encoding = Encoding}, Codepoint); }

usize
String_GetTranscodedLength(string String, string_encoding Encoding)
{
	if (!String.Text) return 0;
	string EncodingStr	 = EString();
	EncodingStr.Encoding = Encoding;

	usize Length = 0;
	while (String.Length) {
		u32 Codepoint  = String_NextCodepoint(&String);
		Length		  += String_GetCodepointLength(Codepoint, Encoding);
	}
	return Length;
}

/***************************************************************************\
|  SECTION: Formatting Operations                                           |
|---------------------------------------------------------------------------|
|  Handles interpreting primitives as strings and string formatting.        |
\***************************************************************************/

/// @brief String descriptions for each format status, used for logging errors.
static string FStringFormatStatusDescriptions[] = {
	[FSTRING_FORMAT_VALID] = CStringL("The format specifier was valid"),
	[FSTRING_FORMAT_INT_NOT_PRESENT] = CStringL("Expected a number"),
	[FSTRING_FORMAT_INT_OVERFLOW]	 = CStringL("Number was too large"),
	[FSTRING_FORMAT_INDEX_NOT_PRESENT] =
		CStringL("Not all parameters were referenced"),
	[FSTRING_FORMAT_INDEX_INCONSISTENT] = CStringL(
		"Format strings cannot contain both indexed and non-indexed parameters"
	),
	[FSTRING_FORMAT_TYPE_INVALID]	 = CStringL("Invalid format type"),
	[FSTRING_FORMAT_PARAM_REDEFINED] = CStringL(
		"Format strings cannot specify an indexed parameter to be multiple "
		"types"
	),
	[FSTRING_FORMAT_BUFFER_TOO_SMALL] =
		CStringL("The provided output buffer was too small"),
	[FSTRING_FORMAT_NOT_IMPLEMENTED] =
		CStringL("The requested format isn't implemented yet"),
};

#define S(C, TYPE) [C - '1'] = FSTRING_FORMAT_##TYPE
/// @brief State machine for format type parsing. Each character is mapped into
/// a lookup table in the range '1'..'z'. Since this is a static table, it's
/// initialized to zero, so any invalid transition results in the invalid type
/// 0. At most 5 iterations are required to completely parse a type, such as
/// `wf64`, but in practice most will only require 1-3.
static fstring_format_type FStringFormatTypeStateMachine[]['z' - '1' + 1] =
	{
		// clang-format off
	[FSTRING_FORMAT_SIZE_INITIAL] = {
		S('h', SIZE_HALF),
		S('l', SIZE_LONG),
		S('q', SIZE_LONGLONG),
		S('L', SIZE_EXTRALONG),
		S('t', SIZE_SIZE),
		S('j', SIZE_SIZE),
		S('z', SIZE_SIZE),
		S('Z', SIZE_SIZE),
		S('w', SIZE_SPEC),
		S('d', TYPE_S32 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S32 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('f', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_STD),
		S('F', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_STD | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('e', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_EXP),
		S('E', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_EXP | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('g', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_FIT),
		S('G', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_FIT | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('a', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_HEX),
		S('A', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('c', TYPE_CHR | FSTRING_FORMAT_FLAG_CHR_BYTE),
		S('C', TYPE_CHR | FSTRING_FORMAT_FLAG_CHR_WIDE),
		S('s', TYPE_STR),
		S('S', TYPE_STR),
		S('p', TYPE_PTR),
		S('T', TYPE_B08),
		S('n', TYPE_QUERY32),
		S('m', TYPE_S32),
	},
	[FSTRING_FORMAT_SIZE_HALFHALF] = {
		S('d', TYPE_S08 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S08 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_HALF] = {
		S('h', SIZE_HALFHALF),
		S('d', TYPE_S16 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S16 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('n', TYPE_QUERY16),
	},
	[FSTRING_FORMAT_SIZE_LONG] = {
		S('l', SIZE_LONGLONG),
		S('d', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('c', TYPE_CHR | FSTRING_FORMAT_FLAG_CHR_WIDE),
		S('s', TYPE_STR),
		S('n', TYPE_QUERY64),
	},
	[FSTRING_FORMAT_SIZE_LONGLONG] = {
		S('d', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_EXTRALONG] = {
		S('d', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('f', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_STD),
		S('F', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_STD | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('e', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_EXP),
		S('E', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_EXP | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('g', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_FIT),
		S('G', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_FIT | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('a', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_HEX),
		S('A', TYPE_R64 | FSTRING_FORMAT_FLAG_FLOAT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_SIZE] = {
		S('d', TYPE_SSIZE | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_SSIZE | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_USIZE | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_USIZE | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_USIZE | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_USIZE | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_USIZE | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_USIZE | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_SPEC] = {
		S('f', SIZE_FASTSPEC),
		S('8', SIZE_SPEC8),
		S('1', SIZE_SPEC1),
		S('3', SIZE_SPEC3),
		S('6', SIZE_SPEC6),
	},
	[FSTRING_FORMAT_SIZE_FASTSPEC] = {
		S('8', SIZE_SPEC8),
		S('1', SIZE_SPEC1),
		S('3', SIZE_SPEC3),
		S('6', SIZE_SPEC6),
	},
	[FSTRING_FORMAT_SIZE_SPEC1] = {
		S('6', SIZE_SPEC16),
	},
	[FSTRING_FORMAT_SIZE_SPEC3] = {
		S('2', SIZE_SPEC32),
	},
	[FSTRING_FORMAT_SIZE_SPEC6] = {
		S('4', SIZE_SPEC64),
	},
	[FSTRING_FORMAT_SIZE_SPEC8] = {
		S('d', TYPE_S08 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S08 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U08 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_SPEC16] = {
		S('d', TYPE_S16 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S16 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U16 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_SPEC32] = {
		S('d', TYPE_S32 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S32 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U32 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
	[FSTRING_FORMAT_SIZE_SPEC64] = {
		S('d', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('i', TYPE_S64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('b', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN),
		S('B', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_BIN | FSTRING_FORMAT_FLAG_UPPERCASE),
		S('o', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_OCT),
		S('u', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_DEC),
		S('x', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX),
		S('X', TYPE_U64 | FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_UPPERCASE),
	},
		// clang-format on
};
#undef S

/// @brief Parse an unsigned decimal int from a format specifier, such as a
/// width, precision, or param index, and report whether it was valid, invalid,
/// or overflowed.
///
/// Regex: `[1-9][0-9]*`
/// @param[in,out] FormatCursor A cursor potentially pointing to the beginning
/// of a number in the format specifier. After return, this will point to the
/// first character after the number or the first invalid character encountered.
/// @param[out] IntOut A pointer to the resulting parsed int. Will only be
/// modified on success. May be null.
/// @return
/// - `FSTRING_FORMAT_VALID`: The number was parsed successfully.
///
/// - `FSTRING_FORMAT_INT_OVERFLOW`: The parsed number exceeds an s32.
///
/// - `FSTRING_FORMAT_INT_NOT_PRESENT`: No number was found, or the number
/// started with 0.
static fstring_format_status
FString_ParseFormatInt(string *FormatCursor, s32 *IntOut)
{
	// If the first character isn't a nonzero digit, fail.
	u32 Digit = String_PeekCodepoint(FormatCursor) - '1';
	if (Digit >= 9) return FSTRING_FORMAT_INT_NOT_PRESENT;

	// Otherwise, iterate until we hit a non-digit.
	s32 Int = 0;
	while ((Digit = String_PeekCodepoint(FormatCursor) - '0') < 10) {
		if (Int > (0x7FFFFFFF - Digit) / 10) return FSTRING_FORMAT_INT_OVERFLOW;
		Int = Int * 10 + Digit;
		String_BumpCodepoints(FormatCursor, 1);
	}

	if (IntOut) *IntOut = Int;
	return FSTRING_FORMAT_VALID;
}

/// @brief Extract a param index from a format specifier, and handle index usage
/// consistency accordingly. Note that param indexes cannot be 0.
///
/// Regex: `[1-9][0-9]*\\$`
/// @param[in,out] FormatCursor A cursor potentially pointing to the beginning
/// of a parameter index in the format specifier. After return, this will point
/// to the first character after the index on success, the first character after
/// the number on `FSTRING_FORMAT_INDEX_INVALID`, or the first invalid character
/// encountered otherwise.
/// @param[out] IndexOut A pointer to the resulting parsed index. Will be
/// modified as long as a valid number is parsed, regardless of whether the
/// index is valid. May be null.
/// @param[in,out] UseIndexes A pointer to a boolean dictating whether or not to
/// use indexes. If `SetIndexUsage` is true, this will be updated with whether
/// or not the index is valid, and parsing will succeed regardless of whether a
/// valid index was parsed. Otherwise, success is determined by whether index
/// usage matches the presence of an index. Cannot be null.
/// @param[in] SetIndexUsage A boolean indicating whether to modify or respect
/// the value in `UseIndexes`.
/// @return
/// - `FSTRING_FORMAT_VALID`: The index was successfully parsed.
///
/// - `FSTRING_FORMAT_INDEX_INCONSISTENT`: The index's presence doesn't match
/// the value in `UseIndexes` and `SetIndexUsage` is true.
///
/// - `FSTRING_FORMAT_INDEX_NOT_PRESENT`: A number was found, but it wasn't an
/// index.
///
/// - `FSTRING_FORMAT_INT_OVERFLOW`: A number was found, but it was too large.
static fstring_format_status
FString_ParseFormatIndex(
	string *FormatCursor,
	s32	   *IndexOut,
	b08	   *UseIndexes,
	b08		SetIndexUsage
)
{
	Assert(UseIndexes);

	s32 Index;

	fstring_format_status Status = FString_ParseFormatInt(FormatCursor, &Index);

	// Propagate the overflow error
	if (Status == FSTRING_FORMAT_INT_OVERFLOW) return Status;

	// There's no int, so we'll either report that we're not using indexes, or
	// fail.
	if (Status == FSTRING_FORMAT_INT_NOT_PRESENT) {
		if (SetIndexUsage) *UseIndexes = FALSE;
		else if (*UseIndexes) return FSTRING_FORMAT_INDEX_INCONSISTENT;
		return FSTRING_FORMAT_VALID;
	}

	// Update IndexOut since the number is valid
	if (IndexOut) *IndexOut = Index;

	// This is an index, so we'll either report that we're using indexes or
	// fail.
	if (String_PeekCodepoint(FormatCursor) == '$') {
		if (SetIndexUsage) *UseIndexes = TRUE;
		else if (!*UseIndexes) return FSTRING_FORMAT_INDEX_INCONSISTENT;
		String_BumpCodepoints(FormatCursor, 1);
		return FSTRING_FORMAT_VALID;
	}

	// This is a number, but not an index, so it's invalid.
	return FSTRING_FORMAT_INDEX_NOT_PRESENT;
}

/// @brief Extract flags from a format specifier, such as alignment, signage,
/// and notation. Flags may be repeated, though you should try not to, and
/// duplicates will be ignored.
///
/// Regex: `[\\-+ #'0_]*`
/// @param[in,out] FormatCursor A cursor potentially pointing to the beginning
/// of the list of flags in a format specifier. After return, this will point to
/// the first character after the flags or the first invalid character
/// encountered.
/// @param[out] FlagsOut A pointer to an enum representing the specifier's
/// flags. Only the flag bits will be modified, so it can point to an existing
/// specifier type for efficient storage. Cannot be null.
/// @return `FSTRING_FORMAT_VALID`.
static fstring_format_status
FString_ParseFormatFlags(string *FormatCursor, fstring_format_type *FlagsOut)
{
	// Run through and see if we find any flags. We'll accept duplicates to be
	// nice.
	while (1) {
		switch (String_PeekCodepoint(FormatCursor)) {
			case '-' : *FlagsOut |= FSTRING_FORMAT_FLAG_LEFT_JUSTIFY; break;
			case '+' : *FlagsOut |= FSTRING_FORMAT_FLAG_PREFIX_SIGN; break;
			case ' ' : *FlagsOut |= FSTRING_FORMAT_FLAG_PREFIX_SPACE; break;
			case '#' : *FlagsOut |= FSTRING_FORMAT_FLAG_SPECIFY_RADIX; break;
			case '\'': *FlagsOut |= FSTRING_FORMAT_FLAG_SEPARATE_GROUPS; break;
			case '0' : *FlagsOut |= FSTRING_FORMAT_FLAG_PAD_WITH_ZERO; break;
			case '_' : *FlagsOut |= FSTRING_FORMAT_FLAG_NO_WRITE; break;

			// If we encounter anything else, we're done parsing the flags.
			default	 : return FSTRING_FORMAT_VALID;
		}

		String_BumpCodepoints(FormatCursor, 1);
	}
}

/// @brief Traverse the state machine to extract the format specifier's type and
/// size.
///
/// Regex:
/// `(?:hh|ll|[hlLqtjzZ]|wf?(?:8|16|32|64))?[dibBouxX]|L?[fFeEgGaA]|l?[cs]|[hl]?n|[CSpTm]`
/// @param [in,out] FormatCursor A cursor potentially pointing to the beginning
/// of the type portion of the format specifier, such as "lld" or "hX". After
/// return, this will point to the first character after the specifier or the
/// first invalid character encountered.
/// @param [out] TypeOut A pointer to the resulting format type. Will only be
/// modified on success, and only the bits within `FSTRING_FORMAT_TYPE_MASK`
/// will be modified. May be null.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format type was parsed successfully.
///
/// - `FSTRING_FORMAT_TYPE_INVALID`: The string doesn't match any type
/// specifier.
static fstring_format_status
FString_ParseFormatType(string *FormatCursor, fstring_format_type *TypeOut)
{
	fstring_format_type State = FSTRING_FORMAT_SIZE_INITIAL;
	while (State < FSTRING_FORMAT_SIZE_DONE) {
		u32 Transition = String_PeekCodepoint(FormatCursor) - '1';

		// Get the next state from the transition table. All invalid transitions
		// return 0.
		State = Transition < 74
				  ? FStringFormatTypeStateMachine[State][Transition]
				  : 0;
		if (!State) return FSTRING_FORMAT_TYPE_INVALID;

		String_BumpCodepoints(FormatCursor, 1);
	}

	if (TypeOut) *TypeOut = (*TypeOut & ~FSTRING_FORMAT_TYPE_MASK) | State;
	return FSTRING_FORMAT_VALID;
}

/// @brief Parse a format specifier into a data structure, and report whether it
/// is valid or not.
/// @param[in,out] FormatCursor A cursor pointing to the beginning of a format
/// specifier. After return, this will point to the first character after the
/// specifier or the first invalid character encountered.
/// @param[out] FormatOut A pointer to a format structure representing the
/// specifier's type, flags, width, precision, and potentially param indexes.
/// May be null.
/// @param[in,out] UseIndexes A pointer to a boolean dictating whether or not to
/// use indexes. If `SetIndexUsage` is true, this will be updated with whether
/// or not indexes are used in this specifier. Otherwise, parsing will fail if
/// index usage does not match the value in `UseIndexes`. Cannot be null.
/// @param[in] SetIndexUsage A boolean indicating whether to modify or respect
/// the value in `UseIndexes`.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was successfully parsed.
///
/// - `FSTRING_FORMAT_INT_OVERFLOW`: A width, precision, or param index was too
/// large.
///
/// - `FSTRING_FORMAT_INDEX_INCONSISTENT`: Only if `SetIndexUsage` is false:
/// `UseIndexes` was true and a param's index was missing, or `UseIndexes` was
/// false and a param index was found.
///
/// - `FSTRING_FORMAT_TYPE_INVALID`: The format's size and type had an invalid
/// pattern.
static fstring_format_status
FString_ParseFormat(
	string		   *FormatCursor,
	fstring_format *FormatOut,
	b08			   *UseIndexes,
	b08				SetIndexUsage
)
{
	fstring_format_status Status;

	fstring_format Format = {0};
	Format.Precision	  = -1;	 // Default

	// The specifier starts at the '%' right before.
	Format.SpecifierString.Text		= FormatCursor->Text;
	Format.SpecifierString.Count	= 0;
	Format.SpecifierString.Encoding = FormatCursor->Encoding;
	String_BumpCodepoints(FormatCursor, 1);

	// First try to parse the first index
	Status = FString_ParseFormatIndex(
		FormatCursor,
		&Format.ValueIndex,
		UseIndexes,
		SetIndexUsage
	);
	if (Status == FSTRING_FORMAT_INDEX_NOT_PRESENT) {
		// This can still be valid if the number is actually a width.
		Format.Width	  = Format.ValueIndex;
		Format.ValueIndex = 0;
		goto precision;
	}
	if (Status != FSTRING_FORMAT_VALID) return Status;

	// Now for the flags
	Status = FString_ParseFormatFlags(FormatCursor, &Format.Type);
	if (Status != FSTRING_FORMAT_VALID) return Status;

	// Now for width. First, we check if it's provided by a param.
	if (String_PeekCodepoint(FormatCursor) == '*') {
		String_BumpCodepoints(FormatCursor, 1);

		Status = FString_ParseFormatIndex(
			FormatCursor,
			&Format.WidthIndex,
			UseIndexes,
			FALSE
		);
		if (Status != FSTRING_FORMAT_VALID) return Status;

		Format.Type |= FSTRING_FORMAT_FLAG_PARAM_WIDTH;
	} else {
		// It's not provided by an argument, so it's either a number or 0.
		Status = FString_ParseFormatInt(FormatCursor, &Format.Width);
		if (Status == FSTRING_FORMAT_INT_NOT_PRESENT) Format.Width = 0;
		else if (Status != FSTRING_FORMAT_VALID) return Status;
	}

precision:
	// Now for precision. We know it's present if there's a period.
	if (String_PeekCodepoint(FormatCursor) == '.') {
		String_BumpCodepoints(FormatCursor, 1);

		// Check if it's provided by a param
		if (String_PeekCodepoint(FormatCursor) == '*') {
			String_BumpCodepoints(FormatCursor, 1);

			Status = FString_ParseFormatIndex(
				FormatCursor,
				&Format.PrecisionIndex,
				UseIndexes,
				FALSE
			);
			if (Status != FSTRING_FORMAT_VALID) return Status;

			Format.Type |= FSTRING_FORMAT_FLAG_PARAM_PRECISION;
		} else {
			// It's not provided by an argument, so it's either a number or 0.
			Status = FString_ParseFormatInt(FormatCursor, &Format.Precision);
			if (Status == FSTRING_FORMAT_INT_NOT_PRESENT) Format.Precision = 0;
			else if (Status != FSTRING_FORMAT_VALID) return Status;
		}
	}

	// Finally, parse the size and type.
	Status = FString_ParseFormatType(FormatCursor, &Format.Type);
	if (Status != FSTRING_FORMAT_VALID) return Status;

	Format.SpecifierString.Length =
		(usize) FormatCursor->Text - (usize) Format.SpecifierString.Text;
	if (FormatOut) *FormatOut = Format;
	return FSTRING_FORMAT_VALID;
}

/// @brief Parse a format string into a data structure containing a list of
/// formats. The arrays are allocated via `Stack_Allocate`.
/// @param[in,out] FormatString A cursor pointing to the beginning of a format
/// string. After return, this will point to the original string or the first
/// invalid character encountered.
/// @param[out] FormatListOut A pointer to the resulting data structure with the
/// format list.
/// @return
/// - `FSTRING_FORMAT_VALID`: All formats were successfully parsed.
///
/// - `FSTRING_FORMAT_INT_OVERFLOW`: A width, precision, or param index was too
/// large.
///
/// - `FSTRING_FORMAT_INDEX_INCONSISTENT`: At least one, but not all params
/// specified an index.
///
/// - `FSTRING_FORMAT_TYPE_INVALID`: A format's size and type had an invalid
/// pattern.
static fstring_format_status
FString_ParseFormatString(
	string				*FormatCursor,
	fstring_format_list *FormatListOut
)
{
	fstring_format_list FormatList = {0};
	if (FormatListOut) *FormatListOut = FormatList;
	if (!FormatCursor || !FormatCursor->Text || !FormatCursor->Length)
		return FSTRING_FORMAT_VALID;

	fstring_format_status Status = FSTRING_FORMAT_VALID;
	FormatList.FormatString		 = *FormatCursor;

	// First we have to iterate through to determine the number of formats and
	// params.
	u32 C;
	b08 UseIndexes = FALSE;
	while ((C = String_PeekCodepoint(FormatCursor))) {
		if (C == '%') {
			string Peeker = *FormatCursor;
			String_BumpCodepoints(&Peeker, 1);

			if (String_PeekCodepoint(&Peeker) != '%') {
				fstring_format Format;

				// As an optimization, we only need to parse the formats if
				// indexes are used, or to determine whether params are used in
				// the first place.
				b08 First = FormatList.FormatCount == 0;
				Status	  = FString_ParseFormat(
					FormatCursor,
					&Format,
					&UseIndexes,
					First
				);
				if (Status != FSTRING_FORMAT_VALID) goto end;

				FormatList.FormatCount++;

				// Update param count to be the max index, plus 1
				if (UseIndexes) {
					if (FormatList.ParamCount <= Format.ValueIndex)
						FormatList.ParamCount = Format.ValueIndex;

					if ((Format.Type & FSTRING_FORMAT_FLAG_PARAM_WIDTH)
						&& FormatList.ParamCount <= Format.WidthIndex)
						FormatList.ParamCount = Format.WidthIndex;

					if ((Format.Type & FSTRING_FORMAT_FLAG_PARAM_PRECISION)
						&& FormatList.ParamCount <= Format.PrecisionIndex)
						FormatList.ParamCount = Format.PrecisionIndex;
				} else {
					FormatList.ParamCount++;
					if (Format.Type & FSTRING_FORMAT_FLAG_PARAM_WIDTH)
						FormatList.ParamCount++;
					if (Format.Type & FSTRING_FORMAT_FLAG_PARAM_PRECISION)
						FormatList.ParamCount++;
				}

				// We also need to update if we'll be using any extra data
				if ((Format.Type & FSTRING_FORMAT_TYPE_MASK)
					== FSTRING_FORMAT_TYPE_STR)
					FormatList.ExtraDataSize += sizeof(string);

				continue;
			} else {
				*FormatCursor = Peeker;
			}
		}

		String_BumpCodepoints(FormatCursor, 1);
	}

	// We can go ahead and early-out if there weren't any formats
	if (!FormatList.FormatCount) goto end;

	FormatList.Formats =
		Stack_Allocate(FormatList.FormatCount * sizeof(fstring_format));
	FormatList.ExtraData = Stack_Allocate(FormatList.ExtraDataSize);

	// Next, we have to run through again and this time, we'll actually save the
	// formats.
	usize			ParamIndex = 1;
	fstring_format *Format	   = FormatList.Formats;
	*FormatCursor			   = FormatList.FormatString;
	while ((C = String_PeekCodepoint(FormatCursor))) {
		if (C == '%') {
			string Peeker = *FormatCursor;
			String_BumpCodepoints(&Peeker, 1);

			if (String_PeekCodepoint(&Peeker) != '%') {
				Status = FString_ParseFormat(
					FormatCursor,
					Format,
					&UseIndexes,
					FALSE
				);
				if (Status != FSTRING_FORMAT_VALID) goto end;

				// Specify the sequential indexes explicitly to make later steps
				// easier
				if (!UseIndexes) {
					Format->ValueIndex = ParamIndex++;

					if (Format->Type & FSTRING_FORMAT_FLAG_PARAM_WIDTH)
						Format->WidthIndex = ParamIndex++;

					if (Format->Type & FSTRING_FORMAT_FLAG_PARAM_PRECISION)
						Format->PrecisionIndex = ParamIndex++;
				}

				Format++;
				continue;
			} else {
				*FormatCursor = Peeker;
			}
		}

		String_BumpCodepoints(FormatCursor, 1);
	}

end:
	if (FormatListOut) *FormatListOut = FormatList;
	if (Status == FSTRING_FORMAT_VALID) *FormatCursor = FormatList.FormatString;
	return Status;
}

/// @brief Uses the formats within a format list, alongside a va_list, to read
/// the params from the va_list and write them into the FormatList's params.
/// This includes updating the extra data for strings.
/// @param[in,out] FormatList A pointer to the format list to be used to
/// interpret the params. Cannot be null. On error, FormatCount will report the
/// format index where the error occurred.
/// @param[in] Args The va_list to source the params from. Note that you must
/// call `VA_End` before using this again.
/// @return
/// - `FSTRING_FORMAT_VALID`: The params were read and updated successfully.
///
/// - `FSTRING_FORMAT_PARAM_REDEFINED`: An index was defined as multiple types,
/// which is disallowed. `FormatList.FormatString` will span the specifier where
/// this occurred.
///
/// - `FSTRING_FORMAT_INDEX_NOT_PRESENT`: At least one param was not referenced
/// by any specifier. `FormatList.FormatString` will span the entire format
/// string.
///
/// - `FSTRING_FORMAT_INT_OVERFLOW`: A width param was -2^31, which overflows on
/// absolute value. `FormatList.FormatString` will span the specifier where this
/// occurred.
static fstring_format_status
FVString_UpdateParamReferences(fstring_format_list *FormatList, va_list Args)
{
	Assert(FormatList);
	fstring_format *Format;

	vptr ExtraData = FormatList->ExtraData;

	fstring_format_type IndexType = FSTRING_FORMAT_TYPE_S32;
	fstring_format_type Mask	  = FSTRING_FORMAT_TYPE_MASK;

	// First, we need to order the params by collecting them into a temporary
	// list
	fstring_param *Params =
		Stack_Allocate(FormatList->ParamCount * sizeof(fstring_param));
	Mem_Set(Params, 0, FormatList->ParamCount * sizeof(fstring_param));

	for (usize I = 0; I < FormatList->FormatCount; I++) {
		Format = &FormatList->Formats[I];

		// It's an error to re-reference a param under a different type.
		// Architectures can depend on the size of args you provide to determine
		// the next ones, so redefining a type can make later param types
		// ambiguous.
		fstring_format_type *ValueType = &Params[Format->ValueIndex - 1].Type;
		if (*ValueType && (*ValueType & Mask) != Format->Type) goto redefined;
		*ValueType = Format->Type;

		if (Format->Type & FSTRING_FORMAT_FLAG_PARAM_WIDTH) {
			fstring_format_type *WidthType =
				&Params[Format->WidthIndex - 1].Type;
			if (*WidthType && (*WidthType & Mask) != IndexType) goto redefined;
			*WidthType = IndexType;
		}

		if (Format->Type & FSTRING_FORMAT_FLAG_PARAM_PRECISION) {
			fstring_format_type *PrecisionType =
				&Params[Format->PrecisionIndex - 1].Type;
			if (*PrecisionType && (*PrecisionType & Mask) != IndexType)
				goto redefined;
			*PrecisionType = IndexType;
		}

		continue;

	redefined:
		FormatList->FormatString = Format->SpecifierString;
		FormatList->FormatCount	 = I;
		return FSTRING_FORMAT_PARAM_REDEFINED;
	}

	// Then we run through each param and update its value
	for (usize I = 0; I < FormatList->ParamCount; I++) {
		switch (Params[I].Type & FSTRING_FORMAT_TYPE_MASK) {
			case FSTRING_FORMAT_TYPE_B08:
				Params[I].Bool = (b08) VA_Next(Args, s32);
				break;
			case FSTRING_FORMAT_TYPE_CHR:
				Params[I].Char = (c32) VA_Next(Args, c32);
				break;
			case FSTRING_FORMAT_TYPE_S08:
				Params[I].Signed = (s08) VA_Next(Args, s32);
				break;
			case FSTRING_FORMAT_TYPE_S16:
				Params[I].Signed = (s16) VA_Next(Args, s32);
				break;
			case FSTRING_FORMAT_TYPE_S32:
				Params[I].Signed = VA_Next(Args, s32);
				break;
			case FSTRING_FORMAT_TYPE_S64:
				Params[I].Signed = VA_Next(Args, s64);
				break;
			case FSTRING_FORMAT_TYPE_SSIZE:
				Params[I].Signed = VA_Next(Args, ssize);
				break;
			case FSTRING_FORMAT_TYPE_U08:
				Params[I].Unsigned = (u08) VA_Next(Args, u32);
				break;
			case FSTRING_FORMAT_TYPE_U16:
				Params[I].Unsigned = (u16) VA_Next(Args, u32);
				break;
			case FSTRING_FORMAT_TYPE_U32:
				Params[I].Unsigned = VA_Next(Args, u32);
				break;
			case FSTRING_FORMAT_TYPE_U64:
				Params[I].Unsigned = VA_Next(Args, u64);
				break;
			case FSTRING_FORMAT_TYPE_USIZE:
				Params[I].Unsigned = VA_Next(Args, usize);
				break;
			case FSTRING_FORMAT_TYPE_R64:
				Params[I].Float = VA_Next(Args, r64);
				break;
			case FSTRING_FORMAT_TYPE_PTR:
				Params[I].Pointer = VA_Next(Args, vptr);
				break;
			case FSTRING_FORMAT_TYPE_QUERY16:
				Params[I].Pointer = VA_Next(Args, s16 *);
				break;
			case FSTRING_FORMAT_TYPE_QUERY32:
				Params[I].Pointer = VA_Next(Args, s32 *);
				break;
			case FSTRING_FORMAT_TYPE_QUERY64:
				Params[I].Pointer = VA_Next(Args, s64 *);
				break;

			// Because C varargs suck, we have to copy the string into buffer
			// data
			case FSTRING_FORMAT_TYPE_STR:
				Params[I].String  = ExtraData;
				ExtraData		  = Params[I].String + 1;
				*Params[I].String = VA_Next(Args, string);
				break;

			// We can't allow skipping any, sadly, similarly because C varargs
			// suck
			default: return FSTRING_FORMAT_INDEX_NOT_PRESENT;
		}
	}

	// Finally, we can run through the formats again, update their values, and
	// pop the params
	for (usize I = 0; I < FormatList->FormatCount; I++) {
		Format = &FormatList->Formats[I];

		Format->Value = Params[Format->ValueIndex - 1];

		if (Format->Type & FSTRING_FORMAT_FLAG_PARAM_WIDTH) {
			Format->Width = Params[Format->WidthIndex - 1].Signed;
			// If width is negative, it means the format is left justified
			if (Format->Width < 0) {
				if (Format->Width == 0x80000000) {
					FormatList->FormatString = Format->SpecifierString;
					FormatList->FormatCount	 = I;
					return FSTRING_FORMAT_INT_OVERFLOW;
				}
				Format->Width  = -Format->Width;
				Format->Type  |= FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;
			}
		}

		if (Format->Type & FSTRING_FORMAT_FLAG_PARAM_PRECISION)
			Format->Precision = Params[Format->PrecisionIndex - 1].Signed;
	}
	return FSTRING_FORMAT_VALID;
}

/// @brief Utility function to call `FVString_UpdateParamReferences` via
/// varargs. Mainly used for testing.
/// @param[in,out] FormatList A pointer to the format list to be used to
/// interpret the params. Cannot be null.
/// @param[in] ... The params to update FormatList's references with.
/// @return See `FVString_UpdateParamReferences` for possible return values.
static fstring_format_status
FString_UpdateParamReferences(fstring_format_list *FormatList, ...)
{
	va_list Args;
	VA_Start(Args, FormatList);

	fstring_format_status Result =
		FVString_UpdateParamReferences(FormatList, Args);

	VA_End(Args);
	return Result;
}

/// @brief Write a string into the buffer, based on the format. Only alignment
/// and width are considered. The param's encoding is used instead of any flags
/// on read, and the written encoding matches the one passed in.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteString(fstring_format *Format, string Buffer)
{
	Assert(Format);

	b08 IsLeft = !!(Format->Type & FSTRING_FORMAT_FLAG_LEFT_JUSTIFY);

	u32	  PadCodepoint = ' ';
	usize PadCharLen = String_GetCodepointLength(PadCodepoint, Buffer.Encoding);

	usize ContentCount = String_GetCount(Format->Value.String);
	usize ContentLength =
		String_GetTranscodedLength(*Format->Value.String, Buffer.Encoding);

	usize PadCount		= MAX(Format->Width, ContentCount) - ContentCount;
	Format->ActualWidth = PadCount * PadCharLen + ContentLength;

	if (!Buffer.Text || Buffer.Length < Format->ActualWidth)
		return FSTRING_FORMAT_BUFFER_TOO_SMALL;

	if (!IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, *Format->Value.String));
	if (IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));

	return FSTRING_FORMAT_VALID;
}

/// @brief Write a character into the buffer, based on the format. Accepts ASCII
/// and UTF32. Only alignment, width, and `FLAG_CHR_WIDE` are considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteChar(fstring_format *Format, string Buffer)
{
	Assert(Format);

	b08 IsWide = !!(Format->Type & FSTRING_FORMAT_FLAG_CHR_WIDE);

	c08	   Backing[4];
	string String = {.Text = Backing, .Length = 4};

	u32 C32 = Format->Value.Char;
	u08 C08 = (u08) Format->Value.Char;
	if (IsWide) {
		String.Encoding = STRING_ENCODING_UTF32;
		String.Length	= String_WriteCodepoint(String, C32);
	} else {
		String.Encoding = STRING_ENCODING_UTF8;
		String.Length	= String_WriteCodepoint(String, C08);
	}

	fstring_format NewFormat = *Format;
	NewFormat.Value.String	 = &String;

	fstring_format_status Status = FString_WriteString(&NewFormat, Buffer);
	Format->ActualWidth			 = NewFormat.ActualWidth;
	return Status;
}

/// @brief Write a boolean 'true' or 'false' into the buffer, based on the
/// format. Only alignment and width are considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteBool(fstring_format *Format, string Buffer)
{
	Assert(Format);

	static string TrueString  = CStringL("true");
	static string FalseString = CStringL("false");

	fstring_format NewFormat = *Format;
	NewFormat.Value.String	 = Format->Value.Bool ? &TrueString : &FalseString;

	fstring_format_status Status = FString_WriteString(&NewFormat, Buffer);
	Format->ActualWidth			 = NewFormat.ActualWidth;
	return Status;
}

/// @brief Write an unsigned int into the buffer, based on the format.
/// Alignment, width, precision, prefixing, grouping, and 0-padding are
/// considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteUnsigned(fstring_format *Format, string Buffer)
{
	Assert(Format);

	b08 IsLeft		 = !!(Format->Type & FSTRING_FORMAT_FLAG_LEFT_JUSTIFY);
	b08 SpecifyRadix = !!(Format->Type & FSTRING_FORMAT_FLAG_SPECIFY_RADIX);
	b08 IsGrouped	 = !!(Format->Type & FSTRING_FORMAT_FLAG_SEPARATE_GROUPS);
	b08 IsUpper		 = !!(Format->Type & FSTRING_FORMAT_FLAG_UPPERCASE);
	b08 PadZero		 = !!(Format->Type & FSTRING_FORMAT_FLAG_PAD_WITH_ZERO);

	u32 PadCodepoint =
		(Format->Precision < 0 && PadZero && !IsLeft) ? '0' : ' ';
	usize PadCharLen = String_GetCodepointLength(PadCodepoint, Buffer.Encoding);

	string RadixPrefix = EString();
	string GroupString = CStringL(",");
	usize  Radix	   = 10;
	usize  GroupSize   = 3;
	if (Format->Type & FSTRING_FORMAT_FLAG_INT_BIN) {
		RadixPrefix = IsUpper ? CStringL("0B") : CStringL("0b");
		GroupString = CStringL("_");
		Radix		= 2;
		GroupSize	= 8;
	} else if (Format->Type & FSTRING_FORMAT_FLAG_INT_OCT) {
		RadixPrefix = CStringL("0");
		GroupString = CStringL("_");
		Radix		= 8;
	} else if (Format->Type & FSTRING_FORMAT_FLAG_INT_HEX) {
		RadixPrefix = IsUpper ? CStringL("0X") : CStringL("0x");
		GroupString = CStringL("_");
		Radix		= 16;
		GroupSize	= 4;
	}
	if (!SpecifyRadix) RadixPrefix = EString();
	if (!IsGrouped) GroupString = EString();

	usize ContentLength =
		String_GetTranscodedLength(RadixPrefix, Buffer.Encoding);
	usize ContentCount = RadixPrefix.Count;

	usize MinDigits = Format->Precision < 0 ? 1 : Format->Precision;
	if (PadCodepoint == '0' && Format->Width > ContentCount) {
		usize PadDigits	 = Format->Width - ContentCount;
		PadDigits		-= ((PadDigits - 1) / (GroupSize + GroupString.Count))
						 * GroupString.Count;
		MinDigits		 = MAX(MinDigits, PadDigits);
	}

	usize ValueDivisor = 1;
	usize Value		   = Format->Value.Unsigned;
	usize ValueDigits  = !!Value;
	while (Value / Radix >= ValueDivisor) {
		ValueDivisor *= Radix;
		ValueDigits++;
	}
	usize ExtraZeroes = ValueDigits < MinDigits ? MinDigits - ValueDigits : 0;
	usize TotalDigits = ExtraZeroes + ValueDigits;
	usize GroupCount  = TotalDigits ? ((TotalDigits - 1) / GroupSize) : 0;

	usize DigitLen = String_GetCodepointLength('0', Buffer.Encoding);
	ContentLength +=
		TotalDigits * DigitLen
		+ GroupCount * String_GetTranscodedLength(GroupString, Buffer.Encoding);
	ContentCount += TotalDigits + GroupString.Count * GroupCount;

	usize PadCount		= MAX(Format->Width, ContentCount) - ContentCount;
	Format->ActualWidth = PadCount * PadCharLen + ContentLength;

	if (!Buffer.Text || Buffer.Length < Format->ActualWidth)
		return FSTRING_FORMAT_BUFFER_TOO_SMALL;

	if (!IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, RadixPrefix));

	usize DigitsSinceGroup = GroupSize - (TotalDigits % GroupSize);
	for (usize I = 0; I < TotalDigits; I++) {
		if (DigitsSinceGroup == GroupSize) {
			DigitsSinceGroup = 0;
			String_BumpBytes(&Buffer, String_Cpy(Buffer, GroupString));
		}

		u32 Codepoint;
		if (I < ExtraZeroes) {
			Codepoint = '0';
		} else {
			usize Digit	  = (Value / ValueDivisor) % Radix;
			ValueDivisor /= Radix;

			Codepoint =
				(Digit < 10 ? '0' + Digit
				 : IsUpper	? 'A' + (Digit - 10)
							: 'a' + (Digit - 10));
		}

		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
		DigitsSinceGroup++;
	}

	if (IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	return FSTRING_FORMAT_VALID;
}

/// @brief Write a pointer into the buffer, based on the format. Effectively the
/// same as `%#x` unles the pointer is null, in which case `(nil)` will be
/// printed.` Only alignment and width are considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WritePointer(fstring_format *Format, string Buffer)
{
	Assert(Format);
	fstring_format_status Status;

	fstring_format NewFormat  = {.Precision = -1, .Width = Format->Width};
	NewFormat.Type			 |= Format->Type & FSTRING_FORMAT_FLAG_LEFT_JUSTIFY;

	if (Format->Value.Pointer) {
		NewFormat.Type |=
			FSTRING_FORMAT_FLAG_INT_HEX | FSTRING_FORMAT_FLAG_SPECIFY_RADIX;
		NewFormat.Value.Unsigned = (usize) Format->Value.Pointer;
		Status					 = FString_WriteUnsigned(&NewFormat, Buffer);
	} else {
		static string NilString = CStringL("(nil)");
		NewFormat.Value.String	= &NilString;
		Status					= FString_WriteString(&NewFormat, Buffer);
	}

	Format->ActualWidth = NewFormat.ActualWidth;
	return Status;
}

/// @brief Write a signed int into the buffer, based on the format. Alignment,
/// width, precision, signage, grouping, and 0-padding are considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteSigned(fstring_format *Format, string Buffer)
{
	Assert(Format);

	b08 IsLeft		= !!(Format->Type & FSTRING_FORMAT_FLAG_LEFT_JUSTIFY);
	b08 PrefixSign	= !!(Format->Type & FSTRING_FORMAT_FLAG_PREFIX_SIGN);
	b08 PrefixSpace = !!(Format->Type & FSTRING_FORMAT_FLAG_PREFIX_SPACE);
	b08 IsGrouped	= !!(Format->Type & FSTRING_FORMAT_FLAG_SEPARATE_GROUPS);
	b08 PadZero		= !!(Format->Type & FSTRING_FORMAT_FLAG_PAD_WITH_ZERO);

	u32 PadCodepoint =
		(Format->Precision < 0 && PadZero && !IsLeft) ? '0' : ' ';
	usize PadCharLen = String_GetCodepointLength(PadCodepoint, Buffer.Encoding);

	string Prefix	   = Format->Value.Signed < 0 ? CStringL("-")
					   : PrefixSign				  ? CStringL("+")
					   : PrefixSpace			  ? CStringL(" ")
												  : EString();
	string GroupString = IsGrouped ? CStringL(",") : EString();

	usize ContentCount	= Prefix.Count;
	usize ContentLength = String_GetTranscodedLength(Prefix, Buffer.Encoding);

	usize DigitLen	= String_GetCodepointLength('0', Buffer.Encoding);
	usize MinDigits = Format->Precision < 0 ? 1 : Format->Precision;
	if (PadCodepoint == '0' && Format->Width > ContentCount) {
		usize PadDigits = Format->Width - ContentCount;
		PadDigits -=
			((PadDigits - 1) / (3 + GroupString.Count)) * GroupString.Count;
		MinDigits = MAX(MinDigits, PadDigits);
	}

	ssize ValueDivisor = 1;
	ssize Value		   = Format->Value.Signed;
	usize ValueDigits  = !!Value;
	if (Value < 0) {
		while (Value / 10 <= -ValueDivisor) {
			ValueDivisor *= 10;
			ValueDigits++;
		}
	} else {
		while (Value / 10 >= ValueDivisor) {
			ValueDivisor *= 10;
			ValueDigits++;
		}
	}
	usize ExtraZeroes = ValueDigits < MinDigits ? MinDigits - ValueDigits : 0;
	usize TotalDigits = ExtraZeroes + ValueDigits;
	usize GroupCount  = TotalDigits ? ((TotalDigits - 1) / 3) : 0;

	ContentLength +=
		TotalDigits * DigitLen
		+ GroupCount * String_GetTranscodedLength(GroupString, Buffer.Encoding);
	ContentCount += TotalDigits + GroupCount * GroupString.Count;

	usize PadCount		= MAX(Format->Width, ContentCount) - ContentCount;
	Format->ActualWidth = PadCount * PadCharLen + ContentLength;

	if (!Buffer.Text || Buffer.Length < Format->ActualWidth)
		return FSTRING_FORMAT_BUFFER_TOO_SMALL;

	if (!IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, Prefix));

	usize DigitsSinceGroup = 3 - (TotalDigits % 3);
	for (usize I = 0; I < TotalDigits; I++) {
		if (DigitsSinceGroup == 3) {
			DigitsSinceGroup = 0;
			String_BumpBytes(&Buffer, String_Cpy(Buffer, GroupString));
		}

		u32 Codepoint = '0';
		if (I >= ExtraZeroes) {
			ssize Digit	  = (Value / ValueDivisor) % 10;
			ValueDivisor /= 10;
			Codepoint	 += Digit < 0 ? -Digit : Digit;
		}

		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
		DigitsSinceGroup++;
	}

	if (IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	return FSTRING_FORMAT_VALID;
}

/// @brief Write a floating point value into the buffer, based on the format,
/// with hexadecimal formatting. Alignment, width, precision, signage, radixing,
/// grouping, and 0-padding are considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteHexFloat(fstring_format *Format, string Buffer)
{
	Assert(Format);

	b08 IsLeft		 = !!(Format->Type & FSTRING_FORMAT_FLAG_LEFT_JUSTIFY);
	b08 SpecifyRadix = !!(Format->Type & FSTRING_FORMAT_FLAG_SPECIFY_RADIX);
	b08 PrefixSign	 = !!(Format->Type & FSTRING_FORMAT_FLAG_PREFIX_SIGN);
	b08 PrefixSpace	 = !!(Format->Type & FSTRING_FORMAT_FLAG_PREFIX_SPACE);
	b08 IsUpper		 = !!(Format->Type & FSTRING_FORMAT_FLAG_UPPERCASE);
	b08 IsGrouped	 = !!(Format->Type & FSTRING_FORMAT_FLAG_SEPARATE_GROUPS);
	b08 PadZero		 = !!(Format->Type & FSTRING_FORMAT_FLAG_PAD_WITH_ZERO);

	u32	  PadCodepoint = PadZero && !IsLeft ? '0' : ' ';
	usize PadCharLen = String_GetCodepointLength(PadCodepoint, Buffer.Encoding);

	r64 Value	 = Format->Value.Float;
	u64 Binary	 = FORCE_CAST(r64, Value, u64);
	b08 Negative = Binary >> 63;
	s64 Exponent = (ssize) ((Binary >> 52) & 0x7FF) - 1023;
	u64 Mantissa = Binary & ((1ull << 52) - 1);

	u64 FracPart = Mantissa;
	if (Exponent == -1023) Exponent = -1022;
	else Mantissa |= 1ull << 52;

	u64 FracDigits	= 13;
	u64 FracDivisor = 1ull << 48;
	if (Format->Precision < 0) {
		if (!FracPart) FracDigits = 0;
		else {
			u64 DigitCheck = FracPart;
			while (DigitCheck % 16 == 0) {
				DigitCheck /= 16;
				FracDigits--;
			}
		}
	} else {
		FracDigits = Format->Precision;
		if (FracDigits < 13) {
			usize RoundingDigit = (FracPart >> (48 - FracDigits * 4)) % 16;
			if (RoundingDigit >= 8) Mantissa += 1ull << (52 - FracDigits * 4);
			FracPart = Mantissa & R64_MANTISSA_MASK;
		}
	}
	u64 WholePart = Mantissa >> 52;

	usize ExpDigits	  = 1;
	usize ExpDivisor  = 1;
	b08	  NegativeExp = Exponent < 0;
	usize ExpPart	  = NegativeExp ? -Exponent : Exponent;
	while (ExpPart / 10 >= ExpDivisor) {
		ExpDivisor *= 10;
		ExpDigits++;
	}
	if (ExpDigits < 1) ExpDigits = 1;

	string SignString  = Negative	 ? CStringL("-")
					   : PrefixSign	 ? CStringL("+")
					   : PrefixSpace ? CStringL(" ")
									 : EString();
	string HexString   = IsUpper ? CStringL("0X") : CStringL("0x");
	string GroupString = IsGrouped ? CStringL("_") : EString();
	string RadixString =
		!SpecifyRadix && !FracDigits ? EString() : CStringL(".");
	string ExpSignString = NegativeExp ? CStringL("-") : CStringL("+");
	string ExpString	 = IsUpper ? CStringL("P") : CStringL("p");

	usize DigitLen = String_GetCodepointLength('0', Buffer.Encoding);
	usize ContentLength =
		String_GetTranscodedLength(SignString, Buffer.Encoding)
		+ String_GetTranscodedLength(HexString, Buffer.Encoding)
		+ String_GetTranscodedLength(RadixString, Buffer.Encoding)
		+ FracDigits * DigitLen
		+ String_GetTranscodedLength(ExpSignString, Buffer.Encoding)
		+ String_GetTranscodedLength(ExpString, Buffer.Encoding)
		+ ExpDigits * DigitLen;
	usize ContentCount = SignString.Count
					   + HexString.Count
					   + RadixString.Count
					   + FracDigits
					   + ExpSignString.Count
					   + ExpString.Count
					   + ExpDigits;

	usize WholeDigits = 1;
	if (PadCodepoint == '0' && Format->Width > ContentCount) {
		usize PadDigits = Format->Width - ContentCount;
		PadDigits -=
			((PadDigits - 1) / (4 + GroupString.Count)) * GroupString.Count;
		WholeDigits = MAX(WholeDigits, PadDigits);
	}
	usize GroupCount = (WholeDigits - 1) / 4;

	ContentLength +=
		WholeDigits * DigitLen
		+ GroupCount * String_GetTranscodedLength(GroupString, Buffer.Encoding);
	ContentCount += WholeDigits + GroupCount * GroupString.Count;

	usize PadCount		= MAX(Format->Width, ContentCount) - ContentCount;
	Format->ActualWidth = PadCount * PadCharLen + ContentLength;

	if (!Buffer.Text || Buffer.Length < Format->ActualWidth)
		return FSTRING_FORMAT_BUFFER_TOO_SMALL;

	if (!IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, SignString));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, HexString));

	usize DigitsSinceGroup = 4 - (WholeDigits % 4);
	for (usize I = 0; I < WholeDigits; I++) {
		if (DigitsSinceGroup == 4) {
			DigitsSinceGroup = 0;
			String_BumpBytes(&Buffer, String_Cpy(Buffer, GroupString));
		}

		u32 Codepoint = '0';
		if (I == WholeDigits - 1) Codepoint += WholePart;
		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
		DigitsSinceGroup++;
	}

	String_BumpBytes(&Buffer, String_Cpy(Buffer, RadixString));

	while (FracDigits) {
		usize Digit		= (FracPart / FracDivisor) % 16;
		u32	  Codepoint = Digit < 10 ? '0' + Digit
						: IsUpper	 ? 'A' + (Digit - 10)
									 : 'a' + (Digit - 10);
		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
		FracDivisor /= 16;
		FracDigits--;
	}

	String_BumpBytes(&Buffer, String_Cpy(Buffer, ExpString));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, ExpSignString));

	while (ExpDigits) {
		usize Digit		= (ExpPart / ExpDivisor) % 10;
		u32	  Codepoint = '0' + Digit;
		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
		ExpDivisor /= 10;
		ExpDigits--;
	}

	if (IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));

	return FSTRING_FORMAT_VALID;
}

/// @brief Write a floating point value into the buffer, based on the format.
/// Alignment, width, precision, signage, radixing, grouping, and 0-padding are
/// considered.
/// @param[in,out] Format A pointer to the format being written. On return, if
/// actual width was 0, it will contain the updated actual width. Cannot be
/// null.
/// @param[in] Buffer The buffer being written into. If this is too small, only
/// the format's actual width and content size will be updated. Otherwise, the
/// buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: Could not write into the buffer because
/// it was too small.
static fstring_format_status
FString_WriteFloat(fstring_format *Format, string Buffer)
{
	Assert(Format);

	b08 IsLeft		 = !!(Format->Type & FSTRING_FORMAT_FLAG_LEFT_JUSTIFY);
	b08 SpecifyRadix = !!(Format->Type & FSTRING_FORMAT_FLAG_SPECIFY_RADIX);
	b08 PrefixSign	 = !!(Format->Type & FSTRING_FORMAT_FLAG_PREFIX_SIGN);
	b08 PrefixSpace	 = !!(Format->Type & FSTRING_FORMAT_FLAG_PREFIX_SPACE);
	b08 IsUpper		 = !!(Format->Type & FSTRING_FORMAT_FLAG_UPPERCASE);
	b08 IsGrouped	 = !!(Format->Type & FSTRING_FORMAT_FLAG_SEPARATE_GROUPS);
	b08 PadZero		 = !!(Format->Type & FSTRING_FORMAT_FLAG_PAD_WITH_ZERO);
	b08 IsExp		 = !!(Format->Type & FSTRING_FORMAT_FLAG_FLOAT_EXP);
	b08 IsFit		 = !!(Format->Type & FSTRING_FORMAT_FLAG_FLOAT_FIT);
	b08 IsHex		 = !!(Format->Type & FSTRING_FORMAT_FLAG_FLOAT_HEX);
	b08 IsStd		 = !IsExp && !IsFit && !IsHex;
	Assert(IsExp + IsFit + IsHex <= 1);

	r64 Value  = Format->Value.Float;
	u64 Binary = FORCE_CAST(r64, Value, u64);

	b08	  Negative = (Binary & R64_SIGN_MASK) >> R64_SIGN_SHIFT;
	ssize Exponent =
		(ssize) ((Binary & R64_EXPONENT_MASK) >> R64_EXPONENT_SHIFT)
		- R64_EXPONENT_BIAS;
	u64 Mantissa = Binary & R64_MANTISSA_MASK;

	if (Exponent == R64_EXPONENT_MAX) {
		c08	   SpecialChars[4];
		string SpecialStr = CLEString(SpecialChars, 4, STRING_ENCODING_ASCII);
		if (Mantissa) Mem_Cpy(SpecialChars + 1, IsUpper ? "NAN" : "nan", 3);
		else Mem_Cpy(SpecialChars + 1, IsUpper ? "INF" : "inf", 3);
		if (Negative) SpecialChars[0] = '-';
		else if (PrefixSign) SpecialChars[0] = '+';
		else if (PrefixSpace) SpecialChars[0] = ' ';
		else String_BumpBytes(&SpecialStr, 1);

		fstring_format NewFormat	 = *Format;
		NewFormat.Value.String		 = &SpecialStr;
		fstring_format_status Status = FString_WriteString(&NewFormat, Buffer);
		Format->ActualWidth			 = NewFormat.ActualWidth;
		return Status;
	}

	if (IsHex) return FString_WriteHexFloat(Format, Buffer);

	u32	  PadCodepoint = PadZero && !IsLeft ? '0' : ' ';
	usize PadCharLen = String_GetCodepointLength(PadCodepoint, Buffer.Encoding);

	// Account for zero and denormals
	if (Exponent == -1023) Exponent = -1022;
	else Mantissa |= 1ull << 52;
	if (!Mantissa) Exponent = 0;

	// Deconstruct the mantissa into fractional and whole parts, removing
	// trailing zero bits
	usize WholeBits			= Exponent < 0 ? 0 : Exponent;
	usize FracBits			= Exponent > 52 ? 0 : 52 - Exponent;
	usize MantissaWholePart = FracBits > 52 ? 0 : Mantissa >> FracBits;
	usize MantissaFracPart =
		FracBits > 52 ? Mantissa : Mantissa & ((1ull << FracBits) - 1);
	u32 FracPartLSB;
	if (Intrin_BitScanForward(&FracPartLSB, MantissaFracPart)) {
		MantissaFracPart >>= FracPartLSB;
		FracBits		  -= MIN(FracBits, FracPartLSB);
	} else {
		FracBits = 0;
	}

	// Utility bigints
	bigint Zero = BigInt(0);
	bigint One	= BigInt(1);
	bigint Five = BigInt(5);
	bigint Ten	= BigInt(10);

	// Get the number of significant digits
	ssize SigDigitCount = Format->Precision;
	if (IsFit && SigDigitCount <= 0) SigDigitCount = 1;
	else if (SigDigitCount < 0) SigDigitCount = 6;

	// Include the whole digit for exponential form
	if (IsExp && SigDigitCount < S32_MAX) SigDigitCount++;

	// Compute the whole portion
	ssize  WholeDigitCount = 0;
	usize  WholeShift	   = WholeBits < 52 ? 0 : WholeBits - 52;
	bigint MinDigitDivisor = One;
	bigint MaxDigitDivisor = One;
	bigint SigDigitDivisor = One;
	bigint WholePart =
		BigInt_SShift(BigInt_SScalar(MantissaWholePart), WholeShift);
	while (BigInt_Compare(WholePart, MaxDigitDivisor) >= 0) {
		if (!IsStd && SigDigitCount == WholeDigitCount)
			SigDigitDivisor = MaxDigitDivisor;
		MaxDigitDivisor = BigInt_SMul(MaxDigitDivisor, Ten);
		WholeDigitCount++;
	}
	if (!IsStd) MinDigitDivisor = BigInt_SDiv(MaxDigitDivisor, SigDigitDivisor);
	if (Value == 0) {
		WholeDigitCount = 1;
		MaxDigitDivisor = Ten;
		MinDigitDivisor = Ten;
	}

	// Standard floats' precision don't include whole digits, so we account for
	// that by adding the whole digit count. This can technically overflow
	// if precision is near max.
	if (IsStd) {
		if (SigDigitCount <= S32_MAX - WholeDigitCount)
			SigDigitCount += WholeDigitCount;
		else SigDigitCount = S32_MAX;
	}

	// Compute the fractional portion
	ssize  DigitCount	= 0;
	ssize  DecimalIndex = 0;
	bigint FullValue	= Zero;

	// We already have MaxDigitDivisor if a whole part exists
	if (WholeDigitCount) {
		bigint FracPart	   = Zero;
		bigint FracDivisor = One;

		// We don't need the fractional part if we've already found all
		// necessary significant digits
		if (SigDigitCount < WholeDigitCount) FracBits = 0;

		for (; DecimalIndex < FracBits; DecimalIndex++) {
			// As we shift the mantissa, existing bits are worth 1/2 as much
			// (e.g., 0.5 -> 0.25 -> 0.125, etc.). This is the same as
			// multiplying by five and keeping track of the decimal place.
			FracPart = BigInt_SMul(FracPart, Five);

			// Grab this divisor so we don't need to recompute it
			if (FracBits - DecimalIndex == SigDigitCount - WholeDigitCount)
				MinDigitDivisor = FracDivisor;

			if (DecimalIndex < 53
				&& (MantissaFracPart & (1ull << DecimalIndex)))
			{
				// Insert a 5 left of the decimal
				FracPart =
					BigInt_SAdd(FracPart, BigInt_SMul(FracDivisor, Five));
			}

			// Bump the decimal place
			FracDivisor = BigInt_SMul(FracDivisor, Ten);
		}
		if (SigDigitCount == WholeDigitCount) MinDigitDivisor = FracDivisor;

		// Combine the two parts together
		DigitCount = WholeDigitCount + DecimalIndex;
		FullValue  = BigInt_SAdd(FracPart, BigInt_SMul(WholePart, FracDivisor));
		MaxDigitDivisor = BigInt_SMul(MaxDigitDivisor, FracDivisor);
	} else {
		bigint FracDivisor = One;

		for (; DecimalIndex < FracBits; DecimalIndex++) {
			// Shift the mantissa
			FullValue = BigInt_SMul(FullValue, Five);

			// Grab this divisor so we don't need to recompute it
			if (DecimalIndex == SigDigitCount) SigDigitDivisor = FracDivisor;

			if (DecimalIndex < 53
				&& (MantissaFracPart & (1ull << DecimalIndex)))
			{
				// Bump the decimal place
				FracDivisor		= BigInt_SMul(FracDivisor, Ten);
				// Bump the max digit's place
				MaxDigitDivisor = FracDivisor;
				DigitCount		= DecimalIndex + 1;
				// Insert a 5 right of the decimal
				FullValue =
					BigInt_SAdd(FullValue, BigInt_SShift(FracDivisor, -1));
			} else {
				FracDivisor = BigInt_SMul(FracDivisor, Ten);

				// The multiply by 5 bumped the max digit
				if (BigInt_Compare(FullValue, MaxDigitDivisor) >= 0) {
					MaxDigitDivisor = BigInt_SMul(MaxDigitDivisor, Ten);
					DigitCount++;
				}
			}
		}

		MinDigitDivisor = BigInt_SDiv(MaxDigitDivisor, SigDigitDivisor);
	}

	bigint SigValue = FullValue;
	if (DigitCount > SigDigitCount) {
		// Truncate to significant digits
		bigint RoundingDigit;
		bigint RoundingFullValue = BigInt_SMul(FullValue, Ten);
		bigint RoundingSigValue =
			BigInt_SDiv(RoundingFullValue, MinDigitDivisor);
		BigInt_SDivRem(RoundingSigValue, Ten, &SigValue, &RoundingDigit);
		MaxDigitDivisor	 = BigInt_SDiv(MaxDigitDivisor, MinDigitDivisor);
		DecimalIndex	-= DigitCount - SigDigitCount;
		DigitCount		 = SigDigitCount;

		// Perform rounding
		if (BigInt_Compare(RoundingDigit, Five) >= 0) {
			SigValue = BigInt_SAdd(SigValue, One);

			// Carrying may have added a new whole digit
			if (BigInt_Compare(MaxDigitDivisor, SigValue) <= 0) {
				if (IsStd) {
					DigitCount++;
					SigDigitCount++;
					MaxDigitDivisor = BigInt_SMul(MaxDigitDivisor, Ten);
				} else {
					DecimalIndex--;
					SigValue = BigInt_SDiv(SigValue, Ten);
				}
			}
		}
	}

	// Adjust the decimal point for exponential form
	ssize PowTen = DigitCount - DecimalIndex - 1;
	if (IsFit && ((PowTen < -4) || PowTen >= SigDigitCount)) IsExp = TRUE;
	if (IsExp) DecimalIndex = DigitCount - 1;

	// Remove trailing zeroes
	if (IsFit && !SpecifyRadix) {
		bigint Quot, Rem;
		while (DigitCount && DecimalIndex > 0) {
			BigInt_SDivRem(SigValue, Ten, &Quot, &Rem);
			if (!BigInt_IsZero(Rem)) break;
			SigValue		= Quot;
			MaxDigitDivisor = BigInt_SDiv(MaxDigitDivisor, Ten);
			DecimalIndex--;
			DigitCount--;
		}
		SigDigitCount = DigitCount;
	}

	// Compute the digit count and divisor of the exponent
	b08 NegativePowTen	= PowTen < 0;
	PowTen				= PowTen < 0 ? -PowTen : PowTen;
	usize ExpDigitCount = IsExp ? 2 : 0;
	usize ExpDivisor	= 10;
	if (IsExp) {
		if (PowTen >= 100) {
			ExpDigitCount++;
			ExpDivisor *= 10;
		}
		if (PowTen >= 1000) {
			ExpDigitCount++;
			ExpDivisor *= 10;
		}
	}

	// Setup the string components
	string SignString	 = Negative	   ? CStringL("-")
						 : PrefixSign  ? CStringL("+")
						 : PrefixSpace ? CStringL(" ")
									   : EString();
	string GroupString	 = IsGrouped ? CStringL(",") : EString();
	string DecimalString = CStringL(".");
	string ExpString =
		IsExp ? (IsUpper ? CStringL("E") : CStringL("e")) : EString();
	string ExpSignString =
		IsExp ? (NegativePowTen ? CStringL("-") : CStringL("+")) : EString();
	usize DigitLen = String_GetCodepointLength('0', Buffer.Encoding);

	WholeDigitCount	 = MAX(DigitCount - DecimalIndex, 1);
	ssize GroupCount = (WholeDigitCount - 1) / 3;
	ssize GroupStrLen =
		String_GetTranscodedLength(GroupString, Buffer.Encoding);

	// Calculate most of the content length, barring value digits and groups
	ssize ContentLength =
		String_GetTranscodedLength(SignString, Buffer.Encoding)
		+ WholeDigitCount * DigitLen
		+ GroupStrLen * GroupCount
		+ String_GetTranscodedLength(DecimalString, Buffer.Encoding)
		+ String_GetTranscodedLength(ExpString, Buffer.Encoding)
		+ String_GetTranscodedLength(ExpSignString, Buffer.Encoding)
		+ ExpDigitCount * DigitLen;
	ssize ContentCount = SignString.Count
					   + WholeDigitCount
					   + GroupCount * GroupString.Count
					   + DecimalString.Count
					   + ExpString.Count
					   + ExpSignString.Count
					   + ExpDigitCount;

	// Recompute the number of digits
	ssize FracDigitCount = 0;
	if (DecimalIndex > 0) FracDigitCount = DecimalIndex;
	if (SigDigitCount > MAX(DigitCount, DecimalIndex)) {
		ssize MaxFracCount = (SSIZE_MAX - ContentLength) / DigitLen;
		ssize DigitsToAdd  = SigDigitCount - MAX(DigitCount, DecimalIndex);
		if (MaxFracCount - FracDigitCount < DigitsToAdd)
			FracDigitCount = MaxFracCount;
		else FracDigitCount += DigitsToAdd;
	}
	ContentLength += FracDigitCount * DigitLen;
	ContentCount  += FracDigitCount;

	// Remove the decimal string if we truly have no frac digits
	if (!FracDigitCount && !SpecifyRadix) {
		ContentLength -= DecimalString.Length;
		ContentCount  -= DecimalString.Count;
		DecimalString  = EString();
	}

	// Add zero-padding if necessary and account for groups
	ssize ExtraWholeDigits = DigitCount <= DecimalIndex;
	if (PadCodepoint == '0' && Format->Width > ContentCount) {
		ContentLength -=
			WholeDigitCount * DigitLen + GroupCount * GroupString.Length;
		ContentCount -= WholeDigitCount + GroupCount * GroupString.Count;

		usize PadDigits = Format->Width - ContentCount;
		PadDigits -=
			((PadDigits - 1) / (3 + GroupString.Count)) * GroupString.Count;
		GroupCount = (PadDigits - 1) / 3;

		usize UnitLen	   = 3 * PadCharLen + GroupStrLen;
		usize MaxUnitCount = (USIZE_MAX - ContentLength) / UnitLen;
		if (GroupCount > MaxUnitCount) {
			GroupCount	 = MaxUnitCount;
			usize RemLen = USIZE_MAX - ContentLength - MaxUnitCount * UnitLen;
			usize RemDigits = MIN(PadDigits % 3, RemLen / PadCharLen);
			PadDigits		= MaxUnitCount * 3 + RemDigits;
		}

		ExtraWholeDigits += PadDigits - WholeDigitCount;
		WholeDigitCount	  = PadDigits;
		ContentLength += WholeDigitCount * DigitLen + GroupCount * GroupStrLen;
		ContentCount  += WholeDigitCount + GroupCount;
	}

	ssize PadCount		= MAX(Format->Width, ContentCount) - ContentCount;
	Format->ActualWidth = PadCount * PadCharLen + ContentLength;

	if (!Buffer.Text || Buffer.Length < Format->ActualWidth)
		return FSTRING_FORMAT_BUFFER_TOO_SMALL;

	if (!IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, SignString));

	usize DigitsSinceGroup = 3 - (WholeDigitCount % 3);
	for (ssize I = 0; I < WholeDigitCount; I++) {
		if (DigitsSinceGroup == 3) {
			DigitsSinceGroup = 0;
			String_BumpBytes(&Buffer, String_Cpy(Buffer, GroupString));
		}

		u32 Codepoint = '0';
		if (I >= ExtraWholeDigits && I - ExtraWholeDigits < DigitCount) {
			bigint Digit;
			MaxDigitDivisor = BigInt_SDiv(MaxDigitDivisor, Ten);
			BigInt_SDivRem(SigValue, MaxDigitDivisor, &Digit, &SigValue);
			Assert(BigInt_Compare(Digit, Ten) < 0);
			Assert(BigInt_Compare(Digit, Zero) >= 0);
			Codepoint += BigInt_ToInt(Digit);
		}

		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
		DigitsSinceGroup++;
	}

	String_BumpBytes(&Buffer, String_Cpy(Buffer, DecimalString));

	for (ssize I = 0; I < FracDigitCount; I++) {
		u32 Codepoint = '0';

		if (I < DecimalIndex && I + DigitCount >= DecimalIndex) {
			bigint Digit;
			MaxDigitDivisor = BigInt_SDiv(MaxDigitDivisor, Ten);
			BigInt_SDivRem(SigValue, MaxDigitDivisor, &Digit, &SigValue);
			Assert(BigInt_Compare(Digit, Ten) < 0);
			Assert(BigInt_Compare(Digit, Zero) >= 0);
			Codepoint += BigInt_ToInt(Digit);
		}

		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
	}

	String_BumpBytes(&Buffer, String_Cpy(Buffer, ExpString));
	String_BumpBytes(&Buffer, String_Cpy(Buffer, ExpSignString));

	for (usize I = 0; I < ExpDigitCount; I++) {
		u32 Codepoint  = '0' + ((PowTen / ExpDivisor) % 10);
		ExpDivisor	  /= 10;
		String_BumpBytes(&Buffer, String_WriteCodepoint(Buffer, Codepoint));
	}

	if (IsLeft)
		String_BumpBytes(&Buffer, String_Fill(Buffer, PadCodepoint, PadCount));

	return FSTRING_FORMAT_VALID;
}

/// @brief Writes a formatted value into the provided buffer.
/// @param[in,out] Format A pointer to the format specifier containing the
/// type, flags, and value. Cannot be null.
/// @param[in] Buffer The buffer being written into. If this is too small,
/// only the format's actual width and content size will be updated.
/// Otherwise, the buffer will be written into with its specified encoding.
/// @return
/// - `FSTRING_FORMAT_VALID`: The format was written successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: The provided output buffer was too
/// small to contain the full output.
///
/// - `FSTRING_FORMAT_TYPE_INVALID`: The provided format's type was
/// unsupported. This can occur, for example, if you provide a non-writable
/// query type.
static fstring_format_status
FString_WriteFormat(fstring_format *Format, string Buffer)
{
	Assert(Format);

	fstring_format_status Status;

	b08 NoWrite = !!(Format->Type & FSTRING_FORMAT_FLAG_NO_WRITE);
	if (NoWrite) Buffer.Length = 0;

	switch (Format->Type & FSTRING_FORMAT_TYPE_MASK) {
		case FSTRING_FORMAT_TYPE_B08:
			Status = FString_WriteBool(Format, Buffer);
			break;

		case FSTRING_FORMAT_TYPE_CHR:
			Status = FString_WriteChar(Format, Buffer);
			break;

		case FSTRING_FORMAT_TYPE_S08:
		case FSTRING_FORMAT_TYPE_S16:
		case FSTRING_FORMAT_TYPE_S32:
		case FSTRING_FORMAT_TYPE_S64:
		case FSTRING_FORMAT_TYPE_SSIZE:
			Status = FString_WriteSigned(Format, Buffer);
			break;

		case FSTRING_FORMAT_TYPE_U08:
		case FSTRING_FORMAT_TYPE_U16:
		case FSTRING_FORMAT_TYPE_U32:
		case FSTRING_FORMAT_TYPE_U64:
		case FSTRING_FORMAT_TYPE_USIZE:
			Status = FString_WriteUnsigned(Format, Buffer);
			break;

		case FSTRING_FORMAT_TYPE_R64:
			Status = FString_WriteFloat(Format, Buffer);
			break;

		case FSTRING_FORMAT_TYPE_PTR:
			Status = FString_WritePointer(Format, Buffer);
			break;

		case FSTRING_FORMAT_TYPE_STR:
			Status = FString_WriteString(Format, Buffer);
			break;

		default: Status = FSTRING_FORMAT_TYPE_INVALID;
	}

	if (NoWrite) {
		Format->ActualWidth = 0;
		if (Status == FSTRING_FORMAT_BUFFER_TOO_SMALL)
			Status = FSTRING_FORMAT_VALID;
	}

	return Status;
}

/// @brief Compute the minimum size the output buffer needs to be to contain
/// the fully formatted string, and if the buffer is large enough, write
/// into it.
/// @param[in,out] FormatList A pointer to the list of formats and other
/// useful data. Format actual widths and total text size will be updated
/// after this call. Cannot be null.
/// @param[in] Buffer The buffer being written into. If this is too small,
/// `FormatList->TotalTextSize` will be set to the required size. The buffer
/// will be written into either way with its specified encoding, up to its
/// max length.
/// @return
/// - `FSTRING_FORMAT_VALID`: The total size was computed successfully.
///
/// - `FSTRING_FORMAT_BUFFER_TOO_SMALL`: The provided output buffer was too
/// small to contain the full output.
///
/// - `FSTRING_FORMAT_TYPE_INVALID`: One of the provided formats had an
/// invalid type.
static fstring_format_status
FString_WriteFormats(fstring_format_list *FormatList, string Buffer)
{
	Assert(FormatList);

	b08 TooSmall			  = FALSE;
	FormatList->TotalTextSize = 0;
	string Src				  = FormatList->FormatString;

	// Run through the formats and accumulate their text sizes
	for (usize I = 0; I < FormatList->FormatCount; I++) {
		fstring_format *Format = &FormatList->Formats[I];

		// Add the length from the plaintext prior
		Src.Length = (usize) Format->SpecifierString.Text - (usize) Src.Text;
		while (Src.Length) {
			u32 Codepoint = String_NextCodepoint(&Src);
			if (Codepoint == '%') String_NextCodepoint(&Src);
			usize Delta = String_WriteCodepoint(Buffer, Codepoint);
			if (Buffer.Length < Delta) TooSmall = TRUE;
			String_BumpBytes(&Buffer, Delta);
			FormatList->TotalTextSize += Delta;
		}
		Src.Text += Format->SpecifierString.Length;

		switch (Format->Type & FSTRING_FORMAT_TYPE_MASK) {
			case FSTRING_FORMAT_TYPE_QUERY16:
				*(s16 *) Format->Value.Pointer = FormatList->TotalTextSize;
				break;
			case FSTRING_FORMAT_TYPE_QUERY32:
				*(s32 *) Format->Value.Pointer = FormatList->TotalTextSize;
				break;
			case FSTRING_FORMAT_TYPE_QUERY64:
				*(s64 *) Format->Value.Pointer = FormatList->TotalTextSize;
				break;

			default:
				fstring_format_status Status =
					FString_WriteFormat(Format, Buffer);
				if (Status == FSTRING_FORMAT_BUFFER_TOO_SMALL) TooSmall = TRUE;
				else if (Status != FSTRING_FORMAT_VALID) return Status;
				String_BumpBytes(&Buffer, Format->ActualWidth);
				FormatList->TotalTextSize += Format->ActualWidth;
		}
	}

	// Add the remaining plaintext length
	Src.Length = (usize) FormatList->FormatString.Text
			   + FormatList->FormatString.Length
			   - (usize) Src.Text;
	while (Src.Length) {
		u32 Codepoint = String_NextCodepoint(&Src);
		if (Codepoint == '%') String_NextCodepoint(&Src);
		usize Delta = String_WriteCodepoint(Buffer, Codepoint);
		if (Buffer.Length < Delta) TooSmall = TRUE;
		String_BumpBytes(&Buffer, Delta);
		FormatList->TotalTextSize += Delta;
	}

	return TooSmall ? FSTRING_FORMAT_BUFFER_TOO_SMALL : FSTRING_FORMAT_VALID;
}

string
FVString(string Format, va_list Args)
{
	fstring_format_list	  FormatList;
	fstring_format_status Status;

	usize  TotalFormats	  = USIZE_MAX;
	string OriginalFormat = Format;
	string ErrorString	  = EString();

	// First we have to parse the format string
	Status = FString_ParseFormatString(&Format, &FormatList);
	if (Status != FSTRING_FORMAT_VALID) {
		ErrorString.Text   = Format.Text;
		ErrorString.Length = 1;
		goto failed;
	}
	TotalFormats = FormatList.FormatCount;

	// Now we populate its params with Args
	Status = FVString_UpdateParamReferences(&FormatList, Args);
	if (Status != FSTRING_FORMAT_VALID) {
		ErrorString = FormatList.FormatString;
		goto failed;
	}

	string Buffer	= EString();
	Buffer.Encoding = Format.Encoding;

	// Need to compute the total size to know how large the buffer should
	// be.
	Status = FString_WriteFormats(&FormatList, Buffer);

	// This shouldn't happen, but...
	if (Status == FSTRING_FORMAT_VALID) return Buffer;
	if (Status != FSTRING_FORMAT_BUFFER_TOO_SMALL) {
		ErrorString = FormatList.FormatString;
		goto failed;
	}

	// Allocate the buffer on the stack. We might support other allocators
	// later.
	Buffer.Length = FormatList.TotalTextSize;
	Buffer.Text	  = Stack_Allocate(Buffer.Length);

	// Write into the buffer and return it.
	Status = FString_WriteFormats(&FormatList, Buffer);

	// This shouldn't happen, but...
	if (Status != FSTRING_FORMAT_VALID) {
		ErrorString = FormatList.FormatString;
		goto failed;
	}

	return Buffer;

// The parsing failed, so we'll return a copy of the original format string
// and log an error
failed:
	string ErrorPointer = LString(OriginalFormat.Length + 1);
	Mem_Set(ErrorPointer.Text, ' ', ErrorPointer.Length);
	Mem_Set(
		ErrorPointer.Text
			+ (usize) ErrorString.Text
			- (usize) OriginalFormat.Text,
		'^',
		ErrorString.Length
	);
	string ErrorFormat =
		FormatList.FormatCount < TotalFormats
			? CStringL(
				  "Error parsing format string, in specifier %d: "
				  "%s.\n\n%s\n%s\n\n"
			  )
			: CStringL("Error parsing format string: %_d%s.\n\n%s\n%s\n\n");
	Platform_WriteError(
		FString(
			ErrorFormat,
			FormatList.FormatCount + 1,
			FStringFormatStatusDescriptions[Status],
			OriginalFormat,
			ErrorPointer
		),
		FALSE
	);

	string Result = OriginalFormat;
	Result.Text	  = Stack_Allocate(Result.Length);
	Mem_Cpy(Result.Text, OriginalFormat.Text, Result.Length);
	return Result;
}

string
FString(string Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);

	string Result = FVString(Format, Args);

	VA_End(Args);
	return Result;
}

void
FPrint(string Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);

	string Result = FVString(Format, Args);

	VA_End(Args);

	Platform_WriteConsole(Result);
}
