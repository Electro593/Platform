/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "core.h"
#include "wli.h"

#include <shared.h>

#define XDG_WM_BASE(T, Q, E, C)                           \
	T(XdgWmBase, xdg_wm_base, WL_REGISTRY, 7)             \
	Q(D(C, Destroy))                                      \
	Q(O(C, CreatePositioner), N(XDG_POSITIONER))          \
	Q(O(C, GetXdgSurface), N(XDG_SURFACE), O(WL_SURFACE)) \
	Q(O(C, Pong), U(Serial))                              \
	E(O(C, Ping), U(Serial))

typedef enum xdg_wm_base_error : u32 {
	XDG_WM_BASE_ERROR_ROLE					= 0,
	XDG_WM_BASE_ERROR_DEFUNCT_SURFACES		= 1,
	XDG_WM_BASE_ERROR_NOT_THE_TOPMOST_POPUP = 2,
	XDG_WM_BASE_ERROR_INVALID_POPUP_PARENT	= 3,
	XDG_WM_BASE_ERROR_INVALID_SURFACE_STATE = 4,
	XDG_WM_BASE_ERROR_INVALID_POSITIONER	= 5,
	XDG_WM_BASE_ERROR_UNRESPONSIVE			= 6,
} xdg_wm_base_error;

#define XDG_POSITIONER(T, Q, E, C)                                     \
	T(XdgPositioner, xdg_positioner, XDG_WM_BASE)                      \
	Q(D(C, Destroy))                                                   \
	Q(O(C, SetSize), I(Width), I(Height))                              \
	Q(O(C, SetAnchorRect), I(X), I(Y), I(Width), I(Height))            \
	Q(O(C, SetAnchor), U(Anchor, xdg_positioner_anchor))               \
	Q(O(C, SetGravity), U(Gravity, xdg_positioner_gravity))            \
	Q(O(C, SetConstraintAdjustment),                                   \
		U(ConstraintAdjustment, xdg_positioner_constraint_adjustment)) \
	Q(O(C, SetOffset), I(X), I(Y))                                     \
	Q(O(C, SetReactive, 3))                                            \
	Q(O(C, SetParentSize, 3), I(ParentWidth), I(ParentHeight))         \
	Q(O(C, SetParentConfigure, 3), U(Serial))

typedef enum xdg_positioner_error : u32 {
	XDG_POSITIONER_ERROR_INVALID_INPUT = 0
} xdg_positioner_error;

typedef enum xdg_positioner_anchor : u32 {
	XDG_POSITIONER_ANCHOR_NONE		   = 0,
	XDG_POSITIONER_ANCHOR_TOP		   = 1,
	XDG_POSITIONER_ANCHOR_BOTTOM	   = 2,
	XDG_POSITIONER_ANCHOR_LEFT		   = 3,
	XDG_POSITIONER_ANCHOR_RIGHT		   = 4,
	XDG_POSITIONER_ANCHOR_TOP_LEFT	   = 5,
	XDG_POSITIONER_ANCHOR_BOTTOM_LEFT  = 6,
	XDG_POSITIONER_ANCHOR_TOP_RIGHT	   = 7,
	XDG_POSITIONER_ANCHOR_BOTTOM_RIGHT = 8,
} xdg_positioner_anchor;

typedef enum xdg_positioner_gravity : u32 {
	XDG_POSITIONER_GRAVITY_NONE			= 0,
	XDG_POSITIONER_GRAVITY_TOP			= 1,
	XDG_POSITIONER_GRAVITY_BOTTOM		= 2,
	XDG_POSITIONER_GRAVITY_LEFT			= 3,
	XDG_POSITIONER_GRAVITY_RIGHT		= 4,
	XDG_POSITIONER_GRAVITY_TOP_LEFT		= 5,
	XDG_POSITIONER_GRAVITY_BOTTOM_LEFT	= 6,
	XDG_POSITIONER_GRAVITY_TOP_RIGHT	= 7,
	XDG_POSITIONER_GRAVITY_BOTTOM_RIGHT = 8,
} xdg_positioner_gravity;

typedef enum xdg_positioner_constraint_adjustment : u32 {
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_NONE	  = 0,
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_X  = 1,
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_Y  = 2,
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_FLIP_X	  = 4,
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_FLIP_Y	  = 8,
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_RESIZE_X = 16,
	XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_RESIZE_Y = 32,
} xdg_positioner_constraint_adjustment;

#define XDG_SURFACE(T, Q, E, C)                                            \
	T(XdgSurface, xdg_surface, XDG_WM_BASE)                                \
	Q(D(C, Destroy))                                                       \
	Q(O(C, GetToplevel), N(XDG_TOPLEVEL))                                  \
	Q(O(C, GetPopup), N(XDG_POPUP), O(, WL_THIS, TRUE), O(XDG_POSITIONER)) \
	Q(O(C, SetWindowGeometry), I(X), I(Y), I(Width), I(Height))            \
	Q(O(C, AckConfigure), U(Serial))                                       \
	E(O(C, Configure), U(Serial))

typedef enum xdg_surface_error : u32 {
	XDG_SURFACE_ERROR_NOT_CONSTRUCTED	  = 1,
	XDG_SURFACE_ERROR_ALREADY_CONSTRUCTED = 2,
	XDG_SURFACE_ERROR_UNCONFIGURED_BUFFER = 3,
	XDG_SURFACE_ERROR_INVALID_SERIAL	  = 4,
	XDG_SURFACE_ERROR_INVALID_SIZE		  = 5,
	XDG_SURFACE_ERROR_DEFUNCT_ROLE_OBJECT = 6,
} xdg_surface_error;

#define XDG_TOPLEVEL(T, Q, E, C)                                               \
	T(XdgToplevel, xdg_toplevel, XDG_SURFACE)                                  \
	Q(D(C, Destroy))                                                           \
	Q(O(C, SetParent), O(, WL_THIS, TRUE))                                     \
	Q(O(C, SetTitle), S(Title))                                                \
	Q(O(C, SetAppId), S(AppId))                                                \
	Q(O(C, ShowWindowMenu), O(WL_SEAT), U(Serial), I(X), I(Y))                 \
	Q(O(C, Move), O(WL_SEAT), U(Serial))                                       \
	Q(O(C, Resize), O(WL_SEAT), U(Serial), U(Edges, xdg_toplevel_resize_edge)) \
	Q(O(C, SetMaxSize), I(Width), I(Height))                                   \
	Q(O(C, SetMinSize), I(Width), I(Height))                                   \
	Q(O(C, SetMaximized))                                                      \
	Q(O(C, UnsetMaximized))                                                    \
	Q(O(C, SetFullscreen), O(, WL_OUTPUT, TRUE))                               \
	Q(O(C, UnsetFullscreen))                                                   \
	Q(O(C, SetMinimized))                                                      \
	E(O(C, Configure), I(Width), I(Height), A(States))                         \
	E(O(C, Close))                                                             \
	E(O(C, ConfigureBounds, 4), I(Width), I(Height))                           \
	E(O(C, WmCapabilities, 5), A(Capabilities))

typedef enum xdg_toplevel_error : u32 {
	XDG_TOPLEVEL_ERROR_INVALID_RESIZE_EDGE = 0,
	XDG_TOPLEVEL_ERROR_INVALID_PARENT	   = 1,
	XDG_TOPLEVEL_ERROR_INVALID_SIZE		   = 2,
} xdg_toplevel_error;

typedef enum xdg_toplevel_resize_edge : u32 {
	XDG_TOPLEVEL_RESIZE_EDGE_NONE		  = 0,
	XDG_TOPLEVEL_RESIZE_EDGE_TOP		  = 1,
	XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM		  = 2,
	XDG_TOPLEVEL_RESIZE_EDGE_LEFT		  = 4,
	XDG_TOPLEVEL_RESIZE_EDGE_TOP_LEFT	  = 5,
	XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM_LEFT  = 6,
	XDG_TOPLEVEL_RESIZE_EDGE_RIGHT		  = 8,
	XDG_TOPLEVEL_RESIZE_EDGE_TOP_RIGHT	  = 9,
	XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM_RIGHT = 10,
} xdg_toplevel_resize_edge;

typedef enum xdg_toplevel_state : u32 {
	XDG_TOPLEVEL_STATE_MAXIMIZED			   = 1,
	XDG_TOPLEVEL_STATE_FULLSCREEN			   = 2,
	XDG_TOPLEVEL_STATE_RESIZING				   = 3,
	XDG_TOPLEVEL_STATE_ACTIVATED			   = 4,
	XDG_TOPLEVEL_STATE_TILED_LEFTSINCE		   = 5,	  // v2
	XDG_TOPLEVEL_STATE_TILED_RIGHTSINCE		   = 6,	  // v2
	XDG_TOPLEVEL_STATE_TILED_TOPSINCE		   = 7,	  // v2
	XDG_TOPLEVEL_STATE_TILED_BOTTOMSINCE	   = 8,	  // v2
	XDG_TOPLEVEL_STATE_SUSPENDEDSINCE		   = 9,	  // v6
	XDG_TOPLEVEL_STATE_CONSTRAINED_LEFTSINCE   = 10,  // v7
	XDG_TOPLEVEL_STATE_CONSTRAINED_RIGHTSINCE  = 11,  // v7
	XDG_TOPLEVEL_STATE_CONSTRAINED_TOPSINCE	   = 12,  // v7
	XDG_TOPLEVEL_STATE_CONSTRAINED_BOTTOMSINCE = 13,  // v7
} xdg_toplevel_state;

typedef enum xdg_toplevel_wm_capabilities : u32 {
	XDG_TOPLEVEL_WM_CAPABILITIES_WINDOW_MENU = 1,
	XDG_TOPLEVEL_WM_CAPABILITIES_MAXIMIZE	 = 2,
	XDG_TOPLEVEL_WM_CAPABILITIES_FULLSCREEN	 = 3,
	XDG_TOPLEVEL_WM_CAPABILITIES_MINIMIZE	 = 4,
} xdg_toplevel_wm_capabilities;

#define XDG_POPUP(T, Q, E, C)                           \
	T(XdgPopup, xdg_popup, XDG_SURFACE)                 \
	Q(D(C, Destroy))                                    \
	Q(O(C, Grab), O(WL_SEAT), U(Serial))                \
	Q(O(C, Reposition, 3), O(XDG_POSITIONER), U(Token)) \
	E(O(C, Configure), I(X), I(Y), I(Width), I(Height)) \
	E(O(C, PopupDone))                                  \
	E(O(C, Repositioned, 3), U(Token))

typedef enum xdg_popup_error : u32 {
	XDG_POPUP_ERROR_INVALID_GRAB = 0,
} xdg_popup_error;

WLI_DECLARE_HEADER(XDG_WM_BASE)
WLI_DECLARE_HEADER(XDG_POSITIONER)
WLI_DECLARE_HEADER(XDG_SURFACE)
WLI_DECLARE_HEADER(XDG_TOPLEVEL)
WLI_DECLARE_HEADER(XDG_POPUP)

WLI_DEFINE_HEADER(XDG_WM_BASE)
WLI_DEFINE_HEADER(XDG_POSITIONER)
WLI_DEFINE_HEADER(XDG_SURFACE)
WLI_DEFINE_HEADER(XDG_TOPLEVEL)
WLI_DEFINE_HEADER(XDG_POPUP)
