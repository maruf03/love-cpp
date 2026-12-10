#ifndef LOVE_LIBLOVE_CONFIG_H
#define LOVE_LIBLOVE_CONFIG_H

#if defined(LOVE_STATIC)
#  define LOVE_API
#elif defined(_WIN32)
#  ifdef LOVE_BUILDING_DLL
#    define LOVE_API __declspec(dllexport)
#  else
#    define LOVE_API __declspec(dllimport)
#  endif
#else
#  define LOVE_API __attribute__((visibility("default")))
#endif

#define LOVE_VERSION_MAJOR 12
#define LOVE_VERSION_MINOR 0
#define LOVE_VERSION_REV   0

#endif /* LOVE_LIBLOVE_CONFIG_H */
