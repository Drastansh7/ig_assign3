//  --- Angel.h ---
//   The main header file for all examples from Angel 6th Edition

#ifndef __ANGEL_H__
#define __ANGEL_H__

// --- Include system headers ---

#include <cmath>
#include <iostream>

//  Define M_PI in the case it's not defined in the math header file
#ifndef M_PI
#  define M_PI  3.14159265358979323846
#endif

// --- Include OpenGL header files and helpers ---
//   Headers live in different places per OS — bundled GL bits sit next to includes.

#ifdef __APPLE__  // include Mac OS X versions of headers
#  include <OpenGL/gl3.h> // Defines APIs for the core profile of OpenGL 3.2
#  define __gl_h_ // This will prevent inclusion of gl.h
#  include <GLUT/glut.h>
// #  include <GLUT/freeglut_ext.h> // Comment out this line to resolve the issue of
                                    // not being able to locate <GLUT/freeglut_ext.h>
#else // non-Mac OS X operating systems
#  include <GL/glew.h>
#  include <GL/glut.h>
#  include <GL/freeglut_ext.h>
#endif  // __APPLE__

// Define a helpful macro for handling offsets into buffer objects
#define BUFFER_OFFSET( offset )   ((GLvoid*) (offset))

//  --- Include our class libraries and constants ---

namespace Angel {

// load vert + frag from disk
GLuint InitShader( const char* vertexShaderFile,
		   const char* fragmentShaderFile );

// tiny denom guard (only if DEBUG)
const GLfloat  DivideByZeroTolerance = GLfloat(1.0e-07);

// pi/180
const GLfloat  DegreesToRadians = GLfloat(M_PI / 180.0);

}  // namespace Angel

#include "vec.h"
#include "mat-yjc-new.h"
#include "CheckError.h"

#define Print(x)  do { std::cerr << #x " = " << (x) << std::endl; } while(0)

// let examples skip Angel::
using namespace Angel;

#endif // __ANGEL_H__
