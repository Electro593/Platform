/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "../../../linux/wire/macro.h"
#include "core.h"

#include <shared.h>

#define XDG_WM_BASE(Def, Btn, Req, Evt, C)                  \
	Def(XdgWmBase, xdg_wm_base, WL_REGISTRY, 7)             \
	Req(D(C, Destroy))                                      \
	Req(O(C, CreatePositioner), N(XDG_POSITIONER))          \
	Req(O(C, GetXdgSurface), N(XDG_SURFACE), O(WL_SURFACE)) \
	Req(O(C, Pong), U(Serial))                              \
	Evt(O(C, Ping), U(Serial))

typedef enum xdg_wm_base_error : u32 {
	XDG_WM_BASE_ERROR_ROLE					= 0,
	XDG_WM_BASE_ERROR_DEFUNCT_SURFACES		= 1,
	XDG_WM_BASE_ERROR_NOT_THE_TOPMOST_POPUP = 2,
	XDG_WM_BASE_ERROR_INVALID_POPUP_PARENT	= 3,
	XDG_WM_BASE_ERROR_INVALID_SURFACE_STATE = 4,
	XDG_WM_BASE_ERROR_INVALID_POSITIONER	= 5,
	XDG_WM_BASE_ERROR_UNRESPONSIVE			= 6,
} xdg_wm_base_error;

#define XDG_POSITIONER(Def, Btn, Req, Evt, C)                          \
	Def(XdgPositioner, xdg_positioner, XDG_WM_BASE)                    \
	Req(D(C, Destroy))                                                 \
	Req(O(C, SetSize), I(Width), I(Height))                            \
	Req(O(C, SetAnchorRect), I(X), I(Y), I(Width), I(Height))          \
	Req(O(C, SetAnchor), U(Anchor, xdg_positioner_anchor))             \
	Req(O(C, SetGravity), U(Gravity, xdg_positioner_gravity))          \
	Req(O(C, SetConstraintAdjustment),                                 \
		U(ConstraintAdjustment, xdg_positioner_constraint_adjustment)) \
	Req(O(C, SetOffset), I(X), I(Y))                                   \
	Req(O(C, SetReactive, 3))                                          \
	Req(O(C, SetParentSize, 3), I(ParentWidth), I(ParentHeight))       \
	Req(O(C, SetParentConfigure, 3), U(Serial))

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

#define XDG_SURFACE(Def, Btn, Req, Evt, C)                                   \
	Def(XdgSurface, xdg_surface, XDG_WM_BASE)                                \
	Req(D(C, Destroy))                                                       \
	Req(O(C, GetToplevel), N(XDG_TOPLEVEL))                                  \
	Req(O(C, GetPopup), N(XDG_POPUP), O(, WL_THIS, true), O(XDG_POSITIONER)) \
	Req(O(C, SetWindowGeometry), I(X), I(Y), I(Width), I(Height))            \
	Req(O(C, AckConfigure), U(Serial))                                       \
	Evt(O(C, Configure), U(Serial))

typedef enum xdg_surface_error : u32 {
	XDG_SURFACE_ERROR_NOT_CONSTRUCTED	  = 1,
	XDG_SURFACE_ERROR_ALREADY_CONSTRUCTED = 2,
	XDG_SURFACE_ERROR_UNCONFIGURED_BUFFER = 3,
	XDG_SURFACE_ERROR_INVALID_SERIAL	  = 4,
	XDG_SURFACE_ERROR_INVALID_SIZE		  = 5,
	XDG_SURFACE_ERROR_DEFUNCT_ROLE_OBJECT = 6,
} xdg_surface_error;

#define XDG_TOPLEVEL(Def, Btn, Req, Evt, C)                      \
	Def(XdgToplevel, xdg_toplevel, XDG_SURFACE)                  \
	Req(D(C, Destroy))                                           \
	Req(O(C, SetParent), O(, WL_THIS, true))                     \
	Req(O(C, SetTitle), S(Title))                                \
	Req(O(C, SetAppId), S(AppId))                                \
	Req(O(C, ShowWindowMenu), O(WL_SEAT), U(Serial), I(X), I(Y)) \
	Req(O(C, Move), O(WL_SEAT), U(Serial))                       \
	Req(O(C, Resize),                                            \
		O(WL_SEAT),                                              \
		U(Serial),                                               \
		U(Edges, xdg_toplevel_resize_edge))                      \
	Req(O(C, SetMaxSize), I(Width), I(Height))                   \
	Req(O(C, SetMinSize), I(Width), I(Height))                   \
	Req(O(C, SetMaximized))                                      \
	Req(O(C, UnsetMaximized))                                    \
	Req(O(C, SetFullscreen), O(, WL_OUTPUT, true))               \
	Req(O(C, UnsetFullscreen))                                   \
	Req(O(C, SetMinimized))                                      \
	Evt(O(C, Configure), I(Width), I(Height), A(States))         \
	Evt(O(C, Close))                                             \
	Evt(O(C, ConfigureBounds, 4), I(Width), I(Height))           \
	Evt(O(C, WmCapabilities, 5), A(Capabilities))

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

#define XDG_POPUP(Def, Btn, Req, Evt, C)                  \
	Def(XdgPopup, xdg_popup, XDG_SURFACE)                 \
	Req(D(C, Destroy))                                    \
	Req(O(C, Grab), O(WL_SEAT), U(Serial))                \
	Req(O(C, Reposition, 3), O(XDG_POSITIONER), U(Token)) \
	Evt(O(C, Configure), I(X), I(Y), I(Width), I(Height)) \
	Evt(O(C, PopupDone))                                  \
	Evt(O(C, Repositioned, 3), U(Token))

typedef enum xdg_popup_error : u32 {
	XDG_POPUP_ERROR_INVALID_GRAB = 0,
} xdg_popup_error;

WL_DECLARE_HEADER(XDG_WM_BASE)
WL_DECLARE_HEADER(XDG_POSITIONER)
WL_DECLARE_HEADER(XDG_SURFACE)
WL_DECLARE_HEADER(XDG_TOPLEVEL)
WL_DECLARE_HEADER(XDG_POPUP)

WL_DEFINE_HEADER(XDG_WM_BASE)
WL_DEFINE_HEADER(XDG_POSITIONER)
WL_DEFINE_HEADER(XDG_SURFACE)
WL_DEFINE_HEADER(XDG_TOPLEVEL)
WL_DEFINE_HEADER(XDG_POPUP)
