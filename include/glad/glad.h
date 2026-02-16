#ifndef __GLAD_H_
#define __GLAD_H_

// Wrapper for GLAD2 - includes the real OpenGL loader
#include "glad/gl.h"

// Compatibility macro: GLAD2 uses gladLoadGL(load) instead of gladLoadGLLoader(load)
#ifndef gladLoadGLLoader
#define gladLoadGLLoader(x) gladLoadGL((GLADloadfunc)(x))
#endif

#endif // __GLAD_H_

