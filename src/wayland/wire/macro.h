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
#include <wayland/wire.h>  // IWYU pragma: export

#define _WL_META_(...) (__VA_ARGS__, , , , )
#define _WL_META(Spec) Spec(_WL_META_, MAC_NONE, MAC_NONE, MAC_NONE, )
#define _WL_META_NAME_(_0, ...)      \
	MAC_IF_EMPTY (_0) (WlObject, _0)
#define _WL_META_NAME(Meta) _WL_META_NAME_ Meta
#define _WL_META_INTERFACE_(_0, ...)    \
	MAC_IF_EMPTY (_0) (, _0##Interface)
#define _WL_META_INTERFACE(Meta)		_WL_META_INTERFACE_ Meta
#define _WL_META_HAS_TYPE_(_0, _1, ...) MAC_IS_SINGLE(_1)
#define _WL_META_HAS_TYPE(Meta)			_WL_META_HAS_TYPE_ Meta
#define _WL_META_TYPE_(_0, _1, ...)   \
	MAC_IF_EMPTY (_1) (wl_object, _1)
#define _WL_META_TYPE(Meta) _WL_META_TYPE_ Meta
#define _WL_META_PARENT_(_0, _1, _2, ...) \
	MAC_IF_EMPTY (_2) (WL_OBJECT, _2)
#define _WL_META_PARENT(Meta) _WL_META_PARENT_ Meta
#define _WL_META_MAX_VERSION_(_0, _1, _2, _3, ...) \
	MAC_IF_EMPTY (_3) (0, _3)
#define _WL_META_MAX_VERSION(Meta)					  _WL_META_MAX_VERSION_ Meta
#define _WL_META_DEPRECATED_(_0, _1, _2, _3, _4, ...) _4
#define _WL_META_DEPRECATED(Meta)					  _WL_META_DEPRECATED_ Meta

#define _WL_NAME(Spec)			_WL_META_NAME(_WL_META(Spec))
#define _WL_INTERFACE(Spec)		_WL_META_INTERFACE(_WL_META(Spec))
#define _WL_TYPE(Spec)			_WL_META_TYPE(_WL_META(Spec))
#define _WL_PARENT(Spec)		_WL_META_PARENT(_WL_META(Spec))
#define _WL_MAX_VERSION(Spec)	_WL_META_MAX_VERSION(_WL_META(Spec))
#define _WL_DEPRECATED(Spec)	_WL_META_DEPRECATED(_WL_META(Spec))
#define _WL_REQUEST_COUNT(Spec) MAC_CAT2(_WL_NAME(Spec), RequestCount)
#define _WL_EVENT_COUNT(Spec)	MAC_CAT2(_WL_NAME(Spec), EventCount)

#define _WL_METHODS(Meta, ...)	 __VA_ARGS__
#define _WL_EXTRACT_CONTEXT(...) __VA_ARGS__
#define _WL_EXTRACT_CONTEXT_O(Context, ...)     \
	_WL_EXTRACT_CONTEXT Context, O(__VA_ARGS__)
#define _WL_EXTRACT_CONTEXT_D(Context, ...)     \
	_WL_EXTRACT_CONTEXT Context, D(__VA_ARGS__)
#define _WL_EXTRACT_SINGLE(Head)	_WL_EXTRACT_CONTEXT_##Head
#define _WL_EXTRACT_LIST(Head, ...) _WL_EXTRACT_CONTEXT_##Head, __VA_ARGS__
#define _WL_METHOD_VISITOR_DISPATCH_(Meta, Mapper, ...) \
	Mapper(Meta, __VA_ARGS__)
#define _WL_METHOD_VISITOR_DISPATCH(...)      \
	_WL_METHOD_VISITOR_DISPATCH_(__VA_ARGS__)
#define _WL_METHOD_VISITOR(...)             \
	_WL_METHOD_VISITOR_DISPATCH(            \
		MAC_IF_LIST (__VA_ARGS__)(          \
			_WL_EXTRACT_LIST(__VA_ARGS__),  \
			_WL_EXTRACT_SINGLE(__VA_ARGS__) \
		)                                   \
	)
#define _WL_FOREACH_BUILTIN(Spec, Mapper)                       \
	Spec(                                                       \
		MAC_NONE,                                               \
		_WL_METHOD_VISITOR,                                     \
		MAC_NONE,                                               \
		MAC_NONE,                                               \
		(_WL_META(Spec), Mapper)                                \
	) WL_BUILTINS(_WL_METHOD_VISITOR, (_WL_META(Spec), Mapper))
#define _WL_FOREACH_REQUEST(Spec, Mapper) \
	Spec(                                 \
		MAC_NONE,                         \
		MAC_NONE,                         \
		_WL_METHOD_VISITOR,               \
		MAC_NONE,                         \
		(_WL_META(Spec), Mapper)          \
	)
#define _WL_FOREACH_EVENT(Spec, Mapper) \
	Spec(                               \
		MAC_NONE,                       \
		MAC_NONE,                       \
		MAC_NONE,                       \
		_WL_METHOD_VISITOR,             \
		(_WL_META(Spec), Mapper)        \
	)

#define _WL_NO_REQUESTS(Spec)                                     \
	MAC_IS_EMPTY(Spec(MAC_NONE, MAC_NONE, MAC_COMMA, MAC_NONE, ))
#define _WL_NO_EVENTS(Spec)                                       \
	MAC_IS_EMPTY(Spec(MAC_NONE, MAC_NONE, MAC_NONE, MAC_COMMA, ))

#define _WL_METHOD_HEAD_O(...) (__VA_ARGS__, , , )
#define _WL_METHOD_HEAD_D(...) (__VA_ARGS__, , , )
#define _WL_METHOD_HEAD(...)   MAC_CAT2(_WL_METHOD_HEAD_, MAC_HEAD(__VA_ARGS__))

#define _WL_METHOD_NAME_(_0, ...) _0
#define _WL_METHOD_NAME(...)                                \
	MAC_EVAL(_WL_METHOD_NAME_ _WL_METHOD_HEAD(__VA_ARGS__))
#define _WL_METHOD_SINCE_(_0, _1, ...) \
	MAC_IF_EMPTY (_1) (1, _1)
#define _WL_METHOD_SINCE(...)                                \
	MAC_EVAL(_WL_METHOD_SINCE_ _WL_METHOD_HEAD(__VA_ARGS__))
#define _WL_METHOD_BUILTIN_RETURN_(_0, _1, ...) \
	MAC_IF_EMPTY (_1) (void, _1)
#define _WL_METHOD_BUILTIN_RETURN(...)                                \
	MAC_EVAL(_WL_METHOD_BUILTIN_RETURN_ _WL_METHOD_HEAD(__VA_ARGS__))
#define _WL_METHOD_UNTIL_(_0, _1, _2, ...) \
	MAC_IF_EMPTY (_2) (0, _2)
#define _WL_METHOD_UNTIL(...)                                \
	MAC_EVAL(_WL_METHOD_UNTIL_ _WL_METHOD_HEAD(__VA_ARGS__))

#define _WL_METHOD_HEAD_ARG_O(...) O(This, WL_THIS)
#define _WL_METHOD_HEAD_ARG_D(...) D(This, WL_THIS)
#define _WL_METHOD_ARGS(...)	   _WL_METHOD_HEAD_ARG_##__VA_ARGS__

#define _WL_UNPACK_ARG_I(...) I, __VA_ARGS__
#define _WL_UNPACK_ARG_U(...) U, __VA_ARGS__
#define _WL_UNPACK_ARG_R(...) R, __VA_ARGS__
#define _WL_UNPACK_ARG_F(...) F, __VA_ARGS__
#define _WL_UNPACK_ARG_S(...) S, __VA_ARGS__
#define _WL_UNPACK_ARG_A(...) A, __VA_ARGS__
#define _WL_UNPACK_ARG_O(...) O, __VA_ARGS__
#define _WL_UNPACK_ARG_D(...) D, __VA_ARGS__
#define _WL_UNPACK_ARG_N(...) N, __VA_ARGS__

#define _WL_DISPATCH_ARG1(Func, _0, ...)			 Func(_0)
#define _WL_DISPATCH_ARG2(Func, _0, _1, ...)		 Func(_0, _1)
#define _WL_DISPATCH_ARG3(Func, _0, _1, _2, ...)	 Func(_0, _1, _2)
#define _WL_DISPATCH_ARG4(Func, _0, _1, _2, _3, ...) Func(_0, _1, _2, _3)
#define _WL_DISPATCH_ARG_I(Meta, ...) _WL_DISPATCH_ARG2(__VA_ARGS__, , )
#define _WL_DISPATCH_ARG_U(Meta, ...) _WL_DISPATCH_ARG2(__VA_ARGS__, , )
#define _WL_DISPATCH_ARG_R(Meta, ...) _WL_DISPATCH_ARG1(__VA_ARGS__, )
#define _WL_DISPATCH_ARG_F(Meta, ...) _WL_DISPATCH_ARG1(__VA_ARGS__, )
#define _WL_DISPATCH_ARG_S(Meta, ...) _WL_DISPATCH_ARG2(__VA_ARGS__, , )
#define _WL_DISPATCH_ARG_A(Meta, ...) _WL_DISPATCH_ARG1(__VA_ARGS__, )
#define _WL_DISPATCH_ARG_O(Meta, Func, ...)            \
	MAC_IF_LIST (__VA_ARGS__)                          \
	(_WL_DISPATCH_ARG4(Func, Meta, __VA_ARGS__, , ),   \
	 _WL_DISPATCH_ARG4(Func, Meta, , __VA_ARGS__, , ))
#define _WL_DISPATCH_ARG_D(Meta, Func, ...)            \
	MAC_IF_LIST (__VA_ARGS__)                          \
	(_WL_DISPATCH_ARG4(Func, Meta, __VA_ARGS__, , ),   \
	 _WL_DISPATCH_ARG4(Func, Meta, , __VA_ARGS__, , ))
#define _WL_DISPATCH_ARG_N(Meta, Func, ...)          \
	MAC_IF_LIST (__VA_ARGS__)                        \
	(_WL_DISPATCH_ARG3(Func, Meta, __VA_ARGS__, ),   \
	 _WL_DISPATCH_ARG3(Func, Meta, , __VA_ARGS__, ))

#define _WL_DISPATCH_UNPACKED_ARG_(Meta, Prefix, Kind, ...)  \
	_WL_DISPATCH_ARG_##Kind(Meta, Prefix##Kind, __VA_ARGS__)
#define _WL_DISPATCH_UNPACKED_ARG(...) _WL_DISPATCH_UNPACKED_ARG_(__VA_ARGS__)
#define _WL_DISPATCH_ARG(Context, Arg)                               \
	_WL_DISPATCH_UNPACKED_ARG(MAC_ALL Context, _WL_UNPACK_ARG_##Arg)
#define _WL_MAP_ARGS(Meta, Prefix, Separator, ...)                    \
	MAC_MAP((Meta, Prefix), _WL_DISPATCH_ARG, Separator, __VA_ARGS__)

#define _WL_OBJ_META(Meta, Wli)              \
	MAC_IF_EMPTY (Wli) (Meta, _WL_META(Wli))
#define _WL_OBJ_NAME(Meta, Name, Wli)                                  \
	MAC_IF_EMPTY (Name) (_WL_META_NAME(_WL_OBJ_META(Meta, Wli)), Name)
#define _WL_OBJ_TYPE(Meta, Wli)		 _WL_META_TYPE(_WL_OBJ_META(Meta, Wli))
#define _WL_OBJ_INTERFACE(Meta, Wli) _WL_META_INTERFACE(_WL_OBJ_META(Meta, Wli))

#define _WL_ARG_NAME_I(Name, ...)			 Name
#define _WL_ARG_NAME_U(Name, ...)			 Name
#define _WL_ARG_NAME_R(Name)				 Name
#define _WL_ARG_NAME_F(Name)				 Name
#define _WL_ARG_NAME_S(Name, ...)			 Name
#define _WL_ARG_NAME_A(Name)				 Name
#define _WL_ARG_NAME_O(Meta, Name, Wli, ...) _WL_OBJ_NAME(Meta, Name, Wli)
#define _WL_ARG_NAME_D(Meta, Name, Wli, ...) _WL_OBJ_NAME(Meta, Name, Wli)
#define _WL_ARG_NAME_N(Meta, Name, Wli)		 _WL_OBJ_NAME(Meta, Name, Wli)

#define _WL_ARG_TYPE_I(_0, Enum)       \
	MAC_IF_EMPTY (Enum) (wl_int, Enum)
#define _WL_ARG_TYPE_U(_0, Enum)        \
	MAC_IF_EMPTY (Enum) (wl_uint, Enum)
#define _WL_ARG_TYPE_R(...)				   wl_fixed
#define _WL_ARG_TYPE_F(...)				   wl_file
#define _WL_ARG_TYPE_S(...)				   wl_string
#define _WL_ARG_TYPE_A(...)				   wl_array
#define _WL_ARG_TYPE_O(Meta, _1, Wli, ...) _WL_OBJ_TYPE(Meta, Wli) *
#define _WL_ARG_TYPE_D(Meta, _1, Wli, ...) _WL_OBJ_TYPE(Meta, Wli) *
#define _WL_ARG_TYPE_N(Meta, _1, Wli)	   _WL_OBJ_TYPE(Meta, Wli) *

#define _WL_SINGLE_CTOR_REQUEST_PARAM_I(...)                  \
	, _WL_ARG_TYPE_I(__VA_ARGS__) _WL_ARG_NAME_I(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_U(...)                  \
	, _WL_ARG_TYPE_U(__VA_ARGS__) _WL_ARG_NAME_U(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_R(...)                  \
	, _WL_ARG_TYPE_R(__VA_ARGS__) _WL_ARG_NAME_R(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_F(...)                  \
	, _WL_ARG_TYPE_F(__VA_ARGS__) _WL_ARG_NAME_F(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_S(...)                  \
	, _WL_ARG_TYPE_S(__VA_ARGS__) _WL_ARG_NAME_S(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_A(...)                  \
	, _WL_ARG_TYPE_A(__VA_ARGS__) _WL_ARG_NAME_A(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_O(...)                        \
	, const _WL_ARG_TYPE_O(__VA_ARGS__) _WL_ARG_NAME_O(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_D(...)                  \
	, _WL_ARG_TYPE_D(__VA_ARGS__) _WL_ARG_NAME_D(__VA_ARGS__)
#define _WL_SINGLE_CTOR_REQUEST_PARAM_N(Meta, Name, Wli)           \
	MAC_WHEN(MAC_IS_EMPTY(_WL_OBJ_INTERFACE(Meta, Wli)))           \
	(, const wl_interface *Name##Interface, wl_uint Name##Version)

#define _WL_MULTI_CTOR_REQUEST_PARAM_I(...)                   \
	, _WL_ARG_TYPE_I(__VA_ARGS__) _WL_ARG_NAME_I(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_U(...)                   \
	, _WL_ARG_TYPE_U(__VA_ARGS__) _WL_ARG_NAME_U(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_R(...)                   \
	, _WL_ARG_TYPE_R(__VA_ARGS__) _WL_ARG_NAME_R(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_F(...)                   \
	, _WL_ARG_TYPE_F(__VA_ARGS__) _WL_ARG_NAME_F(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_S(...)                   \
	, _WL_ARG_TYPE_S(__VA_ARGS__) _WL_ARG_NAME_S(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_A(...)                   \
	, _WL_ARG_TYPE_A(__VA_ARGS__) _WL_ARG_NAME_A(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_O(...)                         \
	, const _WL_ARG_TYPE_O(__VA_ARGS__) _WL_ARG_NAME_O(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_D(...)                   \
	, _WL_ARG_TYPE_D(__VA_ARGS__) _WL_ARG_NAME_D(__VA_ARGS__)
#define _WL_MULTI_CTOR_REQUEST_PARAM_N(Meta, Name, Wli)                   \
	MAC_WHEN(MAC_IS_EMPTY(_WL_OBJ_INTERFACE(Meta, Wli)))                  \
	(, const wl_interface *Name##Interface, wl_uint Name##Version),       \
		_WL_ARG_TYPE_N(Meta, Name, Wli) * _WL_ARG_NAME_N(Meta, Name, Wli)

#define _WL_EVENT_PARAM_I(...)                              \
	_WL_ARG_TYPE_I(__VA_ARGS__) _WL_ARG_NAME_I(__VA_ARGS__)
#define _WL_EVENT_PARAM_U(...)                              \
	_WL_ARG_TYPE_U(__VA_ARGS__) _WL_ARG_NAME_U(__VA_ARGS__)
#define _WL_EVENT_PARAM_R(...)                              \
	_WL_ARG_TYPE_R(__VA_ARGS__) _WL_ARG_NAME_R(__VA_ARGS__)
#define _WL_EVENT_PARAM_F(...)                              \
	_WL_ARG_TYPE_F(__VA_ARGS__) _WL_ARG_NAME_F(__VA_ARGS__)
#define _WL_EVENT_PARAM_S(...)                              \
	_WL_ARG_TYPE_S(__VA_ARGS__) _WL_ARG_NAME_S(__VA_ARGS__)
#define _WL_EVENT_PARAM_A(...)                              \
	_WL_ARG_TYPE_A(__VA_ARGS__) _WL_ARG_NAME_A(__VA_ARGS__)
#define _WL_EVENT_PARAM_O(Meta, Name, Wli, Nullable)        \
	MAC_UNLESS (_WL_META_HAS_TYPE(_WL_OBJ_META(Meta, Wli))) \
	(const) _WL_ARG_TYPE_O(Meta, Name, Wli, Nullable)       \
		_WL_ARG_NAME_O(Meta, Name, Wli, Nullable)
#define _WL_EVENT_PARAM_D(...)                              \
	_WL_ARG_TYPE_D(__VA_ARGS__) _WL_ARG_NAME_D(__VA_ARGS__)
#define _WL_EVENT_PARAM_N(...)                              \
	_WL_ARG_TYPE_N(__VA_ARGS__) _WL_ARG_NAME_N(__VA_ARGS__)

#define _WL_BUILTIN_NAME(Meta, ...)             \
	MAC_CAT2(                                   \
		MAC_CAT2(_WL_META_NAME(Meta), Builtin), \
		_WL_METHOD_NAME(__VA_ARGS__)            \
	)
#define _WL_REQUEST_NAME(Meta, ...)             \
	MAC_CAT2(                                   \
		MAC_CAT2(_WL_META_NAME(Meta), Request), \
		_WL_METHOD_NAME(__VA_ARGS__)            \
	)
#define _WL_EVENT_NAME(Meta, ...) \
	MAC_CAT2(MAC_CAT2(_WL_META_NAME(Meta), Event), _WL_METHOD_NAME(__VA_ARGS__))

#define _WL_REQUEST_OPCODE(Meta, ...)                     \
	MAC_CAT2(_WL_REQUEST_NAME(Meta, __VA_ARGS__), Opcode)
#define _WL_EVENT_OPCODE(Meta, ...)                     \
	MAC_CAT2(_WL_EVENT_NAME(Meta, __VA_ARGS__), Opcode)

#define _WL_DEFINE_REQUEST_OPCODE(Meta, ...) \
	_WL_REQUEST_OPCODE(Meta, __VA_ARGS__),
#define _WL_DEFINE_EVENT_OPCODE(Meta, ...) _WL_EVENT_OPCODE(Meta, __VA_ARGS__),

#define _WL_ARG_FORMAT_I(...)				   "i"
#define _WL_ARG_FORMAT_U(...)				   "u"
#define _WL_ARG_FORMAT_R(...)				   "r"
#define _WL_ARG_FORMAT_F(...)				   "f"
#define _WL_ARG_FORMAT_S(_0, Nullable)		   "s" MAC_WHEN(Nullable)("?")
#define _WL_ARG_FORMAT_A(...)				   "a"
#define _WL_ARG_FORMAT_O(_0, _1, _2, Nullable) "o" MAC_WHEN(Nullable)("?")
#define _WL_ARG_FORMAT_D(_0, _1, _2, Nullable) "d" MAC_WHEN(Nullable)("?")
#define _WL_ARG_FORMAT_N(...)				   "n"

#define _WL_FILTER_CTOR_I(...)
#define _WL_FILTER_CTOR_U(...)
#define _WL_FILTER_CTOR_R(...)
#define _WL_FILTER_CTOR_F(...)
#define _WL_FILTER_CTOR_S(...)
#define _WL_FILTER_CTOR_A(...)
#define _WL_FILTER_CTOR_O(...)
#define _WL_FILTER_CTOR_D(...)
#define _WL_FILTER_CTOR_N(Meta, ...) , N(__VA_ARGS__)

#define _WL_METHOD_CTORS_(...)                                     \
	MAC_UNLESS (MAC_IS_EMPTY(__VA_ARGS__)) (MAC_REST(__VA_ARGS__))
#define _WL_METHOD_CTORS(Meta, ...)  \
	_WL_METHOD_CTORS_(_WL_MAP_ARGS(  \
		Meta,                        \
		_WL_FILTER_CTOR_,            \
		MAC_NONE,                    \
		_WL_METHOD_ARGS(__VA_ARGS__) \
	))

#define _WL_N_CONSTRUCTOR(WliInterface)                 \
	MAC_IF_EMPTY (WliInterface) (nullptr, WliInterface)

#define _WL_ARG_CONSTRUCTOR_I(...)
#define _WL_ARG_CONSTRUCTOR_U(...)
#define _WL_ARG_CONSTRUCTOR_R(...)
#define _WL_ARG_CONSTRUCTOR_F(...)
#define _WL_ARG_CONSTRUCTOR_S(...)
#define _WL_ARG_CONSTRUCTOR_A(...)
#define _WL_ARG_CONSTRUCTOR_O(...)
#define _WL_ARG_CONSTRUCTOR_D(...)
#define _WL_ARG_CONSTRUCTOR_N(Meta, Name, Wli)       \
	_WL_N_CONSTRUCTOR(_WL_OBJ_INTERFACE(Meta, Wli)),

#define _WL_METHOD_CTOR_LITERALS(Meta, ...)                   \
	MAC_IF_EMPTY (__VA_ARGS__)                                \
	(nullptr, ((const wl_interface * const[]) {__VA_ARGS__}))

#define _WL_METHOD_LITERAL(Meta, ...)               \
	(const wl_interface_method){                    \
		STR(MAC_STR(_WL_METHOD_NAME(__VA_ARGS__))), \
		STR(_WL_MAP_ARGS(                           \
			Meta,                                   \
			_WL_ARG_FORMAT_,                        \
			MAC_NONE,                               \
			_WL_METHOD_ARGS(__VA_ARGS__)            \
		)),                                         \
		_WL_METHOD_SINCE(__VA_ARGS__),              \
		_WL_METHOD_UNTIL(__VA_ARGS__),              \
		_WL_METHOD_CTOR_LITERALS(                   \
			Meta,                                   \
			_WL_MAP_ARGS(                           \
				Meta,                               \
				_WL_ARG_CONSTRUCTOR_,               \
				MAC_NONE,                           \
				_WL_METHOD_ARGS(__VA_ARGS__)        \
			)                                       \
		)                                           \
	},

#define _WL_BUILTIN(Spec, Suffix) MAC_CAT2(_WL_NAME(Spec), Suffix)

#define _WL_VTABLE_ENTRY(Name) (void (* const)(void)) & Name

#define _WL_BUILTIN_VTABLE_ENTRY(Meta, ...)                \
	_WL_VTABLE_ENTRY(_WL_BUILTIN_NAME(Meta, __VA_ARGS__)),

#define _WL_REQUEST_VTABLE_ENTRY(Meta, ...)                \
	_WL_VTABLE_ENTRY(_WL_REQUEST_NAME(Meta, __VA_ARGS__)),

#define _WL_ANON_N_REQUEST_ARGS_(Name) Name##Interface, Name##Version,
#define _WL_ANON_N_REQUEST_ARGS(Meta, Name, Wli) \
	MAC_IF_EMPTY (_WL_OBJ_INTERFACE(Meta, Wli))  \
	(_WL_ANON_N_REQUEST_ARGS_(Name), )

#define _WL_REQUEST_ARG_I(...) _WL_ARG_NAME_I(__VA_ARGS__)
#define _WL_REQUEST_ARG_U(...) _WL_ARG_NAME_U(__VA_ARGS__)
#define _WL_REQUEST_ARG_R(...) _WL_ARG_NAME_R(__VA_ARGS__)
#define _WL_REQUEST_ARG_F(...) _WL_ARG_NAME_F(__VA_ARGS__)
#define _WL_REQUEST_ARG_S(...) _WL_ARG_NAME_S(__VA_ARGS__)
#define _WL_REQUEST_ARG_A(...) _WL_ARG_NAME_A(__VA_ARGS__)
#define _WL_REQUEST_ARG_O(...) _WL_ARG_NAME_O(__VA_ARGS__)
#define _WL_REQUEST_ARG_D(...) _WL_ARG_NAME_D(__VA_ARGS__)
#define _WL_REQUEST_ARG_N(...)           \
	_WL_ANON_N_REQUEST_ARGS(__VA_ARGS__) \
	_WL_ARG_NAME_N(__VA_ARGS__)

#define _WL_DECLARE_SINGLE_CTOR_METHOD_TYPE(Meta, Name, Ctor, ...) \
	typedef _WL_DISPATCH_ARG((Meta, _WL_ARG_TYPE_), Ctor) (*Name)( \
		MAC_REST(_WL_MAP_ARGS(                                     \
			Meta,                                                  \
			_WL_SINGLE_CTOR_REQUEST_PARAM_,                        \
			MAC_NONE,                                              \
			_WL_METHOD_ARGS(__VA_ARGS__)                           \
		))                                                         \
	);
#define _WL_DECLARE_MULTI_CTOR_METHOD_TYPE(Meta, Name, Return, ...) \
	typedef Return (*Name)(MAC_REST(_WL_MAP_ARGS(                   \
		Meta,                                                       \
		_WL_MULTI_CTOR_REQUEST_PARAM_,                              \
		MAC_NONE,                                                   \
		_WL_METHOD_ARGS(__VA_ARGS__)                                \
	)));
#define _WL_DECLARE_METHOD_TYPE(Meta, Name, Return, Ctors, ...)           \
	MAC_IF_SINGLE(Ctors)                                                  \
	(_WL_DECLARE_SINGLE_CTOR_METHOD_TYPE(Meta, Name, Ctors, __VA_ARGS__), \
	 _WL_DECLARE_MULTI_CTOR_METHOD_TYPE(Meta, Name, Return, __VA_ARGS__))

#define _WL_REQUEST_TYPE_NAME(Meta, ...)          \
	MAC_CAT2(                                     \
		MAC_CAT2(_WL_META_TYPE(Meta), _request_), \
		_WL_METHOD_NAME(__VA_ARGS__)              \
	)
#define _WL_DECLARE_REQUEST_TYPE(Meta, ...)       \
	_WL_DECLARE_METHOD_TYPE(                      \
		Meta,                                     \
		_WL_REQUEST_TYPE_NAME(Meta, __VA_ARGS__), \
		void,                                     \
		_WL_METHOD_CTORS(Meta, __VA_ARGS__),      \
		__VA_ARGS__                               \
	)
#define _WL_DECLARE_STRUCT_REQUEST(Meta, ...) \
	const _WL_REQUEST_TYPE_NAME(Meta, __VA_ARGS__) _WL_METHOD_NAME(__VA_ARGS__);

#define _WL_BUILTIN_TYPE_NAME(Meta, ...)          \
	MAC_CAT2(                                     \
		MAC_CAT2(_WL_META_TYPE(Meta), _builtin_), \
		_WL_METHOD_NAME(__VA_ARGS__)              \
	)
#define _WL_DECLARE_BUILTIN_TYPE_(Meta, ...)      \
	_WL_DECLARE_METHOD_TYPE(                      \
		Meta,                                     \
		_WL_BUILTIN_TYPE_NAME(Meta, __VA_ARGS__), \
		_WL_METHOD_BUILTIN_RETURN(__VA_ARGS__),   \
		_WL_METHOD_CTORS(Meta, __VA_ARGS__),      \
		__VA_ARGS__                               \
	)
#define _WL_DECLARE_BUILTIN_TYPE(Meta, ...)                      \
	_WL_DECLARE_BUILTIN_TYPE_(Meta, MAC_ALLBUTLAST(__VA_ARGS__))
#define _WL_DECLARE_STRUCT_BUILTIN(Meta, ...) \
	const _WL_BUILTIN_TYPE_NAME(Meta, __VA_ARGS__) _WL_METHOD_NAME(__VA_ARGS__);

#define _WL_EVENT_TYPE_NAME(Meta, ...)          \
	MAC_CAT2(                                   \
		MAC_CAT2(_WL_META_TYPE(Meta), _event_), \
		_WL_METHOD_NAME(__VA_ARGS__)            \
	)
#define _WL_DECLARE_EVENT_TYPE(Meta, ...)                                \
	typedef void (*_WL_EVENT_TYPE_NAME(Meta, __VA_ARGS__))(_WL_MAP_ARGS( \
		Meta,                                                            \
		_WL_EVENT_PARAM_,                                                \
		MAC_COMMA,                                                       \
		_WL_METHOD_ARGS(__VA_ARGS__)                                     \
	));
#define _WL_DECLARE_STRUCT_EVENT(Meta, ...) \
	atomic _WL_EVENT_TYPE_NAME(Meta, __VA_ARGS__) _WL_METHOD_NAME(__VA_ARGS__);

#define _WL_SINGLE_CTOR_HEADER(Meta, Name, Ctor, ...)    \
	static _WL_DISPATCH_ARG((Meta, _WL_ARG_TYPE_), Ctor) \
		Name(MAC_REST(_WL_MAP_ARGS(                      \
			Meta,                                        \
			_WL_SINGLE_CTOR_REQUEST_PARAM_,              \
			MAC_NONE,                                    \
			_WL_METHOD_ARGS(__VA_ARGS__)                 \
		)))
#define _WL_SINGLE_CTOR_BUILTIN_HEADER(Meta, Ctor, ...) \
	_WL_SINGLE_CTOR_HEADER(                             \
		Meta,                                           \
		_WL_BUILTIN_NAME(Meta, __VA_ARGS__),            \
		Ctor,                                           \
		MAC_ALLBUTLAST(__VA_ARGS__)                     \
	)
#define _WL_SINGLE_CTOR_REQUEST_HEADER(Meta, Ctor, ...) \
	_WL_SINGLE_CTOR_HEADER(                             \
		Meta,                                           \
		_WL_REQUEST_NAME(Meta, __VA_ARGS__),            \
		Ctor,                                           \
		__VA_ARGS__                                     \
	)

#define _WL_MULTI_CTOR_HEADER(Meta, Return, Name, ...) \
	static Return Name(MAC_REST(_WL_MAP_ARGS(          \
		Meta,                                          \
		_WL_MULTI_CTOR_REQUEST_PARAM_,                 \
		MAC_NONE,                                      \
		_WL_METHOD_ARGS(__VA_ARGS__)                   \
	)))
#define _WL_MULTI_CTOR_BUILTIN_HEADER(Meta, ...) \
	_WL_MULTI_CTOR_HEADER(                       \
		Meta,                                    \
		_WL_METHOD_BUILTIN_RETURN(__VA_ARGS__),  \
		_WL_BUILTIN_NAME(Meta, __VA_ARGS__),     \
		MAC_ALLBUTLAST(__VA_ARGS__)              \
	)
#define _WL_MULTI_CTOR_REQUEST_HEADER(Meta, ...) \
	_WL_MULTI_CTOR_HEADER(                       \
		Meta,                                    \
		void,                                    \
		_WL_REQUEST_NAME(Meta, __VA_ARGS__),     \
		__VA_ARGS__                              \
	)

#define _WL_HANDLE_REQUEST_O(Meta, ...)                             \
	HandleRequest(ToObject((const wl_object *) This), MAC_ALL Meta)
#define _WL_HANDLE_REQUEST_D(Meta, ...)                          \
	HandleDestroy(ToObjectMut((wl_object *) This), MAC_ALL Meta)
#define _WL_HANDLE_REQUEST(Meta, Head, ...)       \
	_WL_DISPATCH_ARG(                             \
		((_WL_REQUEST_OPCODE(Meta, __VA_ARGS__)   \
			  MAC_WHEN(MAC_IS_LIST(__VA_ARGS__))( \
				  ,                               \
				  _WL_MAP_ARGS(                   \
					  Meta,                       \
					  _WL_REQUEST_ARG_,           \
					  MAC_COMMA,                  \
					  MAC_REST(__VA_ARGS__)       \
				  )                               \
			  )),                                 \
		 _WL_HANDLE_REQUEST_),                    \
		Head                                      \
	)

#define _WL_DEFINE_SINGLE_CTOR_REQUEST_(                              \
	Meta,                                                             \
	Ctor,                                                             \
	CtorType,                                                         \
	CtorName,                                                         \
	OutName,                                                          \
	...                                                               \
)                                                                     \
	_WL_SINGLE_CTOR_REQUEST_HEADER(Meta, Ctor, __VA_ARGS__)           \
	{                                                                 \
		if (!This) return nullptr;                                    \
		CtorType  OutName;                                            \
		CtorType *CtorName = &OutName;                                \
		_WL_HANDLE_REQUEST(Meta, MAC_HEAD(__VA_ARGS__), __VA_ARGS__); \
		return OutName;                                               \
	}
#define _WL_DEFINE_SINGLE_CTOR_REQUEST(Meta, Ctor, ...)               \
	_WL_DEFINE_SINGLE_CTOR_REQUEST_(                                  \
		Meta,                                                         \
		Ctor,                                                         \
		_WL_DISPATCH_ARG((Meta, _WL_ARG_TYPE_), Ctor),                \
		_WL_DISPATCH_ARG((Meta, _WL_ARG_NAME_), Ctor),                \
		MAC_CAT2(_WL_DISPATCH_ARG((Meta, _WL_ARG_NAME_), Ctor), Out), \
		__VA_ARGS__                                                   \
	)
#define _WL_DEFINE_MULTI_CTOR_REQUEST(Meta, ...)                      \
	_WL_MULTI_CTOR_REQUEST_HEADER(Meta, __VA_ARGS__)                  \
	{                                                                 \
		if (!This) return;                                            \
		_WL_HANDLE_REQUEST(Meta, MAC_HEAD(__VA_ARGS__), __VA_ARGS__); \
	}
#define _WL_DEFINE_REQUEST_(Meta, Ctors, ...)                  \
	MAC_IF_SINGLE(Ctors)                                       \
	(_WL_DEFINE_SINGLE_CTOR_REQUEST(Meta, Ctors, __VA_ARGS__), \
	 _WL_DEFINE_MULTI_CTOR_REQUEST(Meta, __VA_ARGS__))
#define _WL_DEFINE_REQUEST(Meta, ...) \
	_WL_DEFINE_REQUEST_(Meta, _WL_METHOD_CTORS(Meta, __VA_ARGS__), __VA_ARGS__)

#define _WL_DEFINE_SINGLE_CTOR_BUILTIN(Meta, Ctor, ...)     \
	_WL_SINGLE_CTOR_BUILTIN_HEADER(Meta, Ctor, __VA_ARGS__) \
	MAC_LAST(__VA_ARGS__)
#define _WL_DEFINE_MULTI_CTOR_BUILTIN(Meta, ...)     \
	_WL_MULTI_CTOR_BUILTIN_HEADER(Meta, __VA_ARGS__) \
	MAC_LAST(__VA_ARGS__)
#define _WL_DEFINE_BUILTIN_(Meta, Ctors, ...)                  \
	MAC_IF_SINGLE(Ctors)                                       \
	(_WL_DEFINE_SINGLE_CTOR_BUILTIN(Meta, Ctors, __VA_ARGS__), \
	 _WL_DEFINE_MULTI_CTOR_BUILTIN(Meta, __VA_ARGS__))
#define _WL_DEFINE_BUILTIN(Meta, ...)                        \
	_WL_DEFINE_BUILTIN_(                                     \
		Meta,                                                \
		_WL_METHOD_CTORS(Meta, MAC_ALLBUTLAST(__VA_ARGS__)), \
		__VA_ARGS__                                          \
	)

#define _WL_BUILTIN_COUNT(Spec)                            \
	MAC_DEC(MAC_LEN(_WL_FOREACH_BUILTIN(Spec, MAC_COMMA)))

#define _WL_IS_BASE(Spec) MAC_IS_EMPTY(_WL_INTERFACE(Spec))

#define _WL_DEPRECATED_ATTRIBUTE_(Message)         \
	MAC_IF_EMPTY (Message) (, deprecated(Message))
#define _WL_DEPRECATED_ATTRIBUTE(Spec)              \
	_WL_DEPRECATED_ATTRIBUTE_(_WL_DEPRECATED(Spec))

// External Interface

// FUTURE: Nullability annotations

#define WL_INTERFACES_START SECTION_START(wlifaces)
#define WL_INTERFACES_END	SECTION_END(wlifaces)

#define WL_THIS
#define WL_OBJECT(Def, Btn, Req, Evt, C)	Def()
#define WL_QUEUE(Def, Btn, Req, Evt, C)		Def(WlQueue, wl_queue)
#define WL_INTERFACE(Def, Btn, Req, Evt, C) Def(WlInterface, wl_interface)

#define WL_NAME	  _WL_NAME
#define WL_TYPE	  _WL_TYPE
#define WL_PARENT _WL_PARENT

#define WL_TYPEC(C) _WL_META_TYPE(MAC_HEAD C)

#define WL_BUILTINS(Btn, C)

#define WL_DECLARE_HEADER(Spec)                                \
	_WL_DEPRECATED_ATTRIBUTE(Spec)                             \
	typedef struct _WL_TYPE(Spec) _WL_TYPE(Spec);              \
	exported extern const wl_interface _WL_INTERFACE(Spec)[1];

#define WL_DEFINE_HEADER(Spec)                                            \
	PUSH_WARNINGS()                                                       \
	CLEAR_DEPRECATION_WARNING()                                           \
	_WL_FOREACH_REQUEST(Spec, _WL_DECLARE_REQUEST_TYPE)                   \
	_WL_FOREACH_EVENT(Spec, _WL_DECLARE_EVENT_TYPE)                       \
	_WL_FOREACH_BUILTIN(Spec, _WL_DECLARE_BUILTIN_TYPE)                   \
	struct _WL_DEPRECATED_ATTRIBUTE(Spec) _WL_TYPE(Spec) {                \
		const wl_uint			   Id;                                    \
		const wl_uint			   Version;                               \
		const wl_interface * const Interface;                             \
		wl_display * const		   Display;                               \
		wl_queue * const atomic	   Queue;                                 \
		MAC_IF (_WL_IS_BASE(Spec)) (const void * const, void *) UserData; \
		MAC_IF (_WL_NO_REQUESTS(Spec))                                    \
			(void (* const * const Do)(void),                             \
			 struct {                                                     \
				 _WL_FOREACH_REQUEST(Spec, _WL_DECLARE_STRUCT_REQUEST)    \
			 } * const Do);                                               \
		MAC_IF (_WL_NO_EVENTS(Spec))                                      \
			(void (* const atomic * const On)(void),                      \
			 struct {                                                     \
				 _WL_FOREACH_EVENT(Spec, _WL_DECLARE_STRUCT_EVENT)        \
			 } * const On);                                               \
		MAC_IF (_WL_IS_BASE(Spec))                                        \
			(void (*Builtins[])(void);                                    \
			 , _WL_FOREACH_BUILTIN(Spec, _WL_DECLARE_STRUCT_BUILTIN))     \
	};                                                                    \
	POP_WARNINGS()

#define WL_DEFINE_SOURCE(Spec)                                           \
	PUSH_WARNINGS()                                                      \
	CLEAR_DEPRECATION_WARNING()                                          \
	enum : u16 {                                                         \
		_WL_FOREACH_REQUEST(Spec, _WL_DEFINE_REQUEST_OPCODE)             \
			_WL_REQUEST_COUNT(Spec),                                     \
	};                                                                   \
	enum : u16 {                                                         \
		_WL_FOREACH_EVENT(Spec, _WL_DEFINE_EVENT_OPCODE)                 \
			_WL_EVENT_COUNT(Spec),                                       \
	};                                                                   \
	_WL_FOREACH_BUILTIN(Spec, _WL_DEFINE_BUILTIN);                       \
	_WL_FOREACH_REQUEST(Spec, _WL_DEFINE_REQUEST);                       \
	used section(wlifaces) const wl_interface _WL_INTERFACE(Spec)[1] = { \
		{STR(MAC_STR(_WL_TYPE(Spec))),                                   \
		 _WL_MAX_VERSION(Spec),                                          \
		 _WL_BUILTIN_COUNT(Spec),                                        \
		 _WL_REQUEST_COUNT(Spec),                                        \
		 _WL_EVENT_COUNT(Spec),                                          \
		 MAC_IF (_WL_NO_REQUESTS(Spec))(                                 \
			 nullptr,                                                    \
			 ((const wl_interface_method[]) {                            \
				 _WL_FOREACH_REQUEST(Spec, _WL_METHOD_LITERAL)           \
			 })                                                          \
		 ),                                                              \
		 MAC_IF (_WL_NO_EVENTS(Spec))(                                   \
			 nullptr,                                                    \
			 (const wl_interface_method[]) {                             \
				 _WL_FOREACH_EVENT(Spec, _WL_METHOD_LITERAL)             \
			 }                                                           \
		 ),                                                              \
		 (void (* const[])(void)) {                                      \
			 _WL_FOREACH_BUILTIN(Spec, _WL_BUILTIN_VTABLE_ENTRY)         \
				 _WL_FOREACH_REQUEST(Spec, _WL_REQUEST_VTABLE_ENTRY)     \
		 }}                                                              \
	};                                                                   \
	POP_WARNINGS()

#define WL_DEFINE_SECTION() DEFINE_SECTION(wlifaces, wl_interface)

DECLARE_SECTION(wlifaces, read)
