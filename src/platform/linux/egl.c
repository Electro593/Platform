/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "egl.h"

#include "gbm.h"

#include <platform/linux.h>
#include <platform/opengl.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

static void * nullable G_LibEgl;

#define X(N, R, ...) R (* nullable Egl##N)(__VA_ARGS__);
EGL_IMPORTS(X)
#undef X

bool
LoadEgl(void)
{
	if (G_LibEgl) return true;

	G_LibEgl = dlopen("libEGL.so.1", SYS_RTLD_LAZY | SYS_RTLD_LOCAL);
	if (!G_LibEgl) return false;

#define X(N, R, ...) Egl##N = dlsym(G_LibEgl, "egl" #N);
	EGL_IMPORTS(X)
#undef X

	return true;
}

void
UnloadEgl(void)
{
	if (G_LibEgl) dlclose(G_LibEgl);
}

egl * nullable
InitEgl(heap * nonnull Heap, gbm_device * nonnull GbmDevice)
{
	egl *Egl = Heap_AllocateA(Heap, sizeof(egl));
	*Egl	 = (egl){.Heap = Heap};

	egl_api Api = EGL_NONE;
	egl_int Major, Minor;

	bool HasApiOpenGl						 = false;
	bool HasEglKhrPlatformGbm				 = false;
	bool HasEglExtImageDmaBufImport			 = false;
	bool HasEglExtImageDmaBufImportModifiers = false;
	bool HasGlExtEglImageStorage			 = false;

#define HASEXT(Key, Variable)                                          \
	(!String_Cmp(Extension, CStringL(Key)) && (Variable = true, true))
#define REQEXT(Key, Variable)                                   \
	if (!(Variable)) {                                          \
		FPrintL("Required extension " Key " is not present\n"); \
		goto error;                                             \
	}

	FPrintL("Initializing egl...\n");

	// Query client extensions
	{
		string ClientExtensions =
			CString(EglQueryString(Egl->Display, EGL_QUERY_EXTENSIONS));
		if (ClientExtensions.Length) FPrintL("- Client Extensions:\n");
		else FPrintL("- No Client Extensions\n");
		while (ClientExtensions.Length) {
			string Extension =
				String_SplitLeftByCodepoint(&ClientExtensions, ' ');
			FPrintL("  - %s\n", Extension);

			(void) HASEXT("EGL_KHR_platform_gbm", HasEglKhrPlatformGbm);
		}
	}

	// Get the egl display
	{
		if (HasEglKhrPlatformGbm) {
			Egl->Display =
				EglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR, GbmDevice, NULL);
		} else {
			FPrintL(
				"Client extension EGL_KHR_platform_bgm is not present. Falling "
				"back to eglGetDisplay.\n"
			);

			Egl->Display = EglGetDisplay(GbmDevice);
		}

		if (Egl->Display == EGL_NO_DISPLAY) {
			FPrintL("Failed to get egl display: code %#x\n", EglGetError());
			goto error;
		}
	}

	// Initialize egl
	{
		if (!EglInitialize(Egl->Display, &Major, &Minor)) {
			FPrintL("Failed to initialize egl: code %#x\n", EglGetError());
			goto error;
		}

		FPrintL("Initialized egl v%d.%d\n", Major, Minor);
		FPrintL(
			"- Vendor: %s\n",
			CString(EglQueryString(Egl->Display, EGL_QUERY_VENDOR))
		);
		FPrintL(
			"- Full Version: %s\n",
			CString(EglQueryString(Egl->Display, EGL_QUERY_VERSION))
		);

		if (Major == 1 && Minor < 5) {
			FPrintL("Egl version is too old! Must be at least v1.5\n");
			goto error;
		}
	}

	// Select client API
	{
		string ClientApis =
			CString(EglQueryString(Egl->Display, EGL_QUERY_CLIENT_APIS));
		FPrintL("- Client APIs:\n");
		string Cursor = ClientApis;
		while (Cursor.Length) {
			string ClientApi = String_SplitLeftByCodepoint(&Cursor, ' ');
			FPrintL("  - %s\n", ClientApi);

			if (String_Cmp(ClientApi, CStringL("OpenGL")) == 0)
				HasApiOpenGl = true;
		}

		if (HasApiOpenGl && EglBindAPI(EGL_API_OPENGL)) Api = EGL_API_OPENGL;

		if (Api != EGL_API_OPENGL) {
			FPrintL("Failed to select OpenGL as EGL's client API\n");
			goto error;
		}
	}

	// Query display extensions
	{
		string Extensions =
			CString(EglQueryString(Egl->Display, EGL_QUERY_EXTENSIONS));
		FPrintL("- Extensions:\n");
		string Cursor = Extensions;
		while (Cursor.Length) {
			string Extension = String_SplitLeftByCodepoint(&Cursor, ' ');
			FPrintL("  - %s\n", Extension);

			(void) (HASEXT(
						"EGL_EXT_image_dma_buf_import",
						HasEglExtImageDmaBufImport
					)
					|| HASEXT(
						"EGL_EXT_image_dma_buf_import_modifiers",
						HasEglExtImageDmaBufImportModifiers
					));
		}

		REQEXT("EGL_EXT_image_dma_buf_import", HasEglExtImageDmaBufImport);
		REQEXT(
			"EGL_EXT_image_dma_buf_import_modifiers",
			HasEglExtImageDmaBufImportModifiers
		);
	}

	// Select Config
	{
		egl_int ConfigCount = 0;
		if (!EglGetConfigs(Egl->Display, NULL, 0, &ConfigCount)) {
			FPrintL(
				"Failed to get egl config count: code %#x\n",
				EglGetError()
			);
			goto error;
		}
		if (ConfigCount < 1) {
			FPrintL("No egl configs were found\n");
			goto error;
		}

		egl_int ConfigAttribs[] = {
			EGL_CONFIG_RED_SIZE,
			1,
			EGL_CONFIG_GREEN_SIZE,
			1,
			EGL_CONFIG_BLUE_SIZE,
			1,
			EGL_CONFIG_ALPHA_SIZE,
			0,
			EGL_CONFIG_COLOR_BUFFER_TYPE,
			EGL_COLOR_BUFFER_RGB,
			EGL_CONFIG_SURFACE_TYPE,
			0,
			EGL_CONFIG_CONFORMANT,
			EGL_CONFORMANCE_OPENGL,
			EGL_CONFIG_RENDERABLE_TYPE,
			EGL_RENDERABLE_TYPE_OPENGL,
			EGL_CONFIG_NONE
		};

		egl_int		MatchCount = 0;
		egl_boolean Success	   = EglChooseConfig(
			Egl->Display,
			ConfigAttribs,
			&Egl->Config,
			1,
			&MatchCount
		);
		if (!Success) {
			FPrintL(
				"Failed to find applicable egl configs: code %#x\n",
				EglGetError()
			);
			goto error;
		}
		if (!MatchCount) {
			FPrintL("No applicable egl configs were found\n");
			goto error;
		}
	}

	// Create context
	{
		egl_int ContextAttribs[] = {
			EGL_CONTEXT_MAJOR_VERSION,
			4,
			EGL_CONTEXT_MINOR_VERSION,
			6,
			EGL_CONTEXT_OPENGL_PROFILE_MASK,
			EGL_PROFILE_OPENGL_CORE,
#if defined(_DEBUG)
			EGL_CONTEXT_OPENGL_DEBUG,
			true,
#endif
			EGL_CONTEXT_OPENGL_FORWARD_COMPATIBLE,
			true,
			EGL_CONTEXT_NONE,
		};

		Egl->Context = EglCreateContext(
			Egl->Display,
			Egl->Config,
			EGL_NO_CONTEXT,
			ContextAttribs
		);

		if (Egl->Context == EGL_NO_CONTEXT) {
			FPrintL("Failed to create egl context: code %#x\n", EglGetError());
			goto error;
		}

		bool Success = EglMakeCurrent(
			Egl->Display,
			EGL_NO_SURFACE,
			EGL_NO_SURFACE,
			Egl->Context
		);
		if (!Success) {
			FPrintL(
				"Failed to make egl context current: code %#x\n",
				EglGetError()
			);
			goto error;
		}
	}

	// Check OpenGL extensions
	{
		s32 ExtensionCount = 0;
		FPrintL("- OpenGL Extensions:\n");
		OpenGL_GetIntegerv(GL_NUM_EXTENSIONS, &ExtensionCount);

		for (s32 I = 0; I < ExtensionCount; I++) {
			string Extension =
				CString((c08 *) OpenGL_GetStringi(GL_EXTENSIONS, I));
			FPrintL("  - %s\n", Extension);

			(void) HASEXT("GL_EXT_EGL_image_storage", HasGlExtEglImageStorage);
		}

		REQEXT("GL_EXT_EGL_image_storage", HasGlExtEglImageStorage);
	}

	FPrintL("Successfully initialized egl!\n");
	return Egl;

error:
	DeinitEgl(Egl);
	return nullptr;

#undef HASEXT
#undef REQEXT
}

void
DeinitEgl(egl * nullable Egl)
{
	if (!Egl) return;

	if (Egl->Display != EGL_NO_DISPLAY) {
		if (Egl->Context != EGL_NO_CONTEXT) {
			if (EglGetCurrentContext() == Egl->Context) {
				EglMakeCurrent(
					Egl->Display,
					EGL_NO_SURFACE,
					EGL_NO_SURFACE,
					EGL_NO_CONTEXT
				);
			}

			EglDestroyContext(Egl->Display, Egl->Context);
		}

		EglTerminate(Egl->Display);
	}

	Heap_FreeA(Egl);
}

egl_window * nullable
InitEglWindow(egl * nonnull Egl, gbm_window * nonnull Gbm)
{
	egl_window *EglWindow = Heap_AllocateA(Egl->Heap, sizeof(egl_window));
	*EglWindow			  = (egl_window){.Egl = Egl, .Gbm = Gbm};

	// Set up framebuffers
	{
		OpenGL_GenFramebuffers(2, EglWindow->FramebufferIds);
		OpenGL_GenRenderbuffers(2, EglWindow->RenderbufferIds);
		OpenGL_GenTextures(2, EglWindow->TextureIds);

		for (usize I = 0; I < 2; I++) {
			gbm_bo *Bo = Gbm->BufferObjects[I];

			sys_drm_format_modifier Modifier   = GbmBoGetModifier(Bo);
			s32						PlaneCount = GbmBoGetPlaneCount(Bo);
			if (PlaneCount <= 0 || PlaneCount > 4) {
				FPrintL(
					"Invalid number of buffer planes: %d (must be 1-4)\n",
					PlaneCount
				);
				goto error;
			}

			s32 BoFds[4];
			for (s32 PI = 0; PI < PlaneCount; PI++) {
				BoFds[PI] = GbmBoGetFdForPlane(Bo, PI);
				if (BoFds[PI] < 0) {
					for (s32 PJ = 0; PJ < PI; PJ++) Sys_Close(BoFds[PJ]);
					FPrintL(
						"Failed to get gbm bo fd for plane %d: code %m\n",
						PI,
						GetGbmError()
					);
					goto error;
				}
			}

			egl_attrib ImageAttribs[] = {
				EGL_IMAGE_ATTRIB_WIDTH,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_HEIGHT,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_LINUX_DRM_FOURCC,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_FD,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_OFFSET,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_PITCH,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_MODIFIER_LO,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE0_MODIFIER_HI,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_FD,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_OFFSET,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_PITCH,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_MODIFIER_LO,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE1_MODIFIER_HI,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_FD,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_OFFSET,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_PITCH,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_MODIFIER_LO,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE2_MODIFIER_HI,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_FD,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_OFFSET,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_PITCH,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_MODIFIER_LO,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_DMA_BUF_PLANE3_MODIFIER_HI,
				EGL_NONE,
				EGL_IMAGE_ATTRIB_NONE
			};

			usize AI				   = 0;
			ImageAttribs[2 * AI++ + 1] = GbmBoGetWidth(Bo);
			ImageAttribs[2 * AI++ + 1] = GbmBoGetHeight(Bo);
			ImageAttribs[2 * AI++ + 1] = GbmBoGetFormat(Bo);
			for (s32 PI = 0; PI < PlaneCount; PI++) {
				ImageAttribs[2 * AI++ + 1] = BoFds[PI];
				ImageAttribs[2 * AI++ + 1] = GbmBoGetOffset(Bo, PI);
				ImageAttribs[2 * AI++ + 1] = GbmBoGetStrideForPlane(Bo, PI);
				ImageAttribs[2 * AI++ + 1] = Modifier & 0xFFFFFFFF;
				ImageAttribs[2 * AI++ + 1] = Modifier >> 32;
			}
			ImageAttribs[2 * AI] = EGL_IMAGE_ATTRIB_NONE;

			EglWindow->Images[I] = EglCreateImage(
				Egl->Display,
				EGL_NO_CONTEXT,
				EGL_IMAGE_TARGET_LINUX_DMA_BUF,
				NULL,
				ImageAttribs
			);

			for (s32 PI = 0; PI < PlaneCount; PI++) Sys_Close(BoFds[PI]);

			if (!EglWindow->Images[I]) {
				FPrintL(
					"Failed to create egl image %d: code %#x\n",
					I,
					EglGetError()
				);
				goto error;
			}

			OpenGL_BindFramebuffer(
				GL_FRAMEBUFFER,
				EglWindow->FramebufferIds[I]
			);
			OpenGL_BindTexture(GL_TEXTURE_2D, EglWindow->TextureIds[I]);
			OpenGL_EGLImageTargetTexStorageEXT(
				GL_TEXTURE_2D,
				EglWindow->Images[I],
				NULL
			);
			OpenGL_FramebufferTexture2D(
				GL_FRAMEBUFFER,
				GL_COLOR_ATTACHMENT0,
				GL_TEXTURE_2D,
				EglWindow->TextureIds[I],
				0
			);

			OpenGL_BindRenderbuffer(
				GL_RENDERBUFFER,
				EglWindow->RenderbufferIds[I]
			);
			OpenGL_RenderbufferStorage(
				GL_RENDERBUFFER,
				GL_DEPTH24_STENCIL8,
				GbmBoGetWidth(Bo),
				GbmBoGetHeight(Bo)
			);
			OpenGL_FramebufferRenderbuffer(
				GL_FRAMEBUFFER,
				GL_DEPTH_ATTACHMENT,
				GL_RENDERBUFFER,
				EglWindow->RenderbufferIds[I]
			);

			u32 Status = OpenGL_CheckFramebufferStatus(GL_FRAMEBUFFER);
			if (Status != GL_FRAMEBUFFER_COMPLETE) {
				FPrintL(
					"Failed to initialize framebuffer %d: code %#x\n",
					I,
					Status
				);
				goto error;
			}
		}
	}

	return EglWindow;

error:
	DeinitEglWindow(EglWindow);
	return nullptr;
}

void
DeinitEglWindow(egl_window * nullable EglWindow)
{
	if (!EglWindow) return;

	ARRAY_FOREACH (EglWindow->Images)
		if (It != EGL_NO_IMAGE) EglDestroyImage(EglWindow->Egl->Display, It);

	OpenGL_DeleteRenderbuffers(
		ARRAY_COUNT(EglWindow->RenderbufferIds),
		EglWindow->RenderbufferIds
	);
	OpenGL_DeleteFramebuffers(
		ARRAY_COUNT(EglWindow->FramebufferIds),
		EglWindow->FramebufferIds
	);
	OpenGL_DeleteTextures(
		ARRAY_COUNT(EglWindow->TextureIds),
		EglWindow->TextureIds
	);

	Heap_FreeA(EglWindow);
}
