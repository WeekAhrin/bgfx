/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#ifndef BGFX_GL_H_HEADER_GUARD
#define BGFX_GL_H_HEADER_GUARD

#include <bgfx/bgfx.h>
#include <cstdint>
#include <cstddef>

#if defined(__ANDROID__) || defined(__EMSCRIPTEN__) || defined(__APPLE__)
#  if defined(__APPLE__)
#    include <TargetConditionals.h>
#    if TARGET_OS_IPHONE
#      include <OpenGLES/ES3/gl.h>
#    else
#      ifndef GL_SILENCE_DEPRECATION
#        define GL_SILENCE_DEPRECATION
#      endif
#      include <OpenGL/gl3.h>
#    endif
#  else
#    include <GLES3/gl3.h>
#  endif

namespace bgfx { namespace gl {

    using ::glActiveTexture;
    using ::glBindBuffer;
    using ::glBindFramebuffer;
    using ::glBindRenderbuffer;
    using ::glBindTexture;
    using ::glBindVertexArray;
    using ::glBlendEquationSeparate;
    using ::glBlendFuncSeparate;
    using ::glBlitFramebuffer;
    using ::glCheckFramebufferStatus;
    using ::glColorMask;
    using ::glCopyTexSubImage2D;
    using ::glCullFace;
    using ::glDeleteFramebuffers;
    using ::glDeleteTextures;
    using ::glDepthFunc;
    using ::glDepthMask;
    using ::glDisable;
    using ::glEnable;
    using ::glFramebufferTexture2D;
    using ::glFrontFace;
    using ::glGenFramebuffers;
    using ::glGenTextures;
    using ::glGetBooleanv;
    using ::glGetIntegerv;
    using ::glGetString;
    using ::glScissor;
    using ::glTexImage2D;
    using ::glTexParameteri;
    using ::glUseProgram;
    using ::glViewport;


    inline bool isLoaded() noexcept
    {
        return glGetString(GL_VERSION) != nullptr;
    }

} /* namespace gl */ } // namespace bgfx

#else
#ifndef GL_APIENTRY
#  if defined(_WIN32)
#    define GL_APIENTRY __stdcall
#  else
#    define GL_APIENTRY
#  endif
#endif

#ifndef GL_APIENTRYP
#  define GL_APIENTRYP GL_APIENTRY*
#endif

#ifndef GL_ZERO
typedef unsigned int   GLenum;
typedef unsigned char  GLboolean;
typedef unsigned int   GLbitfield;
typedef signed char    GLbyte;
typedef short          GLshort;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned char  GLubyte;
typedef unsigned short GLushort;
typedef unsigned int   GLuint;
typedef float          GLfloat;
typedef float          GLclampf;
typedef double         GLdouble;
typedef double         GLclampd;
typedef void           GLvoid;
typedef char           GLchar;
typedef ptrdiff_t      GLintptr;
typedef ptrdiff_t      GLsizeiptr;
typedef int64_t        GLint64;
typedef uint64_t       GLuint64;
typedef struct __GLsync *GLsync;
#endif

namespace bgfx { namespace gl {

#ifndef BGFX_USE_GL_DYNAMIC_LIB
#define BGFX_USE_GL_DYNAMIC_LIB 1
#endif
#define GL_IMPORT_TYPEDEFS 1
#define GL_IMPORT(_optional, _proto, _func, _import) extern _proto _func;
#include "../../src/glimports.h"
#undef GL_IMPORT
#undef GL_IMPORT_TYPEDEFS

	inline bool isLoaded() noexcept
	{
		return glGetIntegerv != nullptr;
	}

} /* namespace gl */ } // namespace bgfx

#endif // platform GL linkage

namespace bgfx { namespace gl {

    template <typename... Proc>
    inline bool isAvailable(Proc... functions) noexcept
    {
        return ((functions != nullptr) && ...);
    }

} /* namespace gl */ } // namespace bgfx

#endif // BGFX_GL_H_HEADER_GUARD
