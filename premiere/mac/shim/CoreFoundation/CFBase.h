// Only for building the macOS plugin on another system, where Apple's own headers are missing. Adobe's headers mention these names; the plugin does not use them.
#pragma once
typedef const void* CFTypeRef;
typedef const struct __CFString* CFStringRef;
typedef const struct __CFLocale* CFLocaleRef;
typedef const struct __CFAllocator* CFAllocatorRef;
typedef signed long CFIndex;
typedef unsigned char Boolean;
typedef int Fixed;
typedef char** Handle;
typedef const struct __CFURL* CFURLRef;
typedef struct { unsigned char hidden[80]; } FSRef;
