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

#define MAC_FOR_ARGS_VEC X, Y, Z, W
#define MAC_FOR_ARGS_MAT X, Y, Z, W

#define DECLARE_VECTOR_TYPE(Count, Type) \
	typedef union v##Count##Type {       \
		struct {                         \
			MAC_FOR(                     \
				Type,                    \
				Count,                   \
				MAC_FOR_OP_SEP,          \
				MAC_FOR_FUNC_DECLVAR,    \
				MAC_FOR_ARGS_VEC         \
			);                           \
		};                               \
		Type E[Count];                   \
	} v##Count##Type;

#define DECLARE_MATRIX_TYPE(Rows, Cols, Type) \
	typedef union m##Rows##x##Cols##Type {    \
		v##Cols##Type V[Rows];                \
		Type		  E[Rows * Cols];         \
	} m##Rows##x##Cols##Type;

DECLARE_VECTOR_TYPE(2, r32)
DECLARE_VECTOR_TYPE(2, r64)
DECLARE_VECTOR_TYPE(2, s16)
DECLARE_VECTOR_TYPE(2, s32)
DECLARE_VECTOR_TYPE(2, u16)
DECLARE_VECTOR_TYPE(2, u32)

DECLARE_VECTOR_TYPE(3, r32)
DECLARE_VECTOR_TYPE(3, s32)
DECLARE_VECTOR_TYPE(3, u08)
DECLARE_VECTOR_TYPE(3, u32)

DECLARE_VECTOR_TYPE(4, r32)
DECLARE_VECTOR_TYPE(4, s16)
DECLARE_VECTOR_TYPE(4, u08)
DECLARE_VECTOR_TYPE(4, u32)

DECLARE_MATRIX_TYPE(4, 4, r32);

#undef DECLARE_MATRIX_TYPE
#undef DECLARE_VECTOR_TYPE

#define M4x4r32_I                                                       \
	(m4x4r32) { .E = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1} }

#define DEFINE_VECTOR_CROSS(N, T) DEFINE_VECTOR_CROSS_##N(T)

api(util) m4x4r32 M4x4r32_Translation(r32 X, r32 Y, r32 Z);
api(util) m4x4r32 M4x4r32_Scaling(r32 X, r32 Y, r32 Z);
api(util) m4x4r32 M4x4r32_Rotation(r32 Theta, v3r32 Axis);
api(util) m4x4r32 M4x4r32_Transpose(m4x4r32 M);
api(util) v4r32 M4x4r32_MulMV(m4x4r32 M, v4r32 V);
api(util) m4x4r32 M4x4r32_Mul(m4x4r32 A, m4x4r32 B);
api(util) b08 RayPlaneIntersection(
	v3r32 PlanePoint,
	v3r32 PlaneNormal,
	v3r32 RayPoint,
	v3r32 RayDir,
	r32	 *T
);
api(util) b08 RayRectIntersectionA(
	v3r32  RectStart,
	v3r32  RectEnd,
	v3r32  RectNormal,
	v3r32  RayPoint,
	v3r32  RayDir,
	r32	  *T,
	v3r32 *Intersection
);

#define VECTOR_FUNCS                 \
	DEFINE_VECTOR_INIT(2, r32)       \
	DEFINE_VECTOR_INIT(2, r64)       \
	DEFINE_VECTOR_INIT(2, s16)       \
	DEFINE_VECTOR_INIT(2, s32)       \
	DEFINE_VECTOR_INIT(2, u32)       \
	DEFINE_VECTOR_INIT(3, r32)       \
	DEFINE_VECTOR_INIT(3, s32)       \
	DEFINE_VECTOR_INIT(3, u08)       \
	DEFINE_VECTOR_INIT(3, u32)       \
	DEFINE_VECTOR_INIT(4, r32)       \
	DEFINE_VECTOR_INIT(4, s16)       \
	DEFINE_VECTOR_INIT(4, u08)       \
	DEFINE_VECTOR_INIT(4, u32)       \
                                     \
	DEFINE_VECTOR_ADD(2, s32)        \
	DEFINE_VECTOR_SUB(2, s32)        \
                                     \
	DEFINE_VECTOR_ADD(2, r32)        \
	DEFINE_VECTOR_ADD(2, r64)        \
	DEFINE_VECTOR_ADD(2, u32)        \
	DEFINE_VECTOR_ADD(2, s16)        \
	DEFINE_VECTOR_ADD(3, r32)        \
	DEFINE_VECTOR_ADD(3, s32)        \
                                     \
	DEFINE_VECTOR_ADDS(3, r32)       \
	DEFINE_VECTOR_ADDS(4, r32)       \
                                     \
	DEFINE_VECTOR_SUB(2, r32)        \
	DEFINE_VECTOR_SUB(3, r32)        \
	DEFINE_VECTOR_SUB(2, s16)        \
	DEFINE_VECTOR_SUB(2, u32)        \
                                     \
	DEFINE_VECTOR_SUBS(3, r32)       \
	DEFINE_VECTOR_SUBS(3, s32)       \
                                     \
	DEFINE_VECTOR_MUL(2, r32)        \
	DEFINE_VECTOR_MUL(3, r32)        \
	DEFINE_VECTOR_MUL(3, s32)        \
                                     \
	DEFINE_VECTOR_MULS(2, r32)       \
	DEFINE_VECTOR_MULS(2, s32)       \
	DEFINE_VECTOR_MULS(3, r32)       \
	DEFINE_VECTOR_MULS(4, r32)       \
	DEFINE_VECTOR_MULS(2, s16)       \
                                     \
	DEFINE_VECTOR_DIV(2, r32)        \
	DEFINE_VECTOR_DIV(3, r32)        \
	DEFINE_VECTOR_DIV(3, s32)        \
                                     \
	DEFINE_VECTOR_DIVS(2, r32)       \
	DEFINE_VECTOR_DIVS(3, r32)       \
	DEFINE_VECTOR_DIVS(4, r32)       \
	DEFINE_VECTOR_DIVS(3, u32)       \
                                     \
	DEFINE_VECTOR_DOT(2, r32)        \
	DEFINE_VECTOR_DOT(2, s16)        \
	DEFINE_VECTOR_DOT(3, r32)        \
	DEFINE_VECTOR_DOT(4, r32)        \
                                     \
	DEFINE_VECTOR_VOLUME(s32, S32)   \
	DEFINE_VECTOR_VOLUME(u32, U32)   \
                                     \
	DEFINE_VECTOR_CROSS(2, r32)      \
	DEFINE_VECTOR_CROSS(3, r32)      \
	DEFINE_VECTOR_CROSS(2, s16)      \
                                     \
	DEFINE_VECTOR_CAST(2, r32, r32)  \
	DEFINE_VECTOR_CAST(2, s16, r32)  \
	DEFINE_VECTOR_CAST(3, r32, r32)  \
	DEFINE_VECTOR_CAST(3, r32, s32)  \
	DEFINE_VECTOR_CAST(3, r32, u32)  \
	DEFINE_VECTOR_CAST(3, s32, r32)  \
	DEFINE_VECTOR_CAST(3, u32, r32)  \
	DEFINE_VECTOR_CAST(3, u32, s32)  \
                                     \
	DEFINE_VECTOR_CLAMP(3, r32, R32) \
	DEFINE_VECTOR_CLAMP(4, r32, R32) \
	DEFINE_VECTOR_CLAMP(3, s32, S32) \
                                     \
	DEFINE_VECTOR_LERP(4, u08, U08)  \
                                     \
	DEFINE_VECTOR_EQUAL(2, s32)      \
	DEFINE_VECTOR_EQUAL(2, u32)      \
	DEFINE_VECTOR_EQUAL(3, r32)      \
	DEFINE_VECTOR_EQUAL(3, s32)      \
	DEFINE_VECTOR_EQUAL(4, u08)      \
	DEFINE_VECTOR_EQUAL(4, u32)      \
                                     \
	DEFINE_VECTOR_ISZERO(2, u32)     \
	DEFINE_VECTOR_ISZERO(4, u08)     \
	DEFINE_VECTOR_ISZERO(4, u32)     \
                                     \
	DEFINE_VECTOR_LEN(2, r32)        \
	DEFINE_VECTOR_LEN(2, s16)        \
	DEFINE_VECTOR_LEN(3, r32)        \
                                     \
	DEFINE_VECTOR_NORM(2, r32)       \
	DEFINE_VECTOR_NORM(2, s16)       \
	DEFINE_VECTOR_NORM(3, r32)

#define DEFINE_VECTOR_INIT(N, T)                                              \
	EXPORT(                                                                   \
		v##N##T,                                                              \
		V##N##T,                                                              \
		MAC_FOR(T, N, MAC_FOR_OP_SEQ, MAC_FOR_FUNC_DECLVAR, MAC_FOR_ARGS_VEC) \
	)
#define DEFINE_VECTOR_ADD(N, T) EXPORT(v##N##T, V##N##T##_Add, v##N##T, v##N##T)
#define DEFINE_VECTOR_ADDS(N, T) EXPORT(v##N##T, V##N##T##_AddS, v##N##T, T)
#define DEFINE_VECTOR_SUB(N, T) EXPORT(v##N##T, V##N##T##_Sub, v##N##T, v##N##T)
#define DEFINE_VECTOR_SUBS(N, T) EXPORT(v##N##T, V##N##T##_SubS, v##N##T, T)
#define DEFINE_VECTOR_MUL(N, T) EXPORT(v##N##T, V##N##T##_Mul, v##N##T, v##N##T)
#define DEFINE_VECTOR_MULS(N, T) EXPORT(v##N##T, V##N##T##_MulS, v##N##T, T)
#define DEFINE_VECTOR_DIV(N, T) EXPORT(v##N##T, V##N##T##_Div, v##N##T, v##N##T)
#define DEFINE_VECTOR_DIVS(N, T)	EXPORT(v##N##T, V##N##T##_DivS, v##N##T, T)
#define DEFINE_VECTOR_VOLUME(T, TN) EXPORT(T, V##3##T##_Volume, v##3##T)
#define DEFINE_VECTOR_DOT(N, T)		EXPORT(T, V##N##T##_Dot, v##N##T, v##N##T)
#define DEFINE_VECTOR_CROSS_2(T)	EXPORT(T, V##2##T##_Cross, v##2##T, v##2##T)
#define DEFINE_VECTOR_CROSS_3(T)                       \
	EXPORT(v##3##T, V##3##T##_Cross, v##3##T, v##3##T)
#define DEFINE_VECTOR_CAST(N, FT, TT)                 \
	EXPORT(v##N##TT, V##N##FT##_ToV##N##TT, v##N##FT)
#define DEFINE_VECTOR_CLAMP(N, T, TN)               \
	EXPORT(v##N##T, V##N##T##_Clamp, v##N##T, T, T)
#define DEFINE_VECTOR_LERP(N, T, TN)                       \
	EXPORT(v##N##T, V##N##T##_Lerp, v##N##T, v##N##T, r32)
#define DEFINE_VECTOR_EQUAL(N, T)  EXPORT(b08, V##N##T##_Eq, v##N##T, v##N##T)
#define DEFINE_VECTOR_ISZERO(N, T) EXPORT(b08, V##N##T##_IsZero, v##N##T)
#define DEFINE_VECTOR_LEN(N, T)	   EXPORT(r32, V##N##T##_Len, v##N##T)
#define DEFINE_VECTOR_NORM(N, T)   EXPORT(v##N##r32, V##N##T##_Norm, v##N##T)

#define EXPORT(R, N, ...) api(util) R N(__VA_ARGS__);
VECTOR_FUNCS
#undef EXPORT
