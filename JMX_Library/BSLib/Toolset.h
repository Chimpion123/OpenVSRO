#pragma once

// Included into every compile ahead of the source (/FI, targets.py), C sources too, so that it is
// in place before any library header.

#ifdef __cplusplus

// C_ASSERT records the layouts of the originals next to the classes, for comparing with their code.
// The originals are 32-bit: a class with a pointer has another layout here, so it checks nothing.
// BS_WIRE_ASSERT checks what has to stay the same: the structures that go over the network, come
// out of a file or are a row of the database. (The check of all packet types is
// tools\check_packets.py.)
#include <windows.h>
#ifndef STRSAFE_NO_DEPRECATE
#define STRSAFE_NO_DEPRECATE
#endif
#include <strsafe.h>            // it defines C_ASSERT again, as <intsafe.h> does
#include <intsafe.h>
#undef C_ASSERT
// (The expression is still compiled: a sizeof lays a class template out with the packing in effect
// at the assert, and GObjPC_QuestManager.h depends on that.)
#define C_ASSERT(e) static_assert((e) || true, "layout of the original")
#define BS_WIRE_ASSERT(e) static_assert(e, #e)

// What a failed check of the C++ library's checked iterators and subscripts does.
//
// The originals were built with VC++ 2005's checked iterators (_SECURE_SCL=1) and
// _SECURE_SCL_THROWS=1: an out-of-range subscript or a bad iterator threw std::out_of_range, and
// the message handlers rely on it (a bad index from a message ends in their catch (...)). The
// current library's checked mode is _ITERATOR_DEBUG_LEVEL=1 (targets.py); a failed check calls
// _MSVC_STL_DOOM_FUNCTION, which by default ends the process at once (__fastfail). Here it throws
// std::out_of_range again, with the current library's message ("vector subscript out of range").
// The library headers the build uses are the ones tools\gen_stl.py makes from the compiler's: the
// library declares the checked functions noexcept, and does not check the end() of a map or list.
//
// OPENVSRO_STL_CHECKS_INVALID_PARAMETER (GFXFileManager.dll, built without _SECURE_SCL_THROWS
// like its original): a failed check goes to the CRT's invalid parameter handler instead.
#ifndef _MSVC_STL_DOOM_FUNCTION
#ifdef OPENVSRO_STL_CHECKS_INVALID_PARAMETER
#include <corecrt.h>
#define _MSVC_STL_DOOM_FUNCTION(mesg) ::_invalid_parameter_noinfo_noreturn()
#else
// The library's own thrower (declared the same way in <xutility>, defined in the static CRT).
namespace std
{
extern "C++" [[noreturn]] void __cdecl _Xout_of_range(const char*);
}
#define _MSVC_STL_DOOM_FUNCTION(mesg) ::std::_Xout_of_range(mesg)
#endif
#endif

#endif // __cplusplus
