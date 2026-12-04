/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "connection.h"

#include <shared.h>
#include <util/intrin.h>

#define FILE_COUNT_BITS 16
#define WORD_COUNT_BITS (_WORD_SIZE - FILE_COUNT_BITS)

typedef struct unpacked_ref {
	usize WordCount;
	usize FileCount;
} unpacked_ref;

static unpacked_ref
UnpackRef(message_ref Ref)
{ return (unpacked_ref){Ref >> FILE_COUNT_BITS, Ref & MASK(FILE_COUNT_BITS)}; }

static message_ref
PackRef(unpacked_ref Unpacked)
{
	Assert(Unpacked.WordCount <= MASK(WORD_COUNT_BITS));
	Assert(Unpacked.FileCount <= MASK(FILE_COUNT_BITS));
	return (Unpacked.WordCount << FILE_COUNT_BITS) | Unpacked.FileCount;
}

bool
ReserveMessage(
	connection *Connection,
	usize		WordCount,
	usize		FileCount,
	message	   *MessageOut
)
{
	Assert(Connection);
	Assert(WordCount >= 2);
	Assert(WordCount < MASK(WORD_COUNT_BITS));
	Assert(FileCount < MASK(FILE_COUNT_BITS));
	Assert(MessageOut);
	if (!IsConnected(Connection)) return false;

	message Message = {Connection, WordCount, FileCount, false};

	if (WordCount > Connection->SendWordsCount
		|| FileCount > Connection->SendFilesCount)
	{
		Message.Direct = true;
		*MessageOut	   = Message;
		return true;
	}

	message_ref Ref = AtomicLoad(&Connection->SendReserved, ATOMIC_FENCE_NONE);
	while (true) {
		unpacked_ref Unpacked  = UnpackRef(Ref);
		Unpacked.WordCount	  += WordCount;
		Unpacked.FileCount	  += FileCount;

		if (Unpacked.WordCount > Connection->SendWordsCount
			|| Unpacked.FileCount > Connection->SendFilesCount)
		{
			Flush(Connection);
			continue;
		}

		bool Success = AtomicCompareExchange(
			&Connection->SendReserved,
			&Ref,
			PackRef(Unpacked)
		);
		if (Success) {
			*MessageOut = Message;
			return true;
		}
	}
}

bool CommitMessage(message Message) {
	return false;
}