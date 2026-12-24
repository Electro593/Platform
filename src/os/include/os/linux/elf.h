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

#define ELF_CAT__(Width, Suffix) elf##Width##_##Suffix
#define ELF_CAT_(Width, Suffix)	 ELF_CAT__(Width, Suffix)
#define ELF_CAT(Suffix)			 ELF_CAT_(SIZE_BITS, Suffix)

typedef enum elf_at {
	ELF_AT_NULL	  = 0,
	ELF_AT_PAGESZ = 6,
} elf_at;

typedef struct elf32_auxv {
	u32 Type;
	union {
		u32	  Val;
		void *Ptr;
		void (*Func)(void);
	};
} elf32_auxv;

typedef struct elf64_auxv {
	u64 Type;
	union {
		u64	  Val;
		void *Ptr;
		void (*Func)(void);
	};
} elf64_auxv;

#if IS_64BIT
typedef elf64_auxv elf_auxv;
#else
typedef elf32_auxv elf_auxv;
#endif
