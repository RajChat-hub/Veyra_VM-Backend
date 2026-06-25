#ifndef VEYRA_RUNTIME_API_H
#define VEYRA_RUNTIME_API_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#ifndef VEYRA_RUNTIME_API
#  if defined(_WIN32) || defined(__CYGWIN__)
#    if defined(VEYRA_RUNTIME_BUILD_SHARED) || defined(VEYRA_RUNTIME_BUILD_DLL)
#      if defined(VEYRA_RUNTIME_BUILDING_LIBRARY) || defined(VEYRA_RUNTIME_BUILD_DLL)
#        define VEYRA_RUNTIME_API __declspec(dllexport)
#      else
#        define VEYRA_RUNTIME_API __declspec(dllimport)
#      endif
#    elif defined(VEYRA_RUNTIME_USE_SHARED) || defined(VEYRA_RUNTIME_USE_DLL)
#      define VEYRA_RUNTIME_API __declspec(dllimport)
#    else
#      define VEYRA_RUNTIME_API
#    endif
#  elif defined(__GNUC__) || defined(__clang__)
#    define VEYRA_RUNTIME_API __attribute__((visibility("default")))
#  else
#    define VEYRA_RUNTIME_API
#  endif
#endif

#ifndef VEYRA_RUNTIME_LOCAL
#  if defined(_WIN32) || defined(__CYGWIN__)
#    define VEYRA_RUNTIME_LOCAL
#  elif defined(__GNUC__) || defined(__clang__)
#    define VEYRA_RUNTIME_LOCAL __attribute__((visibility("hidden")))
#  else
#    define VEYRA_RUNTIME_LOCAL
#  endif
#endif

#ifndef VEYRA_RUNTIME_CALL
#  define VEYRA_RUNTIME_CALL
#endif

#endif /* VEYRA_RUNTIME_API_H */
