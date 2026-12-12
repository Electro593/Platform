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

#define GL_ZERO				   0x0000
#define GL_ONE				   0x0001
#define GL_LINES			   0x0001
#define GL_LINE_LOOP		   0x0002
#define GL_TRIANGLES		   0x0004
#define GL_SRC_COLOR		   0x0300
#define GL_SRC_ALPHA		   0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_DST_COLOR		   0x0306
#define GL_ONE_MINUS_DST_COLOR 0x0307
#define GL_FRONT			   0x0404
#define GL_BACK				   0x0405
#define GL_FRONT_AND_BACK	   0x0408

typedef enum opengl_error {
	OPENGL_ERROR_INVALID_ENUM	   = 0x0500,
	OPENGL_ERROR_INVALID_VALUE	   = 0x0501,
	OPENGL_ERROR_INVALID_OPERATION = 0x0502,
	OPENGL_ERROR_STACK_OVERFLOW	   = 0x0503,
	OPENGL_ERROR_STACK_UNDERFLOW   = 0x0504,
	OPENGL_ERROR_OUT_OF_MEMORY	   = 0x0505,
} opengl_error;

#define GL_LINE_SMOOTH				0x0B20
#define GL_SMOOTH_LINE_WIDTH_RANGE	0x0B22
#define GL_CULL_FACE				0x0B44
#define GL_DEPTH_TEST				0x0B71
#define GL_BLEND					0x0BE2
#define GL_COLOR_LOGIC_OP			0x0BF2
#define GL_SCISSOR_TEST				0x0C11
#define GL_TEXTURE_2D				0x0DE1
#define GL_DONT_CARE				0x1100
#define GL_UNSIGNED_BYTE			0x1401
#define GL_SHORT					0x1402
#define GL_UNSIGNED_SHORT			0x1403
#define GL_UNSIGNED_INT				0x1405
#define GL_FLOAT					0x1406
#define GL_COPY						0x1503
#define GL_INVERT					0x150A
#define GL_RGBA						0x1908
#define GL_LINE						0x1B01
#define GL_FILL						0x1B02
#define GL_EXTENSIONS				0x1F03
#define GL_NEAREST					0x2600
#define GL_LINEAR					0x2601
#define GL_TEXTURE_MAG_FILTER		0x2800
#define GL_TEXTURE_MIN_FILTER		0x2801
#define GL_TEXTURE_WRAP_S			0x2802
#define GL_TEXTURE_WRAP_T			0x2803
#define GL_UNSIGNED_INT_8_8_8_8		0x8035
#define GL_RGBA8					0x8058
#define GL_CLAMP_TO_EDGE			0x812F
#define GL_DEPTH_STENCIL_ATTACHMENT 0x821A
#define GL_NUM_EXTENSIONS			0x821D
#define GL_R32UI					0x8236

typedef enum opengl_debug_source {
	OPENGL_DEBUG_SOURCE_API				= 0x8246,
	OPENGL_DEBUG_SOURCE_WINDOW_SYSTEM	= 0x8247,
	OPENGL_DEBUG_SOURCE_SHADER_COMPILER = 0x8248,
	OPENGL_DEBUG_SOURCE_THIRD_PARTY		= 0x8249,
	OPENGL_DEBUG_SOURCE_APPLICATION		= 0x824A,
	OPENGL_DEBUG_SOURCE_OTHER			= 0x824B,
} opengl_debug_source;

typedef enum opengl_debug_type {
	OPENGL_DEBUG_TYPE_ERROR				  = 0x824C,
	OPENGL_DEBUG_TYPE_DEPRECATED_BEHAVIOR = 0x824D,
	OPENGL_DEBUG_TYPE_UNDEFINED_BEHAVIOR  = 0x824E,
	OPENGL_DEBUG_TYPE_PORTABILITY		  = 0x824F,
	OPENGL_DEBUG_TYPE_PERFORMANCE		  = 0x8250,
	OPENGL_DEBUG_TYPE_OTHER				  = 0x8251,
	OPENGL_DEBUG_TYPE_MARKER			  = 0x8268,
	OPENGL_DEBUG_TYPE_PUSH_GROUP		  = 0x8269,
	OPENGL_DEBUG_TYPE_POP_GROUP			  = 0x826A,
} opengl_debug_type;

typedef enum opengl_debug_severity {
	OPENGL_DEBUG_SEVERITY_NOTIFICATION = 0x826B,
	OPENGL_DEBUG_SEVERITY_HIGH		   = 0x9146,
	OPENGL_DEBUG_SEVERITY_MEDIUM	   = 0x9147,
	OPENGL_DEBUG_SEVERITY_LOW		   = 0x9148,
} opengl_debug_severity;

#define GL_ALIASED_LINE_WIDTH_RANGE 0x846E
#define GL_TEXTURE0					0x84C0
#define GL_BUFFER_SIZE				0x8764
#define GL_ARRAY_BUFFER				0x8892
#define GL_ELEMENT_ARRAY_BUFFER		0x8893
#define GL_DEPTH24_STENCIL8			0x88F0
#define GL_STATIC_DRAW				0x88E4
#define GL_STATIC_READ				0x88E5
#define GL_DYNAMIC_DRAW				0x88E8
#define GL_FRAGMENT_SHADER			0x8B30
#define GL_VERTEX_SHADER			0x8B31
#define GL_COMPILE_STATUS			0x8B81
#define GL_LINK_STATUS				0x8B82
#define GL_INFO_LOG_LENGTH			0x8B84
#define GL_TEXTURE_2D_ARRAY			0x8C1A
#define GL_TEXTURE_BUFFER			0x8C2A
#define GL_FRAMEBUFFER_BINDING		0x8CA6
#define GL_READ_FRAMEBUFFER			0x8CA8
#define GL_DRAW_FRAMEBUFFER			0x8CA9
#define GL_FRAMEBUFFER_COMPLETE		0x8CD5
#define GL_COLOR_ATTACHMENT0		0x8CE0
#define GL_DEPTH_ATTACHMENT			0x8D00
#define GL_FRAMEBUFFER				0x8D40
#define GL_RENDERBUFFER				0x8D41
#define GL_RGBA32UI					0x8D70
#define GL_INT_2_10_10_10_REV		0x8D9F
#define GL_SHADER_STORAGE_BUFFER	0x90D2
#define GL_DEBUG_OUTPUT				0x92E0

#define GL_DEPTH_BUFFER_BIT	  0x00000100
#define GL_STENICL_BUFFER_BIT 0x00000400
#define GL_COLOR_BUFFER_BIT	  0x00004000

// TODO: Ensure the nonnull and const annotations are correct
// TODO: Use enums
// TODO: GL types

typedef void(func_OpenGL_DebugProc)(
	u32					 Source,
	u32					 Type,
	u32					 ID,
	u32					 Severity,
	s32					 Length,
	const char * nonnull Message,
	void * nullable		 UserParam
);

#ifdef _LINUX
// clang-format off
#define OPENGL_FUNCS_EGL(X) \
	X(EGLImageTargetRenderbufferStorageOES, void, u32 Target, void * nonnull EglImage) \
	X(EGLImageTargetTexStorageEXT,          void, u32 Target, void * nonnull EglImage, s32 nonnull * Attribs) \
	X(EGLImageTargetTexture2DOES,           void, u32 Target, void * nonnull EglImage)
// clang-format on
#else
	#define OPENGL_FUNCS_EGL(X)
#endif

// clang-format off
#define OPENGL_FUNCS_TYPE_1(X) \
	X(BindTexture,      void,         u32 Target, u32 Id) \
	X(BlendFunc,        void,         u32 SFactor, u32 DFactor) \
	X(Clear,            void,         u32 Mask) \
	X(ClearColor,       void,         r32 Red, r32 Green, r32 Blue, r32 Alpha) \
	X(ColorMask,        void,         bool Red, bool Green, bool Blue, bool Alpha) \
	X(CullFace,         void,         u32 Mode) \
	X(Disable,          void,         u32 Capability) \
	X(DrawArrays,       void,         u32 Mode, s32 First, s32 Count) \
	X(DrawElements,     void,         u32 Mode, s32 Count, u32 Type, void * nonnull Indices) \
	X(Enable,           void,         u32 Capability) \
	X(Finish,           void,         void) \
	X(GetError,         opengl_error, void) \
	X(GetFloatv,        void,         u32 Name, r32 * nonnull Data) \
	X(GetIntegerv,      void,         u32 Name, s32 * nonnull Data) \
	X(GenTextures,      void,         s32 Count, u32 * nonnull Ids) \
	X(LineWidth,        void,         r32 Width) \
	X(LogicOp,          void,         u32 OpCode) \
	X(PolygonMode,      void,         u32 Face, u32 Mode) \
	X(ReadPixels,       void,         s32 X, s32 Y, ssize Width, ssize Height, u32 Format, u32 Type, void * Data) \
	X(Scissor,          void,         s32 X, s32 Y, s32 Width, s32 Height) \
	X(TexParameteri,    void,         u32 Target, u32 Name, s32 Param) \
	X(Viewport,         void,         s32 X, s32 Y, s32 Width, s32 Height)
// clang-format on

// clang-format off
#define OPENGL_FUNCS_TYPE_2(X) \
	OPENGL_FUNCS_EGL(X) \
	X(ActiveTexture,               void,                 u32 Texture) \
	X(AttachShader,                void,                 u32 Program, u32 Shader) \
	X(BindBuffer,                  void,                 u32 Target, u32 Buffer) \
	X(BindBufferBase,              void,                 u32 Target, u32 Index, u32 Buffer) \
	X(BindFramebuffer,             void,                 u32 Target, u32 Id) \
	X(BindRenderbuffer,            void,                 u32 Target, u32 Id) \
	X(BindSampler,                 void,                 u32 Unit, u32 Sampler) \
	X(BindVertexArray,             void,                 u32 ArrayID) \
	X(BlitFramebuffer,             void,                 s32 SrcX0, s32 SrcY0, s32 SrcX1, s32 SrcY1, s32 DestX0, s32 DestY0, s32 DestX1, s32 DestY1, u32 Mask, u32 Filter) \
	X(BufferData,                  void,                 u32 Target, s64 Size, void * nonnull Data, u32 Usage) \
	X(BufferSubData,               void,                 u32 Target, s64 Offset, s64 Size, void * nonnull Data) \
	X(CheckFramebufferStatus,      u32,                  u32 Target) \
	X(CompileShader,               void,                 u32 Shader) \
	X(CreateProgram,               u32,                  void) \
	X(CreateShader,                u32,                  u32 Type) \
	X(DebugMessageCallback,        void,                 func_OpenGL_DebugProc Callback, void * nullable UserParam) \
	X(DebugMessageControl,         void,                 u32 Source, u32 Type, u32 Severity, s32 Count, u32 * nonnull Ids, bool Enabled) \
	X(DeleteBuffers,               void,                 u32 Count, u32 * nonnull Buffers) \
	X(DeleteFramebuffers,          void,                 u32 Count, u32 * nonnull Framebuffers) \
	X(DeleteProgram,               void,                 u32 Program) \
	X(DeleteShader,                void,                 u32 Shader) \
	X(DetachShader,                void,                 u32 Program, u32 Shader) \
	X(DeleteRenderbuffers,         void,                 u32 Count, u32 * nonnull Renderbuffers) \
	X(DeleteTextures,              void,                 u32 Count, u32 * nonnull Textures) \
	X(DrawElementsBaseVertex,      void,                 u32 Mode, s32 Count, u32 Type, void * nonnull * nonnull Indices, s32 BaseVertex) \
	X(EnableVertexAttribArray,     void,                 u32 Index) \
	X(FramebufferRenderbuffer,     void,                 u32 Target, u32 Attachment, u32 RenderbufferTarget, u32 RenderbufferId) \
	X(FramebufferTexture2D,        void,                 u32 Target, u32 Attachment, u32 TextureTarget, u32 TextureId, s32 Level) \
	X(GenBuffers,                  void,                 s32 Count, u32 * nonnull BufferIDs) \
	X(GenFramebuffers,             void,                 s32 Count, u32 * nonnull Ids) \
	X(GenRenderbuffers,            void,                 s32 Count, u32 * nonnull Ids) \
	X(GenSamplers,                 void,                 s32 Count, u32 * nonnull SamplerIDs) \
	X(GenVertexArrays,             void,                 s32 Count, u32 * nonnull ArrayIDs) \
	X(GetBufferParameteriv,        void,                 u32 Target, u32 Value, s32 * nonnull Data) \
	X(GetProgramiv,                void,                 u32 Program, u32 ParamName, s32 * nonnull Param) \
	X(GetProgramInfoLog,           void,                 u32 Program, s32 BufferSize, s32 * nonnull Length, const char * nonnull InfoLog) \
	X(GetShaderiv,                 void,                 u32 Shader, u32 ParamName, s32 * nonnull Param) \
	X(GetShaderInfoLog,            void,                 u32 Shader, s32 BufferSize, s32 * nonnull Length, const char * nonnull InfoLog) \
	X(GetStringi,                  const char * nonnull, u32 Name, u32 Index) \
	X(GetUniformLocation,          s32,                  u32 Program, const char * nonnull Name) \
	X(LinkProgram,                 void,                 u32 Program) \
	X(MultiDrawArrays,             void,                 u32 Mode, s32 * nonnull First, s32 * nonnull Count, s32 PrimitiveCount) \
	X(MultiDrawElementsBaseVertex, void,                 u32 Mode, s32 * nonnull Count, u32 Type, void * nonnull * nonnull Indices, s32 PrimitiveCount, s32 * nonnull BaseVertex) \
	X(RenderbufferStorage,         void,                 u32 Target, u32 InternalFormat, ssize Width, ssize Height) \
	X(TexBuffer,                   void,                 u32 Target, u32 InternalFormat, u32 Buffer) \
	X(TexImage3D,                  void,                 u32 Target, s32 Level, s32 InternalFormat, s32 Width, s32 Height, s32 Depth, s32 Border, u32 Format, u32 Type, void * nonnull Pixels) \
	X(SamplerParameteri,           void,                 u32 Sampler, u32 Name, s32 Param) \
	X(ShaderSource,                void,                 u32 Shader, s32 Count, const char * nonnull * nonnull String, s32 * nonnull Length) \
	X(Uniform1f,                   void,                 s32 Location, r32 V0) \
	X(Uniform1i,                   void,                 s32 Location, s32 V0) \
	X(Uniform2ui,                  void,                 s32 Location, u32 V0, u32 V1) \
	X(Uniform3f,                   void,                 s32 Location, r32 V0, r32 V1, r32 V2) \
	X(Uniform4f,                   void,                 s32 Location, r32 V0, r32 V1, r32 V2, r32 V3) \
	X(UniformMatrix4fv,            void,                 s32 Location, u32 Count, bool Transpose, const r32 * nonnull Value) \
	X(UseProgram,                  void,                 u32 Program) \
	X(VertexAttribPointer,         void,                 u32 Index, s32 Size, u32 Type, bool Normalized, s32 Stride, void * nonnull Offset) \
	X(VertexAttribIPointer,        void,                 u32 Index, s32 Size, u32 Type, s32 Stride, void * nonnull Offset)
// clang-format on

#define OPENGL_FUNCS(X) OPENGL_FUNCS_TYPE_1(X) OPENGL_FUNCS_TYPE_2(X)

#define X(N, R, ...)                               \
	typedef R func_OpenGL_##N(__VA_ARGS__);        \
	extern R (* nullable OpenGL_##N)(__VA_ARGS__);
OPENGL_FUNCS(X)
#undef X

typedef struct opengl_funcs {
#define X(N, R, ...) func_OpenGL_##N *OpenGL_##N;
	OPENGL_FUNCS(X)
#undef X

	bool Initialized;
} opengl_funcs;
