/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
#include <util/intrin.h>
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
typedef enum fstring_format_type : u32 {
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

/// @brief String descriptions for each format status, used for logging errors.
extern string FStringFormatStatusDescriptions[];

/// @brief State machine for format type parsing. Each character is mapped into
/// a lookup table in the range '1'..'z'. Since this is a static table, it's
/// initialized to zero, so any invalid transition results in the invalid type
/// 0. At most 5 iterations are required to completely parse a type, such as
/// `wf64`, but in practice most will only require 1-3.
extern fstring_format_type FStringFormatTypeStateMachine[]['z' - '1' + 1];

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
fstring_format_status FString_ParseFormatInt(string *FormatCursor, s32 *IntOut);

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
fstring_format_status FString_ParseFormatIndex(
	string *FormatCursor,
	s32	   *IndexOut,
	b08	   *UseIndexes,
	b08		SetIndexUsage
);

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
fstring_format_status
FString_ParseFormatFlags(string *FormatCursor, fstring_format_type *FlagsOut);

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
fstring_format_status
FString_ParseFormatType(string *FormatCursor, fstring_format_type *TypeOut);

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
fstring_format_status FString_ParseFormat(
	string		   *FormatCursor,
	fstring_format *FormatOut,
	b08			   *UseIndexes,
	b08				SetIndexUsage
);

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
/// pattern.fstring_format_status
fstring_format_status FString_ParseFormatString(
	string				*FormatCursor,
	fstring_format_list *FormatListOut
);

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
fstring_format_status
FVString_UpdateParamReferences(fstring_format_list *FormatList, va_list Args);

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
fstring_format_status
FString_WriteString(fstring_format *Format, string Buffer);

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
fstring_format_status FString_WriteChar(fstring_format *Format, string Buffer);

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
fstring_format_status FString_WriteBool(fstring_format *Format, string Buffer);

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
fstring_format_status
FString_WriteUnsigned(fstring_format *Format, string Buffer);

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
fstring_format_status
FString_WritePointer(fstring_format *Format, string Buffer);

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
fstring_format_status
FString_WriteSigned(fstring_format *Format, string Buffer);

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
fstring_format_status
FString_WriteHexFloat(fstring_format *Format, string Buffer);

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
fstring_format_status FString_WriteFloat(fstring_format *Format, string Buffer);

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
fstring_format_status
FString_WriteFormat(fstring_format *Format, string Buffer);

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
fstring_format_status
FString_WriteFormats(fstring_format_list *FormatList, string Buffer);
