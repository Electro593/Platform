/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#ifdef _LINUX
// clang-format off
#define OPENGL_FUNCS_EGL(X) \
	X(EGLImageTargetRenderbufferStorageOES, void, u32 Target, void *  EglImage) \
	X(EGLImageTargetTexStorageEXT,          void, u32 Target, void *  EglImage, s32  * Attribs) \
	X(EGLImageTargetTexture2DOES,           void, u32 Target, void *  EglImage)
// clang-format on
#else
	#define OPENGL_FUNCS_EGL(X)
#endif
