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

#define INVALID_HANDLE_VALUE ((vptr) (s64) - 1)

#define BRUSH_BLACK		4
#define CW_USEDEFAULT	((s32) 0x80000000)
#define IDC_ARROW		((c08 *) ((u64) ((u16) (32512))))
#define IDI_APPLICATION ((c08 *) ((u64) ((u16) (32512))))

#define READ_CONTROL		  0x00020000l
#define SYNCHRONIZE			  0x00100000l
#define GENERIC_WRITE		  0x40000000l
#define GENERIC_READ		  0x80000000l
#define FILE_SHARE_READ		  0x00000001
#define FILE_ATTRIBUTE_NORMAL 0x80

#define ERROR_SUCCESS		 0l
#define ERROR_FILE_NOT_FOUND 2l
#define ERROR_PATH_NOT_FOUND 3l
#define ERROR_ALREADY_EXISTS 183l

#define CREATE_NEW	  1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3

#define HID_USAGE_PAGE_GENERIC 0x01

#define HID_USAGE_GENERIC_MOUSE 0x02

#define RIDEV_REMOVE   0x00000001
#define RIDEV_NOLEGACY 0x00000030

#define RID_INPUT 0x10000003

#define MOUSE_MOVE_RELATIVE 0x00
#define MOUSE_MOVE_ABSOLUTE 0x01

#define RI_MOUSE_LEFT_BUTTON_DOWN	0x0001
#define RI_MOUSE_LEFT_BUTTON_UP		0x0002
#define RI_MOUSE_RIGHT_BUTTON_DOWN	0x0004
#define RI_MOUSE_RIGHT_BUTTON_UP	0x0008
#define RI_MOUSE_MIDDLE_BUTTON_DOWN 0x0010
#define RI_MOUSE_MIDDLE_BUTTON_UP	0x0020
#define RI_MOUSE_BUTTON_4_DOWN		0x0040
#define RI_MOUSE_BUTTON_4_UP		0x0080
#define RI_MOUSE_BUTTON_5_DOWN		0x0100
#define RI_MOUSE_BUTTON_5_UP		0x0200

#define CP_UTF8 65001

#define HTCLIENT 1

#define MA_ACTIVATE			1
#define MA_ACTIVATEANDEAT	2
#define MA_NOACTIVATE		3
#define MA_NOACTIVATEANDEAT 4

typedef u16				 windows_atom;
typedef vptr			 windows_handle;
typedef windows_handle	 windows_hlocal;
typedef windows_handle	 windows_brush;
typedef windows_handle	 windows_cursor;
typedef windows_handle	 windows_device_context;
typedef windows_handle	 windows_gdi_object;
typedef windows_handle	 windows_icon;
typedef windows_handle	 windows_instance;
typedef windows_handle	 windows_menu;
typedef windows_handle	 windows_opengl_render_context;
typedef windows_handle	 windows_raw_input_handle;
typedef windows_handle	 windows_window;
typedef windows_instance windows_module;

typedef u32 (*func_Win32_ThreadCallback)(vptr Parameter);
typedef s64 (*func_Win32_WindowCallback)(
	windows_window Window,
	u32			   Message,
	s64			   WParam,
	s64			   LParam
);

#define WS_OVERLAPPED  0x00000000
#define WS_MAXIMIZEBOX 0x00010000
#define WS_MINIMIZEBOX 0x00020000
#define WS_THICKFRAME  0x00040000
#define WS_SYSMENU	   0x00080000
#define WS_CAPTION	   0x00C00000
#define WS_VISIBLE	   0x10000000

#define WM_DESTROY		  0x0002
#define WM_SIZE			  0x0005
#define WM_SETFOCUS		  0x0007
#define WM_KILLFOCUS	  0x0008
#define WM_CLOSE		  0x0010
#define WM_QUIT			  0x0012
#define WM_MOUSEACTIVATE  0x0021
#define WM_INPUT		  0x00FF
#define WM_KEYDOWN		  0x0100
#define WM_KEYUP		  0x0101
#define WM_SYSKEYDOWN	  0x0104
#define WM_SYSKEYUP		  0x0105
#define WM_MOUSEMOVE	  0x0200
#define WM_LBUTTONDOWN	  0x0201
#define WM_LBUTTONUP	  0x0202
#define WM_SIZING		  0x0214
#define WM_CAPTURECHANGED 0x0215

#define PM_REMOVE 0x1

#define PFD_TYPE_RGBA	   0x00
#define PFD_MAIN_PLANE	   0x00
#define PFD_DOUBLE_BUFFER  0x01
#define PFD_DRAW_TO_WINDOW 0x04
#define PFD_SUPPORT_OPENGL 0x20

#define WGL_DRAW_TO_WINDOW_ARB	  0x2001
#define WGL_ACCELERATION_ARB	  0x2003
#define WGL_SUPPORT_OPENGL_ARB	  0x2010
#define WGL_DOUBLE_BUFFER_ARB	  0x2011
#define WGL_PIXEL_TYPE_ARB		  0x2013
#define WGL_COLOR_BITS_ARB		  0x2014
#define WGL_DEPTH_BITS_ARB		  0x2022
#define WGL_STENCIL_BITS_ARB	  0x2023
#define WGL_FULL_ACCELERATION_ARB 0x2027
#define WGL_TYPE_RGBA_ARB		  0x202B
#define WGL_SAMPLE_BUFFERS_ARB	  0x2041
#define WGL_SAMPLES_ARB			  0x2042

#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB	   0x0001
#define WGL_CONTEXT_DEBUG_BIT_ARB			   0x0001
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB 0x0002
#define WGL_CONTEXT_MAJOR_VERSION_ARB		   0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB		   0x2092
#define WGL_CONTEXT_LAYER_PLANE_ARB			   0x2093
#define WGL_CONTEXT_FLAGS_ARB				   0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB		   0x9126

#define STD_INPUT_HANDLE  ((u32) - 10)
#define STD_OUTPUT_HANDLE ((u32) - 11)
#define STD_ERROR_HANDLE  ((u32) - 12)

typedef enum windows_exception_disposition {
	Win32Exception_ContinueExecution,
	Win32Exception_ContinueSearch,
	Win32Exception_NestedException,
	Win32Exception_CollidedUnwind,
} windows_exception_disposition;

typedef struct windows_rect {
	s32 Left;
	s32 Top;
	s32 Right;
	s32 Bottom;
} windows_rect;

typedef struct windows_unicode_string {
	u16	   Length;
	u16	   MaximumLength;
	u08	   _Padding0_[4];
	wchar *Buffer;
} windows_unicode_string;

typedef struct windows_list_entry {
	struct windows_list_entry *Next;
	struct windows_list_entry *Prev;
} windows_list_entry;

typedef union windows_large_integer {
	u32 LowPart;
	s32 HighPart;
	struct {
		u32 LowPart;
		s32 HighPart;
	} U;
	s64 QuadPart;
} windows_large_integer;

typedef struct windows_file_time {
	u32 LowDateTime;
	u32 HighDateTime;
} windows_file_time;

typedef struct windows_system_time {
	u16 Year;
	u16 Month;
	u16 DayOfWeek;
	u16 Day;
	u16 Hour;
	u16 Minute;
	u16 Second;
	u16 Milliseconds;
} windows_system_time;

typedef struct windows_window_class_a {
	u32						  Style;
	func_Win32_WindowCallback Callback;
	s32						  WindowClassExtraBytes;
	s32						  WindowInstanceExtraBytes;
	windows_instance		  Instance;
	windows_icon			  Icon;
	windows_cursor			  Cursor;
	windows_brush			  Background;
	c08						 *MenuName;
	c08						 *ClassName;
} windows_window_class_a;

typedef struct windows_overlapped {
	u64 Internal;
	u64 InternalHigh;
	union {
		struct {
			u32 Offset;
			u32 OffsetHigh;
		};
		vptr Pointer;
	};
	windows_handle Event;
} windows_overlapped;

typedef struct windows_pixel_format_descriptor {
	u16 Size;
	u16 Version;
	u32 Flags;
	u08 PixelType;
	u08 ColorBits;
	u08 RedBits;
	u08 RedShift;
	u08 GreenBits;
	u08 GreenShift;
	u08 BlueBits;
	u08 BlueShift;
	u08 AlphaBits;
	u08 AlphaShift;
	u08 AccumBits;
	u08 AccumRedBits;
	u08 AccumGreenBits;
	u08 AccumBlueBits;
	u08 AccumAlphaBits;
	u08 DepthBits;
	u08 StencilBits;
	u08 AuxBuffers;
	u08 LayerType;
	u08 Reserved;
	u32 LayerMask;
	u32 VisibleMask;
	u32 DamageMask;
} windows_pixel_format_descriptor;

typedef struct windows_point {
	s32 X;
	s32 Y;
} windows_point;

typedef struct windows_message {
	windows_window Window;
	u32			   Message;
	u64			   WParam;
	s64			   LParam;
	u32			   Time;
	windows_point  Point;
	u32			   Private;
} windows_message;

typedef struct windows_exception_record {
	u32								 ExceptionCode;
	u32								 ExceptionFlags;
	struct windows_exception_record *ExceptionRecord;
	vptr							 ExceptionAddress;
	u32								 NumberParameters;
	u64								 ExceptionInformation[15];
} windows_exception_record;

typedef struct windows_context {
	u64 P1Home;
	u64 P2Home;
	u64 P3Home;
	u64 P4Home;
	u64 P5Home;
	u64 P6Home;
	u32 ContextFlags;
	u32 MxCsr;
	u16 SegCs;
	u16 SegDs;
	u16 SegEs;
	u16 SegFs;
	u16 SegGs;
	u16 SegSs;
	u32 EFlags;
	u64 Dr0;
	u64 Dr1;
	u64 Dr2;
	u64 Dr3;
	u64 Dr6;
	u64 Dr7;
	u64 Rax;
	u64 Rcx;
	u64 Rdx;
	u64 Rbx;
	u64 Rsp;
	u64 Rbp;
	u64 Rsi;
	u64 Rdi;
	u64 R8;
	u64 R9;
	u64 R10;
	u64 R11;
	u64 R12;
	u64 R13;
	u64 R14;
	u64 R15;
	u64 Rip;
	union {
		struct windows_xsave_format {
			u16 ControlWord;
			u16 StatusWord;
			u08 TagWord;
			u08 Reserved1;
			u16 ErrorOpcode;
			u32 ErrorOffset;
			u16 ErrorSelector;
			u16 Reserved2;
			u32 DataOffset;
			u16 DataSelector;
			u16 Reserved3;
			u32 MxCsr;
			u32 MxCsr_Mask;
			struct windows_m128a {
				u64 Low;
				s64 High;
			} FloatRegisters[8];
			struct windows_m128a XmmRegisters[16];
			u08					 Reserved4[96];
		} FltSave;
		struct {
			struct windows_m128a Header[2];
			struct windows_m128a Legacy[8];
			struct windows_m128a Xmm0;
			struct windows_m128a Xmm1;
			struct windows_m128a Xmm2;
			struct windows_m128a Xmm3;
			struct windows_m128a Xmm4;
			struct windows_m128a Xmm5;
			struct windows_m128a Xmm6;
			struct windows_m128a Xmm7;
			struct windows_m128a Xmm8;
			struct windows_m128a Xmm9;
			struct windows_m128a Xmm10;
			struct windows_m128a Xmm11;
			struct windows_m128a Xmm12;
			struct windows_m128a Xmm13;
			struct windows_m128a Xmm14;
			struct windows_m128a Xmm15;
		};
	};
	struct windows_m128a VectorRegister[26];
	u64					 VectorControl;
	u64					 DebugControl;
	u64					 LastBranchToRip;
	u64					 LastBranchFromRip;
	u64					 LastExceptionToRip;
	u64					 LastExceptionFromRip;
} windows_context;

typedef struct windows_ldr_data_table_entry {
	windows_list_entry	   LoadOrderLinks;
	windows_list_entry	   MemoryOrderLinks;
	windows_list_entry	   InitializationOrderLinks;
	vptr				   DllBase;
	vptr				   EntryPoint;
	u32					   SizeOfImage;
	u08					   _Padding0_[4];
	windows_unicode_string FullDllName;
	windows_unicode_string BaseDllName;
	union {
		u08 FlagGroup[4];
		u32 Flags;
		struct {
			u32 PackagedBinary			: 1;
			u32 MarkedForRemoval		: 1;
			u32 ImageDll				: 1;
			u32 LoadNotificationsSent	: 1;
			u32 TelemetryEntryProcessed : 1;
			u32 ProcessStaticImport		: 1;
			u32 InLegacyLists			: 1;
			u32 InIndexes				: 1;
			u32 ShimDll					: 1;
			u32 InExceptionTable		: 1;
			u32 ReservedFlags1			: 2;
			u32 LoadInProgress			: 1;
			u32 LoadConfigProcessed		: 1;
			u32 EntryProcessed			: 1;
			u32 ProtectDelayLoad		: 1;
			u32 ReservedFlags3			: 2;
			u32 DontCallForThreads		: 1;
			u32 ProcessAttachCalled		: 1;
			u32 ProcessAttachFailed		: 1;
			u32 CorDeferredValidate		: 1;
			u32 CorImage				: 1;
			u32 DontRelocate			: 1;
			u32 CorILOnly				: 1;
			u32 ChpeImage				: 1;
			u32 ReservedFlags5			: 2;
			u32 Redirected				: 1;
			u32 ReservedFlags6			: 2;
			u32 CompatDatabaseProcessed : 1;
		};
	};
	u16								   ObsoleteLoadCount;
	u16								   TlsIndex;
	windows_list_entry				   HashLinks;
	u32								   TimeDateStamp;
	u08								   _Padding1_[4];
	struct windows_activation_context *EntryPointActivationContext;
	vptr							   Lock;
	struct windows_ldr_ddag_node {
		windows_list_entry Modules;
		struct windows_ldr_service_tag_record {
			struct windows_ldr_service_tag_record *Next;
			u32									   ServiceTag;
			u08									   _Padding0_[4];
		}  *ServiceTagList;
		u32 LoadCount;
		u32 LoadWhileUnloadingCount;
		u32 LowestLink;
		u08 _Padding0_[4];
		struct windows_ldrp_cslist {
			struct windows_single_list_entry {
				struct windows_single_list_entry *Next;
			} *Tail;
		} Dependencies;
		struct windows_ldrp_cslist IncomingDependencies;
		enum windows_ldr_ddag_state {
			Win32Ldr_ModulesMerged				   = -5,
			Win32Ldr_ModulesInitError			   = -4,
			Win32Ldr_ModulesSnapError			   = -3,
			Win32Ldr_ModulesUnloaded			   = -2,
			Win32Ldr_ModulesUnloading			   = -1,
			Win32Ldr_ModulesPlaceHolder			   = 0,
			Win32Ldr_ModulesMapping				   = 1,
			Win32Ldr_ModulesMapped				   = 2,
			Win32Ldr_ModulesWaitingForDependencies = 3,
			Win32Ldr_ModulesSnapping			   = 4,
			Win32Ldr_ModulesSnapped				   = 5,
			Win32Ldr_ModulesCondensed			   = 6,
			Win32Ldr_ModulesReadyToInit			   = 7,
			Win32Ldr_ModulesInitializing		   = 8,
			Win32Ldr_ModulesReadyToRun			   = 9,
		} State;
		u08								 _Padding1_[4];
		struct windows_single_list_entry CondenseLink;
		u32								 PreorderNumber;
		u08								 _Padding2_[4];
	}								 *DdagNode;
	windows_list_entry				  NodeModuleLink;
	struct windows_ldrp_load_context *LoadContext;
	vptr							  ParentDllBase;
	vptr							  SwitchBackContext;
	struct windows_rtl_balanced_node {
		union {
			struct windows_rtl_balanced_node *Children[2];
			struct {
				struct windows_rtl_balanced_node *Left;
				struct windows_rtl_balanced_node *Right;
			};
		};
		union {
			struct {
				u08 Red		: 1;
				u08 Balance : 2;
			};
			u64 ParentValue;
		};
	} BaseAddressIndexNode;
	struct windows_rtl_balanced_node MappingInfoIndexNode;
	u64								 OriginalBase;
	u08								 _Padding2_[4];
	windows_large_integer			 LoadTime;
	u32								 BaseNameHashValue;
	enum windows_ldr_dll_load_reason {
		Win32LoadReason_Unknown					   = -1,
		Win32LoadReason_StaticDependency		   = 0,
		Win32LoadReason_StaticForwarderDependency  = 1,
		Win32LoadReason_DynamicForwarderDependency = 2,
		Win32LoadReason_DelayloadDependency		   = 3,
		Win32LoadReason_DynamicLoad				   = 4,
		Win32LoadReason_AsImageLoad				   = 5,
		Win32LoadReason_AsDataLoad				   = 6,
		Win32LoadReason_EnclavePrimary			   = 7,
		Win32LoadReason_EnclaveDependency		   = 8,
	} LoadReason;
	u32 ImplicitPathOptions;
	u32 ReferenceCount;
	u32 DependentLoadFlags;
	u08 SigningLevel;
	u08 _Padding3_[3];
} windows_ldr_data_table_entry;

typedef struct windows_teb {
	struct windows_nt_tib {
		struct windows_exception_registration_record {
			struct windows_exception_registration_record *Next;
			windows_exception_disposition (*Handler)(
				windows_exception_record *ExceptionRecord,
				vptr					  EstablisherFrame,
				windows_context			 *ContextRecord,
				vptr					  DispatcherContext
			);
		}	*ExceptionList;
		vptr StackBase;
		vptr StackLimit;
		vptr SubSystemTib;
		union {
			vptr FiberData;
			u32	 Version;
		};
		vptr				   ArbitraryUserPointer;
		struct windows_nt_tib *Self;
	} NtTib;
	vptr EnvironmentPointer;
	struct windows_client_id {
		windows_handle UniqueProcess;
		windows_handle UniqueThread;
	} ClientId;
	vptr ActiveRpcHandle;
	vptr ThreadLocalStoragePointer;
	struct windows_peb {
		u08 InheritedAddressSpace;
		u08 ReadImageFileExecOptions;
		u08 BeingDebugged;
		union {
			u08 BitField;
			struct {
				u08 ImageUsesLargePages			 : 1;
				u08 IsProtectedProcess			 : 1;
				u08 IsImageDynamicallyRelocated	 : 1;
				u08 SkipPatchingUser32Forwarders : 1;
				u08 IsPackagedProcess			 : 1;
				u08 IsAppContainer				 : 1;
				u08 IsProtectedProcessLight		 : 1;
				u08 IsLongPathAwareProcess		 : 1;
			};
		};
		u08	 _Padding0_[4];
		vptr Mutant;
		vptr ImageBaseAddress;
		struct windows_peb_ldr_data {
			u32				   Length;
			u08				   Initialized;
			u08				   _Padding0_[3];
			vptr			   SsHandle;
			windows_list_entry LoadOrderList;
			windows_list_entry MemoryOrderList;
			windows_list_entry InitializationOrderList;
			vptr			   EntryInProgress;
			u08				   ShutdownInProgress;
			u08				   _Padding1_[7];
			vptr			   ShutdownThreadId;
		} *Ldr;
		struct windows_rtl_user_process_parameters {
			u32	 MaximumLength;
			u32	 Length;
			u32	 Flags;
			u32	 DebugFlags;
			vptr ConsoleHandle;
			u32	 ConsoleFlags;
			u08	 _Padding0_[4];
			vptr StandardInput;
			vptr StandardOutput;
			vptr StandardError;
			struct windows_curdir {
				windows_unicode_string DosPath;
				vptr				   Handle;
			} CurrentDirectory;
			windows_unicode_string DllPath;
			windows_unicode_string ImagePathName;
			windows_unicode_string CommandLine;
			wchar				  *Environment;
			u32					   StartingX;
			u32					   StartingY;
			u32					   CountX;
			u32					   CountY;
			u32					   CountCharsX;
			u32					   CountCharsY;
			u32					   FillAttribute;
			u32					   WindowFlags;
			u32					   ShowWindowFlags;
			u08					   _Padding1_[4];
			windows_unicode_string WindowTitle;
			windows_unicode_string DesktopInfo;
			windows_unicode_string ShellInfo;
			windows_unicode_string RuntimeData;
			struct windows_rtl_drive_letter_curdir {
				u16 Flags;
				u16 Length;
				u32 TimeStamp;
				struct windows_string {
					u16	 Length;
					u16	 MaximumLength;
					u08	 _Padding0_[4];
					c08 *Buffer;
				} DosPath;
			} CurrentDirectores[32];
			u64					   EnvironmentSize;
			u64					   EnvironmentVersion;
			vptr				   PackageDependencyData;
			u32					   ProcessGroupId;
			u32					   LoaderThreads;
			windows_unicode_string RedirectionDllName;
			windows_unicode_string HeapPartitionName;
			u64					   DefaultThreadpoolCpuSetMasks;
			u32					   DefaultThreadpoolCpuSetMaskCount;
			u08					   _Padding2_[4];
		}	*ProcessParameters;
		vptr SubSystemData;
		vptr ProcessHeap;
		struct windows_rtl_critical_section {
			struct windows_rtl_critical_section_debug {
				u16									 Type;
				u16									 CreatorBackTraceIndex;
				u08									 _Padding0_[4];
				struct windows_rtl_critical_section *CriticalSection;
				windows_list_entry					 ProcessLocksList;
				u32									 EntryCount;
				u32									 ContentionCount;
				u32									 Flags;
				u16									 CreatorBackTraceIndexHigh;
				u16									 SpareUSHORT;
			}	*DebugInfo;
			s32	 LockCount;
			s32	 RecursionCount;
			vptr OwningThread;
			vptr LockSemaphore;
			u64	 SpinCount;
		} *FastPebLock;
		union windows_slist_header {
			u64 Alignment;
			u64 Region;
			struct {
				u64 Depth	  : 16;
				u64 Sequence  : 48;
				u64 Reserved  : 4;
				u64 NextEntry : 60;
			} HeaderX64;
		}	*AtlThunkSListPtr;
		vptr IFEOKey;
		union {
			u32 CrossProcessFlags;
			struct {
				u32 ProcessInJob			   : 1;
				u32 ProcessInitializing		   : 1;
				u32 ProcessUsingVEH			   : 1;
				u32 ProcessUsingVCH			   : 1;
				u32 ProcessUsingFTH			   : 1;
				u32 ProcessPreviouslyThrottled : 1;
				u32 ProcessCurrentlyThrottled  : 1;
				u32 ProcessImagesHotPatched	   : 1;
				u32 ReservedBits0			   : 24;
			};
		};
		u08 _Padding1_[4];
		union {
			vptr KernelCallbackTable;
			vptr UserSharedInfoPtr;
		};
		u32									 SystemReserved;
		u32									 AtlThunkSListPtr32;
		vptr								 ApiSetMap;
		u32									 TlsExpansionCounter;
		u08									 _Padding2_[4];
		vptr								 TlsBitmap;
		u32									 TlsBitmapBits[2];
		vptr								 ReadOnlySharedMemoryBase;
		vptr								 SharedData;
		vptr								*ReadOnlyStaticServerData;
		vptr								 AnsiCodePageData;
		vptr								 OemCodePageData;
		vptr								 UnicodeCaseTableData;
		u32									 NumberOfProcessors;
		u32									 NtGlobalFlag;
		u08									 _Padding3_[4];
		windows_large_integer				 CriticalSectionTimeout;
		u64									 HeapSegmentReserve;
		u64									 HeapSegmentCommit;
		u64									 HeapDeCommitTotalFreeThreshold;
		u64									 HeapDeCommitFreeBlockThreshold;
		u32									 NumberOfHeaps;
		u32									 MaximumNumberOfHeaps;
		vptr								*ProcessHeaps;
		vptr								 GdiSharedHandleTable;
		vptr								 ProcessStarterHelper;
		u32									 GdiDCAttributeList;
		u08									 _Padding4_[4];
		struct windows_rtl_critical_section *LoaderLock;
		u32									 OSMajorVersion;
		u32									 OSMinorVersion;
		u16									 OSBuildNumber;
		u16									 OSCSDVersion;
		u32									 OSPlatformId;
		u32									 ImageSubsystem;
		u32									 ImageSubsystemMajorVersion;
		u32									 ImageSubsystemMinorVersion;
		u08									 _Padding5_[4];
		u64									 ActiveProcessAffinityMask;
		u32									 GdiHandleBuffer[60];
		void (*PostProcessInitRoutine)(void);
		vptr TlsExpansionBitmap;
		u32	 TlsExpansionBitmapBits[32];
		u32	 SessionId;
		u08	 _Padding6_[4];
		union windows_ularge_integer {
			u32 LowPart;
			u32 HighPart;
			struct {
				u32 LowPart;
				u32 HighPart;
			} U;
			u64 QuadPart;
		} AppCompatFlags;
		union windows_ularge_integer			AppCompatFlagsUser;
		vptr									ShimData;
		vptr									AppCompatInfo;
		windows_unicode_string					CSDVersion;
		struct windows_activation_context_data *ActivationContextData;
		struct windows_assembly_storage_map	   *ProcessAssemblyStorageMap;
		struct windows_activation_context_data
											*SystemDefaultActivationContextData;
		struct windows_assembly_storage_map *SystemAssemblyStorageMap;
		u64									 MinimumStackCommit;
		vptr								 SparePointers[4];
		u32									 SpareUlongs[5];
		u08									 _Padding7_[4];
		vptr								 WerRegistrationData;
		vptr								 WerShipAssertPtr;
		vptr								 Unused;
		vptr								 ImageHeaderHash;
		union {
			u32 TracingFlags;
			struct {
				u32 HeapTracingEnabled		: 1;
				u32 CritSecTracingEnabled	: 1;
				u32 LibLoaderTracingEnabled : 1;
				u32 SpareTracingBits		: 29;
			};
		};
		u08				   _Padding8_[4];
		u64				   CsrServerReadOnlySharedMemoryBase;
		u64				   TppWorkerpListLock;
		windows_list_entry TppWorkerpList;
		vptr			   WaitOnAddressHashTable[128];
		vptr			   TelemetryCoverageHeader;
		u32				   CloudFileFlags;
		u32				   CloudFileDiagFlags;
		c08				   PlaceholderCompatibilityMode;
		c08				   PlaceholderCompatibilityModeReserved[7];
		struct windows_leap_second_data {
			u08					  Enabled;
			u08					  _Padding0_[3];
			u32					  Count;
			windows_large_integer Data[1];
		} *LeapSecondData;
		union {
			u32 LeapSecondFlags;
			struct {
				u32 SixtySecondEnabled : 1;
				u32 Reserved		   : 31;
			};
		};
		u32 NtGlobalFlag2;
	}	*PEB;
	u32	 LastErrorValue;
	u32	 CountOfOwnedCriticalSections;
	vptr CsrClientThread;
	vptr Win32ThreadInfo;
	u32	 User32Reserved[26];
	u32	 UserReserved[5];
	u08	 _Padding0_[4];
	vptr WOW32Reserved;
	u32	 CurrentLocale;
	u32	 FpSoftwareStatusRegister;
	vptr ReservedForDebuggerInstrumentation[16];
	vptr SystemReserved1[30];
	c08	 PlaceholderCompatibilityMode;
	u08	 PlaceholderHydrationAlwaysExplicit;
	c08	 PlaceholderReserved[10];
	u32	 ProxiedProcessId;
	struct windows_activation_context_stack {
		struct windows_rtl_activation_context_stack_frame {
			struct windows_rtl_activation_context_stack_frame *Previous;
			struct windows_activation_context *ActivationContext;
			u32								   Flags;
			u08								   _Padding0_[4];
		}				  *ActiveFrame;
		windows_list_entry FrameListCache;
		u32				   Flags;
		u32				   NextCookieSequenceNumber;
		u32				   StackId;
		u08				   _Padding0_[4];
	} ActivationStack;
	u08										 WorkingOnBehalfOfTicket[8];
	s32										 ExceptionCode;
	u08										 _Padding1_[4];
	struct windows_activation_context_stack *ActivationContextStackPointer;
	u64										 InstrumentationCallbackSp;
	u64										 InstrumentationCallbackPreviousPc;
	u64										 InstrumentationCallbackPreviousSp;
	u32										 TxFsContext;
	u08										 InstrumentationCallbackDisabled;
	u08										 UnalignedLoadStoreExceptions;
	u08										 _Padding2_[2];
	struct windows_gdi_teb_batch {
		struct {
			u32 Offset				: 31;
			u32 HasRenderingCommand : 1;
		};
		u64 HDC;
		u32 Buffer[310];
	} GdiTebBatch;
	struct windows_client_id RealClientId;
	vptr					 GdiCachedProcessHandle;
	u32						 GdiClientPID;
	u32						 GdiClientTID;
	vptr					 GdiThreadLocalInfo;
	u64						 Win32ClientInfo[62];
	vptr					 GLDispatchTable[223];
	u64						 GLReserved1[29];
	vptr					 GLReserved2;
	vptr					 GLSectionInfo;
	vptr					 GLSection;
	vptr					 GLTable;
	vptr					 GLCurrentRC;
	vptr					 GLContext;
	u32						 LastStatusValue;
	u08						 _Padding3_[4];
	windows_unicode_string	 StaticUnicodeString;
	c16						 StaticUnicodeBuffer[261];
	u08						 _Padding4_[6];
	vptr					 DeallocationStack;
	vptr					 TlsSlots[64];
	windows_list_entry		 TlsLinks;
	vptr					 Vdm;
	vptr					 ReservedForNtRpc;
	vptr					 DbgSsReserved[2];
	u32						 HardErrorMode;
	u08						 _Padding5_[4];
	vptr					 Instrumentation[11];
	struct windows_guid {
		u32 Data1;
		u16 Data2;
		u16 Data3;
		u08 Data4[8];
	} ActivityId;
	vptr SubProcessTag;
	vptr PerflibData;
	vptr EtwTraceData;
	vptr WinSockData;
	u32	 GdiBatchCount;
	union {
		struct windows_processor_number {
			u16 Group;
			u08 Number;
			u08 Reserved;
		} CurrentIdealProcessor;
		u32 IdealProcessorValue;
		struct {
			u08 ReservedPad0;
			u08 ReservedPad1;
			u08 ReservedPad2;
			u08 IdealProcessor;
		};
	};
	u32	  GuaranteedStackBytes;
	u08	  _Padding6_[4];
	vptr  ReservedForPerf;
	vptr  ReservedForOle;
	u32	  WaitingOnLoaderLock;
	u08	  _Padding7_[4];
	vptr  SavedPriorityState;
	u64	  ReservedForCodeCoverage;
	vptr  ThreadPoolData;
	vptr *TlsExpansionSlots;
	vptr  DeallocationBStore;
	vptr  BStoreLimit;
	u32	  MuiGeneration;
	u32	  IsImpersonating;
	vptr  NlsCache;
	vptr  ShimData;
	u32	  HeapData;
	u08	  _Padding8_[4];
	vptr  CurrentTransactionHandle;
	struct windows_teb_active_frame {
		u32								 Flags;
		u08								 _Padding0_[4];
		struct windows_teb_active_frame *Previous;
		struct windows_teb_active_frame_context {
			u32	 Flags;
			u08	 _Padding0_[4];
			c08 *FrameName;
		} *Context;
	}	*ActiveFrame;
	vptr FlsData;
	vptr PreferredLanguages;
	vptr UserPrefLanguages;
	u32	 MuiImpersonation;
	union {
		u16 CrossTebFlags;
		u16 SpareCrossTebBits;
	};
	union {
		u16 SameTebFlags;
		struct {
			u16 SafeThunkCall		 : 1;
			u16 InDebugPrint		 : 1;
			u16 HasFiberData		 : 1;
			u16 SkipThreadAttach	 : 1;
			u16 WerInShipAssertCode	 : 1;
			u16 RanProcessInit		 : 1;
			u16 ClonedThread		 : 1;
			u16 SuppressDebugMsg	 : 1;
			u16 DisableUserStackWalk : 1;
			u16 RtlExceptionAttached : 1;
			u16 InitialThread		 : 1;
			u16 SessionAware		 : 1;
			u16 LoadOwner			 : 1;
			u16 LoaderWorker		 : 1;
			u16 SkipLoaderInit		 : 1;
			u16 SpareSameTebBits	 : 1;
		};
	};
	vptr				TxnScopeEnterCallback;
	vptr				TxnScopeExitCallback;
	vptr				TxnScopeContext;
	u32					LockCount;
	s32					WowTebOffset;
	vptr				ResourceRetValue;
	vptr				ReservedForWdf;
	u64					ReservedForCrt;
	struct windows_guid EffectiveContainerId;
} windows_teb;

typedef struct windows_image_dos_header {
	u16 e_magic;	 // Magic number
	u16 e_cblp;		 // Bytes on last page of file
	u16 e_cp;		 // Pages in file
	u16 e_crlc;		 // Relocations
	u16 e_cparhdr;	 // Size of header in paragraphs
	u16 e_minalloc;	 // Minimum extra paragraphs needed
	u16 e_maxalloc;	 // Maximum extra paragraphs needed
	u16 e_ss;		 // Initial (relative) SS value
	u16 e_sp;		 // Initial SP value
	u16 e_csum;		 // Checksum
	u16 e_ip;		 // Initial IP value
	u16 e_cs;		 // Initial (relative) CS value
	u16 e_lfarlc;	 // File address of relocation table
	u16 e_ovno;		 // Overlay number
	u16 e_res[4];	 // Reserved words
	u16 e_oemid;	 // OEM identifier (for e_oeminfo)
	u16 e_oeminfo;	 // OEM information; e_oemid specific
	u16 e_res2[10];	 // Reserved words
	s32 e_lfanew;	 // File address of new exe header
} windows_image_dos_header;

typedef struct windows_image_nt_headers {
	u32 Signature;
	struct windows_image_file_header {
		u16 Machine;
		u16 NumberOfSections;
		u32 TimeDateStamp;
		u32 PointerToSymbolTable;
		u32 NumberOfSymbols;
		u16 SizeOfOptionalHeader;
		u16 Characteristics;
	} FileHeader;
	struct windows_image_optional_header {
		u16 Magic;
		u08 MajorLinkerVersion;
		u08 MinorLinkerVersion;
		u32 SizeOfCode;
		u32 SizeOfInitializedData;
		u32 SizeOfUninitializedData;
		u32 AddressOfEntryPoint;
		u32 BaseOfCode;
		u64 ImageBase;
		u32 SectionAlignment;
		u32 FileAlignment;
		u16 MajorOperatingSystemVersion;
		u16 MinorOperatingSystemVersion;
		u16 MajorImageVersion;
		u16 MinorImageVersion;
		u16 MajorSubsystemVersion;
		u16 MinorSubsystemVersion;
		u32 Win32VersionValue;
		u32 SizeOfImage;
		u32 SizeOfHeaders;
		u32 CheckSum;
		u16 Subsystem;
		u16 DllCharacteristics;
		u64 SizeOfStackReserve;
		u64 SizeOfStackCommit;
		u64 SizeOfHeapReserve;
		u64 SizeOfHeapCommit;
		u32 LoaderFlags;
		u32 NumberOfRvaAndSizes;
		struct windows_image_data_directory {
			u32 VirtualAddress;
			u32 Size;
		} ExportTable;
		struct windows_image_data_directory ImportTable;
		struct windows_image_data_directory ResourceTable;
		struct windows_image_data_directory ExceptionTable;
		struct windows_image_data_directory CertificateTable;
		struct windows_image_data_directory BaseRelocationTable;
		struct windows_image_data_directory Debug;
		struct windows_image_data_directory Architecture;
		struct windows_image_data_directory GlobalPtr;
		struct windows_image_data_directory TLSTable;
		struct windows_image_data_directory LoadConfigTable;
		struct windows_image_data_directory BoundImport;
		struct windows_image_data_directory IAT;
		struct windows_image_data_directory DelayImportDescriptor;
		struct windows_image_data_directory CLRRuntimeHeader;
		struct windows_image_data_directory ReservedTable;
	} OptionalHeader;
} windows_image_nt_headers;

typedef struct windows_image_export_directory {
	u32 Characteristics;
	u32 TimeDateStamp;
	u16 MajorVersion;
	u16 MinorVersion;
	u32 Name;
	u32 Base;
	u32 NumberOfFunctions;
	u32 NumberOfNames;
	u32 AddressOfFunctions;
	u32 AddressOfNames;
	u32 AddressOfNameOrdinals;
} windows_image_export_directory;

typedef struct windows_raw_input_device {
	u16			   UsagePage;
	u16			   Usage;
	u32			   Flags;
	windows_window Target;
} windows_raw_input_device;

typedef struct windows_raw_input_header {
	u32			   Type;
	u32			   Size;
	windows_handle Device;
	u64			   WParam;
} windows_raw_input_header;

typedef struct windows_raw_mouse {
	u16 Flags;
	union {
		u32 Buttons;
		struct {
			u16 ButtonFlags;
			u16 ButtonData;
		};
	};
	u32 RawButtons;
	s32 LastX;
	s32 LastY;
	u32 ExtraInformation;
} windows_raw_mouse;

typedef struct windows_raw_keyboard {
	u16 MakeCode;
	u16 Flags;
	u16 Reserved;
	u16 VKey;
	u32 Message;
	u32 ExtraInformation;
} windows_raw_keyboard;

typedef struct windows_raw_hid {
	u32 Size;
	u32 Count;
	u08 RawData[1];
} windows_raw_hid;

typedef struct windows_raw_input {
	windows_raw_input_header Header;
	union {
		windows_raw_mouse	 Mouse;
		windows_raw_keyboard Keyboard;
		windows_raw_hid		 HID;
	};
} windows_raw_input;

typedef struct windows_find_data_a {
	u32				  FileAttributes;
	windows_file_time CreationTime;
	windows_file_time LastAccessTime;
	windows_file_time LastWriteTime;
	u32				  FileSizeHigh;
	u32				  FileSizeLow;
	u32				  Reserved0;
	u32				  Reserved1;
	c08				  FileName[260];
	c08				  AlternateFileName[14];
} windows_find_data_a;

#define WINDOWS_DECLARE_HANDLE(Name) \
	typedef struct {                 \
		bool _;                      \
	} *Name;

#define WINDOWS_INFINITE 0xFFFFFFFF

WINDOWS_DECLARE_HANDLE(windows_hinstance);

typedef void		 windows_void, *windows_pvoid, *windows_lpvoid;
typedef s32			 windows_bool;
typedef u16			 windows_word;
typedef u32			 windows_ulong, windows_dword, *windows_lpdword;
typedef u64			 windows_dword64;
typedef uptr		 windows_ulong_ptr, windows_dword_ptr, windows_size;
typedef const char	*windows_lpcstr;
typedef const wchar *windows_lpcwstr;
typedef wchar		*windows_lpwch, *windows_lpwstr;

typedef s32 (*windows_farproc)();

typedef windows_hinstance windows_hmodule;
typedef windows_pvoid	  windows_handle;

typedef enum windows_create_thread_flags : windows_dword {
	WINDOWS_CREATE_SUSPENDED				  = 0x00000004,
	WINDOWS_STACK_SIZE_PARAM_IS_A_RESERVATION = 0x00010000,
} windows_create_thread_flags;

typedef enum windows_dll_entry_reason : windows_dword {
	WINDOWS_DLL_PROCESS_DETACH = 0,
	WINDOWS_DLL_PROCESS_ATTACH = 1,
	WINDOWS_DLL_THREAD_ATTACH  = 2,
	WINDOWS_DLL_THREAD_DETACH  = 3,
} windows_dll_entry_reason;

typedef enum windows_page_protection : windows_ulong {
	WINDOWS_PAGE_NOACCESS				= 0x00000001,
	WINDOWS_PAGE_READONLY				= 0x00000002,
	WINDOWS_PAGE_READWRITE				= 0x00000004,
	WINDOWS_PAGE_WRITECOPY				= 0x00000008,
	WINDOWS_PAGE_EXECUTE				= 0x00000010,
	WINDOWS_PAGE_EXECUTE_READ			= 0x00000020,
	WINDOWS_PAGE_EXECUTE_READWRITE		= 0x00000040,
	WINDOWS_PAGE_EXECUTE_WRITECOPY		= 0x00000080,
	WINDOWS_PAGE_GUARD					= 0x00000100,
	WINDOWS_PAGE_NOCACHE				= 0x00000200,
	WINDOWS_PAGE_WRITECOMBINE			= 0x00000400,
	WINDOWS_PAGE_ENCLAVE_DECOMMIT		= 0x10000000,
	WINDOWS_PAGE_ENCLAVE_UNVALIDATED	= 0x20000000,
	WINDOWS_PAGE_TARGETS_INVALID		= 0x40000000,
	WINDOWS_PAGE_TARGETS_NO_UPDATE		= WINDOWS_PAGE_TARGETS_INVALID,
	WINDOWS_PAGE_ENCLAVE_THREAD_CONTROL = 0x80000000,
} windows_page_protection;

typedef enum windows_mem_extended_parameter_type: windows_dword64 {
	WINDOWS_MEM_EXTENDED_PARAMETER_INVALID_TYPE = 0,
	WINDOWS_MEM_EXTENDED_PARAMETER_ADDRESS_REQUIREMENTS,
	WINDOWS_MEM_EXTENDED_PARAMETER_NUMA_NODE,
	WINDOWS_MEM_EXTENDED_PARAMETER_PARTITION_HANDLE,
	WINDOWS_MEM_EXTENDED_PARAMETER_USER_PHYSICAL_HANDLE,
	WINDOWS_MEM_EXTENDED_PARAMETER_ATTRIBUTE_FLAGS,
	WINDOWS_MEM_EXTENDED_PARAMETER_IMAGE_MACHINE,
	WINDOWS_MEM_EXTENDED_PARAMETER_MAX
} windows_mem_extended_parameter_type, * windows_pmem_extended_parameter_type;

typedef enum windows_mem_extended_parameter_attribute_flags : windows_dword64 {
	WINDOWS_MEM_EXTENDED_PARAMETER_NONPAGED		  = 0x02,
	WINDOWS_MEM_EXTENDED_PARAMETER_NONPAGED_LARGE = 0x08,
	WINDOWS_MEM_EXTENDED_PARAMETER_NONPAGED_HUGE  = 0x10,
	WINDOWS_MEM_EXTENDED_PARAMETER_EC_CODE		  = 0x40,
} windows_mem_extended_parameter_attribute_flags;

typedef enum windows_virtual_alloc_type : windows_ulong {
	WINDOWS_MEM_COMMIT				= 0x00001000,
	WINDOWS_MEM_RESERVE				= 0x00002000,
	WINDOWS_MEM_REPLACE_PLACEHOLDER = 0x00004000,
	WINDOWS_MEM_RESERVE_PLACEHOLDER = 0x00040000,
	WINDOWS_MEM_RESET				= 0x00080000,
	WINDOWS_MEM_TOP_DOWN			= 0x00100000,
	WINDOWS_MEM_PHYSICAL			= 0x00400000,
	WINDOWS_MEM_RESET_UNDO			= 0x01000000,
	WINDOWS_MEM_LARGE_PAGES			= 0x20000000,
	WINDOWS_MEM_64K_PAGES = WINDOWS_MEM_LARGE_PAGES | WINDOWS_MEM_PHYSICAL,
} windows_virtual_alloc_type;

typedef enum windows_virtual_free_type : windows_dword {
	WINDOWS_MEM_COALESCE_PLACEHOLDERS = 0x00000001,
	WINDOWS_MEM_PRESERVE_PLACEHOLDER  = 0x00000002,
	WINDOWS_MEM_DECOMMIT			  = 0x00004000,
	WINDOWS_MEM_RELEASE				  = 0x00008000,
} windows_virtual_free_type;

typedef enum windows_wait : windows_dword {
	WINDOWS_WAIT_OBJECT_0  = 0x00000000l,
	WINDOWS_WAIT_ABANDONED = 0x00000080l,
	WINDOWS_WAIT_TIMEOUT   = 0x00000102l,
	WINDOWS_WAIT_FAILED	   = 0xFFFFFFFFl,
} windows_wait;

typedef struct windows_mem_extended_parameter {
	windows_mem_extended_parameter_type Type;
	union {
		windows_dword64 ULong64;
		windows_pvoid	Pointer;
		windows_size	Size;
		windows_handle	Handle;
		windows_dword	ULong;
	};
} windows_mem_extended_parameter, *windows_pmem_extended_parameter;

typedef struct windows_security_attributes {
	windows_dword  Length;
	windows_lpvoid SecurityDescriptor;
	windows_bool   InheritHandle;
} windows_security_attributes, *windows_lpsecurity_attributes;

typedef struct windows_system_info {
	union {
		windows_dword OemId;
		struct {
			windows_word ProcessorArchitecture;
			windows_word Reserved;
		};
	};
	windows_dword	  PageSize;
	windows_lpvoid	  MinimumApplicationAddress;
	windows_lpvoid	  MaximumApplicationAddress;
	windows_dword_ptr ActiveProcessorMask;
	windows_dword	  NumberOfProcessors;
	windows_dword	  ProcessorType;
	windows_dword	  AllocationGranularity;
	windows_word	  ProcessorLevel;
	windows_word	  ProcessorRevision;
} windows_system_info, *windows_lpsystem_info;

typedef windows_dword (*windows_lpthread_start_routine)(nullable windows_lpvoid
															Parameter);

// clang-format off
#define WINDOWS_KERNEL32_IMPORTS(X) \
	X(CloseHandle,			windows_bool,				nonnull windows_handle Object) \
	X(CreateMutexW,			nullable windows_handle,	nullable windows_lpsecurity_attributes MutexAttributes, windows_bool InitialOwner, nullable windows_lpcwstr Name) \
	X(CreateThread,			nullable windows_handle,	nullable windows_lpsecurity_attributes ThreadAttributes, windows_size StackSize, nonnull windows_lpthread_start_routine StartAddress, nullable windows_lpvoid Parameter, windows_create_thread_flags CreationFlags, nullable windows_lpdword ThreadIdOut) \
	X(ExitThread,			windows_void,				windows_dword ExitCode) \
	X(GetCurrentThreadId,	windows_dword) \
	X(GetExitCodeThread,	windows_bool,				nonnull windows_handle Thread, nonnull windows_lpdword ExitCode) \
	X(GetProcAddress,		nullable windows_farproc,	nonnull windows_hmodule Module, nonnull windows_lpcstr ProcName) \
	X(GetSystemInfo,		windows_void,				nonnull windows_lpsystem_info SystemInfo) \
	X(LoadLibraryW,			nullable windows_hmodule,	nonnull windows_lpcwstr LibFileName) \
	X(ReleaseMutex,			windows_bool,				nonnull windows_handle Mutex) \
	X(VirtualAlloc2,		nullable windows_lpvoid,	nullable windows_handle Process, nullable windows_pvoid BaseAddress, windows_size Size, windows_virtual_alloc_type AllocationType, windows_page_protection PageProtection, nullable windows_mem_extended_parameter *ExtendedParameters, windows_ulong ParameterCount) \
	X(VirtualFree,			windows_bool,				nonnull windows_lpvoid Address, windows_size Size, windows_virtual_free_type FreeType) \
	X(WaitForSingleObject,	windows_wait,				nonnull windows_handle Handle, windows_dword Milliseconds) \

#define WINDOWS_IMPORTS(X) \
    X(Gdi32,    s32,                  ChoosePixelFormat,         windows_device_context DeviceContext, windows_pixel_format_descriptor *PixelFormatDescriptor) \
    X(User32,   b32,                  ClientToScreen,            windows_window Window, windows_point *Point) \
    X(User32,   b32,                  ClipCursor,                windows_rect *ClipRect) \
    X(Shell32,  c16**,                CommandLineToArgvW,        c16 *CommandLineString, s32 *ArgCount) \
    X(Kernel32, s32,                  CompareFileTime,           windows_file_time *FileTime1, windows_file_time *FileTime2) \
    X(Kernel32, b32,                  CopyFileA,                 c08 *ExistingFileName, c08 *NewFileName, b32 FailIfExists) \
    X(Kernel32, windows_handle,       CreateFileA,               c08 *FileName, u32 DesiredAccess, u32 ShareMode, windows_security_attributes *SecurityAttributes, u32 CreationDisposition, u32 FlagsAndAttributes, windows_handle TemplateFile) \
    X(User32,   windows_window,       CreateWindowExA,           u32 StyleEx, c08 *ClassName, c08 *WindowName, u32 Style, s32 x, s32 y, s32 Width, s32 Height, windows_window ParentWindow, windows_menu Menu, windows_instance Instance, vptr Param) \
    X(User32,   s64,                  DefWindowProcA,            windows_window Window, u32 Message, s64 WParam, s64 LParam) \
    X(Gdi32,    s32,                  DescribePixelFormat,       windows_device_context DeviceContext, s32 PixelFormat, u32 BytesCount, windows_pixel_format_descriptor *PixelFormatDescriptor) \
    X(User32,   b32,                  DestroyWindow,             windows_window Window) \
    X(User32,   s64,                  DispatchMessageA,          windows_message *Message) \
    X(Kernel32, void,                 ExitProcess,               u32 ExitCode) \
    X(Kernel32, b32,                  FileTimeToSystemTime,      windows_file_time *FileTime, windows_system_time *SystemTime) \
    X(Kernel32, b32,                  FindClose,                 windows_handle FindHandle) \
    X(Kernel32, windows_handle,         FindFirstFileA,            c08 *FileName, windows_find_data_a *FindData) \
    X(Kernel32, b32,                  FindNextFileA,             windows_handle FindHandle, windows_find_data_a *FindData) \
    X(Kernel32, b32,                  FreeEnvironmentStringsW,   u16 *Strings) \
    X(Kernel32, b32,                  FreeLibrary,               windows_module Library) \
    X(User32,   b32,                  GetClientRect,             windows_window Window, windows_rect *RectOut) \
    X(Kernel32, c16*,                 GetCommandLineW,           void) \
    X(User32,   b32,                  GetCursorPos,              windows_point *Point) \
    X(User32,   windows_device_context, GetDC,                   windows_window Window) \
    X(Kernel32, c16*,                 GetEnvironmentStringsW,    void) \
    X(Kernel32, b32,                  GetFileSizeEx,             windows_handle File, windows_large_integer *FileSize) \
    X(Kernel32, b32,                  GetFileTime,               windows_handle File, windows_file_time *CreationTime, windows_file_time *LastAccessTime, windows_file_time *LastWriteTime) \
    X(Kernel32, u32,                  GetLastError,              void) \
    X(User32,   b32,                  GetMessageA,               windows_message *Msg, windows_window Window, u32 MessageFilterMin, u32 MessageFilterMax) \
    X(Kernel32, windows_module,         GetModuleHandleA,          c08 *ModuleName) \
    X(User32,   vptr,                 GetPropA,                  windows_window Window, c08 *Name) \
    X(User32,   u32,                  GetRawInputData,           windows_raw_input_handle RawInputHandle, u32 Command, vptr Data, u32 *DataSize, u32 HeaderSize) \
    X(Kernel32, windows_handle,         GetStdHandle,              u32 ID) \
    X(Gdi32,    windows_gdi_object,     GetStockObject,            s32 I) \
    X(User32,   windows_cursor,         LoadCursorA,               windows_instance Instance, c08 *CursorName) \
    X(User32,   windows_icon,           LoadIconA,                 windows_instance Instance, c08 *IconName) \
    X(Kernel32, windows_hlocal,         LocalFree,                 windows_hlocal Mem) \
    X(Kernel32, void,                 OutputDebugStringA,        c08 *String) \
    X(User32,   b32,                  PeekMessageA,              windows_message *Message, windows_window Window, u32 MessageFilterMin, u32 MessageFilterMax, u32 RemoveMessage) \
    X(Kernel32, b32,                  QueryPerformanceCounter,   s64 *Time) \
    X(Kernel32, b32,                  QueryPerformanceFrequency, s64 *Frequency) \
    X(Kernel32, b32,                  ReadFile,                  windows_handle File, vptr Buffer, u32 NumberOfBytesToRead, u32 *NumberOfBytesRead, windows_overlapped *Overlapped) \
    X(User32,   windows_atom,           RegisterClassA,            windows_window_class_a *WindowClass) \
    X(User32,   b32,                  RegisterRawInputDevices,   windows_raw_input_device *Devices, u32 DeviceCount, u32 Size) \
    X(User32,   s32,                  ReleaseDC,                 windows_window Window, windows_device_context DeviceContext) \
    X(User32,   b32,                  ScreenToClient,            windows_window Window, windows_point *Point) \
    X(User32,   s64,                  SendMessageA,              windows_window Window, u32 Message, s64 WParam, s64 LParam) \
    X(User32,   b32,                  SetCursor,                 windows_cursor Cursor) \
    X(User32,   b32,                  SetCursorPos,              s32 X, s32 Y) \
    X(Kernel32, b32,                  SetEnvironmentVariableW,   const c16 *Name, const c16 *Value) \
    X(Kernel32, void,                 SetLastError,              u32 ErrorCode) \
    X(Gdi32,    b32,                  SetPixelFormat,            windows_device_context DeviceContext, s32 Format, windows_pixel_format_descriptor *PixelFormatDescriptor) \
    X(User32,   b32,                  SetPropA,                  windows_window Window, c08 *Name, vptr Data) \
    X(Gdi32,    b32,                  SwapBuffers,               windows_device_context DeviceContext) \
    X(User32,   b32,                  TranslateMessage,          windows_message *Message) \
    X(Kernel32, vptr,                 VirtualAlloc,              vptr Address, u64 Size, u32 AllocationType, u32 Protect) \
    X(User32,   b32,                  WaitMessage,               void) \
    X(Kernel32, s32,                  WideCharToMultiByte,       u32 CodePage, u32 Flags, c16 *Src, s32 SrcLen, c08 *Dest, s32 DestLen, c08 *DefaultChar, b32 *UsedDefaultChar) \
    X(Kernel32, b32,                  WriteConsoleA,             windows_handle Handle, vptr Buffer, u32 Count, u32 *NumWritten, vptr Reserved) \
    X(Kernel32, b32,                  WriteFile,                 windows_handle File, vptr Buffer, u32 NumberOfBytesToWrite, u32 *NumberOfBytesWritten, windows_overlapped *Overlapped)

#define WGL_FUNCS_TYPE_1 \
    IMPORT(windows_opengl_render_context, CreateContext,           windows_device_context DeviceContext) \
    IMPORT(b08,                         DeleteContext,           windows_opengl_render_context RenderContext) \
    IMPORT(fptr,                        GetProcAddress,          c08 *Process) \
    IMPORT(b08,                         MakeCurrent,             windows_device_context DeviceContext, windows_opengl_render_context RenderContext)

#define WGL_FUNCS_TYPE_2 \
    IMPORT(b08,                         ChoosePixelFormatARB,    windows_device_context DeviceContext, s32 *AttribListI, r32 *AttribListF, u32 MaxFormats, s32 *Formats, u32 *NumFormats) \
    IMPORT(windows_opengl_render_context, CreateContextAttribsARB, windows_device_context DeviceContext, windows_opengl_render_context ShareContext, s32 *AttribList) \
    IMPORT(b08,                         SwapIntervalEXT,         s32 Num)
// clang-format on

#define X(N, R, ...) api(os) extern R (* nullable Windows##N)(__VA_ARGS__);
WINDOWS_KERNEL32_IMPORTS(X)
#undef X

#define X(M, R, N, ...) api(os) extern R (* nullable Windows##N)(__VA_ARGS__);
WINDOWS_IMPORTS(X)
#undef X

#define IMPORT(ReturnType, Name, ...)                \
	typedef ReturnType func_WGL_##Name(__VA_ARGS__);
#define X WGL_FUNCS_TYPE_1 WGL_FUNCS_TYPE_2
#include <x.h>
