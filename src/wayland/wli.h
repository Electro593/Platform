/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <macro.h>
#include <shared.h>
#include <util/string.h>
#include <wayland.h>  // IWYU pragma: export

#define _WLI_META_(...) (__VA_ARGS__, , , , )
#define _WLI_META(Spec) Spec(_WLI_META_, MAC_NONE, MAC_NONE, )
#define _WLI_META_NAME_(_0, ...)     \
	MAC_IF_EMPTY (_0) (WlObject, _0)
#define _WLI_META_NAME(Meta) _WLI_META_NAME_ Meta
#define _WLI_META_INTERFACE_(_0, ...)   \
	MAC_IF_EMPTY (_0) (, _0##Interface)
#define _WLI_META_INTERFACE(Meta) _WLI_META_INTERFACE_ Meta
#define _WLI_META_TYPE_(_0, _1, ...)  \
	MAC_IF_EMPTY (_1) (wl_object, _1)
#define _WLI_META_TYPE(Meta) _WLI_META_TYPE_ Meta
#define _WLI_META_PARENT_(_0, _1, _2, ...) \
	MAC_IF_EMPTY (_2) (WL_OBJECT, _2)
#define _WLI_META_PARENT(Meta) _WLI_META_PARENT_ Meta
#define _WLI_META_MAX_VERSION_(_0, _1, _2, _3, ...) \
	MAC_IF_EMPTY (_3) (0, _3)
#define _WLI_META_MAX_VERSION(Meta) _WLI_META_MAX_VERSION_ Meta
#define _WLI_META_DEPRECATED_(_0, _1, _2, _3, _4, ...) \
	MAC_IF_EMPTY (_4) (false, _4)
#define _WLI_META_DEPRECATED(Meta) _WLI_META_DEPRECATED_ Meta

#define _WLI_NAME(Spec)			 _WLI_META_NAME(_WLI_META(Spec))
#define _WLI_INTERFACE(Spec)	 _WLI_META_INTERFACE(_WLI_META(Spec))
#define _WLI_TYPE(Spec)			 _WLI_META_TYPE(_WLI_META(Spec))
#define _WLI_PARENT(Spec)		 _WLI_META_PARENT(_WLI_META(Spec))
#define _WLI_MAX_VERSION(Spec)	 _WLI_META_MAX_VERSION(_WLI_META(Spec))
#define _WLI_DEPRECATED(Spec)	 _WLI_META_DEPRECATED(_WLI_META(Spec))
#define _WLI_REQUEST_COUNT(Spec) MAC_CAT2(_WLI_NAME(Spec), RequestCount)
#define _WLI_EVENT_COUNT(Spec)	 MAC_CAT2(_WLI_NAME(Spec), EventCount)

#define _WLI_METHODS(Meta, ...)	  __VA_ARGS__
#define _WLI_EXTRACT_CONTEXT(...) __VA_ARGS__
#define _WLI_EXTRACT_CONTEXT_O(Context, ...)     \
	_WLI_EXTRACT_CONTEXT Context, O(__VA_ARGS__)
#define _WLI_EXTRACT_CONTEXT_D(Context, ...)     \
	_WLI_EXTRACT_CONTEXT Context, D(__VA_ARGS__)
#define _WLI_EXTRACT_SINGLE(Head)	 _WLI_EXTRACT_CONTEXT_##Head
#define _WLI_EXTRACT_LIST(Head, ...) _WLI_EXTRACT_CONTEXT_##Head, __VA_ARGS__
#define _WLI_METHOD_VISITOR_DISPATCH_(Meta, Mapper, ...) \
	Mapper(Meta, __VA_ARGS__)
#define _WLI_METHOD_VISITOR_DISPATCH(...)      \
	_WLI_METHOD_VISITOR_DISPATCH_(__VA_ARGS__)
#define _WLI_METHOD_VISITOR(...)             \
	_WLI_METHOD_VISITOR_DISPATCH(            \
		MAC_IF_LIST (__VA_ARGS__)(           \
			_WLI_EXTRACT_LIST(__VA_ARGS__),  \
			_WLI_EXTRACT_SINGLE(__VA_ARGS__) \
		)                                    \
	)
#define _WLI_FOREACH_REQUEST(Spec, Mapper)                                   \
	Spec(MAC_NONE, _WLI_METHOD_VISITOR, MAC_NONE, (_WLI_META(Spec), Mapper))
#define _WLI_FOREACH_EVENT(Spec, Mapper)                                     \
	Spec(MAC_NONE, MAC_NONE, _WLI_METHOD_VISITOR, (_WLI_META(Spec), Mapper))

#define _WLI_NO_REQUESTS(Spec)                          \
	MAC_IS_EMPTY(Spec(MAC_NONE, MAC_COMMA, MAC_NONE, ))
#define _WLI_NO_EVENTS(Spec) MAC_IS_EMPTY(Spec(MAC_NONE, MAC_NONE, MAC_COMMA, ))

#define _WLI_METHOD_HEAD_O(...) (__VA_ARGS__, , , )
#define _WLI_METHOD_HEAD_D(...) (__VA_ARGS__, , , )
#define _WLI_METHOD_HEAD(...) MAC_CAT2(_WLI_METHOD_HEAD_, MAC_HEAD(__VA_ARGS__))

#define _WLI_METHOD_NAME_(_0, ...) _0
#define _WLI_METHOD_NAME(...)                                 \
	MAC_EVAL(_WLI_METHOD_NAME_ _WLI_METHOD_HEAD(__VA_ARGS__))
#define _WLI_METHOD_SINCE_(_0, _1, ...) \
	MAC_IF_EMPTY (_1) (1, _1)
#define _WLI_METHOD_SINCE(...)                                 \
	MAC_EVAL(_WLI_METHOD_SINCE_ _WLI_METHOD_HEAD(__VA_ARGS__))
#define _WLI_METHOD_UNTIL_(_0, _1, _2, ...) \
	MAC_IF_EMPTY (_2) (0, _2)
#define _WLI_METHOD_UNTIL(...)                                 \
	MAC_EVAL(_WLI_METHOD_UNTIL_ _WLI_METHOD_HEAD(__VA_ARGS__))

#define _WLI_METHOD_HEAD_ARG_O(...) O(This, WL_THIS)
#define _WLI_METHOD_HEAD_ARG_D(...) D(This, WL_THIS)
#define _WLI_METHOD_ARGS(...)		_WLI_METHOD_HEAD_ARG_##__VA_ARGS__

#define _WLI_UNPACK_ARG_I(...) I, __VA_ARGS__
#define _WLI_UNPACK_ARG_U(...) U, __VA_ARGS__
#define _WLI_UNPACK_ARG_R(...) R, __VA_ARGS__
#define _WLI_UNPACK_ARG_F(...) F, __VA_ARGS__
#define _WLI_UNPACK_ARG_S(...) S, __VA_ARGS__
#define _WLI_UNPACK_ARG_A(...) A, __VA_ARGS__
#define _WLI_UNPACK_ARG_O(...) O, __VA_ARGS__
#define _WLI_UNPACK_ARG_D(...) D, __VA_ARGS__
#define _WLI_UNPACK_ARG_N(...) N, __VA_ARGS__

#define _WLI_DISPATCH_ARG1(Func, _0, ...)			  Func(_0)
#define _WLI_DISPATCH_ARG2(Func, _0, _1, ...)		  Func(_0, _1)
#define _WLI_DISPATCH_ARG3(Func, _0, _1, _2, ...)	  Func(_0, _1, _2)
#define _WLI_DISPATCH_ARG4(Func, _0, _1, _2, _3, ...) Func(_0, _1, _2, _3)
#define _WLI_DISPATCH_ARG_I(Meta, ...) _WLI_DISPATCH_ARG2(__VA_ARGS__, , )
#define _WLI_DISPATCH_ARG_U(Meta, ...) _WLI_DISPATCH_ARG2(__VA_ARGS__, , )
#define _WLI_DISPATCH_ARG_R(Meta, ...) _WLI_DISPATCH_ARG1(__VA_ARGS__, )
#define _WLI_DISPATCH_ARG_F(Meta, ...) _WLI_DISPATCH_ARG1(__VA_ARGS__, )
#define _WLI_DISPATCH_ARG_S(Meta, ...) _WLI_DISPATCH_ARG2(__VA_ARGS__, , )
#define _WLI_DISPATCH_ARG_A(Meta, ...) _WLI_DISPATCH_ARG1(__VA_ARGS__, )
#define _WLI_DISPATCH_ARG_O(Meta, Func, ...)            \
	MAC_IF_LIST (__VA_ARGS__)                           \
	(_WLI_DISPATCH_ARG4(Func, Meta, __VA_ARGS__, , ),   \
	 _WLI_DISPATCH_ARG4(Func, Meta, , __VA_ARGS__, , ))
#define _WLI_DISPATCH_ARG_D(Meta, Func, ...)            \
	MAC_IF_LIST (__VA_ARGS__)                           \
	(_WLI_DISPATCH_ARG4(Func, Meta, __VA_ARGS__, , ),   \
	 _WLI_DISPATCH_ARG4(Func, Meta, , __VA_ARGS__, , ))
#define _WLI_DISPATCH_ARG_N(Meta, Func, ...)          \
	MAC_IF_LIST (__VA_ARGS__)                         \
	(_WLI_DISPATCH_ARG3(Func, Meta, __VA_ARGS__, ),   \
	 _WLI_DISPATCH_ARG3(Func, Meta, , __VA_ARGS__, ))

#define _WLI_DISPATCH_UNPACKED_ARG_(Meta, Prefix, Kind, ...)  \
	_WLI_DISPATCH_ARG_##Kind(Meta, Prefix##Kind, __VA_ARGS__)
#define _WLI_DISPATCH_UNPACKED_ARG(...) _WLI_DISPATCH_UNPACKED_ARG_(__VA_ARGS__)
#define _WLI_DISPATCH_ARG(Context, Arg)                                \
	_WLI_DISPATCH_UNPACKED_ARG(MAC_ALL Context, _WLI_UNPACK_ARG_##Arg)
#define _WLI_MAP_ARGS(Meta, Prefix, Separator, ...)                    \
	MAC_MAP((Meta, Prefix), _WLI_DISPATCH_ARG, Separator, __VA_ARGS__)

#define _WLI_OBJ_META(Meta, Wli)              \
	MAC_IF_EMPTY (Wli) (Meta, _WLI_META(Wli))
#define _WLI_OBJ_NAME(Meta, Name, Wli)                                   \
	MAC_IF_EMPTY (Name) (_WLI_META_NAME(_WLI_OBJ_META(Meta, Wli)), Name)
#define _WLI_OBJ_TYPE(Meta, Wli) _WLI_META_TYPE(_WLI_OBJ_META(Meta, Wli))
#define _WLI_OBJ_INTERFACE(Meta, Wli)             \
	_WLI_META_INTERFACE(_WLI_OBJ_META(Meta, Wli))

#define _WLI_ARG_NAME_I(Name, ...)			  Name
#define _WLI_ARG_NAME_U(Name, ...)			  Name
#define _WLI_ARG_NAME_R(Name)				  Name
#define _WLI_ARG_NAME_F(Name)				  Name
#define _WLI_ARG_NAME_S(Name, ...)			  Name
#define _WLI_ARG_NAME_A(Name)				  Name
#define _WLI_ARG_NAME_O(Meta, Name, Wli, ...) _WLI_OBJ_NAME(Meta, Name, Wli)
#define _WLI_ARG_NAME_D(Meta, Name, Wli, ...) _WLI_OBJ_NAME(Meta, Name, Wli)
#define _WLI_ARG_NAME_N(Meta, Name, Wli)	  _WLI_OBJ_NAME(Meta, Name, Wli)

#define _WLI_ARG_TYPE_I(_0, Enum)      \
	MAC_IF_EMPTY (Enum) (wl_int, Enum)
#define _WLI_ARG_TYPE_U(_0, Enum)       \
	MAC_IF_EMPTY (Enum) (wl_uint, Enum)
#define _WLI_ARG_TYPE_R(...)				wl_fixed
#define _WLI_ARG_TYPE_F(...)				wl_file
#define _WLI_ARG_TYPE_S(...)				wl_string
#define _WLI_ARG_TYPE_A(...)				wl_array
#define _WLI_ARG_TYPE_O(Meta, _1, Wli, ...) _WLI_OBJ_TYPE(Meta, Wli) *
#define _WLI_ARG_TYPE_D(Meta, _1, Wli, ...) _WLI_OBJ_TYPE(Meta, Wli) *
#define _WLI_ARG_TYPE_N(Meta, _1, Wli)		_WLI_OBJ_TYPE(Meta, Wli) *

#define _WLI_SINGLE_CTOR_REQUEST_PARAM_I(...)                   \
	, _WLI_ARG_TYPE_I(__VA_ARGS__) _WLI_ARG_NAME_I(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_U(...)                   \
	, _WLI_ARG_TYPE_U(__VA_ARGS__) _WLI_ARG_NAME_U(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_R(...)                   \
	, _WLI_ARG_TYPE_R(__VA_ARGS__) _WLI_ARG_NAME_R(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_F(...)                   \
	, _WLI_ARG_TYPE_F(__VA_ARGS__) _WLI_ARG_NAME_F(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_S(...)                   \
	, _WLI_ARG_TYPE_S(__VA_ARGS__) _WLI_ARG_NAME_S(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_A(...)                   \
	, _WLI_ARG_TYPE_A(__VA_ARGS__) _WLI_ARG_NAME_A(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_O(...)                         \
	, const _WLI_ARG_TYPE_O(__VA_ARGS__) _WLI_ARG_NAME_O(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_D(...)                   \
	, _WLI_ARG_TYPE_D(__VA_ARGS__) _WLI_ARG_NAME_D(__VA_ARGS__)
#define _WLI_SINGLE_CTOR_REQUEST_PARAM_N(Meta, Name, Wli)          \
	MAC_WHEN(MAC_IS_EMPTY(_WLI_OBJ_INTERFACE(Meta, Wli)))          \
	(, const wl_interface *Name##Interface, wl_uint Name##Version)

#define _WLI_MULTI_CTOR_REQUEST_PARAM_I(...)                    \
	, _WLI_ARG_TYPE_I(__VA_ARGS__) _WLI_ARG_NAME_I(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_U(...)                    \
	, _WLI_ARG_TYPE_U(__VA_ARGS__) _WLI_ARG_NAME_U(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_R(...)                    \
	, _WLI_ARG_TYPE_R(__VA_ARGS__) _WLI_ARG_NAME_R(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_F(...)                    \
	, _WLI_ARG_TYPE_F(__VA_ARGS__) _WLI_ARG_NAME_F(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_S(...)                    \
	, _WLI_ARG_TYPE_S(__VA_ARGS__) _WLI_ARG_NAME_S(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_A(...)                    \
	, _WLI_ARG_TYPE_A(__VA_ARGS__) _WLI_ARG_NAME_A(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_O(...)                          \
	, const _WLI_ARG_TYPE_O(__VA_ARGS__) _WLI_ARG_NAME_O(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_D(...)                    \
	, _WLI_ARG_TYPE_D(__VA_ARGS__) _WLI_ARG_NAME_D(__VA_ARGS__)
#define _WLI_MULTI_CTOR_REQUEST_PARAM_N(Meta, Name, Wli)                    \
	MAC_WHEN(MAC_IS_EMPTY(_WLI_OBJ_INTERFACE(Meta, Wli)))                   \
	(, const wl_interface *Name##Interface, wl_uint Name##Version),         \
		_WLI_ARG_TYPE_N(Meta, Name, Wli) * _WLI_ARG_NAME_N(Meta, Name, Wli)

#define _WLI_EVENT_PARAM_I(...)                               \
	_WLI_ARG_TYPE_I(__VA_ARGS__) _WLI_ARG_NAME_I(__VA_ARGS__)
#define _WLI_EVENT_PARAM_U(...)                               \
	_WLI_ARG_TYPE_U(__VA_ARGS__) _WLI_ARG_NAME_U(__VA_ARGS__)
#define _WLI_EVENT_PARAM_R(...)                               \
	_WLI_ARG_TYPE_R(__VA_ARGS__) _WLI_ARG_NAME_R(__VA_ARGS__)
#define _WLI_EVENT_PARAM_F(...)                               \
	_WLI_ARG_TYPE_F(__VA_ARGS__) _WLI_ARG_NAME_F(__VA_ARGS__)
#define _WLI_EVENT_PARAM_S(...)                               \
	_WLI_ARG_TYPE_S(__VA_ARGS__) _WLI_ARG_NAME_S(__VA_ARGS__)
#define _WLI_EVENT_PARAM_A(...)                               \
	_WLI_ARG_TYPE_A(__VA_ARGS__) _WLI_ARG_NAME_A(__VA_ARGS__)
#define _WLI_EVENT_PARAM_O(...)                               \
	_WLI_ARG_TYPE_O(__VA_ARGS__) _WLI_ARG_NAME_O(__VA_ARGS__)
#define _WLI_EVENT_PARAM_D(...)                               \
	_WLI_ARG_TYPE_D(__VA_ARGS__) _WLI_ARG_NAME_D(__VA_ARGS__)
#define _WLI_EVENT_PARAM_N(...)                               \
	_WLI_ARG_TYPE_N(__VA_ARGS__) _WLI_ARG_NAME_N(__VA_ARGS__)

#define _WLI_REQUEST_NAME(Meta, ...)             \
	MAC_CAT2(                                    \
		MAC_CAT2(_WLI_META_NAME(Meta), Request), \
		_WLI_METHOD_NAME(__VA_ARGS__)            \
	)
#define _WLI_EVENT_NAME(Meta, ...)             \
	MAC_CAT2(                                  \
		MAC_CAT2(_WLI_META_NAME(Meta), Event), \
		_WLI_METHOD_NAME(__VA_ARGS__)          \
	)

#define _WLI_REQUEST_OPCODE(Meta, ...)                     \
	MAC_CAT2(_WLI_REQUEST_NAME(Meta, __VA_ARGS__), Opcode)
#define _WLI_EVENT_OPCODE(Meta, ...)                     \
	MAC_CAT2(_WLI_EVENT_NAME(Meta, __VA_ARGS__), Opcode)

#define _WLI_DEFINE_REQUEST_OPCODE(Meta, ...) \
	_WLI_REQUEST_OPCODE(Meta, __VA_ARGS__),
#define _WLI_DEFINE_EVENT_OPCODE(Meta, ...) \
	_WLI_EVENT_OPCODE(Meta, __VA_ARGS__),

#define _WLI_ARG_FORMAT_I(...)					"i"
#define _WLI_ARG_FORMAT_U(...)					"u"
#define _WLI_ARG_FORMAT_R(...)					"r"
#define _WLI_ARG_FORMAT_F(...)					"f"
#define _WLI_ARG_FORMAT_S(_0, Nullable)			"s" MAC_WHEN(Nullable)("?")
#define _WLI_ARG_FORMAT_A(...)					"a"
#define _WLI_ARG_FORMAT_O(_0, _1, _2, Nullable) "o" MAC_WHEN(Nullable)("?")
#define _WLI_ARG_FORMAT_D(_0, _1, _2, Nullable) "d" MAC_WHEN(Nullable)("?")
#define _WLI_ARG_FORMAT_N(...)					"n"

#define _WLI_FILTER_CTOR_I(...)
#define _WLI_FILTER_CTOR_U(...)
#define _WLI_FILTER_CTOR_R(...)
#define _WLI_FILTER_CTOR_F(...)
#define _WLI_FILTER_CTOR_S(...)
#define _WLI_FILTER_CTOR_A(...)
#define _WLI_FILTER_CTOR_O(...)
#define _WLI_FILTER_CTOR_D(...)
#define _WLI_FILTER_CTOR_N(Meta, ...) , N(__VA_ARGS__)

#define _WLI_METHOD_CTORS_(...)                                    \
	MAC_UNLESS (MAC_IS_EMPTY(__VA_ARGS__)) (MAC_REST(__VA_ARGS__))
#define _WLI_METHOD_CTORS(Meta, ...)  \
	_WLI_METHOD_CTORS_(_WLI_MAP_ARGS( \
		Meta,                         \
		_WLI_FILTER_CTOR_,            \
		MAC_NONE,                     \
		_WLI_METHOD_ARGS(__VA_ARGS__) \
	))

#define _WLI_N_CONSTRUCTOR(WliInterface)                 \
	MAC_IF_EMPTY (WliInterface) (nullptr, &WliInterface)

#define _WLI_ARG_CONSTRUCTOR_I(...)
#define _WLI_ARG_CONSTRUCTOR_U(...)
#define _WLI_ARG_CONSTRUCTOR_R(...)
#define _WLI_ARG_CONSTRUCTOR_F(...)
#define _WLI_ARG_CONSTRUCTOR_S(...)
#define _WLI_ARG_CONSTRUCTOR_A(...)
#define _WLI_ARG_CONSTRUCTOR_O(...)
#define _WLI_ARG_CONSTRUCTOR_D(...)
#define _WLI_ARG_CONSTRUCTOR_N(Meta, Name, Wli)        \
	_WLI_N_CONSTRUCTOR(_WLI_OBJ_INTERFACE(Meta, Wli)),

#define _WLI_METHOD_CTOR_LITERALS(Meta, ...)                 \
	MAC_IF_EMPTY (__VA_ARGS__)                               \
	(nullptr, ((const wl_interface * const[]){__VA_ARGS__}))

#define _WLI_METHOD_LITERAL(Meta, ...)                    \
	(const wl_interface_method){                          \
		CStringL(MAC_STR(_WLI_METHOD_NAME(__VA_ARGS__))), \
		CStringL(_WLI_MAP_ARGS(                           \
			Meta,                                         \
			_WLI_ARG_FORMAT_,                             \
			MAC_NONE,                                     \
			_WLI_METHOD_ARGS(__VA_ARGS__)                 \
		)),                                               \
		_WLI_METHOD_SINCE(__VA_ARGS__),                   \
		_WLI_METHOD_UNTIL(__VA_ARGS__),                   \
		_WLI_METHOD_CTOR_LITERALS(_WLI_MAP_ARGS(          \
			Meta,                                         \
			_WLI_ARG_CONSTRUCTOR_,                        \
			MAC_NONE,                                     \
			_WLI_METHOD_ARGS(__VA_ARGS__)                 \
		))                                                \
	},

#define _WLI_BUILTIN(Spec, Suffix) MAC_CAT2(_WLI_NAME(Spec), Suffix)

#define _WLI_VTABLE_ENTRY(Name) (void (*)(void)) & Name

#define _WLI_REQUEST_VTABLE_ENTRY(Meta, ...)                 \
	_WLI_VTABLE_ENTRY(_WLI_REQUEST_NAME(Meta, __VA_ARGS__)),

#define _WLI_ANON_N_REQUEST_ARGS_(Name) Name##Interface, Name##Version,
#define _WLI_ANON_N_REQUEST_ARGS(Meta, Name, Wli) \
	MAC_IF_EMPTY (_WLI_OBJ_INTERFACE(Meta, Wli))  \
	(_WLI_ANON_N_REQUEST_ARGS_(Name), )

#define _WLI_REQUEST_ARG_I(...) _WLI_ARG_NAME_I(__VA_ARGS__)
#define _WLI_REQUEST_ARG_U(...) _WLI_ARG_NAME_U(__VA_ARGS__)
#define _WLI_REQUEST_ARG_R(...) _WLI_ARG_NAME_R(__VA_ARGS__)
#define _WLI_REQUEST_ARG_F(...) _WLI_ARG_NAME_F(__VA_ARGS__)
#define _WLI_REQUEST_ARG_S(...) _WLI_ARG_NAME_S(__VA_ARGS__)
#define _WLI_REQUEST_ARG_A(...) _WLI_ARG_NAME_A(__VA_ARGS__)
#define _WLI_REQUEST_ARG_O(...) _WLI_ARG_NAME_O(__VA_ARGS__)
#define _WLI_REQUEST_ARG_D(...) _WLI_ARG_NAME_D(__VA_ARGS__)
#define _WLI_REQUEST_ARG_N(...)           \
	_WLI_ANON_N_REQUEST_ARGS(__VA_ARGS__) \
	_WLI_ARG_NAME_N(__VA_ARGS__)

#define _WLI_DECLARE_SINGLE_CTOR_STRUCT_REQUEST(Meta, Ctor, ...)                         \
	_WLI_DISPATCH_ARG((Meta, _WLI_ARG_TYPE_), Ctor) (* const                             \
														 _WLI_METHOD_NAME(__VA_ARGS__))( \
		MAC_REST(_WLI_MAP_ARGS(                                                          \
			Meta,                                                                        \
			_WLI_SINGLE_CTOR_REQUEST_PARAM_,                                             \
			MAC_NONE,                                                                    \
			_WLI_METHOD_ARGS(__VA_ARGS__)                                                \
		))                                                                               \
	);
#define _WLI_DECLARE_MULTI_CTOR_STRUCT_REQUEST(Meta, ...)                \
	void (* const _WLI_METHOD_NAME(__VA_ARGS__))(MAC_REST(_WLI_MAP_ARGS( \
		Meta,                                                            \
		_WLI_MULTI_CTOR_REQUEST_PARAM_,                                  \
		MAC_NONE,                                                        \
		_WLI_METHOD_ARGS(__VA_ARGS__)                                    \
	)));

#define _WLI_DECLARE_STRUCT_REQUEST_(Meta, Ctors, ...)                  \
	MAC_IF_SINGLE(Ctors)                                                \
	(_WLI_DECLARE_SINGLE_CTOR_STRUCT_REQUEST(Meta, Ctors, __VA_ARGS__), \
	 _WLI_DECLARE_MULTI_CTOR_STRUCT_REQUEST(Meta, __VA_ARGS__))
#define _WLI_DECLARE_STRUCT_REQUEST(Meta, ...) \
	_WLI_DECLARE_STRUCT_REQUEST_(              \
		Meta,                                  \
		_WLI_METHOD_CTORS(Meta, __VA_ARGS__),  \
		__VA_ARGS__                            \
	)

#define _WLI_DECLARE_STRUCT_EVENT(Meta, ...)                     \
	void (* atomic _WLI_METHOD_NAME(__VA_ARGS__))(_WLI_MAP_ARGS( \
		Meta,                                                    \
		_WLI_EVENT_PARAM_,                                       \
		MAC_COMMA,                                               \
		_WLI_METHOD_ARGS(__VA_ARGS__)                            \
	));

#define _WLI_SINGLE_CTOR_REQUEST_HEADER(Meta, Ctor, ...)         \
	_WLI_DISPATCH_ARG((Meta, _WLI_ARG_TYPE_), Ctor)              \
	_WLI_REQUEST_NAME(Meta, __VA_ARGS__)(MAC_REST(_WLI_MAP_ARGS( \
		Meta,                                                    \
		_WLI_SINGLE_CTOR_REQUEST_PARAM_,                         \
		MAC_NONE,                                                \
		_WLI_METHOD_ARGS(__VA_ARGS__)                            \
	)))

#define _WLI_MULTI_CTOR_REQUEST_HEADER(Meta, ...)                     \
	void _WLI_REQUEST_NAME(Meta, __VA_ARGS__)(MAC_REST(_WLI_MAP_ARGS( \
		Meta,                                                         \
		_WLI_MULTI_CTOR_REQUEST_PARAM_,                               \
		MAC_NONE,                                                     \
		_WLI_METHOD_ARGS(__VA_ARGS__)                                 \
	)))

#define _WLI_DECLARE_REQUEST_(Meta, Ctors, ...)                 \
	MAC_IF_SINGLE(Ctors)                                        \
	(_WLI_SINGLE_CTOR_REQUEST_HEADER(Meta, Ctors, __VA_ARGS__); \
	 , _WLI_MULTI_CTOR_REQUEST_HEADER(Meta, __VA_ARGS__);)
#define _WLI_DECLARE_REQUEST(Meta, ...)       \
	_WLI_DECLARE_REQUEST_(                    \
		Meta,                                 \
		_WLI_METHOD_CTORS(Meta, __VA_ARGS__), \
		__VA_ARGS__                           \
	)

#define _WLI_HANDLE_REQUEST_O(Meta, ...)                                    \
	HandleRequest(WlObjectToObject((const wl_object *) This), MAC_ALL Meta)
#define _WLI_HANDLE_REQUEST_D(Meta, ...)                                 \
	HandleDestroy(WlObjectToObjectMut((wl_object *) This), MAC_ALL Meta)
#define _WLI_HANDLE_REQUEST(Meta, Head, ...)      \
	_WLI_DISPATCH_ARG(                            \
		((_WLI_REQUEST_OPCODE(Meta, __VA_ARGS__)  \
			  MAC_WHEN(MAC_IS_LIST(__VA_ARGS__))( \
				  ,                               \
				  _WLI_MAP_ARGS(                  \
					  Meta,                       \
					  _WLI_REQUEST_ARG_,          \
					  MAC_COMMA,                  \
					  MAC_REST(__VA_ARGS__)       \
				  )                               \
			  )),                                 \
		 _WLI_HANDLE_REQUEST_),                   \
		Head                                      \
	)

#define _WLI_DEFINE_SINGLE_CTOR_REQUEST_(                              \
	Meta,                                                              \
	Ctor,                                                              \
	CtorType,                                                          \
	CtorName,                                                          \
	OutName,                                                           \
	...                                                                \
)                                                                      \
	_WLI_SINGLE_CTOR_REQUEST_HEADER(Meta, Ctor, __VA_ARGS__)           \
	{                                                                  \
		CtorType  OutName;                                             \
		CtorType *CtorName = &OutName;                                 \
		_WLI_HANDLE_REQUEST(Meta, MAC_HEAD(__VA_ARGS__), __VA_ARGS__); \
		return OutName;                                                \
	}
#define _WLI_DEFINE_SINGLE_CTOR_REQUEST(Meta, Ctor, ...)                \
	_WLI_DEFINE_SINGLE_CTOR_REQUEST_(                                   \
		Meta,                                                           \
		Ctor,                                                           \
		_WLI_DISPATCH_ARG((Meta, _WLI_ARG_TYPE_), Ctor),                \
		_WLI_DISPATCH_ARG((Meta, _WLI_ARG_NAME_), Ctor),                \
		MAC_CAT2(_WLI_DISPATCH_ARG((Meta, _WLI_ARG_NAME_), Ctor), Out), \
		__VA_ARGS__                                                     \
	)
#define _WLI_DEFINE_MULTI_CTOR_REQUEST(Meta, ...)                      \
	_WLI_MULTI_CTOR_REQUEST_HEADER(Meta, __VA_ARGS__)                  \
	{ _WLI_HANDLE_REQUEST(Meta, MAC_HEAD(__VA_ARGS__), __VA_ARGS__); }

#define _WLI_DEFINE_REQUEST_(Meta, Ctors, ...)                  \
	MAC_IF_SINGLE(Ctors)                                        \
	(_WLI_DEFINE_SINGLE_CTOR_REQUEST(Meta, Ctors, __VA_ARGS__), \
	 _WLI_DEFINE_MULTI_CTOR_REQUEST(Meta, __VA_ARGS__))
#define _WLI_DEFINE_REQUEST(Meta, ...)        \
	_WLI_DEFINE_REQUEST_(                     \
		Meta,                                 \
		_WLI_METHOD_CTORS(Meta, __VA_ARGS__), \
		__VA_ARGS__                           \
	)

// External Interface

#define WL_THIS
#define WL_OBJECT(T, Q, E, C) T()

#define WL_PARENT(Spec) _WLI_PARENT(Spec)

#define WLI_DECLARE_HEADER(Spec)                                     \
	typedef struct _WLI_TYPE(Spec) _WLI_TYPE(Spec);                  \
	exported extern const wl_interface * const _WLI_INTERFACE(Spec);

#define WLI_DEFINE_HEADER(Spec)                                              \
	struct _WLI_TYPE(Spec) {                                                 \
		const wl_uint				  Id;                                    \
		const wl_uint				  Version;                               \
		const wl_interface * const	  Interface;                             \
		wl_display * const			  Display;                               \
		wl_event_queue * const atomic EventQueue;                            \
		void * atomic				  UserData;                              \
		_WLI_TYPE(Spec)                                                      \
		*(* const CreateShim)(_WLI_TYPE(Spec) * This);                       \
		void (* const LinkEventQueue)(                                       \
			_WLI_TYPE(Spec) * This,                                          \
			wl_event_queue *EventQueue                                       \
		);                                                                   \
		void (* const DestroyClient)(_WLI_TYPE(Spec) * This);                \
		const MAC_IF (_WLI_NO_REQUESTS(Spec))(                               \
			void,                                                            \
			struct {_WLI_FOREACH_REQUEST(Spec, _WLI_DECLARE_STRUCT_REQUEST)} \
		) * const Requests;                                                  \
		MAC_IF (_WLI_NO_EVENTS(Spec))                                        \
			(const void,                                                     \
			 struct {                                                        \
				 _WLI_FOREACH_EVENT(Spec, _WLI_DECLARE_STRUCT_EVENT)         \
			 }) * const Events;                                              \
	};

#define WLI_DEFINE_SOURCE(Spec)                                               \
	enum : u16 {                                                              \
		_WLI_FOREACH_REQUEST(Spec, _WLI_DEFINE_REQUEST_OPCODE)                \
			_WLI_REQUEST_COUNT(Spec),                                         \
	};                                                                        \
	enum : u16 {                                                              \
		_WLI_FOREACH_EVENT(Spec, _WLI_DEFINE_EVENT_OPCODE)                    \
			_WLI_EVENT_COUNT(Spec),                                           \
	};                                                                        \
	_WLI_TYPE(Spec)                                                           \
	*_WLI_BUILTIN(Spec, CreateShim)(_WLI_TYPE(Spec) * This)                   \
	{                                                                         \
		if (!This) return nullptr;                                            \
		object *Shim =                                                        \
			CreateShimObject(WlObjectToObjectMut((wl_object *) This));        \
		return (_WLI_TYPE(Spec) *) &Shim->Wl;                                 \
	}                                                                         \
	void _WLI_BUILTIN(Spec, LinkEventQueue)(                                  \
		_WLI_TYPE(Spec) * This,                                               \
		wl_event_queue * EventQueue                                           \
	)                                                                         \
	{                                                                         \
		if (!This) return;                                                    \
		LinkEventQueue(WlObjectToObjectMut((wl_object *) This), EventQueue);  \
	}                                                                         \
	void _WLI_BUILTIN(Spec, DestroyClient)(_WLI_TYPE(Spec) * This)            \
	{                                                                         \
		if (!This) return;                                                    \
		DestroyObject(WlObjectToObjectMut((wl_object *) This));               \
	}                                                                         \
	_WLI_FOREACH_REQUEST(Spec, _WLI_DEFINE_REQUEST);                          \
	const wl_interface * const _WLI_INTERFACE(Spec) = &(const wl_interface)   \
	{                                                                         \
		CStringL(MAC_STR(_WLI_TYPE(Spec))), _WLI_MAX_VERSION(Spec),           \
			_WLI_DEPRECATED(Spec), _WLI_REQUEST_COUNT(Spec),                  \
			_WLI_EVENT_COUNT(Spec),                                           \
			MAC_IF (_WLI_NO_REQUESTS(Spec))(                                  \
				nullptr,                                                      \
				((const wl_interface_method[]){                               \
					_WLI_FOREACH_REQUEST(Spec, _WLI_METHOD_LITERAL)           \
				})                                                            \
			),                                                                \
			MAC_IF (_WLI_NO_EVENTS(Spec))(                                    \
				nullptr,                                                      \
				(const wl_interface_method[]){                                \
					_WLI_FOREACH_EVENT(Spec, _WLI_METHOD_LITERAL)             \
				}                                                             \
			),                                                                \
		{                                                                     \
			_WLI_VTABLE_ENTRY(_WLI_BUILTIN(Spec, CreateShim)),                \
				_WLI_VTABLE_ENTRY(_WLI_BUILTIN(Spec, LinkEventQueue)),        \
				_WLI_VTABLE_ENTRY(_WLI_BUILTIN(Spec, DestroyClient)),         \
				MAC_IF (_WLI_NO_REQUESTS(Spec))(                              \
					nullptr,                                                  \
					(void (* const[])(void)){                                 \
						_WLI_FOREACH_REQUEST(Spec, _WLI_REQUEST_VTABLE_ENTRY) \
					}                                                         \
				)                                                             \
		}                                                                     \
	}                                                                         \
	MAC_SEMI()
