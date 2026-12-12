/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/linux/gbm.h>
#include <shared.h>

typedef s64				egl_attrib;
typedef u32				egl_boolean;
typedef void * nullable egl_client_buffer;
typedef void * nullable egl_config;
typedef void * nullable egl_context;
typedef void * nullable egl_display;
typedef void * nullable egl_image;
typedef s32				egl_int;
typedef void * nullable egl_native_display_type;
typedef void * nullable egl_native_window_type;
typedef void * nullable egl_surface;
typedef void * nullable egl_sync;

#define EGL_DONT_CARE ((egl_int) (-1))	// v1.0
#define EGL_UNKNOWN	  ((egl_int) (-1))	// v1.2
#define EGL_FALSE	  0					// v1.0
#define EGL_TRUE	  1					// v1.0
#define EGL_NONE	  0x3038			// v1.0
#define EGL_HEIGHT	  0x3056			// v1.0
#define EGL_WIDTH	  0x3057			// v1.0

#define EGL_DISPLAY_SCALING 10000				   // v1.2
#define EGL_FOREVER			0xFFFFFFFFFFFFFFFFull  // v1.5

#define EGL_NO_CONTEXT		((egl_context) (0))				 // v1.0
#define EGL_NO_DISPLAY		((egl_display) (0))				 // v1.0
#define EGL_NO_SURFACE		((egl_surface) (0))				 // v1.0
#define EGL_DEFAULT_DISPLAY ((egl_native_display_type) (0))	 // v1.4
#define EGL_NO_SYNC			((egl_sync) (0))				 // v1.5
#define EGL_NO_IMAGE		((egl_image) (0))				 // v1.5

#define EGL_LARGEST_PBUFFER				 0x3058	 // v1.0
#define EGL_DRAW						 0x3059	 // v1.0
#define EGL_READ						 0x305A	 // v1.0
#define EGL_CORE_NATIVE_ENGINE			 0x305B	 // v1.0
#define EGL_NO_TEXTURE					 0x305C	 // v1.1
#define EGL_TEXTURE_RGB					 0x305D	 // v1.1
#define EGL_TEXTURE_RGBA				 0x305E	 // v1.1
#define EGL_TEXTURE_2D					 0x305F	 // v1.1
#define EGL_TEXTURE_FORMAT				 0x3080	 // v1.1
#define EGL_TEXTURE_TARGET				 0x3081	 // v1.1
#define EGL_MIPMAP_TEXTURE				 0x3082	 // v1.1
#define EGL_MIPMAP_LEVEL				 0x3083	 // v1.1
#define EGL_BACK_BUFFER					 0x3084	 // v1.1
#define EGL_SINGLE_BUFFER				 0x3085	 // v1.2
#define EGL_RENDER_BUFFER				 0x3086	 // v1.2
#define EGL_COLORSPACE					 0x3087	 // v1.2
#define EGL_VG_COLORSPACE				 0x3087	 // v1.3
#define EGL_ALPHA_FORMAT				 0x3088	 // v1.2
#define EGL_VG_ALPHA_FORMAT				 0x3088	 // v1.3
#define EGL_COLORSPACE_sRGB				 0x3089	 // v1.2
#define EGL_GL_COLORSPACE_SRGB			 0x3089	 // v1.5
#define EGL_VG_COLORSPACE_sRGB			 0x3089	 // v1.3
#define EGL_COLORSPACE_LINEAR			 0x308A	 // v1.2
#define EGL_GL_COLORSPACE_LINEAR		 0x308A	 // v1.5
#define EGL_VG_COLORSPACE_LINEAR		 0x308A	 // v1.3
#define EGL_ALPHA_FORMAT_NONPRE			 0x308B	 // v1.2
#define EGL_VG_ALPHA_FORMAT_NONPRE		 0x308B	 // v1.3
#define EGL_ALPHA_FORMAT_PRE			 0x308C	 // v1.2
#define EGL_VG_ALPHA_FORMAT_PRE			 0x308C	 // v1.3
#define EGL_HORIZONTAL_RESOLUTION		 0x3090	 // v1.2
#define EGL_VERTICAL_RESOLUTION			 0x3091	 // v1.2
#define EGL_PIXEL_ASPECT_RATIO			 0x3092	 // v1.2
#define EGL_SWAP_BEHAVIOR				 0x3093	 // v1.2
#define EGL_BUFFER_PRESERVED			 0x3094	 // v1.2
#define EGL_BUFFER_DESTROYED			 0x3095	 // v1.2
#define EGL_OPENVG_IMAGE				 0x3096	 // v1.2
#define EGL_CONTEXT_CLIENT_TYPE			 0x3097	 // v1.2
#define EGL_MULTISAMPLE_RESOLVE			 0x3099	 // v1.4
#define EGL_MULTISAMPLE_RESOLVE_DEFAULT	 0x309A	 // v1.4
#define EGL_MULTISAMPLE_RESOLVE_BOX		 0x309B	 // v1.4
#define EGL_CL_EVENT_HANDLE				 0x309C	 // v1.5
#define EGL_GL_COLORSPACE				 0x309D	 // v1.5
#define EGL_SYNC_PRIOR_COMMANDS_COMPLETE 0x30F0	 // v1.5
#define EGL_SYNC_STATUS					 0x30F1	 // v1.5
#define EGL_SIGNALED					 0x30F2	 // v1.5
#define EGL_UNSIGNALED					 0x30F3	 // v1.5
#define EGL_TIMEOUT_EXPIRED				 0x30F5	 // v1.5
#define EGL_CONDITION_SATISFIED			 0x30F6	 // v1.5
#define EGL_SYNC_TYPE					 0x30F7	 // v1.5
#define EGL_SYNC_CONDITION				 0x30F8	 // v1.5
#define EGL_SYNC_FENCE					 0x30F9	 // v1.5
#define EGL_SYNC_CL_EVENT				 0x30FE	 // v1.5
#define EGL_SYNC_CL_EVENT_COMPLETE		 0x30FF	 // v1.5

#define EGL_SYNC_FLUSH_COMMANDS_BIT 0x0001	// v1.5

typedef enum egl_api						 egl_api;
typedef enum egl_config_attrib				 egl_config_attrib;
typedef enum egl_context_attrib				 egl_context_attrib;
typedef enum egl_color_buffer_type			 egl_color_buffer_type;
typedef enum egl_config_caveat				 egl_config_caveat;
typedef enum egl_conformance_flags			 egl_conformance_flags;
typedef enum egl_error						 egl_error;
typedef enum egl_image_attrib				 egl_image_attrib;
typedef enum egl_image_target				 egl_image_target;
typedef enum egl_platform					 egl_platform;
typedef enum egl_profile_flags				 egl_profile_flags;
typedef enum egl_query						 egl_query;
typedef enum egl_renderable_type_flags		 egl_renderable_type_flags;
typedef enum egl_reset_notification_strategy egl_reset_notification_strategy;
typedef enum egl_sample_range_hint			 egl_sample_range_hint;
typedef enum egl_surface_type_flags			 egl_surface_type_flags;
typedef enum egl_transparent_type			 egl_transparent_type;
typedef enum egl_window_attrib				 egl_window_attrib;
typedef enum egl_yuv_chroma_horizontal_siting_hint
									  egl_yuv_chroma_horizontal_siting_hint;
typedef enum egl_yuv_color_space_hint egl_yuv_color_space_hint;

typedef struct egl egl;

enum egl_api {
	EGL_API_NONE	  = EGL_NONE,  // v1.0
	EGL_API_OPENGL_ES = 0x30A0,	   // v1.2
	EGL_API_OPENVG	  = 0x30A1,	   // v1.2
	EGL_API_OPENGL	  = 0x30A2,	   // v1.4
};

enum egl_config_attrib {
	EGL_ATTRIB_BUFFER_SIZE			   = 0x3020,	// v1.0
	EGL_CONFIG_ALPHA_SIZE			   = 0x3021,	// v1.0
	EGL_CONFIG_BLUE_SIZE			   = 0x3022,	// v1.0
	EGL_CONFIG_GREEN_SIZE			   = 0x3023,	// v1.0
	EGL_CONFIG_RED_SIZE				   = 0x3024,	// v1.0
	EGL_CONFIG_DEPTH_SIZE			   = 0x3025,	// v1.0
	EGL_CONFIG_STENCIL_SIZE			   = 0x3026,	// v1.0
	EGL_CONFIG_CAVEAT				   = 0x3027,	// v1.0
	EGL_CONFIG_ID					   = 0x3028,	// v1.0
	EGL_CONFIG_LEVEL				   = 0x3029,	// v1.0
	EGL_CONFIG_MAX_PBUFFER_HEIGHT	   = 0x302A,	// v1.0 - get attrib only
	EGL_CONFIG_MAX_PBUFFER_PIXELS	   = 0x302B,	// v1.0 - get attrib only
	EGL_CONFIG_MAX_PBUFFER_WIDTH	   = 0x302C,	// v1.0 - get attrib only
	EGL_CONFIG_NATIVE_RENDERABLE	   = 0x302D,	// v1.0
	EGL_CONFIG_NATIVE_VISUAL_ID		   = 0x302E,	// v1.0 - get attrib only
	EGL_CONFIG_NATIVE_VISUAL_TYPE	   = 0x302F,	// v1.0 - get attrib only
	EGL_CONFIG_SAMPLES				   = 0x3031,	// v1.0
	EGL_CONFIG_SAMPLE_BUFFERS		   = 0x3032,	// v1.0
	EGL_CONFIG_SURFACE_TYPE			   = 0x3033,	// v1.0
	EGL_CONFIG_TRANSPARENT_TYPE		   = 0x3034,	// v1.0
	EGL_CONFIG_TRANSPARENT_BLUE_VALUE  = 0x3035,	// v1.0
	EGL_CONFIG_TRANSPARENT_GREEN_VALUE = 0x3036,	// v1.0
	EGL_CONFIG_TRANSPARENT_RED_VALUE   = 0x3037,	// v1.0
	EGL_CONFIG_NONE					   = EGL_NONE,	// v1.0
	EGL_CONFIG_BIND_TO_TEXTURE_RGB	   = 0x3039,	// v1.1
	EGL_CONFIG_BIND_TO_TEXTURE_RGBA	   = 0x303A,	// v1.1
	EGL_CONFIG_MIN_SWAP_INTERVAL	   = 0x303B,	// v1.1
	EGL_CONFIG_MAX_SWAP_INTERVAL	   = 0x303C,	// v1.1
	EGL_CONFIG_LUMINANCE_SIZE		   = 0x303D,	// v1.2
	EGL_CONFIG_ALPHA_MASK_SIZE		   = 0x303E,	// v1.2
	EGL_CONFIG_COLOR_BUFFER_TYPE	   = 0x303F,	// v1.2
	EGL_CONFIG_RENDERABLE_TYPE		   = 0x3040,	// v1.2
	EGL_CONFIG_MATCH_NATIVE_PIXMAP	   = 0x3041,	// v1.3
	EGL_CONFIG_CONFORMANT			   = 0x3042,	// v1.3
};

enum egl_context_attrib {
	EGL_CONTEXT_NONE							   = EGL_NONE,	// v1.0
	EGL_CONTEXT_CLIENT_VERSION					   = 0x3098,	// v1.3
	EGL_CONTEXT_MAJOR_VERSION					   = 0x3098,	// v1.5
	EGL_CONTEXT_MINOR_VERSION					   = 0x30FB,	// v1.5
	EGL_CONTEXT_OPENGL_PROFILE_MASK				   = 0x30FD,	// v1.5
	EGL_CONTEXT_OPENGL_DEBUG					   = 0x31B0,	// v1.5
	EGL_CONTEXT_OPENGL_FORWARD_COMPATIBLE		   = 0x31B1,	// v1.5
	EGL_CONTEXT_OPENGL_ROBUST_ACCESS			   = 0x31B2,	// v1.5
	EGL_CONTEXT_OPENGL_RESET_NOTIFICATION_STRATEGY = 0x31BD,	// v1.5
};

enum egl_color_buffer_type {
	EGL_COLOR_BUFFER_RGB	   = 0x308E,  // v1.2
	EGL_COLOR_BUFFER_LUMINANCE = 0x308F,  // v1.2
};

enum egl_config_caveat {
	EGL_CONFIG_CAVEAT_DONT_CARE		 = EGL_DONT_CARE,  // v1.0
	EGL_CONFIG_CAVEAT_NONE			 = EGL_NONE,	   // v1.0
	EGL_CONFIG_CAVEAT_SLOW			 = 0x3050,		   // v1.0
	EGL_CONFIG_CAVEAT_NON_CONFORMANT = 0x3051,		   // v1.0 - v1.2
};

enum egl_conformance_flags {
	EGL_CONFORMANCE_OPENGL_ES  = 0x0001,  // v1.2
	EGL_CONFORMANCE_OPENVG	   = 0x0002,  // v1.2
	EGL_CONFORMANCE_OPENGL_ES2 = 0x0004,  // v1.3
	EGL_CONFORMANCE_OPENGL	   = 0x0008,  // v1.4
	EGL_CONFORMANCE_OPENGL_ES3 = 0x0040,  // v1.5
};

enum egl_error {
	EGL_ERROR_SUCCESS			  = 0x3000,	 // v1.0
	EGL_ERROR_NOT_INITIALIZED	  = 0x3001,	 // v1.0
	EGL_ERROR_BAD_ACCESS		  = 0x3002,	 // v1.0
	EGL_ERROR_BAD_ALLOC			  = 0x3003,	 // v1.0
	EGL_ERROR_BAD_ATTRIBUTE		  = 0x3004,	 // v1.0
	EGL_ERROR_BAD_CONFIG		  = 0x3005,	 // v1.0
	EGL_ERROR_BAD_CONTEXT		  = 0x3006,	 // v1.0
	EGL_ERROR_BAD_CURRENT_SURFACE = 0x3007,	 // v1.0
	EGL_ERROR_BAD_DISPLAY		  = 0x3008,	 // v1.0
	EGL_ERROR_BAD_MATCH			  = 0x3009,	 // v1.0
	EGL_ERROR_BAD_NATIVE_PIXMAP	  = 0x300A,	 // v1.0
	EGL_ERROR_BAD_NATIVE_WINDOW	  = 0x300B,	 // v1.0
	EGL_ERROR_BAD_PARAMETER		  = 0x300C,	 // v1.0
	EGL_ERROR_BAD_SURFACE		  = 0x300D,	 // v1.0
	EGL_ERROR_CONTEXT_LOST		  = 0x300E,	 // v1.1
};

enum egl_image_attrib {
	EGL_IMAGE_ATTRIB_NONE			 = EGL_NONE,  // v1.0
	EGL_IMAGE_ATTRIB_TEXTURE_LEVEL	 = 0x30BC,	  // v1.5
	EGL_IMAGE_ATTRIB_TEXTURE_ZOFFSET = 0x30BD,	  // v1.5
	EGL_IMAGE_ATTRIB_PRESERVED		 = 0x30D2,	  // v1.5

	// EGL_EXT_image_dma_buf_import
	EGL_IMAGE_ATTRIB_WIDTH							   = EGL_WIDTH,
	EGL_IMAGE_ATTRIB_HEIGHT							   = EGL_HEIGHT,
	EGL_IMAGE_ATTRIB_LINUX_DRM_FOURCC				   = 0x3271,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_FD				   = 0x3272,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_OFFSET			   = 0x3273,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_PITCH			   = 0x3274,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_FD				   = 0x3275,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_OFFSET			   = 0x3276,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_PITCH			   = 0x3277,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_FD				   = 0x3278,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_OFFSET			   = 0x3279,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_PITCH			   = 0x327A,
	EGL_IMAGE_ATTRIB_YUV_COLOR_SPACE_HINT			   = 0x327B,
	EGL_IMAGE_ATTRIB_SAMPLE_RANGE_HINT				   = 0x327C,
	EGL_IMAGE_ATTRIB_YUV_CHROMA_HORIZONTAL_SITING_HINT = 0x327D,
	EGL_IMAGE_ATTRIB_YUV_CHROMA_VERTICAL_SITING_HINT   = 0x327E,

	// EGL_EXT_image_dma_buf_import_modifiers
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_MODIFIER_LO = 0x3443,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_MODIFIER_HI = 0x3444,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_MODIFIER_LO = 0x3445,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_MODIFIER_HI = 0x3446,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_MODIFIER_LO = 0x3447,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_MODIFIER_HI = 0x3448,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_FD			= 0x3440,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_OFFSET		= 0x3441,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_PITCH		= 0x3442,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_MODIFIER_LO = 0x3449,
	EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_MODIFIER_HI = 0x344A,
};

enum egl_image_target {
	EGL_IMAGE_TARGET_TEXTURE_2D					 = 0x30B1,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_3D					 = 0x30B2,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_CUBE_MAP_POSITIVE_X = 0x30B3,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_CUBE_MAP_NEGATIVE_X = 0x30B4,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_CUBE_MAP_POSITIVE_Y = 0x30B5,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_CUBE_MAP_NEGATIVE_Y = 0x30B6,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_CUBE_MAP_POSITIVE_Z = 0x30B7,	// v1.5
	EGL_IMAGE_TARGET_TEXTURE_CUBE_MAP_NEGATIVE_Z = 0x30B8,	// v1.5
	EGL_IMAGE_TARGET_RENDERBUFFER				 = 0x30B9,	// v1.5

	// EGL_EXT_image_dma_buf_import
	EGL_IMAGE_TARGET_LINUX_DMA_BUF = 0x3270,
};

enum egl_platform {
	// EGL_KHR_platform_gbm
	EGL_PLATFORM_GBM_KHR = 0x31D7,
};

enum egl_profile_flags {
	EGL_PROFILE_OPENGL_CORE			 = 0x00000001,	// v1.5
	EGL_PROFILE_OPENGL_COMPATIBILITY = 0x00000002,	// v1.5
};

enum egl_query {
	EGL_QUERY_VENDOR	  = 0x3053,	 // v1.0
	EGL_QUERY_VERSION	  = 0x3054,	 // v1.0
	EGL_QUERY_EXTENSIONS  = 0x3055,	 // v1.0
	EGL_QUERY_CLIENT_APIS = 0x308D,	 // v1.2
};

enum egl_renderable_type_flags {
	EGL_RENDERABLE_TYPE_OPENGL_ES  = 0x0001,  // v1.2
	EGL_RENDERABLE_TYPE_OPENVG	   = 0x0002,  // v1.2
	EGL_RENDERABLE_TYPE_OPENGL_ES2 = 0x0004,  // v1.3
	EGL_RENDERABLE_TYPE_OPENGL	   = 0x0008,  // v1.4
	EGL_RENDERABLE_TYPE_OPENGL_ES3 = 0x0040,  // v1.5
};

enum egl_reset_notification_strategy {
	EGL_NO_RESET_NOTIFICATION = 0x31BE,	 // v1.5
	EGL_LOSE_CONTEXT_ON_RESET = 0x31BF,	 // v1.5
};

enum egl_sample_range_hint {
	// EGL_EXT_image_dma_buf_import
	EGL_SAMPLE_RANGE_YUV_FULL	= 0x3282,
	EGL_SAMPLE_RANGE_YUV_NARROW = 0x3283,
};

enum egl_surface_type_flags {
	EGL_SURFACE_TYPE_PBUFFER				 = 0x0001,	// v1.0
	EGL_SURFACE_TYPE_PIXMAP					 = 0x0002,	// v1.0
	EGL_SURFACE_TYPE_WINDOW					 = 0x0004,	// v1.0
	EGL_SURFACE_TYPE_VG_COLORSPACE_LINEAR	 = 0x0020,	// v1.3
	EGL_SURFACE_TYPE_VG_ALPHA_FORMAT_PRE	 = 0x0040,	// v1.3
	EGL_SURFACE_TYPE_MULTISAMPLE_RESOLVE_BOX = 0x0200,	// v1.4
	EGL_SURFACE_TYPE_SWAP_BEHAVIOR_PRESERVED = 0x0400,	// v1.4
};

enum egl_transparent_type {
	EGL_TRANSPARENT_NONE = EGL_NONE,  // v1.0
	EGL_TRANSPARENT_RGB	 = 0x3052,	  // v1.0
};

enum egl_window_attrib {
	EGL_WINDOW_NONE = EGL_NONE	// v1.0
};

enum egl_yuv_chroma_horizontal_siting_hint {
	// EGL_EXT_image_dma_buf_import
	EGL_YUV_CHROMA_HORIZONTAL_SITING_0	 = 0x3284,
	EGL_YUV_CHROMA_HORIZONTAL_SITING_0_5 = 0x3285,
};

enum egl_yuv_color_space_hint {
	// EGL_EXT_image_dma_buf_import
	EGL_YUV_COLOR_SPACE_ITU_REC601	= 0x327F,
	EGL_YUV_COLOR_SPACE_ITU_REC709	= 0x3280,
	EGL_YUV_COLOR_SPACE_ITU_REC2020 = 0x3281,
};

struct egl {
	gbm * nonnull Gbm;

	egl_image Images[2];
	u32		  FramebufferIds[2];
	u32		  RenderbufferIds[2];
	u32		  TextureIds[2];

	egl_display Display;
	egl_context Context;
	egl_config	Config;
};

/**
 * @brief Loads libegl and its symbols.
 *
 * You may call other Egl functions after success. Note that not all Egl
 * functions may be defined even if the load was successful, so you should check
 * for null pointers and have a fallback prepared if necessary.
 *
 * If libegl was already loaded, UnloadEgl() will return true as a no-op.
 *
 * @warning Do not call concurrently. Do not call any Egl functions until
 * LoadEgl() succeeds.
 *
 * @retval true libegl has been successfully loaded and function pointers have
 * been initialized.
 * @retval false libegl could not be loaded.
 */
bool LoadEgl(void);

/**
 * @brief Unloads libegl and its symbols.
 *
 * Note that the function pointers will not be cleared, so calling them may
 * attempt to execute arbitrary memory. Don't do that.
 *
 * @warning Afterward, do not call any Egl functions unless LoadEgl() is called
 * successfully first.
 */
void UnloadEgl(void);

/**
 * @brief Initializes and configures a new egl instance.
 *
 * @param[in] Gbm The buffers to use as framebuffers.
 * @param[out] EglOut The initialized egl instance on success, unmodified on
 * failure.
 * @retval true The egl instance was successfully initialized and made current.
 * @retval false The egl instance could not be initialized.
 */
bool InitEgl(gbm * nonnull Gbm, egl * nonnull EglOut);

/**
 * @brief Deinitializes and frees the given egl instance.
 *
 * @param[in] Egl The instance to terminate.
 */
void DeinitEgl(egl * nonnull Egl);

// clang-format off
#define EGL_IMPORTS(X) \
	X(BindAPI,             egl_boolean,     egl_api Api) \
	X(ChooseConfig,        egl_boolean,     egl_display Display, egl_int *nullable Attribs, egl_config * nullable ConfigsOut, egl_int ConfigSize, egl_int * nullable ConfigCountOut) \
	X(CreateContext,       egl_context,     egl_display Display, egl_config Config, egl_context ShareContext, egl_int * nullable Attribs) \
	X(CreateImage,         egl_image,       egl_display Display, egl_context Context, egl_image_target Target, egl_client_buffer Buffer, egl_attrib * nullable Attribs) \
	X(CreateWindowSurface, egl_surface,     egl_display Display, egl_config Config, egl_native_window_type NativeWindow, egl_int * nullable Attribs) \
	X(DestroyContext,      egl_boolean,     egl_display Display, egl_context Context) \
	X(DestroyImage,        egl_boolean,     egl_display Display, egl_image Image) \
	X(DestroySurface,      egl_boolean,     egl_display Display, egl_surface Surface) \
	X(GetConfigAttrib,     egl_boolean,     egl_display Display, egl_config Config, egl_config_attrib Attrib, egl_int * nonnull ValueOut) \
	X(GetConfigs,          egl_boolean,     egl_display Display, egl_config * nullable ConfigsOut, egl_int ConfigSize, egl_int * nonnull ConfigCountOut) \
	X(GetCurrentContext,   egl_context,     void) \
	X(GetDisplay,          egl_display,     egl_native_display_type Display) \
	X(GetError,            egl_int,         void) \
	X(GetPlatformDisplay,  egl_display,     egl_platform Platform, egl_native_display_type Display, egl_attrib * nullable Attribs) \
	X(GetProcAddress,      void * nullable, const char * nonnull Name) \
	X(Initialize,          egl_boolean,     egl_display Display, egl_int *nullable Major, egl_int * nullable Minor) \
	X(MakeCurrent,         egl_boolean,     egl_display Display, egl_surface Draw, egl_surface Read, egl_context Context) \
	X(QueryAPI,            egl_api,         void) \
	X(QueryString,         egl_display,     egl_display Display, egl_int Name) \
	X(SwapBuffers,         egl_boolean,     egl_display Display, egl_surface Surface) \
	X(Terminate,           egl_boolean,     egl_display Display)
// clang-format on

#define X(N, R, ...) extern R (* nullable Egl##N)(__VA_ARGS__);
EGL_IMPORTS(X)
#undef X
