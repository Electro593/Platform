/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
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

fstring_format_status
FVString_UpdateParamReferences(fstring_format_list *FormatList, va_list Args);
