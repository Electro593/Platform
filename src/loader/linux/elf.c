/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "elf.h"

#include "entry.h"
#include "linux.h"

#include <linux.h>
#include <loader.h>
#include <shared.h>
#include <util/string.h>

#ifdef X64
__asm__(
	".globl Elf_LazyRelocationCallback  \n"
	"Elf_LazyRelocationCallback:        \n"
	"	push %rdi                       \n"
	"	push %rsi                       \n"
	"	push %rdx                       \n"
	"	push %rcx                       \n"
	"	push %r8                        \n"
	"	push %r9                        \n"
	"	push %r10                       \n"
	"	mov 56(%rsp), %rdi              \n"
	"	mov 64(%rsp), %rsi              \n"
	"	call Elf_HandleLazyRelocation   \n"
	"	pop %r10                        \n"
	"	pop %r9                         \n"
	"	pop %r8                         \n"
	"	pop %rcx                        \n"
	"	pop %rdx                        \n"
	"	pop %rsi                        \n"
	"	pop %rdi                        \n"
	"	add $16, %rsp                   \n"
	"	jmp *%rax                       \n"
);
extern usize Elf_LazyRelocationCallback(elf_state *State, usize RelocIndex);
#endif

elf_program_header *
Elf_GetProgramHeader(elf_state *State, u64 Index)
{
	if (!State->ProgramHeaderTable) return 0;
	return (vptr) (State->ProgramHeaderTable
				   + State->Header.ProgramHeaderSize * Index);
}

b08
Elf_StrEqual(c08 *Name, c08 *Expected)
{
	c08 *A, *B;
	for (A = Name, B = Expected; *A && *B && *A == *B; A++, B++);
	return !*A && !*B;
}

u32
Elf_Hash(c08 *Name)
{
	u32 Hash = 0;
	while (*Name) {
		Hash  = (Hash << 4) + *Name++;
		u32 G = Hash & 0xF0000000;
		if (G) Hash ^= G >> 24;
		Hash &= ~G;
	}
	return Hash;
}

u32
Elf_GnuHash(c08 *Name)
{
	u32 Hash = 5381;
	while (*Name) Hash = (Hash << 5) + Hash + *Name++;
	return Hash;
}

elf_symbol *
Elf_LookupSymbol_Hash(elf_state *State, c08 *Name)
{
	elf_hash_table *HashTab			= State->Dynamic.Hash;
	c08			   *StrTab			= State->Dynamic.StrTab;
	vptr			SymTab			= State->Dynamic.SymTab;
	usize			SymTabEntrySize = State->Dynamic.SymTabEntrySize;

	elf_word *Buckets = HashTab->Data;
	elf_word *Chains  = Buckets + HashTab->BucketCount;

	u32 Hash = Elf_GnuHash(Name);

	u32 SymIndex = Buckets[Hash % HashTab->BucketCount];
	while (SymIndex != ELF_SYMBOL_INDEX_UNDEFINED) {
		elf_symbol *Symbol	= SymTab + SymIndex * SymTabEntrySize;
		c08		   *SymName = StrTab + Symbol->Name;
		if (Elf_StrEqual(SymName, Name)) return Symbol;

		SymIndex = Chains[SymIndex];
	}

	return NULL;
}

elf_symbol *
Elf_LookupSymbol_GnuHash(elf_state *State, c08 *Name)
{
	elf_gnu_hash_table *HashTab			= State->Dynamic.GnuHash;
	c08				   *StrTab			= State->Dynamic.StrTab;
	vptr				SymTab			= State->Dynamic.SymTab;
	usize				SymTabEntrySize = State->Dynamic.SymTabEntrySize;

	usize BloomWords =
		HashTab->BloomSize
		* ((State->Header.Ident.FileClass == ELF_CLASS_32) ? 1 : 2);

	elf32_word	*Bloom32 = (vptr) HashTab->Data;
	elf64_xword *Bloom64 = (vptr) HashTab->Data;

	elf_word *Buckets = HashTab->Data + BloomWords;
	elf_word *Chain	  = Buckets + HashTab->BucketCount;

	u32 Hash  = Elf_GnuHash(Name);
	u32 Hash2 = Hash >> HashTab->BloomShift;

	if (State->Header.Ident.FileClass == 32) {
		u32 N = Bloom32[(Hash >> 5) & (HashTab->BloomSize - 1)];
		u32 B = (1 << (Hash & 31)) | (1 << (Hash2 & 31));
		if ((N & B) != B) return NULL;
	} else {
		u64 N = Bloom64[(Hash >> 6) & (HashTab->BloomSize - 1)];
		u64 B = (1ull << (Hash & 63)) | (1ull << (Hash2 & 63));
		if ((N & B) != B) return NULL;
	}

	u32	 SymIndex	= Buckets[Hash % HashTab->BucketCount];
	u32 *ChainEntry = Chain + SymIndex - HashTab->SymbolOffset;

	while (1) {
		if ((Hash >> 1) == (*ChainEntry >> 1)) {
			elf_symbol *Symbol	= SymTab + SymIndex * SymTabEntrySize;
			c08		   *SymName = StrTab + Symbol->Name;
			if (Elf_StrEqual(SymName, Name)) return Symbol;
		}

		if (*ChainEntry & 1) break;
		ChainEntry++, SymIndex++;
	}

	return NULL;
}

elf_symbol *
Elf_LookupSymbol(
	elf_state  *State,
	c08		   *Name,
	elf_symbol *Symbol,
	elf_state **StateOut
)
{
	if (!Symbol) {
		if (State->Dynamic.Hash) Symbol = Elf_LookupSymbol_Hash(State, Name);
		if (State->Dynamic.GnuHash)
			Symbol = Elf_LookupSymbol_GnuHash(State, Name);
	}

	if (Symbol && Symbol->SectionIndex != ELF_SYMBOL_INDEX_UNDEFINED) {
		*StateOut = State;
		return Symbol;
	}

	// TODO: Handle nested dependencies with breadth-first search

	elf_dynamic *Dynamic = State->Dynamic.Dynamics;
	while (Dynamic->Tag != ELF_DYNAMIC_TAG_NULL) {
		if (Dynamic->Tag == ELF_DYNAMIC_TAG_NEEDED) {
			loader_module *Module =
				Loader_OpenShared(State->Dynamic.StrTab + Dynamic->Value);

			if (Module) {
				Symbol = Elf_LookupSymbol(&Module->Elf, Name, NULL, StateOut);

				Loader_CloseShared(Module);

				if (Symbol) return Symbol;
			}
		}
		Dynamic++;
	}

	return NULL;
}

usize
Elf_ResolveSymbol(elf_state *State, c08 *Name, elf_symbol *Symbol)
{
	elf_state *FoundState;
	if (Name) Symbol = Elf_LookupSymbol(State, Name, Symbol, &FoundState);

	if (!Symbol || Symbol->SectionIndex == ELF_SYMBOL_INDEX_UNDEFINED) return 0;

	usize Value = Symbol->Value;
	if (Symbol->SectionIndex != ELF_SYMBOL_INDEX_ABSOLUTE)
		Value += (usize) FoundState->ImageAddress;

	return Value;
}

usize
Elf_ExtractAddend(elf_state *State, unused usize Type)
{
	switch (State->Header.Machine) {
		case ELF_MACHINE_X86_64: return 0;	// X86_64 uses only Rela
		default				   : return 0;
	}
}

usize
Elf_ComputeRelocation(elf_state *State, usize Type, usize A, usize S, usize B)
{
	usize V = 0;
	switch (State->Header.Machine) {
		case ELF_MACHINE_X86_64: {
			switch (Type) {
				case ELF_RELOCATION_X86_64_64		: V = S + A; break;
				case ELF_RELOCATION_X86_64_GLOB_DAT : V = S; break;
				case ELF_RELOCATION_X86_64_JUMP_SLOT: V = S; break;
				case ELF_RELOCATION_X86_64_RELATIVE : V = B + A; break;
			}
		} break;
	}
	return V;
}

void
Elf_ApplyRelocation(elf_state *State, vptr Target, usize Type, usize Value)
{
	u64 *V64 = Target;
	switch (State->Header.Machine) {
		case ELF_MACHINE_X86_64: {
			switch (Type) {
				case ELF_RELOCATION_X86_64_64		: *V64 = Value; break;
				case ELF_RELOCATION_X86_64_GLOB_DAT : *V64 = Value; break;
				case ELF_RELOCATION_X86_64_JUMP_SLOT: *V64 = Value; break;
				case ELF_RELOCATION_X86_64_RELATIVE : *V64 = Value; break;
			}
		} break;
	}
}

elf_error
Elf_HandleRelocations(
	elf_state *State,
	vptr	   Relocs,
	usize	   RelocEntrySize,
	usize	   RelocsSize,
	b08		   IsRela,
	c08		  *StrTab,
	vptr	   SymTab,
	usize	   SymTabEntrySize
)
{
	vptr  PrevTarget = NULL;
	usize Value		 = 0;
	usize RelocType	 = 0;
	vptr  Cursor	 = Relocs;
	usize Base		 = (usize) State->ImageAddress;
	while (Cursor < Relocs + RelocsSize) {
		elf_relocation	 *Rel  = Cursor;
		elf_relocation_a *Rela = Cursor;

		vptr Target = (vptr) Base + Rel->Offset;
		if (PrevTarget != Target) {
			if (PrevTarget)
				Elf_ApplyRelocation(State, PrevTarget, RelocType, Value);

			if (IsRela) Value = Rela->Addend;
			else Value = Elf_ExtractAddend(State, RelocType);
		}

		usize SymbolIndex;
		if (State->Header.Ident.FileClass == ELF_CLASS_32) {
			SymbolIndex = Rela->Info >> 8;
			RelocType	= Rela->Info & 0xFF;
		} else {
			SymbolIndex = Rela->Info >> 32;
			RelocType	= Rela->Info & 0xFFFFFFFF;
		}

		usize SymbolValue = 0;
		if (SymbolIndex) {
			elf_symbol *Symbol =
				(elf_symbol *) (SymTab + SymTabEntrySize * SymbolIndex);
			c08 *SymbolName = StrTab + Symbol->Name;
			SymbolValue		= Elf_ResolveSymbol(State, SymbolName, Symbol);
		}

		Value =
			Elf_ComputeRelocation(State, RelocType, Value, SymbolValue, Base);

		PrevTarget	= Target;
		Cursor	   += RelocEntrySize;
	}

	if (PrevTarget) Elf_ApplyRelocation(State, PrevTarget, RelocType, Value);

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_SetupLazyRelocation(
	elf_state *State,
	vptr	   Relocs,
	usize	   RelocEntrySize,
	usize	   RelocsSize,
	vptr	   PltGot
)
{
	vptr  Cursor = Relocs;
	usize Base	 = (usize) State->ImageAddress;
	while (Cursor < Relocs + RelocsSize) {
		elf_relocation *Rel		= Cursor;
		usize		   *Target	= (vptr) Base + Rel->Offset;
		*Target				   += Base;
		Cursor				   += RelocEntrySize;
	}

	usize *Words = PltGot;
	Words[1]	 = (usize) State;
	Words[2]	 = (usize) Elf_LazyRelocationCallback;

	return ELF_ERROR_SUCCESS;
}

usize
Elf_HandleLazyRelocation(elf_state *State, usize RelocIndex)
{
	usize IsRela = State->Dynamic.PltRel == ELF_DYNAMIC_TAG_RELA;
	usize RelocSize =
		IsRela ? sizeof(elf_relocation_a) : sizeof(elf_relocation);

	elf_relocation_a *Reloc =
		(vptr) (State->Dynamic.JmpRel + RelocIndex * RelocSize);

	usize Base	 = (usize) State->ImageAddress;
	vptr  Target = State->ImageAddress + Reloc->Offset;
	usize SymbolIndex, RelocType;
	if (State->Header.Ident.FileClass == ELF_CLASS_32) {
		SymbolIndex = Reloc->Info >> 8;
		RelocType	= Reloc->Info & 0xFF;
	} else {
		SymbolIndex = Reloc->Info >> 32;
		RelocType	= Reloc->Info & 0xFFFFFFFF;
	}

	usize Addend = IsRela ? Reloc->Addend : Elf_ExtractAddend(State, RelocType);

	usize SymbolValue = 0;
	if (SymbolIndex) {
		elf_symbol *Symbol	   = State->Dynamic.SymTab
							   + State->Dynamic.SymTabEntrySize * SymbolIndex;
		c08		   *SymbolName = State->Dynamic.StrTab + Symbol->Name;
		SymbolValue			   = Elf_ResolveSymbol(State, SymbolName, Symbol);
	}

	usize Value =
		Elf_ComputeRelocation(State, RelocType, Addend, SymbolValue, Base);

	Elf_ApplyRelocation(State, Target, RelocType, Value);

	return Value;
}

elf_error
Elf_ReadDynamics(elf_state *State)
{
	elf_dynamic_state *DynState = &State->Dynamic;
	vptr			   Base		= State->ImageAddress;

	for (usize I = 0; I < State->Header.ProgramHeaderCount; I++) {
		elf_program_header *Header = Elf_GetProgramHeader(State, I);
		if (Header->Type != ELF_SEGMENT_TYPE_DYNAMIC) continue;
		DynState->Dynamics = Base + Header->VirtualAddress;
		break;
	}

	usize SoName = 0, RPath = 0, RunPath = 0;

	elf_dynamic *Dynamic = DynState->Dynamics;
	while (Dynamic->Tag != ELF_DYNAMIC_TAG_NULL) {
		switch (Dynamic->Tag) {
			case ELF_DYNAMIC_TAG_PLTRELSZ:
				DynState->PltRelSize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_PLTGOT:
				DynState->PltGot = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_HASH:
				DynState->Hash = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_STRTAB:
				DynState->StrTab = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_SYMTAB:
				DynState->SymTab = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_RELA:
				DynState->Rela = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_RELASZ:
				DynState->RelaSize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_RELAENT:
				DynState->RelaEntrySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_STRSZ:
				DynState->StrTabSize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_SYMENT:
				DynState->SymTabEntrySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_INIT:
				DynState->Init = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_FINI:
				DynState->Fini = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_SONAME: SoName = Dynamic->Value; break;
			case ELF_DYNAMIC_TAG_RPATH : RPath = Dynamic->Value; break;
			case ELF_DYNAMIC_TAG_SYMBOLIC:
				DynState->Flags |= ELF_DYNAMIC_FLAG_SYMBOLIC;
				break;
			case ELF_DYNAMIC_TAG_REL:
				DynState->Rel = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_RELSZ:
				DynState->RelSize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_RELENT:
				DynState->RelEntrySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_PLTREL:
				DynState->PltRel = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_DEBUG:
				Dynamic->Pointer = (elf_addr) DynState->Debug;
				break;
			case ELF_DYNAMIC_TAG_TEXTREL:
				DynState->Flags |= ELF_DYNAMIC_FLAG_TEXTREL;
				break;
			case ELF_DYNAMIC_TAG_JMPREL:
				DynState->JmpRel = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_BIND_NOW:
				DynState->Flags |= ELF_DYNAMIC_FLAG_BIND_NOW;
				break;
			case ELF_DYNAMIC_TAG_INIT_ARRAY:
				DynState->InitArray = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_FINI_ARRAY:
				DynState->FiniArray = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_INIT_ARRAYSZ:
				DynState->InitArraySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_FINI_ARRAYSZ:
				DynState->FiniArraySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_RUNPATH: RunPath = Dynamic->Value; break;
			case ELF_DYNAMIC_TAG_FLAGS:
				DynState->Flags |= Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_PREINIT_ARRAY:
				DynState->PreinitArray = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_PREINIT_ARRAYSZ:
				DynState->PreinitArraySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_SYMTAB_SHNDX:
				DynState->SymTabShndx = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_RELRSZ:
				DynState->RelrSize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_RELR:
				DynState->Relr = Base + Dynamic->Pointer;
				break;
			case ELF_DYNAMIC_TAG_RELRENT:
				DynState->RelrEntrySize = Dynamic->Value;
				break;
			case ELF_DYNAMIC_TAG_GNU_HASH:
				DynState->GnuHash = Base + Dynamic->Pointer;
				break;
		}
		Dynamic++;
	}

	DynState->SoName  = DynState->StrTab + SoName;
	DynState->RPath	  = DynState->StrTab + RPath;
	DynState->RunPath = DynState->StrTab + RunPath;

	if (State->Dynamic.Flags & ELF_DYNAMIC_FLAG_STATIC_TLS)
		return ELF_ERROR_NOT_SUPPORTED;

	if (!State->Dynamic.Hash && !State->Dynamic.GnuHash)
		return ELF_ERROR_INVALID_FORMAT;

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_HandleDynamicRelocations(elf_state *State)
{
	if (State->Dynamic.Rel) {
		elf_error Error = Elf_HandleRelocations(
			State,
			State->Dynamic.Rel,
			State->Dynamic.RelEntrySize,
			State->Dynamic.RelSize,
			FALSE,
			State->Dynamic.StrTab,
			State->Dynamic.SymTab,
			State->Dynamic.SymTabEntrySize
		);
		if (Error) return Error;
	}

	if (State->Dynamic.Rela) {
		elf_error Error = Elf_HandleRelocations(
			State,
			State->Dynamic.Rela,
			State->Dynamic.RelaEntrySize,
			State->Dynamic.RelaSize,
			TRUE,
			State->Dynamic.StrTab,
			State->Dynamic.SymTab,
			State->Dynamic.SymTabEntrySize
		);
		if (Error) return Error;
	}

	if (State->Dynamic.JmpRel) {
		b08 IsRela = State->Dynamic.PltRel == ELF_DYNAMIC_TAG_RELA;
		if (State->Dynamic.Flags & ELF_DYNAMIC_FLAG_BIND_NOW) {
			elf_error Error = Elf_HandleRelocations(
				State,
				State->Dynamic.JmpRel,
				IsRela ? sizeof(elf_relocation_a) : sizeof(elf_relocation),
				State->Dynamic.PltRelSize,
				IsRela,
				State->Dynamic.StrTab,
				State->Dynamic.SymTab,
				State->Dynamic.SymTabEntrySize
			);
			if (Error) return Error;
		} else {
			elf_error Error = Elf_SetupLazyRelocation(
				State,
				State->Dynamic.JmpRel,
				IsRela ? sizeof(elf_relocation_a) : sizeof(elf_relocation),
				State->Dynamic.PltRelSize,
				State->Dynamic.PltGot
			);
			if (Error) return Error;
		}
	}

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_LoadDynamicLoadSegment(
	elf_state		   *State,
	vptr				Base,
	elf_program_header *Header
)
{
	usize PageMask = State->PageSize - 1;

	usize Padding  = Header->VirtualAddress & PageMask;
	vptr  ProgBase = Base + (Header->VirtualAddress - State->VAddrOffset);

	s32 Prot = ((Header->Flags & ELF_SEGMENT_FLAG_READ) ? LINUX_PROT_READ : 0)
			 | ((Header->Flags & ELF_SEGMENT_FLAG_WRITE) ? LINUX_PROT_WRITE : 0)
			 | ((Header->Flags & ELF_SEGMENT_FLAG_EXEC) ? LINUX_PROT_EXEC : 0);

	s32 Flags = LINUX_MAP_PRIVATE | LINUX_MAP_FIXED;

	// Try to map the file portion into memory
	if (Header->FileSize > 0) {
		vptr Addr = LinuxMMap(
			(vptr) ((usize) ProgBase & ~PageMask),
			(Header->FileSize + Padding + PageMask) & ~PageMask,
			Prot,
			Flags,
			State->FileDescriptor,
			Header->Offset - Padding
		);
		if ((usize) Addr & PageMask) return ELF_ERROR_INVALID_MEM_MAP;
	}

	// Try to map the nobits portion into memory
	if (Header->MemSize > Header->FileSize) {
		vptr NoBitsStart = ProgBase + Header->FileSize;

		usize NoBitsPadding =
			State->PageSize - ((usize) NoBitsStart & PageMask);

		for (usize I = 0; I < NoBitsPadding; I++) ((u08 *) NoBitsStart)[I] = 0;

		if (Header->MemSize > Header->FileSize + NoBitsPadding) {
			vptr NoBitsBase =
				(vptr) (((usize) ProgBase + Header->FileSize + PageMask)
						& ~PageMask);
			usize NoBitsExtra =
				Header->MemSize - Header->FileSize - NoBitsPadding;
			vptr Addr = LinuxMMap(
				NoBitsBase,
				NoBitsExtra,
				Prot,
				Flags | LINUX_MAP_ANONYMOUS,
				-1,
				0
			);
			if ((usize) Addr & PageMask) return ELF_ERROR_INVALID_MEM_MAP;

			for (usize I = 0; I < NoBitsExtra; I++) ((u08 *) NoBitsBase)[I] = 0;
		}
	}

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_ReadSegments(elf_state *State)
{
	usize MinVAddr = (usize) -1;
	usize MaxVAddr = 0;

	for (usize I = 0; I < State->Header.ProgramHeaderCount; I++) {
		elf_program_header *Header = Elf_GetProgramHeader(State, I);
		switch (Header->Type) {
			case ELF_SEGMENT_TYPE_LOAD: {
				if (MinVAddr > Header->VirtualAddress)
					MinVAddr = Header->VirtualAddress;
				if (MaxVAddr < Header->VirtualAddress + Header->MemSize)
					MaxVAddr = Header->VirtualAddress + Header->MemSize;
			} break;
		}
	}

	if (MinVAddr == (usize) -1) return ELF_ERROR_INVALID_FORMAT;

	usize PageMask		= State->PageSize - 1;
	MinVAddr		   &= ~PageMask;
	State->VAddrOffset	= MinVAddr;
	State->ImageSize	= (MaxVAddr - MinVAddr + PageMask) & ~PageMask;

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_LoadSegments(elf_state *State)
{
	if (State->Header.Type == ELF_TYPE_DYNAMIC) {
		elf_error Error = Elf_ReadSegments(State);
		if (Error) return Error;

		vptr Base = LinuxMMap(
			NULL,
			State->ImageSize,
			LINUX_PROT_NONE,
			LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS | LINUX_MAP_NORESERVE,
			-1,
			0
		);
		State->ImageAddress = Base - State->VAddrOffset;
		if ((ssize) Base == -1) return ELF_ERROR_OUT_OF_MEMORY;

		for (usize I = 0; I < State->Header.ProgramHeaderCount; I++) {
			elf_program_header *Header = Elf_GetProgramHeader(State, I);
			switch (Header->Type) {
				case ELF_SEGMENT_TYPE_LOAD: {
					Error = Elf_LoadDynamicLoadSegment(State, Base, Header);
					if (Error) return Error;
				} break;
			}
		}
	} else {
		return ELF_ERROR_NOT_SUPPORTED;
	}

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_FixPermsAfterReloc(elf_state *State)
{
	for (usize I = 0; I < State->Header.ProgramHeaderCount; I++) {
		elf_program_header *Header = Elf_GetProgramHeader(State, I);
		if (Header->Type == ELF_SEGMENT_TYPE_GNU_RELRO) {
			usize PageMask = State->PageSize - 1;
			u32	 *Data = (vptr) State->ImageAddress + Header->VirtualAddress;
			s32	  Prot =
				0
				| ((Header->Flags & ELF_SEGMENT_FLAG_READ) ? LINUX_PROT_READ
														   : 0)
				| ((Header->Flags & ELF_SEGMENT_FLAG_WRITE) ? LINUX_PROT_WRITE
															: 0)
				| ((Header->Flags & ELF_SEGMENT_FLAG_EXEC) ? LINUX_PROT_EXEC
														   : 0);
			LinuxMProtect(
				(vptr) ((usize) Data & ~PageMask),
				(Header->MemSize + PageMask) & ~PageMask,
				Prot
			);
		}
	}

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_SetupAndValidate(elf_state *State, c08 **EnvParams)
{
	State->Header = *(elf_header *) State->File;

	if (*(u32 *) State->Header.Ident.MagicNumber != *(u32 *) ELF_MAGIC_NUMBER)
		return ELF_ERROR_INVALID_FORMAT;
	if (State->Header.Ident.FileClass != ELF_EXPECTED_CLASS)
		return ELF_ERROR_NOT_SUPPORTED;
	if (State->Header.Ident.DataEncoding != ELF_EXPECTED_ENCODING)
		return ELF_ERROR_NOT_SUPPORTED;
	if (State->Header.Ident.FileVersion != ELF_EXPECTED_VERSION)
		return ELF_ERROR_NOT_SUPPORTED;

	if (State->Header.Type != ELF_TYPE_DYNAMIC) return ELF_ERROR_NOT_SUPPORTED;
	if (State->Header.Machine != ELF_EXPECTED_MACHINE)
		return ELF_ERROR_NOT_SUPPORTED;
	if (State->Header.Version != ELF_EXPECTED_VERSION)
		return ELF_ERROR_NOT_SUPPORTED;
	if (State->Header.ElfHeaderSize < sizeof(elf_header))
		return ELF_ERROR_INVALID_FORMAT;
	if (State->Header.SectionHeaderSize < sizeof(elf_section_header))
		return ELF_ERROR_INVALID_FORMAT;
	if (State->Header.ProgramHeaderSize < sizeof(elf_program_header))
		return ELF_ERROR_INVALID_FORMAT;

	if (State->Header.ProgramHeaderCount) {
		State->ProgramHeaderTable =
			State->File + State->Header.ProgramHeaderTableOffset;

		b08 FoundDynamic  = FALSE;
		b08 FoundLoadable = FALSE;
		b08 FoundPHDR	  = FALSE;
		b08 FoundInterp	  = FALSE;

		for (u32 I = 0; I < State->Header.ProgramHeaderCount; I++) {
			elf_program_header *Header = Elf_GetProgramHeader(State, I);
			switch (Header->Type) {
				case ELF_SEGMENT_TYPE_LOAD:
					if (Header->FileSize > Header->MemSize)
						return ELF_ERROR_INVALID_FORMAT;
					break;
				case ELF_SEGMENT_TYPE_DYNAMIC:
					if (FoundDynamic) return ELF_ERROR_INVALID_FORMAT;
					FoundDynamic = TRUE;
					break;
				case ELF_SEGMENT_TYPE_INTERP:
					if (FoundLoadable) return ELF_ERROR_INVALID_FORMAT;
					if (FoundInterp) return ELF_ERROR_INVALID_FORMAT;
					FoundInterp = TRUE;
					break;
				case ELF_SEGMENT_TYPE_SHLIB: return ELF_ERROR_INVALID_FORMAT;
				case ELF_SEGMENT_TYPE_PHDR:
					if (FoundLoadable) return ELF_ERROR_INVALID_FORMAT;
					if (FoundPHDR) return ELF_ERROR_INVALID_FORMAT;
					FoundPHDR = TRUE;
					break;
			}
		}
	} else {
		return ELF_ERROR_INVALID_FORMAT;
	}

	while (*EnvParams) {
		c08 *A = *EnvParams, *B = "LD_BIND_NOW";
		for (; *A && *B && *A == *B; A++, B++);
		if (*A == '=' && A[1] && !*B)
			State->Dynamic.Flags |= ELF_DYNAMIC_FLAG_BIND_NOW;
		EnvParams++;
	}

	return ELF_ERROR_SUCCESS;
}

/* ========== EXTERNAL API ========== */

elf_error
Elf_LoadWithDescriptor(
	elf_state	*State,
	u32			 FileDescriptor,
	c08		   **EnvParams,
	unused usize PageSize
)
{
	// TODO: Don't allocate the entire file, just map what's needed
	if (!State) return ELF_ERROR_INVALID_ARGUMENT;

	State->FileDescriptor = FileDescriptor;

	linux_stat Stat;
	s32		   StatResult = LinuxFileStat(State->FileDescriptor, &Stat);
	if (StatResult < 0 && StatResult >= -4096) return ELF_ERROR_UNKNOWN;
	State->FileSize = Stat.Size;

	State->File = LinuxMMap(
		NULL,
		State->FileSize,
		LINUX_PROT_READ,
		LINUX_MAP_PRIVATE,
		State->FileDescriptor,
		0
	);
	if ((usize) State->File >= 0xFFFFFFFFFFFFF000) return ELF_ERROR_UNKNOWN;

	elf_error Error = Elf_SetupAndValidate(State, EnvParams);
	if (Error) return Error;

	Error = Elf_LoadSegments(State);
	if (Error) return Error;

	Error = Elf_ReadDynamics(State);
	if (Error) return Error;

	Error = Elf_HandleDynamicRelocations(State);
	if (Error) return Error;

	Error = Elf_FixPermsAfterReloc(State);
	if (Error) return Error;

	LinuxMUnmap(State->File, State->FileSize);
	LinuxClose(State->FileDescriptor);

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_Load(elf_state *State, string FileName, c08 **EnvParams, usize PageSize)
{
	if (!State || !FileName.Text) return ELF_ERROR_INVALID_ARGUMENT;

	State->FileName = FileName;
	State->PageSize = PageSize;

	u32 FD = LinuxOpen(FileName.Text, LINUX_OPEN_READONLY, 0);
	if (FD >= 0xFFFFF000) return ELF_ERROR_UNKNOWN;

	return Elf_LoadWithDescriptor(State, FD, EnvParams, PageSize);
}

elf_error
Elf_ReadLoadedImage(
	elf_state *State,
	vptr	   BaseAddress,
	c08		 **EnvParams,
	usize	   PageSize
)
{
	if (!State || !BaseAddress) return ELF_ERROR_INVALID_ARGUMENT;

	State->File		= BaseAddress;
	State->PageSize = PageSize;

	// TODO: Get the actual full file name

	elf_error Error = Elf_SetupAndValidate(State, EnvParams);
	if (Error) return Error;

	Error = Elf_ReadSegments(State);
	if (Error) return Error;

	State->ImageAddress = BaseAddress - State->VAddrOffset;

	Error = Elf_ReadDynamics(State);
	if (Error) return Error;

	elf_dynamic *Dynamic = State->Dynamic.Dynamics;
	while (Dynamic->Tag != ELF_DYNAMIC_TAG_NULL) {
		if (Dynamic->Tag == ELF_DYNAMIC_TAG_NEEDED)
			Loader_OpenShared(State->Dynamic.StrTab + Dynamic->Value);
		Dynamic++;
	}

	Error = Elf_HandleDynamicRelocations(State);
	if (Error) return Error;

	Error = Elf_FixPermsAfterReloc(State);
	if (Error) return Error;

	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_GetProcAddress(elf_state *State, c08 *ProcName, vptr *ProcOut)
{
	if (!State || !ProcName || !ProcOut) return ELF_ERROR_INVALID_ARGUMENT;

	vptr Addr = (vptr) Elf_ResolveSymbol(State, ProcName, NULL);
	if (!Addr) return ELF_ERROR_NOT_FOUND;

	*ProcOut = Addr;
	return ELF_ERROR_SUCCESS;
}

elf_error
Elf_Unload(elf_state *State)
{
	if (!State) return ELF_ERROR_INVALID_ARGUMENT;

	elf_dynamic *Dynamic = State->Dynamic.Dynamics;
	while (Dynamic->Tag != ELF_DYNAMIC_TAG_NULL) {
		if (Dynamic->Tag == ELF_DYNAMIC_TAG_NEEDED) {
			loader_module *Module =
				Loader_OpenShared(State->Dynamic.StrTab + Dynamic->Value);
			Loader_CloseShared(Module);
			Loader_CloseShared(Module);
		}
		Dynamic++;
	}

	LinuxMUnmap(State->ImageAddress + State->VAddrOffset, State->ImageSize);

	return ELF_ERROR_SUCCESS;
}
