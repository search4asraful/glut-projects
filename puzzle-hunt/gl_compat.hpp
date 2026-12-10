#ifndef PUZZLE_HUNT_GL_COMPAT_HPP
#define PUZZLE_HUNT_GL_COMPAT_HPP

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

#ifdef __APPLE__
#  include <GLUT/glut.h>
#else
#  include <GL/glut.h>
#endif

// Cross-platform replacement for FreeGLUT-only glutSolidCylinder using standard GLU.
inline void drawSolidCylinder(GLdouble radius, GLdouble height, GLint slices, GLint stacks) {
    GLUquadric* q = gluNewQuadric();
    if (!q) return;
    gluQuadricNormals(q, GLU_SMOOTH);

    gluCylinder(q, radius, radius, height, slices, stacks);

    // Bottom cap (at z = 0, facing -Z)
    gluQuadricOrientation(q, GLU_INSIDE);
    gluDisk(q, 0.0, radius, slices, 1);

    // Top cap (at z = height, facing +Z)
    glPushMatrix();
    glTranslated(0.0, 0.0, height);
    gluQuadricOrientation(q, GLU_OUTSIDE);
    gluDisk(q, 0.0, radius, slices, 1);
    glPopMatrix();

    gluDeleteQuadric(q);
}

#endif // PUZZLE_HUNT_GL_COMPAT_HPP
