// The OpenGL calls the renderer makes: vitaGL's on the Vita, OpenGL ES 3's
// elsewhere (the PC tests, on Mesa). The parent makes them through LWJGL's
// GL11-GL30 classes (on Android, its org.lwjgl shims over GLES 3).
#pragma once

#ifdef __vita__
#include <vitaGL.h>
#else
#include <GLES3/gl3.h>
#endif

// Legacy OpenGL's quads, which BulkColourRenderer turns into triangles (as
// LWJGL's GL11.GL_QUADS; GLES has none)
#ifndef GL_QUADS
#define GL_QUADS 0x0007
#endif
