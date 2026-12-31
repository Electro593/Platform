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
#include <util/alloc.h>
#include <util/array.h>

array AllocateFromBacking(
	allocator				   Backing,
	usize					   Size,
	usize					   Align,
	usize					   MetaSize,
	usize					   MetaAlign,
	void * nullable * nullable MetaOut
);
