/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "intrin.h"
#include "memory.h"

#include <shared.h>

/// @brief This file contains string constructors and operations, including
/// string building, transcoding, parsing, and formatting. All strings are
/// represented via the `string` datastructure, which contains information about
/// its length and encoding.
///
/// All string operations currently allocate on the stack, so be sure to copy it
/// to a heap buffer for longer-term storage.
///
/// TODO:
///  - Rework printing to write to UTF32 and transcode afterward? It would
///    reduce a lot of the nastier float performance issues...
///  - Only FString & co. are tested currently. Test everything else.
///  - Finish documenting the operation functions

/***************************************************************************\
|  SECTION: Data Types                                                      |
|---------------------------------------------------------------------------|
|  All data types required to store and represent strings.                  |
\***************************************************************************/

/// @brief Represents the currently supported encoding formats for a string to
/// take on.
typedef enum string_encoding {
	/// @brief No encoding
	STRING_ENCODING_BIN,

	/// @brief 7-bit ASCII
	STRING_ENCODING_ASCII,

	/// @brief Unicode UTF-8
	STRING_ENCODING_UTF8,

	/// @brief Unicode UTF-16
	STRING_ENCODING_UTF16,

	/// @brief Unicode UTF-32
	STRING_ENCODING_UTF32,

	/// @brief WTF-16, using wchar
	STRING_ENCODING_WTF16
} string_encoding;

/// @brief Stores all relevant information about a string, including its size
/// and encoding. Null terminators are not required, and null bytes can be
/// stored within the string without issue.
typedef struct string {
	/// @brief Stores the string's total number of bytes.
	usize Length;

	/// @brief The string's total number of codepoints. May be zero, in which
	/// case either the string is empty or the count needs to be recomputed.
	usize Count;

	/// @brief The string's encoding. Must be a valid value.
	string_encoding Encoding;

	/// @brief The string's data pointer. A null pointer is treated as an empty
	/// string.
	union {
		c08					  *Text;
		char8				  *Text8;
		c16					  *Text16;
		c32					  *Text32;
		const u08 * nullable   Data;
		const char * nullable  TextC;
		const wchar * nullable TextW;
	};
} string;

/***************************************************************************\
|  SECTION: Macros                                                          |
|---------------------------------------------------------------------------|
|  Helper macros for conveniently converting literal C strings.             |
\***************************************************************************/

#define nullstr ((string) {})

/// @brief Constructs a null ASCII string.
/// @return The newly constructed string.
#define NString() nullstr

/// @brief Constructs an empty ASCII string.
/// @return The newly constructed string.
#define EString(...)                                             \
	((string) {                                                  \
		.TextC	  = MAC_IF_EMPTY (__VA_ARGS__)("", __VA_ARGS__), \
		.Encoding = STRING_ENCODING_ASCII                        \
	})

#define STRB(Array)                      \
	((string) {                          \
		.Length	  = Array.Size,          \
		.Count	  = Array.Size,          \
		.Encoding = STRING_ENCODING_BIN, \
		.Data	  = Array.Data,          \
	})
#define STR(CString)                       \
	((string) {                            \
		.Length	  = sizeof(CString) - 1,   \
		.Count	  = sizeof(CString) - 1,   \
		.Encoding = STRING_ENCODING_ASCII, \
		.TextC	  = CString,               \
	})
#define STR8(CString)                                              \
	((string) {                                                    \
		.Length	  = sizeof(MAC_CAT2(u8, CString)) - sizeof(char8), \
		.Encoding = STRING_ENCODING_UTF8,                          \
		.Text8	  = MAC_CAT2(u8, CString),                         \
	})
#define STR16(CString)                                             \
	((string) {                                                    \
		.Length	  = sizeof(MAC_CAT2(u, CString)) - sizeof(char16), \
		.Encoding = STRING_ENCODING_UTF16,                         \
		.Text16	  = MAC_CAT2(u, CString),                          \
	})
#define STR32(CString)                                             \
	((string) {                                                    \
		.Length	  = sizeof(MAC_CAT2(U, CString)) - sizeof(char32), \
		.Encoding = STRING_ENCODING_UTF32,                         \
		.Text32	  = MAC_CAT2(U, CString),                          \
	})
#define STRW(CString)                                             \
	((string) {                                                   \
		.Length	  = sizeof(MAC_CAT2(L, CString)) - sizeof(wchar), \
		.Encoding = STRING_ENCODING_WTF16,                        \
		.TextW	  = MAC_CAT2(L, CString),                         \
	})

/// @brief Constructs an ASCII string from a literal C string. Preferable over
/// `CString` since it can determine the string's size via `sizeof`. Includes
/// the null terminator.
/// @param[in] LITERAL The string literal to use. It must be a literal without
/// any width or encoding modifiers.
/// @return The newly constructed string.
#define CNStringL(LITERAL)                                     \
	CLEString(LITERAL, sizeof(LITERAL), STRING_ENCODING_ASCII)

/// @brief Calls FString with a literal format string, without its null
/// terminator.
/// @param[in] LITERAL The literal format string to use.
/// @param[in] ... The arguments to pass into FString.
/// @return The resulting formatted string.
#define FStringL(LITERAL, ...) FString(STR(LITERAL) __VA_OPT__(, ) __VA_ARGS__)

/// @brief Calls FString with a literal format string, including its null
/// terminator.
/// @param[in] LITERAL The literal format string to use.
/// @param[in] ... The arguments to pass into FString.
/// @return The resulting formatted string.
#define FNStringL(LITERAL, ...)                            \
	FString(CNStringL(LITERAL) __VA_OPT__(, ) __VA_ARGS__)

/// @brief Calls FPrint with a literal format string, including its null
/// terminator.
/// @param[in] LITERAL The literal format string to use.
/// @param[in] ... The arguments to pass into FPrint.
#define FPrintL(LITERAL, ...) FPrint(STR(LITERAL) __VA_OPT__(, ) __VA_ARGS__)

/// @brief Iterates through the codepoints of a string. Supports continue and
/// break. Does not iterate by pointer.
/// @param[in] I The name of the variable representing the codepoint's index
/// @param[in] Codepoint The name of the variable representing the codepoint
/// @param[in] Cursor The name of the variable representing the string cursor
/// @param[in] String The string to iterate over
#define STRING_FOREACH(I, Codepoint, Cursor, String)                  \
	for (string Cursor = (String); Cursor.Length; Cursor.Length = 0)  \
		for (usize I = 0; Cursor.Length; Cursor.Length = 0)           \
			for (                                                     \
				c32 Codepoint = 0;                                    \
				Cursor.Length                                         \
				&& (Codepoint = String_PeekCodepoint(&Cursor), true); \
				String_NextCodepoint(&Cursor), I++                    \
			)

/***************************************************************************\
|  SECTION: Function Prototypes                                             |
|---------------------------------------------------------------------------|
|  A listing of this file's function prototypes.                            |
\***************************************************************************/

/// @brief Constructs a new string given a text pointer, length, and
/// encoding. Count is computed based on the encoding. Make sure `Length` is
/// no larger than `Text`'s allocated size.
/// @param Text A pointer to the string's text. If null, the string will be
/// considered empty.
/// @param Length The string's length. Make sure this is correct to avoid
/// segfaults.
/// @param Encoding The string's encoding. Must be valid.
/// @return The newly constructed string.
api(util) string CLEString(vptr Text, usize Length, string_encoding Encoding);

/// @brief Constructs a new string given a null-terminated ASCII C string. The
/// string's length is the number of bytes up to, but not including, the first
/// null byte encountered. This may segfault if there isn't a null terminator.
/// @param Text A pointer to the C string to use. Will be interpreted as ASCII.
/// @return The newly constructed string.
api(util) string CString(c08 *Text);

/// @brief Constructs a new string given a null-terminated ASCII C string. The
/// string's length is the number of bytes up to and including the first null
/// byte encountered. This may segfault if there isn't a null terminator.
/// @param Text A pointer to the C string to use. Will be interpreted as ASCII.
/// @return The newly constructed string.
api(util) string CNString(c08 *Text);

/// @brief Same as `CString`, except the new string's data is allocated on the
/// heap and copied in from the provided text.
/// @param Src The string to copy.
/// @return The newly constructed string.
api(util) string HString(heap *Heap, string Src);

/// @brief Constructs a new ASCII string with a stack-allocated buffer. The
/// buffer will not be initialized.
/// @param Length The number of bytes the new string should contain.
/// @return The newly constructed string.
api(util) string LString(usize Length);

api(util) string String_TrimWhitespace(string Str);

/// @brief Locate the first index a codepoint appears in a string, starting from
/// the first character.
/// @param Str The string to search
/// @param Target The codepoint to find
/// @return The index the codepoint was found at, or `(usize) -1` if not found.
api(util) usize String_FindCharFromLeft(string Str, c32 Target);

/// @brief Find the first instance of Codepoint from the left and and split on
/// it, returning the first half and writing the second half into Cursor.
///
/// The returned strings will be views pointing to the same data.
///
/// If the codepoint is not found in the string, the full string will be
/// returned and Cursor will be an empty view at the end of the string.
/// @param Str A pointer to the string to split.
/// @param Codepoint The codepoint to split at.
/// @return The first half of the split string.
api(util) string String_SplitLeftByCodepoint(string *Str, c32 Codepoint);

/// @brief Find the first instance of Codepoint from the right and and split on
/// it, returning the second half and writing the first half into Cursor.
///
/// The returned strings will be views pointing to the same data.
///
/// If the codepoint is not found in the string, the full string will be
/// returned and Str will be nullstr.
/// @param Str A pointer to the string to split.
/// @param Codepoint The codepoint to split at.
/// @return The first half of the split string.
api(util) string String_SplitRightByCodepoint(string *Str, c32 Codepoint);

/// @brief Check whether a string begins with another, respecting encoding.
/// @param Str The string to check against.
/// @param Target The substring to find within @p Str.
/// @return Whether @p Str begins with @p Target.
api(util) b08 String_BeginsWith(string Str, string Target);

/// @brief Copy a string's entire contents into another, respecting encoding.
/// @param Dest The string to copy into.
/// @param Src The string to copy from.
/// @return The number of copied bytes.
api(util) usize String_Cpy(string Dest, string Src);

/// @brief Fill a string with a repeated codepoint, starting at index 0.
/// @param Dest The string to fill into.
/// @param Codepoint The codepoint to write.
/// @param Count The number of codepoints to fill.
/// @return The number of filled bytes.
api(util) usize String_Fill(string Dest, u32 Codepoint, usize Count);

api(util) s08 String_Cmp(string A, string B);
api(util) s08 String_CmpPtr(string *A, string *B, vptr _);
api(util) usize String_Hash(string S);
api(util) usize String_HashPtr(string *S, vptr _);
api(util) b08 String_TryParseS32(string S, s32 *NumOut);

/// @brief Bumps the string by the provided amount of bytes, up to the end of
/// the string. This includes increasing the text pointer based on the encoding
/// and reducing the length accordingly. Note that this does not consider
/// encoding, and bumping a string by an invalid amount for its encoding (such
/// as bumping a UTF-32 string by 2 bytes) may result in an invalid string. You
/// will also need to recompute the string's count afterward.
/// @param String The string to be bumped.
/// @param Amount The amount of bytes to bump the string by.
/// @return The amount the string was actually bumped by. Zero if the string is
/// invalid.
api(util) usize String_BumpBytes(string *String, usize Count);

/// @brief Bumps the string by the provided amount of codepoints, based on its
/// encoding, up to the end of the string. This includes increasing the text
/// pointer based on the encoding and reducing the length and count accordingly.
/// @param String The string to be bumped.
/// @param Amount The amount of codepoints to bump the string by.
/// @return The amount the string was actually bumped by. Zero if the string is
/// invalid.
api(util) usize String_BumpCodepoints(string *String, usize Count);

/// @brief Reads the next codepoint from a string, based on its encoding, and
/// returns it. Then bumps the string.
/// @param[in,out] String A pointer to the string being read. Will be bumped
/// past the character being read.
/// @return A unicode codepoint equivalent to the character that was read. If
/// the codepoint was invalid, such as being a surrogate half or malformed
/// UTF-8, 0xFFFD is returned instead.
api(util) u32 String_NextCodepoint(string *String);

/// @brief Reads the next codepoint from a string, based on its encoding, and
/// returns it.
/// @param[in] String A pointer to the string being read.
/// @return A unicode codepoint equivalent to the character that was read. If
/// the codepoint was invalid, such as being a surrogate half or malformed
/// UTF-8, 0xFFFD is returned instead.
api(util) u32 String_PeekCodepoint(string *String);

/// @brief Attempts to convert the provided codepoint into a character sequence
/// based on the target encoding and write it into the string.
/// @param[in] String The string to be written into. If it's not large enough to
/// contain the encoded character sequence, it remains unchanged and the
/// necessary size is returned.
/// @param[in] Codepoint The codepoint to encode into the string. If this is
/// invalid, such as being a surrogate half or greater than `0x10FFFF`, it will
/// be converted into `0xFFFD` before being encoded.
/// @return The number of characters that were written. If `String` is too
/// small, this is the number of characters that would have been written.
api(util) usize String_WriteCodepoint(string String, u32 Codepoint);

/// @brief Recomputes a string's count based on its encoding, text, and length.
/// Only count is overwritten. Invalid code sequences are counted as if they
/// were encoded as error replacement codepoints.
/// @param String The string to recount.
api(util) void String_Recount(string *String);

/// @brief Retrieves a string's count, and recomputes it if necessary.
/// @param String The string to retrieve from.
/// @return The string's count.
api(util) usize String_GetCount(string *String);

/// @brief Queries the number of bytes a given codepoint will take up in an
/// encoding.
/// @param Codepoint The codepoint to query the length of.
/// @param Encoding The encoding to convert the codepoint into.
/// @return The number of bytes necessary to represent the codepoint in the
/// provided encoding.
api(util) usize
String_GetCodepointLength(u32 Codepoint, string_encoding Encoding);

/// @brief Query what the length of a string would be if it was transcoded into
/// another format.
/// @param String The string to query.
/// @param Encoding The encoding to check the length of.
/// @return The number of bytes the transcoded string would require.
api(util) usize
String_GetTranscodedLength(string String, string_encoding Encoding);

/// @brief Format the provided template string with the given args.
/// @param[in] Format A template string to insert the parameters into. See
/// `FString` for more details.
/// @param[in] Args A va_list of parameters to insert into the format
/// string. These must align with the patterns in `Format` or stack
/// corruption may occur.
/// @return A stack-backed formatted string. If any errors occurred during
/// parsing, this will be a copy of the format string, and an error will be
/// logged.
api(util) string FVString(string Format, va_list Args);

/// @brief Format the provided template string with the given args.
/// @param[in] Format A template string to insert the parameters into. It
/// can be a string of any encoding, but special character sequences
/// beginning with '%' are treated as format specifiers. To print a plain
/// percent sign, use '%%'.
///
/// Format specifiers can be in one of two forms. All formats in the string
/// must use the same form:
///  - '%' [ flags ] [ width | '*' ] [ '.' [ precision | '*' ] ] [ size ]
///    type
///
///  - '%' index '$' [ flags ] [ width | '*' index '$' ]
///    [ '.' [ precision | '*' index '$' ] ] [ size ] type
///
/// Width is an integer that specifies the minimum number of codepoints that
/// the result should contain. If not specified, it defaults to zero. You
/// cannot specify zero directly since that would be treated as a flag. If
/// the result is smaller, it suffixes with spaces until it reaches the
/// specified width. If the result is larger, it does nothing. You can also
/// specify '*' instead of a number to read the next param as an s32 and use
/// its value as width. Negative values will be treated as positive with
/// Left Justify. Width cannot be larger than S32_MAX or less than -S32_MAX.
///
/// Precision generally specifies the minimum number of digits to print. If
/// a precision would cause the full value to be cut off, the next smallest
/// digit is rounded away from zero. You can also specify '*' instead of a
/// number to read the next param as an s32 and use its value as precision.
/// Negative values will be treated as default. Precision cannot be larger
/// than S32_MAX. If you specify '.' but no precision, it will be treated as
/// 0.
///  - For %d, %i, %x, %o, and %b, it defaults to 1 and dictates the minimum
///    number of digits to print, prefixing with zero if necessary.
///
///  - For %f and %e, it defaults to 6 and dictates the number of fractional
///    digits to print, suffixing with zero if necessary. If zero, no decimal
///    point will be printed.
///
///  - For %a, it dictates the number of fractional digits to print,
///    suffixing with zero if necessary. If zero, no radix point will be
///    printed. If default, the full precision will be printed with trailing
///    zeroes trimmed off.
///
///  - For %g, it defaults to 1 and dictates the number of significant
///    digits to print. Zero is also treated as 1. If 1, no decimal point will
///    be printed.
///
/// Flags control various formatting styles. They can be repeated as many
/// times as you'd like. The following flags are supported:
///  - '-': Left Justify. If the format's width is greater than its content,
///    padding will be suffixed instead of prefixed, effectively aligning
///    the result to the left.
///
///  - '+': Prefix Sign. For %d, %i, %f, %e, %g, and %a, this forces '+' to
///    be prefixed for positive values.
///
///  - ' ': Prefix Space. For %d, %i, %f, %e, %g, and %a, this forces ' ' to
///    be prefixed for positive values. This does nothing if Prefix Sign is
///    specified as well.
///
///  - '#': Specify Radix. This usually prints radix-specific information.
///    For %x, prefix with '0x'. For %o, prefix with '0'. For %b, prefix with
///    '0b'. For %a, %f, and %e, force '.' even with no fractional digits.
///    For %g, force '.' and don't trim trailing zeroes.
///
///  - ''': Separate Groups. This delimits integer digits with separator
///    characters, usually ',' every three digits for decimal numbers, '_'
///    every four for hex, '_' every eight for binary, and '_' every three
///    for octal.
///
///  - '0': Pad With Zero. This extends integer values with leading zeroes
///    up to the format's width, rather than padding with spaces. These zeroes
///    are delimited if Separate Groups is flagged as well. A group delimiter
///    may cause the result to exceed the format's width by at most one
///    digit. This does nothing if Left Justify or a precision is specified.
///
///  - '_': No Write. This reads a param as the provided type but does not
///    print it, which can be useful to skip params or indexes.
///
/// Indexes specify which parameter to use for the type, width, or precision.
/// For example, `%2$*1$.*3$` would specify width via the first parameter, the
/// value via the second, and precision via the third. Indexes must be at least
/// 1 and no greater than S32_MAX. You cannot skip any indexes due to
/// limitations with C varargs, but you can use the '_' flag to achieve the same
/// effect. You cannot redefine a parameter to be different types-- for example,
/// `%1$*1$f` is invalid because you're defining parameter 1 as both an r64 (the
/// value) and an s32 (width). Note that `%1$*1$d` is valid since both specify
/// s32.
///
/// Type specifies what kind of data a parameter should be printed as. Some
/// types allow uppercase variants-- those will capitalize any relevant
/// alphabetical characters in their outputs. Note that '%C' and '%S' will not
/// capitalize their contents. The following parameters are supported:
///  - %d/%i : Signed decimal integer.
///  - %u    : Unsigned decimal integer.
///  - %o    : Unsigned octal integer. Uses the digits [0-7].
///  - %x/%X : Unsigned hexadecimal integer. Uses the digits [0-9a-f].
///  - %b/%B : Unsigned binary integer. Uses the digits [01].
///  - %f/%F : Standard float. Prints as 'nan', 'inf', or `[-]ddd.ddd`.
///  - %e/%E : Exponential float. Prints as 'nan', 'inf', or `[-]d.ddde[+-]dd`.
///  - %g/%G : Fit float. Prints as exponential if the exponent would be >=
///            precision or < -4. Otherwise, prints as standard.
///  - %a/%A : Hex float. Prints as 'nan', 'inf', or `[-]0xh.hhhp[+-]dd`. The
///            whole digit will always be 1 unless the number is denormal or
///            zero, in which case it will be zero.
///  - %T    : Boolean value. Prints 'true' or 'false'.
///  - %c/%C : Character. Wide characters (%C and %lc) are unicode codepoints.
///  - %s/%S : String. It's transcoded into the output encoding.
///  - %p    : Pointer. Will be treated as %#x regardless of flags or precision.
///  - %n    : Query. The integer it points to will be updated with the current
///            number of characters output at that point.
///
/// Size refers to a character sequence that denotes, in combination with type,
/// what kind of data to interpret each parameter as. The following sizes are
/// supported:
///
/// |      | %d/%i | %u    | %f/%F | %T  | %c  | %C  | %s/%S  |  %p  |  %n  |
/// |      |       | %o    | %e/%E |     |     |     |        |      |      |
/// |      |       | %x/%X | %g/%G |     |     |     |        |      |      |
/// |      |       | %b/%B | %a/%A |     |     |     |        |      |      |
/// |------|-------|-------|-------|-----|-----|-----|--------|------|------|
/// |      |  s32  |  u32  |  r64  | b08 | c08 | c32 | string | vptr | s32* |
/// | hh   |  s08  |  u08  |       |     |     |     |        |      |      |
/// | h    |  s16  |  u16  |       |     |     |     |        |      | s16* |
/// | l    |  s64  |  u64  |       |     | c32 |     | string |      | s64* |
/// | ll   |  s64  |  u64  |       |     |     |     |        |      |      |
/// | q    |  s64  |  u64  |       |     |     |     |        |      |      |
/// | L    |       |       |  r64  |     |     |     |        |      |      |
/// | j    | ssize | usize |       |     |     |     |        |      |      |
/// | t    | ssize | usize |       |     |     |     |        |      |      |
/// | z    | ssize | usize |       |     |     |     |        |      |      |
/// | Z    | ssize | usize |       |     |     |     |        |      |      |
/// | w8   |  s08  |  u08  |       |     |     |     |        |      |      |
/// | w16  |  s16  |  u16  |       |     |     |     |        |      |      |
/// | w32  |  s32  |  u32  |       |     |     |     |        |      |      |
/// | w64  |  s64  |  u64  |       |     |     |     |        |      |      |
/// | wf8  |  s08  |  u08  |       |     |     |     |        |      |      |
/// | wf16 |  s16  |  u16  |       |     |     |     |        |      |      |
/// | wf32 |  s32  |  u32  |       |     |     |     |        |      |      |
/// | wf64 |  s64  |  u64  |       |     |     |     |        |      |      |
///
/// @param[in] ... A vaiadic list of parameters to insert into the format
/// string. These must align with the patterns in `Format` or stack
/// corruption may occur.
/// @return A stack-backed formatted string. If any errors occurred during
/// parsing, this will be a copy of the format string, and an error will be
/// logged.
api(util) string FString(string Format, ...);
api(util) void FPrint(string Format, ...);
