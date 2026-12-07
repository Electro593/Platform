/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "request.h"

#include "client.h"
#include "object.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <wayland.h>

static void
DestroyRequest(request *Request)
{
	Assert(Request);
	if (!Request->IsInitialized) return;

	if (Request->IsDirect) Heap_FreeA(Request->Words);
	for (usize I = 0; I < Request->FileCount; I++) Sys_Close(Request->Files[I]);

	Mem_Set(Request, 0, sizeof(request));
}

static bool
MaybeCompact(request *Request, usize WithCount)
{
	Assert(Request);
	if (Request->IsDirect) return true;

	client *Client = Request->Client;

	u08 *RequestWordsEnd =
		(u08 *) (Request->Words + Request->WordCount + WithCount);
	u08 *ConnectionWordsEnd = Client->OutData + sizeof(Client->OutData);
	if (RequestWordsEnd <= ConnectionWordsEnd) return true;

	Platform_LockMutex(&Client->OutLock);

	if (Client->OutDataSize) {
		sys_cmsghdr *Files		  = (sys_cmsghdr *) Client->OutFilesData;
		u16			 OldFilesSize = Files->Length;
		u16			 OldDataSize  = Client->OutDataSize;

		Platform_UnlockMutex(&Client->OutLock);
		if (!FlushInternal(Client, Client->OutData)) return false;
		Platform_LockMutex(&Client->OutLock);

		if (OldFilesSize != Files->Length) {
			Assert(!Files->Length);
			Mem_Cpy(
				Files->Data,
				Request->Files,
				Request->FileCount * sizeof(wl_file)
			);
			Request->Files = (wl_file *) Files->Data;
		}

		if (OldDataSize != Client->OutDataSize) {
			wl_uint *OutWords =
				(wl_uint *) &Client->OutData[Client->OutDataSize];
			Mem_Cpy(
				OutWords,
				Request->Words,
				Request->WordCount * sizeof(wl_uint)
			);
			Request->Words = OutWords;
			RequestWordsEnd =
				(u08 *) (Request->Words + Request->WordCount + WithCount);
		}
	}

	if (RequestWordsEnd <= ConnectionWordsEnd) {
		Request->IsDirect = true;
		wl_uint *OldWords = Request->Words;
		Request->Words	  = Heap_AllocateA(Client->Heap, MAX_REQUEST_SIZE);
		Mem_Cpy(Request->Words, OldWords, Request->WordCount * sizeof(wl_uint));
	}

	Platform_UnlockMutex(&Client->OutLock);
	return true;
}

bool
WriteWord(request *Request, wl_uint Word)
{ return WriteWords(Request, sizeof(Word), &Word); }

bool
WriteWords(request *Request, usize Size, void *Data)
{
	Assert(Request);
	Assert(!Size || Data);
	if (!Request->IsInitialized) return true;

	usize Count = ALIGN_UP(Size, sizeof(wl_uint)) / sizeof(wl_uint);
	if (!Count) return true;

	if ((usize) Request->WordCount + Count > MAX_REQUEST_WORDS) {
		Disconnect(Request->Client);
		DestroyRequest(Request);
		Request->IsTooLarge = true;
		return false;
	}

	if (!MaybeCompact(Request, Count)) {
		DestroyRequest(Request);
		return false;
	}

	Request->Words[Count - 1] = 0;
	Mem_Cpy(&Request->Words[Request->WordCount], Data, Size);
	Request->WordCount += Count;
	return true;
}

bool
WriteFile(request *Request, wl_file File)
{
	Assert(Request);
	Assert(Request->FileCount < MAX_REQUEST_FILES);

	sys_fd Result = Sys_Fcntl(File, SYS_F_DUPFD_CLOEXEC, 0);
	if (Result < 0) {
		Disconnect(Request->Client);
		DestroyRequest(Request);
		return false;
	}

	if (!Request->IsInitialized) {
		Sys_Close(Result);
		return true;
	}

	Request->Files[Request->FileCount++] = Result;
	return true;
}

request
BeginRequest(const object *Object, u16 Opcode)
{
	Assert(Object);
	client *Client = ObjectConnection(Object);

	Platform_LockMutex(&Client->RequestLock);
	request Request = {};

	Platform_LockMutex(&Client->OutLock);
	if (IsConnected(Client)) {
		Request.IsInitialized = true;
		Request.Words = (wl_uint *) (Client->OutData + Client->OutDataSize);
		Request.Files =
			(wl_file *) ((sys_cmsghdr *) Client->OutFilesData)->Data;
	}
	Platform_UnlockMutex(&Client->OutLock);

	WriteWord(&Request, Object->Wl.Id);
	WriteWord(&Request, Opcode);

	return Request;
}

void
EndRequest(request *Request)
{
	Assert(Request);
	client *Client = Request->Client;

	if (Request->IsInitialized) {
		Request->Words[1] |= (Request->WordCount * sizeof(wl_uint)) << 16;

		Platform_LockMutex(&Client->OutLock);
		sys_cmsghdr *Files = (sys_cmsghdr *) Client->OutFilesData;
		Assert(Client->OutData + Client->OutDataSize == (u08 *) Request->Words);
		Assert(Client->OutFilesData + Files->Length == (u08 *) Request->Files);
		Client->OutDataSize += Request->WordCount * sizeof(wl_uint);
		Files->Length		+= Request->FileCount * sizeof(wl_file);
		Platform_UnlockMutex(&Client->OutLock);

		if (Request->IsDirect) FlushInternal(Client, Request->Words);
		DestroyRequest(Request);
	}

	Platform_UnlockMutex(&Client->RequestLock);
}
