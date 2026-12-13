// AUTO-GENERATED bởi tools/gen_ext_aliases.py — KHÔNG SỬA TAY.
// Alias extension functions: extern "C" forward 1:1 sang hàm đã implement.
// Chỉ sinh khi chữ ký khớp (gl.xml ↔ gl.xml, hoặc parse từ src/gl).
// LWJGL dlsym("glXxxARB") thấy symbol này khi extension được advertise.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
using namespace tglmt;
namespace tglmt { bool tglmt_extension_advertised(const char*); }
namespace tglmt { bool CoreFnAvailable(const char*); }
namespace tglmt { namespace gl {
void glMultiDrawArraysIndirect(GLenum a0, const void * a1, GLsizei a2, GLsizei a3);
void glMultiDrawElementsIndirect(GLenum a0, GLenum a1, const void * a2, GLsizei a3, GLsizei a4);
void glBlitFramebuffer(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLint a7, GLbitfield a8, GLenum a9);
void glRenderbufferStorageMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
void glDrawArraysInstanced(GLenum a0, GLint a1, GLsizei a2, GLsizei a3);
void glDrawElementsInstanced(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4);
void glVertexAttribDivisor(GLuint a0, GLuint a1);
void glFlushMappedBufferRange(GLenum a0, GLintptr a1, GLsizeiptr a2);
void glRenderbufferStorageMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
GLenum glClientWaitSync(GLsync a0, GLbitfield a1, GLuint64 a2);
void glDeleteSync(GLsync a0);
GLsync glFenceSync(GLenum a0, GLbitfield a1);
void glGetInteger64v(GLenum a0, GLint64 * a1);
void glGetSynciv(GLsync a0, GLenum a1, GLsizei a2, GLsizei * a3, GLint * a4);
GLboolean glIsSync(GLsync a0);
void glWaitSync(GLsync a0, GLbitfield a1, GLuint64 a2);
void glBindVertexArray(GLuint a0);
void glDeleteVertexArrays(GLsizei a0, const GLuint * a1);
void glGenVertexArrays(GLsizei a0, GLuint * a1);
GLboolean glIsVertexArray(GLuint a0);
void glPrimitiveBoundingBox(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5, GLfloat a6, GLfloat a7);
void glClampColor(GLenum a0, GLenum a1);
void glDispatchComputeGroupSize(GLuint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4, GLuint a5);
void glDebugMessageCallback(GLDEBUGPROC a0, const void * a1);
void glDebugMessageControl(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, const GLuint * a4, GLboolean a5);
void glDebugMessageInsert(GLenum a0, GLenum a1, GLuint a2, GLenum a3, GLsizei a4, const GLchar * a5);
GLuint glGetDebugMessageLog(GLuint a0, GLsizei a1, GLenum * a2, GLenum * a3, GLuint * a4, GLenum * a5, GLsizei * a6, GLchar * a7);
void glDrawBuffers(GLsizei a0, const GLenum * a1);
void glBlendEquationSeparatei(GLuint a0, GLenum a1, GLenum a2);
void glBlendEquationi(GLuint a0, GLenum a1);
void glBlendFuncSeparatei(GLuint a0, GLenum a1, GLenum a2, GLenum a3, GLenum a4);
void glBlendFunci(GLuint a0, GLenum a1, GLenum a2);
void glDrawArraysInstanced(GLenum a0, GLint a1, GLsizei a2, GLsizei a3);
void glDrawElementsInstanced(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4);
GLboolean glIsProgram(GLuint a0);
void glFramebufferTexture(GLenum a0, GLenum a1, GLuint a2, GLint a3);
void glFramebufferTextureFace(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLenum a4);
void glFramebufferTextureLayer(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLint a4);
void glProgramParameteri(GLuint a0, GLenum a1, GLint a2);
void glSpecializeShader(GLuint a0, const GLchar * a1, GLuint a2, const GLuint * a3, const GLuint * a4);
void glMultiDrawArraysIndirectCount(GLenum a0, const void * a1, GLintptr a2, GLsizei a3, GLsizei a4);
void glMultiDrawElementsIndirectCount(GLenum a0, GLenum a1, const void * a2, GLintptr a3, GLsizei a4, GLsizei a5);
void glVertexAttribDivisor(GLuint a0, GLuint a1);
void glSampleCoverage(GLfloat a0, GLboolean a1);
void glActiveTexture(GLenum a0);
void glClientActiveTexture(GLenum a0);
void glMultiTexCoord1d(GLenum a0, GLdouble a1);
void glMultiTexCoord1dv(GLenum a0, const GLdouble * a1);
void glMultiTexCoord1f(GLenum a0, GLfloat a1);
void glMultiTexCoord1fv(GLenum a0, const GLfloat * a1);
void glMultiTexCoord1i(GLenum a0, GLint a1);
void glMultiTexCoord1iv(GLenum a0, const GLint * a1);
void glMultiTexCoord1s(GLenum a0, GLshort a1);
void glMultiTexCoord1sv(GLenum a0, const GLshort * a1);
void glMultiTexCoord2d(GLenum a0, GLdouble a1, GLdouble a2);
void glMultiTexCoord2dv(GLenum a0, const GLdouble * a1);
void glMultiTexCoord2f(GLenum a0, GLfloat a1, GLfloat a2);
void glMultiTexCoord2fv(GLenum a0, const GLfloat * a1);
void glMultiTexCoord2i(GLenum a0, GLint a1, GLint a2);
void glMultiTexCoord2iv(GLenum a0, const GLint * a1);
void glMultiTexCoord2s(GLenum a0, GLshort a1, GLshort a2);
void glMultiTexCoord2sv(GLenum a0, const GLshort * a1);
void glMultiTexCoord3d(GLenum a0, GLdouble a1, GLdouble a2, GLdouble a3);
void glMultiTexCoord3dv(GLenum a0, const GLdouble * a1);
void glMultiTexCoord3f(GLenum a0, GLfloat a1, GLfloat a2, GLfloat a3);
void glMultiTexCoord3fv(GLenum a0, const GLfloat * a1);
void glMultiTexCoord3i(GLenum a0, GLint a1, GLint a2, GLint a3);
void glMultiTexCoord3iv(GLenum a0, const GLint * a1);
void glMultiTexCoord3s(GLenum a0, GLshort a1, GLshort a2, GLshort a3);
void glMultiTexCoord3sv(GLenum a0, const GLshort * a1);
void glMultiTexCoord4d(GLenum a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4);
void glMultiTexCoord4dv(GLenum a0, const GLdouble * a1);
void glMultiTexCoord4f(GLenum a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glMultiTexCoord4fv(GLenum a0, const GLfloat * a1);
void glMultiTexCoord4i(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4);
void glMultiTexCoord4iv(GLenum a0, const GLint * a1);
void glMultiTexCoord4s(GLenum a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4);
void glMultiTexCoord4sv(GLenum a0, const GLshort * a1);
void glBeginQuery(GLenum a0, GLuint a1);
void glDeleteQueries(GLsizei a0, const GLuint * a1);
void glEndQuery(GLenum a0);
void glGenQueries(GLsizei a0, GLuint * a1);
void glGetQueryObjectiv(GLuint a0, GLenum a1, GLint * a2);
void glGetQueryObjectuiv(GLuint a0, GLenum a1, GLuint * a2);
void glGetQueryiv(GLenum a0, GLenum a1, GLint * a2);
GLboolean glIsQuery(GLuint a0);
void glMaxShaderCompilerThreads(GLuint a0);
void glPointParameterf(GLenum a0, GLfloat a1);
void glPointParameterfv(GLenum a0, const GLfloat * a1);
GLenum glGetGraphicsResetStatus(void);
void glGetnColorTable(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, void * a4);
void glGetnCompressedTexImage(GLenum a0, GLint a1, GLsizei a2, void * a3);
void glGetnConvolutionFilter(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, void * a4);
void glGetnHistogram(GLenum a0, GLboolean a1, GLenum a2, GLenum a3, GLsizei a4, void * a5);
void glGetnMapdv(GLenum a0, GLenum a1, GLsizei a2, GLdouble * a3);
void glGetnMapfv(GLenum a0, GLenum a1, GLsizei a2, GLfloat * a3);
void glGetnMapiv(GLenum a0, GLenum a1, GLsizei a2, GLint * a3);
void glGetnMinmax(GLenum a0, GLboolean a1, GLenum a2, GLenum a3, GLsizei a4, void * a5);
void glGetnPixelMapfv(GLenum a0, GLsizei a1, GLfloat * a2);
void glGetnPixelMapuiv(GLenum a0, GLsizei a1, GLuint * a2);
void glGetnPixelMapusv(GLenum a0, GLsizei a1, GLushort * a2);
void glGetnPolygonStipple(GLsizei a0, GLubyte * a1);
void glGetnSeparableFilter(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, void * a4, GLsizei a5, void * a6, void * a7);
void glGetnTexImage(GLenum a0, GLint a1, GLenum a2, GLenum a3, GLsizei a4, void * a5);
void glGetnUniformdv(GLuint a0, GLint a1, GLsizei a2, GLdouble * a3);
void glGetnUniformfv(GLuint a0, GLint a1, GLsizei a2, GLfloat * a3);
void glGetnUniformiv(GLuint a0, GLint a1, GLsizei a2, GLint * a3);
void glGetnUniformuiv(GLuint a0, GLint a1, GLsizei a2, GLuint * a3);
void glReadnPixels(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, GLsizei a6, void * a7);
void glMinSampleShading(GLfloat a0);
void glCompileShader(GLuint a0);
void glGetActiveUniform(GLuint a0, GLuint a1, GLsizei a2, GLsizei * a3, GLint * a4, GLenum * a5, GLchar * a6);
void glGetShaderSource(GLuint a0, GLsizei a1, GLsizei * a2, GLchar * a3);
GLint glGetUniformLocation(GLuint a0, const GLchar * a1);
void glGetUniformfv(GLuint a0, GLint a1, GLfloat * a2);
void glGetUniformiv(GLuint a0, GLint a1, GLint * a2);
void glLinkProgram(GLuint a0);
void glShaderSource(GLuint a0, GLsizei a1, const GLchar *const* a2, const GLint * a3);
void glUniform1f(GLint a0, GLfloat a1);
void glUniform1fv(GLint a0, GLsizei a1, const GLfloat * a2);
void glUniform1i(GLint a0, GLint a1);
void glUniform1iv(GLint a0, GLsizei a1, const GLint * a2);
void glUniform2f(GLint a0, GLfloat a1, GLfloat a2);
void glUniform2fv(GLint a0, GLsizei a1, const GLfloat * a2);
void glUniform2i(GLint a0, GLint a1, GLint a2);
void glUniform2iv(GLint a0, GLsizei a1, const GLint * a2);
void glUniform3f(GLint a0, GLfloat a1, GLfloat a2, GLfloat a3);
void glUniform3fv(GLint a0, GLsizei a1, const GLfloat * a2);
void glUniform3i(GLint a0, GLint a1, GLint a2, GLint a3);
void glUniform3iv(GLint a0, GLsizei a1, const GLint * a2);
void glUniform4f(GLint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glUniform4fv(GLint a0, GLsizei a1, const GLfloat * a2);
void glUniform4i(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4);
void glUniform4iv(GLint a0, GLsizei a1, const GLint * a2);
void glUniformMatrix2fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix3fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix4fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glValidateProgram(GLuint a0);
void glTexBuffer(GLenum a0, GLenum a1, GLuint a2);
void glCompressedTexImage1D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLint a4, GLsizei a5, const void * a6);
void glCompressedTexImage2D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLint a5, GLsizei a6, const void * a7);
void glCompressedTexImage3D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLint a6, GLsizei a7, const void * a8);
void glCompressedTexSubImage1D(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLenum a4, GLsizei a5, const void * a6);
void glCompressedTexSubImage2D(GLenum a0, GLint a1, GLint a2, GLint a3, GLsizei a4, GLsizei a5, GLenum a6, GLsizei a7, const void * a8);
void glCompressedTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLsizei a9, const void * a10);
void glGetCompressedTexImage(GLenum a0, GLint a1, void * a2);
void glLoadTransposeMatrixd(const GLdouble * a0);
void glLoadTransposeMatrixf(const GLfloat * a0);
void glMultTransposeMatrixd(const GLdouble * a0);
void glMultTransposeMatrixf(const GLfloat * a0);
void glBindBuffer(GLenum a0, GLuint a1);
void glBufferData(GLenum a0, GLsizeiptr a1, const void * a2, GLenum a3);
void glBufferSubData(GLenum a0, GLintptr a1, GLsizeiptr a2, const void * a3);
void glDeleteBuffers(GLsizei a0, const GLuint * a1);
void glGenBuffers(GLsizei a0, GLuint * a1);
void glGetBufferParameteriv(GLenum a0, GLenum a1, GLint * a2);
void glGetBufferPointerv(GLenum a0, GLenum a1, void ** a2);
void glGetBufferSubData(GLenum a0, GLintptr a1, GLsizeiptr a2, void * a3);
GLboolean glIsBuffer(GLuint a0);
void * glMapBuffer(GLenum a0, GLenum a1);
GLboolean glUnmapBuffer(GLenum a0);
void glDisableVertexAttribArray(GLuint a0);
void glEnableVertexAttribArray(GLuint a0);
void glGetVertexAttribPointerv(GLuint a0, GLenum a1, void ** a2);
void glGetVertexAttribdv(GLuint a0, GLenum a1, GLdouble * a2);
void glGetVertexAttribfv(GLuint a0, GLenum a1, GLfloat * a2);
void glGetVertexAttribiv(GLuint a0, GLenum a1, GLint * a2);
GLboolean glIsProgram(GLuint a0);
void glVertexAttrib1d(GLuint a0, GLdouble a1);
void glVertexAttrib1dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib1f(GLuint a0, GLfloat a1);
void glVertexAttrib1fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib1s(GLuint a0, GLshort a1);
void glVertexAttrib1sv(GLuint a0, const GLshort * a1);
void glVertexAttrib2d(GLuint a0, GLdouble a1, GLdouble a2);
void glVertexAttrib2dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib2f(GLuint a0, GLfloat a1, GLfloat a2);
void glVertexAttrib2fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib2s(GLuint a0, GLshort a1, GLshort a2);
void glVertexAttrib2sv(GLuint a0, const GLshort * a1);
void glVertexAttrib3d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3);
void glVertexAttrib3dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib3f(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3);
void glVertexAttrib3fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib3s(GLuint a0, GLshort a1, GLshort a2, GLshort a3);
void glVertexAttrib3sv(GLuint a0, const GLshort * a1);
void glVertexAttrib4Nbv(GLuint a0, const GLbyte * a1);
void glVertexAttrib4Niv(GLuint a0, const GLint * a1);
void glVertexAttrib4Nsv(GLuint a0, const GLshort * a1);
void glVertexAttrib4Nub(GLuint a0, GLubyte a1, GLubyte a2, GLubyte a3, GLubyte a4);
void glVertexAttrib4Nubv(GLuint a0, const GLubyte * a1);
void glVertexAttrib4Nuiv(GLuint a0, const GLuint * a1);
void glVertexAttrib4Nusv(GLuint a0, const GLushort * a1);
void glVertexAttrib4bv(GLuint a0, const GLbyte * a1);
void glVertexAttrib4d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4);
void glVertexAttrib4dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib4f(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glVertexAttrib4fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib4iv(GLuint a0, const GLint * a1);
void glVertexAttrib4s(GLuint a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4);
void glVertexAttrib4sv(GLuint a0, const GLshort * a1);
void glVertexAttrib4ubv(GLuint a0, const GLubyte * a1);
void glVertexAttrib4uiv(GLuint a0, const GLuint * a1);
void glVertexAttrib4usv(GLuint a0, const GLushort * a1);
void glVertexAttribPointer(GLuint a0, GLint a1, GLenum a2, GLboolean a3, GLsizei a4, const void * a5);
void glBindAttribLocation(GLuint a0, GLuint a1, const GLchar * a2);
void glDisableVertexAttribArray(GLuint a0);
void glEnableVertexAttribArray(GLuint a0);
void glGetActiveAttrib(GLuint a0, GLuint a1, GLsizei a2, GLsizei * a3, GLint * a4, GLenum * a5, GLchar * a6);
GLint glGetAttribLocation(GLuint a0, const GLchar * a1);
void glGetVertexAttribPointerv(GLuint a0, GLenum a1, void ** a2);
void glGetVertexAttribdv(GLuint a0, GLenum a1, GLdouble * a2);
void glGetVertexAttribfv(GLuint a0, GLenum a1, GLfloat * a2);
void glGetVertexAttribiv(GLuint a0, GLenum a1, GLint * a2);
void glVertexAttrib1d(GLuint a0, GLdouble a1);
void glVertexAttrib1dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib1f(GLuint a0, GLfloat a1);
void glVertexAttrib1fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib1s(GLuint a0, GLshort a1);
void glVertexAttrib1sv(GLuint a0, const GLshort * a1);
void glVertexAttrib2d(GLuint a0, GLdouble a1, GLdouble a2);
void glVertexAttrib2dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib2f(GLuint a0, GLfloat a1, GLfloat a2);
void glVertexAttrib2fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib2s(GLuint a0, GLshort a1, GLshort a2);
void glVertexAttrib2sv(GLuint a0, const GLshort * a1);
void glVertexAttrib3d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3);
void glVertexAttrib3dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib3f(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3);
void glVertexAttrib3fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib3s(GLuint a0, GLshort a1, GLshort a2, GLshort a3);
void glVertexAttrib3sv(GLuint a0, const GLshort * a1);
void glVertexAttrib4Nbv(GLuint a0, const GLbyte * a1);
void glVertexAttrib4Niv(GLuint a0, const GLint * a1);
void glVertexAttrib4Nsv(GLuint a0, const GLshort * a1);
void glVertexAttrib4Nub(GLuint a0, GLubyte a1, GLubyte a2, GLubyte a3, GLubyte a4);
void glVertexAttrib4Nubv(GLuint a0, const GLubyte * a1);
void glVertexAttrib4Nuiv(GLuint a0, const GLuint * a1);
void glVertexAttrib4Nusv(GLuint a0, const GLushort * a1);
void glVertexAttrib4bv(GLuint a0, const GLbyte * a1);
void glVertexAttrib4d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4);
void glVertexAttrib4dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib4f(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glVertexAttrib4fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib4iv(GLuint a0, const GLint * a1);
void glVertexAttrib4s(GLuint a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4);
void glVertexAttrib4sv(GLuint a0, const GLshort * a1);
void glVertexAttrib4ubv(GLuint a0, const GLubyte * a1);
void glVertexAttrib4uiv(GLuint a0, const GLuint * a1);
void glVertexAttrib4usv(GLuint a0, const GLushort * a1);
void glVertexAttribPointer(GLuint a0, GLint a1, GLenum a2, GLboolean a3, GLsizei a4, const void * a5);
void glWindowPos2d(GLdouble a0, GLdouble a1);
void glWindowPos2dv(const GLdouble * a0);
void glWindowPos2f(GLfloat a0, GLfloat a1);
void glWindowPos2fv(const GLfloat * a0);
void glWindowPos2i(GLint a0, GLint a1);
void glWindowPos2iv(const GLint * a0);
void glWindowPos2s(GLshort a0, GLshort a1);
void glWindowPos2sv(const GLshort * a0);
void glWindowPos3d(GLdouble a0, GLdouble a1, GLdouble a2);
void glWindowPos3dv(const GLdouble * a0);
void glWindowPos3f(GLfloat a0, GLfloat a1, GLfloat a2);
void glWindowPos3fv(const GLfloat * a0);
void glWindowPos3i(GLint a0, GLint a1, GLint a2);
void glWindowPos3iv(const GLint * a0);
void glWindowPos3s(GLshort a0, GLshort a1, GLshort a2);
void glWindowPos3sv(const GLshort * a0);
void glDrawBuffers(GLsizei a0, const GLenum * a1);
void glStencilFuncSeparate(GLenum a0, GLenum a1, GLint a2, GLuint a3);
void glStencilOpSeparate(GLenum a0, GLenum a1, GLenum a2, GLenum a3);
void glDrawArraysInstancedBaseInstance(GLenum a0, GLint a1, GLsizei a2, GLsizei a3, GLuint a4);
void glDrawElementsInstancedBaseInstance(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLuint a5);
void glDrawElementsInstancedBaseVertexBaseInstance(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLint a5, GLuint a6);
void glBlendColor(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3);
void glBlendEquationSeparate(GLenum a0, GLenum a1);
void glBindFragDataLocation(GLuint a0, GLuint a1, const GLchar * a2);
void glBindFragDataLocationIndexed(GLuint a0, GLuint a1, GLuint a2, const GLchar * a3);
GLint glGetFragDataIndex(GLuint a0, const GLchar * a1);
GLint glGetProgramResourceLocationIndex(GLuint a0, GLenum a1, const GLchar * a2);
void glBlendFuncSeparate(GLenum a0, GLenum a1, GLenum a2, GLenum a3);
void glBlendEquation(GLenum a0);
void glBufferStorage(GLenum a0, GLsizeiptr a1, const void * a2, GLbitfield a3);
void glClearTexImage(GLuint a0, GLint a1, GLenum a2, GLenum a3, const void * a4);
void glClearTexSubImage(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLenum a9, const void * a10);
void glClipControl(GLenum a0, GLenum a1);
void glCopyImageSubData(GLuint a0, GLenum a1, GLint a2, GLint a3, GLint a4, GLint a5, GLuint a6, GLenum a7, GLint a8, GLint a9, GLint a10, GLint a11, GLsizei a12, GLsizei a13, GLsizei a14);
void glCopyTexImage1D(GLenum a0, GLint a1, GLenum a2, GLint a3, GLint a4, GLsizei a5, GLint a6);
void glCopyTexImage2D(GLenum a0, GLint a1, GLenum a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLint a7);
void glCopyTexSubImage1D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5);
void glCopyTexSubImage2D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLsizei a6, GLsizei a7);
void glCopyTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLsizei a7, GLsizei a8);
void glGetObjectLabel(GLenum a0, GLuint a1, GLsizei a2, GLsizei * a3, GLchar * a4);
void glLabelObject(GLenum a0, GLuint a1, GLsizei a2, const GLchar * a3);
void glInsertEventMarker(GLsizei a0, const GLchar * a1);
void glPopGroupMarker(void);
void glPushGroupMarker(GLsizei a0, const GLchar * a1);
GLenum glCheckNamedFramebufferStatus(GLuint a0, GLenum a1);
void glClearNamedBufferData(GLuint a0, GLenum a1, GLenum a2, GLenum a3, const void * a4);
void glClearNamedBufferSubData(GLuint a0, GLenum a1, GLintptr a2, GLsizeiptr a3, GLenum a4, GLenum a5, const void * a6);
void glDisableVertexArrayAttrib(GLuint a0, GLuint a1);
void glEnableVertexArrayAttrib(GLuint a0, GLuint a1);
void glFlushMappedNamedBufferRange(GLuint a0, GLintptr a1, GLsizeiptr a2);
void glGetDoublei_v(GLenum a0, GLuint a1, GLdouble * a2);
void glGetFloati_v(GLenum a0, GLuint a1, GLfloat * a2);
void glGetNamedBufferParameteriv(GLuint a0, GLenum a1, GLint * a2);
void glGetNamedBufferPointerv(GLuint a0, GLenum a1, void ** a2);
void glGetNamedBufferSubData(GLuint a0, GLintptr a1, GLsizeiptr a2, void * a3);
void glGetNamedFramebufferAttachmentParameteriv(GLuint a0, GLenum a1, GLenum a2, GLint * a3);
void glGetNamedFramebufferParameteriv(GLuint a0, GLenum a1, GLint * a2);
void glGetNamedRenderbufferParameteriv(GLuint a0, GLenum a1, GLint * a2);
void * glMapNamedBuffer(GLuint a0, GLenum a1);
void * glMapNamedBufferRange(GLuint a0, GLintptr a1, GLsizeiptr a2, GLbitfield a3);
void glNamedBufferData(GLuint a0, GLsizeiptr a1, const void * a2, GLenum a3);
void glNamedBufferStorage(GLuint a0, GLsizeiptr a1, const void * a2, GLbitfield a3);
void glNamedBufferSubData(GLuint a0, GLintptr a1, GLsizeiptr a2, const void * a3);
void glNamedFramebufferParameteri(GLuint a0, GLenum a1, GLint a2);
void glNamedFramebufferRenderbuffer(GLuint a0, GLenum a1, GLenum a2, GLuint a3);
void glNamedFramebufferTexture(GLuint a0, GLenum a1, GLuint a2, GLint a3);
void glNamedFramebufferTextureLayer(GLuint a0, GLenum a1, GLuint a2, GLint a3, GLint a4);
void glNamedRenderbufferStorage(GLuint a0, GLenum a1, GLsizei a2, GLsizei a3);
void glNamedRenderbufferStorageMultisample(GLuint a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
void glProgramUniform1d(GLuint a0, GLint a1, GLdouble a2);
void glProgramUniform1dv(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3);
void glProgramUniform1f(GLuint a0, GLint a1, GLfloat a2);
void glProgramUniform1fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform1i(GLuint a0, GLint a1, GLint a2);
void glProgramUniform1iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform1ui(GLuint a0, GLint a1, GLuint a2);
void glProgramUniform1uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniform2d(GLuint a0, GLint a1, GLdouble a2, GLdouble a3);
void glProgramUniform2dv(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3);
void glProgramUniform2f(GLuint a0, GLint a1, GLfloat a2, GLfloat a3);
void glProgramUniform2fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform2i(GLuint a0, GLint a1, GLint a2, GLint a3);
void glProgramUniform2iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform2ui(GLuint a0, GLint a1, GLuint a2, GLuint a3);
void glProgramUniform2uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniform3d(GLuint a0, GLint a1, GLdouble a2, GLdouble a3, GLdouble a4);
void glProgramUniform3dv(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3);
void glProgramUniform3f(GLuint a0, GLint a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glProgramUniform3fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform3i(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4);
void glProgramUniform3iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform3ui(GLuint a0, GLint a1, GLuint a2, GLuint a3, GLuint a4);
void glProgramUniform3uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniform4d(GLuint a0, GLint a1, GLdouble a2, GLdouble a3, GLdouble a4, GLdouble a5);
void glProgramUniform4dv(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3);
void glProgramUniform4f(GLuint a0, GLint a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5);
void glProgramUniform4fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform4i(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5);
void glProgramUniform4iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform4ui(GLuint a0, GLint a1, GLuint a2, GLuint a3, GLuint a4, GLuint a5);
void glProgramUniform4uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniformMatrix2dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix2fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix2x3dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix2x3fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix2x4dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix2x4fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix3dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix3fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix3x2dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix3x2fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix3x4dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix3x4fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix4dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix4fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix4x2dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix4x2fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix4x3dv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4);
void glProgramUniformMatrix4x3fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
GLboolean glUnmapNamedBuffer(GLuint a0);
void glDiscardFramebuffer(GLenum a0, GLsizei a1, const GLenum * a2);
void glBeginQuery(GLenum a0, GLuint a1);
void glDeleteQueries(GLsizei a0, const GLuint * a1);
void glEndQuery(GLenum a0);
void glGenQueries(GLsizei a0, GLuint * a1);
void glGetInteger64v(GLenum a0, GLint64 * a1);
void glGetQueryObjecti64v(GLuint a0, GLenum a1, GLint64 * a2);
void glGetQueryObjectiv(GLuint a0, GLenum a1, GLint * a2);
void glGetQueryObjectui64v(GLuint a0, GLenum a1, GLuint64 * a2);
void glGetQueryObjectuiv(GLuint a0, GLenum a1, GLuint * a2);
void glGetQueryiv(GLenum a0, GLenum a1, GLint * a2);
GLboolean glIsQuery(GLuint a0);
void glQueryCounter(GLuint a0, GLenum a1);
void glDrawBuffers(GLsizei a0, const GLenum * a1);
void glBlendEquationSeparatei(GLuint a0, GLenum a1, GLenum a2);
void glBlendEquationi(GLuint a0, GLenum a1);
void glBlendFuncSeparatei(GLuint a0, GLenum a1, GLenum a2, GLenum a3, GLenum a4);
void glBlendFunci(GLuint a0, GLenum a1, GLenum a2);
void glColorMaski(GLuint a0, GLboolean a1, GLboolean a2, GLboolean a3, GLboolean a4);
void glDisablei(GLenum a0, GLuint a1);
void glEnablei(GLenum a0, GLuint a1);
GLboolean glIsEnabledi(GLenum a0, GLuint a1);
void glDrawElementsBaseVertex(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLint a4);
void glDrawElementsInstancedBaseVertex(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLint a5);
void glDrawRangeElementsBaseVertex(GLenum a0, GLuint a1, GLuint a2, GLsizei a3, GLenum a4, const void * a5, GLint a6);
void glMultiDrawElementsBaseVertex(GLenum a0, const GLsizei * a1, GLenum a2, const void *const* a3, GLsizei a4, const GLint * a5);
void glDrawArraysInstanced(GLenum a0, GLint a1, GLsizei a2, GLsizei a3);
void glDrawElementsInstanced(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4);
void glDrawRangeElements(GLenum a0, GLuint a1, GLuint a2, GLsizei a3, GLenum a4, const void * a5);
void glDrawTransformFeedback(GLenum a0, GLuint a1);
void glDrawTransformFeedbackInstanced(GLenum a0, GLuint a1, GLsizei a2);
void glFogCoordPointer(GLenum a0, GLsizei a1, const void * a2);
void glFogCoordd(GLdouble a0);
void glFogCoorddv(const GLdouble * a0);
void glFogCoordf(GLfloat a0);
void glFogCoordfv(const GLfloat * a0);
void glBlitFramebuffer(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLint a7, GLbitfield a8, GLenum a9);
void glRenderbufferStorageMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
void glBindFramebuffer(GLenum a0, GLuint a1);
void glBindRenderbuffer(GLenum a0, GLuint a1);
GLenum glCheckFramebufferStatus(GLenum a0);
void glDeleteFramebuffers(GLsizei a0, const GLuint * a1);
void glDeleteRenderbuffers(GLsizei a0, const GLuint * a1);
void glFramebufferRenderbuffer(GLenum a0, GLenum a1, GLenum a2, GLuint a3);
void glFramebufferTexture1D(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4);
void glFramebufferTexture2D(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4);
void glFramebufferTexture3D(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLint a5);
void glGenFramebuffers(GLsizei a0, GLuint * a1);
void glGenRenderbuffers(GLsizei a0, GLuint * a1);
void glGenerateMipmap(GLenum a0);
void glGetFramebufferAttachmentParameteriv(GLenum a0, GLenum a1, GLenum a2, GLint * a3);
void glGetRenderbufferParameteriv(GLenum a0, GLenum a1, GLint * a2);
GLboolean glIsFramebuffer(GLuint a0);
GLboolean glIsRenderbuffer(GLuint a0);
void glRenderbufferStorage(GLenum a0, GLenum a1, GLsizei a2, GLsizei a3);
void glFramebufferTexture(GLenum a0, GLenum a1, GLuint a2, GLint a3);
void glProgramParameteri(GLuint a0, GLenum a1, GLint a2);
void glBindFragDataLocation(GLuint a0, GLuint a1, const GLchar * a2);
GLint glGetFragDataLocation(GLuint a0, const GLchar * a1);
void glGetUniformuiv(GLuint a0, GLint a1, GLuint * a2);
void glGetVertexAttribIiv(GLuint a0, GLenum a1, GLint * a2);
void glGetVertexAttribIuiv(GLuint a0, GLenum a1, GLuint * a2);
void glUniform1ui(GLint a0, GLuint a1);
void glUniform1uiv(GLint a0, GLsizei a1, const GLuint * a2);
void glUniform2ui(GLint a0, GLuint a1, GLuint a2);
void glUniform2uiv(GLint a0, GLsizei a1, const GLuint * a2);
void glUniform3ui(GLint a0, GLuint a1, GLuint a2, GLuint a3);
void glUniform3uiv(GLint a0, GLsizei a1, const GLuint * a2);
void glUniform4ui(GLint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4);
void glUniform4uiv(GLint a0, GLsizei a1, const GLuint * a2);
void glVertexAttribI1i(GLuint a0, GLint a1);
void glVertexAttribI1iv(GLuint a0, const GLint * a1);
void glVertexAttribI1ui(GLuint a0, GLuint a1);
void glVertexAttribI1uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI2i(GLuint a0, GLint a1, GLint a2);
void glVertexAttribI2iv(GLuint a0, const GLint * a1);
void glVertexAttribI2ui(GLuint a0, GLuint a1, GLuint a2);
void glVertexAttribI2uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI3i(GLuint a0, GLint a1, GLint a2, GLint a3);
void glVertexAttribI3iv(GLuint a0, const GLint * a1);
void glVertexAttribI3ui(GLuint a0, GLuint a1, GLuint a2, GLuint a3);
void glVertexAttribI3uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI4bv(GLuint a0, const GLbyte * a1);
void glVertexAttribI4i(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4);
void glVertexAttribI4iv(GLuint a0, const GLint * a1);
void glVertexAttribI4sv(GLuint a0, const GLshort * a1);
void glVertexAttribI4ubv(GLuint a0, const GLubyte * a1);
void glVertexAttribI4ui(GLuint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4);
void glVertexAttribI4uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI4usv(GLuint a0, const GLushort * a1);
void glVertexAttribIPointer(GLuint a0, GLint a1, GLenum a2, GLsizei a3, const void * a4);
void glDrawArraysInstanced(GLenum a0, GLint a1, GLsizei a2, GLsizei a3);
void glDrawElementsInstanced(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4);
void glVertexAttribDivisor(GLuint a0, GLuint a1);
void glFlushMappedBufferRange(GLenum a0, GLintptr a1, GLsizeiptr a2);
void * glMapBufferRange(GLenum a0, GLintptr a1, GLsizeiptr a2, GLbitfield a3);
void glMultiDrawArrays(GLenum a0, const GLint * a1, const GLsizei * a2, GLsizei a3);
void glMultiDrawElements(GLenum a0, const GLsizei * a1, GLenum a2, const void *const* a3, GLsizei a4);
void glMultiDrawArraysIndirect(GLenum a0, const void * a1, GLsizei a2, GLsizei a3);
void glMultiDrawElementsIndirect(GLenum a0, GLenum a1, const void * a2, GLsizei a3, GLsizei a4);
void glRenderbufferStorageMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
void glGetIntegeri_v(GLenum a0, GLuint a1, GLint * a2);
void glBeginQuery(GLenum a0, GLuint a1);
void glDeleteQueries(GLsizei a0, const GLuint * a1);
void glEndQuery(GLenum a0);
void glGenQueries(GLsizei a0, GLuint * a1);
void glGetQueryObjectuiv(GLuint a0, GLenum a1, GLuint * a2);
void glGetQueryiv(GLenum a0, GLenum a1, GLint * a2);
GLboolean glIsQuery(GLuint a0);
void glPointParameterf(GLenum a0, GLfloat a1);
void glPointParameterfv(GLenum a0, const GLfloat * a1);
void glPolygonOffset(GLfloat a0, GLfloat a1);
void glPolygonOffsetClamp(GLfloat a0, GLfloat a1, GLfloat a2);
void glPrimitiveBoundingBox(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5, GLfloat a6, GLfloat a7);
void glProvokingVertex(GLenum a0);
GLenum glGetGraphicsResetStatus(void);
void glGetnUniformfv(GLuint a0, GLint a1, GLsizei a2, GLfloat * a3);
void glGetnUniformiv(GLuint a0, GLint a1, GLsizei a2, GLint * a3);
void glReadnPixels(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, GLsizei a6, void * a7);
void glSecondaryColor3b(GLbyte a0, GLbyte a1, GLbyte a2);
void glSecondaryColor3bv(const GLbyte * a0);
void glSecondaryColor3d(GLdouble a0, GLdouble a1, GLdouble a2);
void glSecondaryColor3dv(const GLdouble * a0);
void glSecondaryColor3f(GLfloat a0, GLfloat a1, GLfloat a2);
void glSecondaryColor3fv(const GLfloat * a0);
void glSecondaryColor3i(GLint a0, GLint a1, GLint a2);
void glSecondaryColor3iv(const GLint * a0);
void glSecondaryColor3s(GLshort a0, GLshort a1, GLshort a2);
void glSecondaryColor3sv(const GLshort * a0);
void glSecondaryColor3ub(GLubyte a0, GLubyte a1, GLubyte a2);
void glSecondaryColor3ubv(const GLubyte * a0);
void glSecondaryColor3ui(GLuint a0, GLuint a1, GLuint a2);
void glSecondaryColor3uiv(const GLuint * a0);
void glSecondaryColor3us(GLushort a0, GLushort a1, GLushort a2);
void glSecondaryColor3usv(const GLushort * a0);
void glSecondaryColorPointer(GLint a0, GLenum a1, GLsizei a2, const void * a3);
void glActiveShaderProgram(GLuint a0, GLuint a1);
void glBindProgramPipeline(GLuint a0);
GLuint glCreateShaderProgramv(GLenum a0, GLsizei a1, const GLchar *const* a2);
void glDeleteProgramPipelines(GLsizei a0, const GLuint * a1);
void glGenProgramPipelines(GLsizei a0, GLuint * a1);
void glGetProgramPipelineInfoLog(GLuint a0, GLsizei a1, GLsizei * a2, GLchar * a3);
void glGetProgramPipelineiv(GLuint a0, GLenum a1, GLint * a2);
GLboolean glIsProgramPipeline(GLuint a0);
void glProgramParameteri(GLuint a0, GLenum a1, GLint a2);
void glProgramUniform1f(GLuint a0, GLint a1, GLfloat a2);
void glProgramUniform1fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform1i(GLuint a0, GLint a1, GLint a2);
void glProgramUniform1iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform1ui(GLuint a0, GLint a1, GLuint a2);
void glProgramUniform1uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniform2f(GLuint a0, GLint a1, GLfloat a2, GLfloat a3);
void glProgramUniform2fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform2i(GLuint a0, GLint a1, GLint a2, GLint a3);
void glProgramUniform2iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform2ui(GLuint a0, GLint a1, GLuint a2, GLuint a3);
void glProgramUniform2uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniform3f(GLuint a0, GLint a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glProgramUniform3fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform3i(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4);
void glProgramUniform3iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform3ui(GLuint a0, GLint a1, GLuint a2, GLuint a3, GLuint a4);
void glProgramUniform3uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniform4f(GLuint a0, GLint a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5);
void glProgramUniform4fv(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3);
void glProgramUniform4i(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5);
void glProgramUniform4iv(GLuint a0, GLint a1, GLsizei a2, const GLint * a3);
void glProgramUniform4ui(GLuint a0, GLint a1, GLuint a2, GLuint a3, GLuint a4, GLuint a5);
void glProgramUniform4uiv(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3);
void glProgramUniformMatrix2fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix2x3fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix2x4fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix3fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix3x2fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix3x4fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix4fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix4x2fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glProgramUniformMatrix4x3fv(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4);
void glUseProgramStages(GLuint a0, GLbitfield a1, GLuint a2);
void glValidateProgramPipeline(GLuint a0);
void glMemoryBarrier(GLbitfield a0);
void glTexSubImage1D(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLenum a4, GLenum a5, const void * a6);
void glTexSubImage2D(GLenum a0, GLint a1, GLint a2, GLint a3, GLsizei a4, GLsizei a5, GLenum a6, GLenum a7, const void * a8);
void glPatchParameteri(GLenum a0, GLint a1);
void glTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLenum a9, const void * a10);
void glFramebufferTextureLayer(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLint a4);
void glGetSamplerParameterIiv(GLuint a0, GLenum a1, GLint * a2);
void glGetSamplerParameterIuiv(GLuint a0, GLenum a1, GLuint * a2);
void glGetTexParameterIiv(GLenum a0, GLenum a1, GLint * a2);
void glGetTexParameterIuiv(GLenum a0, GLenum a1, GLuint * a2);
void glSamplerParameterIiv(GLuint a0, GLenum a1, const GLint * a2);
void glSamplerParameterIuiv(GLuint a0, GLenum a1, const GLuint * a2);
void glTexParameterIiv(GLenum a0, GLenum a1, const GLint * a2);
void glTexParameterIuiv(GLenum a0, GLenum a1, const GLuint * a2);
void glTexBuffer(GLenum a0, GLenum a1, GLuint a2);
void glTexBufferRange(GLenum a0, GLenum a1, GLuint a2, GLintptr a3, GLsizeiptr a4);
void glTexBuffer(GLenum a0, GLenum a1, GLuint a2);
void glGetTexParameterIiv(GLenum a0, GLenum a1, GLint * a2);
void glGetTexParameterIuiv(GLenum a0, GLenum a1, GLuint * a2);
void glTexParameterIiv(GLenum a0, GLenum a1, const GLint * a2);
void glTexParameterIuiv(GLenum a0, GLenum a1, const GLuint * a2);
GLboolean glAreTexturesResident(GLsizei a0, const GLuint * a1, GLboolean * a2);
void glBindTexture(GLenum a0, GLuint a1);
void glDeleteTextures(GLsizei a0, const GLuint * a1);
void glGenTextures(GLsizei a0, GLuint * a1);
GLboolean glIsTexture(GLuint a0);
void glTexStorage1D(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3);
void glTexStorage2D(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
void glTexStorage3D(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5);
void glTextureView(GLuint a0, GLenum a1, GLuint a2, GLenum a3, GLuint a4, GLuint a5, GLuint a6, GLuint a7);
void glGetQueryObjecti64v(GLuint a0, GLenum a1, GLint64 * a2);
void glGetQueryObjectui64v(GLuint a0, GLenum a1, GLuint64 * a2);
void glBeginTransformFeedback(GLenum a0);
void glBindBufferBase(GLenum a0, GLuint a1, GLuint a2);
void glBindBufferRange(GLenum a0, GLuint a1, GLuint a2, GLintptr a3, GLsizeiptr a4);
void glEndTransformFeedback(void);
void glGetTransformFeedbackVarying(GLuint a0, GLuint a1, GLsizei a2, GLsizei * a3, GLsizei * a4, GLenum * a5, GLchar * a6);
void glTransformFeedbackVaryings(GLuint a0, GLsizei a1, const GLchar *const* a2, GLenum a3);
void glArrayElement(GLint a0);
void glDrawArrays(GLenum a0, GLint a1, GLsizei a2);
void glGetPointerv(GLenum a0, void ** a1);
void glGetVertexAttribLdv(GLuint a0, GLenum a1, GLdouble * a2);
void glVertexAttribL1d(GLuint a0, GLdouble a1);
void glVertexAttribL1dv(GLuint a0, const GLdouble * a1);
void glVertexAttribL2d(GLuint a0, GLdouble a1, GLdouble a2);
void glVertexAttribL2dv(GLuint a0, const GLdouble * a1);
void glVertexAttribL3d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3);
void glVertexAttribL3dv(GLuint a0, const GLdouble * a1);
void glVertexAttribL4d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4);
void glVertexAttribL4dv(GLuint a0, const GLdouble * a1);
void glVertexAttribLPointer(GLuint a0, GLint a1, GLenum a2, GLsizei a3, const void * a4);
void glDebugMessageCallback(GLDEBUGPROC a0, const void * a1);
void glDebugMessageControl(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, const GLuint * a4, GLboolean a5);
void glDebugMessageInsert(GLenum a0, GLenum a1, GLuint a2, GLenum a3, GLsizei a4, const GLchar * a5);
GLuint glGetDebugMessageLog(GLuint a0, GLsizei a1, GLenum * a2, GLenum * a3, GLuint * a4, GLenum * a5, GLsizei * a6, GLchar * a7);
void glGetObjectLabel(GLenum a0, GLuint a1, GLsizei a2, GLsizei * a3, GLchar * a4);
void glGetObjectPtrLabel(const void * a0, GLsizei a1, GLsizei * a2, GLchar * a3);
void glGetPointerv(GLenum a0, void ** a1);
void glObjectLabel(GLenum a0, GLuint a1, GLsizei a2, const GLchar * a3);
void glObjectPtrLabel(const void * a0, GLsizei a1, const GLchar * a2);
void glPopDebugGroup(void);
void glPushDebugGroup(GLenum a0, GLuint a1, GLsizei a2, const GLchar * a3);
void glMaxShaderCompilerThreads(GLuint a0);
GLenum glGetGraphicsResetStatus(void);
void glGetnUniformfv(GLuint a0, GLint a1, GLsizei a2, GLfloat * a3);
void glGetnUniformiv(GLuint a0, GLint a1, GLsizei a2, GLint * a3);
void glGetnUniformuiv(GLuint a0, GLint a1, GLsizei a2, GLuint * a3);
void glReadnPixels(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, GLsizei a6, void * a7);
void glFramebufferParameteri(GLenum a0, GLenum a1, GLint a2);
void glGetFramebufferParameteriv(GLenum a0, GLenum a1, GLint * a2);
void glWindowPos2d(GLdouble a0, GLdouble a1);
void glWindowPos2dv(const GLdouble * a0);
void glWindowPos2f(GLfloat a0, GLfloat a1);
void glWindowPos2fv(const GLfloat * a0);
void glWindowPos2i(GLint a0, GLint a1);
void glWindowPos2iv(const GLint * a0);
void glWindowPos2s(GLshort a0, GLshort a1);
void glWindowPos2sv(const GLshort * a0);
void glWindowPos3d(GLdouble a0, GLdouble a1, GLdouble a2);
void glWindowPos3dv(const GLdouble * a0);
void glWindowPos3f(GLfloat a0, GLfloat a1, GLfloat a2);
void glWindowPos3fv(const GLfloat * a0);
void glWindowPos3i(GLint a0, GLint a1, GLint a2);
void glWindowPos3iv(const GLint * a0);
void glWindowPos3s(GLshort a0, GLshort a1, GLshort a2);
void glWindowPos3sv(const GLshort * a0);
void glBeginConditionalRender(GLuint a0, GLenum a1);
void glEndConditionalRender(void);
void glCopyBufferSubData(GLenum a0, GLenum a1, GLintptr a2, GLintptr a3, GLsizeiptr a4);
void glCopyImageSubData(GLuint a0, GLenum a1, GLint a2, GLint a3, GLint a4, GLint a5, GLuint a6, GLenum a7, GLint a8, GLint a9, GLint a10, GLint a11, GLsizei a12, GLsizei a13, GLsizei a14);
void glDrawBuffers(GLsizei a0, const GLenum * a1);
void glDrawArraysInstanced(GLenum a0, GLint a1, GLsizei a2, GLsizei a3);
void glDrawElementsInstanced(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4);
void glGetMultisamplefv(GLenum a0, GLuint a1, GLfloat * a2);
void glBlitFramebuffer(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLint a7, GLbitfield a8, GLenum a9);
void glRenderbufferStorageMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4);
void glFramebufferTexture(GLenum a0, GLenum a1, GLuint a2, GLint a3);
void glFramebufferTextureFace(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLenum a4);
void glFramebufferTextureLayer(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLint a4);
void glVertexAttribDivisor(GLuint a0, GLuint a1);
void glUniformMatrix2x3fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix2x4fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix3x2fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix3x4fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix4x2fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glUniformMatrix4x3fv(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3);
void glPointParameteri(GLenum a0, GLint a1);
void glPointParameteriv(GLenum a0, const GLint * a1);
void glPolygonMode(GLenum a0, GLenum a1);
void glPrimitiveRestartIndex(GLuint a0);
void glReadBuffer(GLenum a0);
void glTextureBarrier(void);
void glBeginTransformFeedback(GLenum a0);
void glBindBufferBase(GLenum a0, GLuint a1, GLuint a2);
void glBindBufferRange(GLenum a0, GLuint a1, GLuint a2, GLintptr a3, GLsizeiptr a4);
void glEndTransformFeedback(void);
void glBindTransformFeedback(GLenum a0, GLuint a1);
void glDeleteTransformFeedbacks(GLsizei a0, const GLuint * a1);
void glDrawTransformFeedback(GLenum a0, GLuint a1);
void glGenTransformFeedbacks(GLsizei a0, GLuint * a1);
GLboolean glIsTransformFeedback(GLuint a0);
void glPauseTransformFeedback(void);
void glResumeTransformFeedback(void);
void glGetProgramiv(GLuint a0, GLenum a1, GLint * a2);
void glGetVertexAttribPointerv(GLuint a0, GLenum a1, void ** a2);
void glGetVertexAttribdv(GLuint a0, GLenum a1, GLdouble * a2);
void glGetVertexAttribfv(GLuint a0, GLenum a1, GLfloat * a2);
void glGetVertexAttribiv(GLuint a0, GLenum a1, GLint * a2);
GLboolean glIsProgram(GLuint a0);
void glVertexAttrib1d(GLuint a0, GLdouble a1);
void glVertexAttrib1dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib1f(GLuint a0, GLfloat a1);
void glVertexAttrib1fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib1s(GLuint a0, GLshort a1);
void glVertexAttrib1sv(GLuint a0, const GLshort * a1);
void glVertexAttrib2d(GLuint a0, GLdouble a1, GLdouble a2);
void glVertexAttrib2dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib2f(GLuint a0, GLfloat a1, GLfloat a2);
void glVertexAttrib2fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib2s(GLuint a0, GLshort a1, GLshort a2);
void glVertexAttrib2sv(GLuint a0, const GLshort * a1);
void glVertexAttrib3d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3);
void glVertexAttrib3dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib3f(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3);
void glVertexAttrib3fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib3s(GLuint a0, GLshort a1, GLshort a2, GLshort a3);
void glVertexAttrib3sv(GLuint a0, const GLshort * a1);
void glVertexAttrib4d(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4);
void glVertexAttrib4dv(GLuint a0, const GLdouble * a1);
void glVertexAttrib4f(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glVertexAttrib4fv(GLuint a0, const GLfloat * a1);
void glVertexAttrib4s(GLuint a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4);
void glVertexAttrib4sv(GLuint a0, const GLshort * a1);
void glVertexAttrib4ubv(GLuint a0, const GLubyte * a1);
void glGetVertexAttribIiv(GLuint a0, GLenum a1, GLint * a2);
void glGetVertexAttribIuiv(GLuint a0, GLenum a1, GLuint * a2);
void glVertexAttribI1i(GLuint a0, GLint a1);
void glVertexAttribI1iv(GLuint a0, const GLint * a1);
void glVertexAttribI1ui(GLuint a0, GLuint a1);
void glVertexAttribI1uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI2i(GLuint a0, GLint a1, GLint a2);
void glVertexAttribI2iv(GLuint a0, const GLint * a1);
void glVertexAttribI2ui(GLuint a0, GLuint a1, GLuint a2);
void glVertexAttribI2uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI3i(GLuint a0, GLint a1, GLint a2, GLint a3);
void glVertexAttribI3iv(GLuint a0, const GLint * a1);
void glVertexAttribI3ui(GLuint a0, GLuint a1, GLuint a2, GLuint a3);
void glVertexAttribI3uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI4bv(GLuint a0, const GLbyte * a1);
void glVertexAttribI4i(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4);
void glVertexAttribI4iv(GLuint a0, const GLint * a1);
void glVertexAttribI4sv(GLuint a0, const GLshort * a1);
void glVertexAttribI4ubv(GLuint a0, const GLubyte * a1);
void glVertexAttribI4ui(GLuint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4);
void glVertexAttribI4uiv(GLuint a0, const GLuint * a1);
void glVertexAttribI4usv(GLuint a0, const GLushort * a1);
void glVertexAttribIPointer(GLuint a0, GLint a1, GLenum a2, GLsizei a3, const void * a4);
void glDisablei(GLenum a0, GLuint a1);
void glEnablei(GLenum a0, GLuint a1);
void glGetFloati_v(GLenum a0, GLuint a1, GLfloat * a2);
GLboolean glIsEnabledi(GLenum a0, GLuint a1);
void glScissorArrayv(GLuint a0, GLsizei a1, const GLint * a2);
void glScissorIndexed(GLuint a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4);
void glScissorIndexedv(GLuint a0, const GLint * a1);
void glViewportArrayv(GLuint a0, GLsizei a1, const GLfloat * a2);
void glViewportIndexedf(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glViewportIndexedfv(GLuint a0, const GLfloat * a1);
void glBlendEquationSeparate(GLenum a0, GLenum a1);
void glBlendFuncSeparate(GLenum a0, GLenum a1, GLenum a2, GLenum a3);
void glBlendEquation(GLenum a0);
void glCopyImageSubData(GLuint a0, GLenum a1, GLint a2, GLint a3, GLint a4, GLint a5, GLuint a6, GLenum a7, GLint a8, GLint a9, GLint a10, GLint a11, GLsizei a12, GLsizei a13, GLsizei a14);
void glBlendEquationSeparatei(GLuint a0, GLenum a1, GLenum a2);
void glBlendEquationi(GLuint a0, GLenum a1);
void glBlendFuncSeparatei(GLuint a0, GLenum a1, GLenum a2, GLenum a3, GLenum a4);
void glBlendFunci(GLuint a0, GLenum a1, GLenum a2);
void glColorMaski(GLuint a0, GLboolean a1, GLboolean a2, GLboolean a3, GLboolean a4);
void glDisablei(GLenum a0, GLuint a1);
void glEnablei(GLenum a0, GLuint a1);
GLboolean glIsEnabledi(GLenum a0, GLuint a1);
void glDrawElementsBaseVertex(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLint a4);
void glDrawElementsInstancedBaseVertex(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLint a5);
void glDrawRangeElementsBaseVertex(GLenum a0, GLuint a1, GLuint a2, GLsizei a3, GLenum a4, const void * a5, GLint a6);
void glMultiDrawElementsBaseVertex(GLenum a0, const GLsizei * a1, GLenum a2, const void *const* a3, GLsizei a4, const GLint * a5);
void glBindFramebuffer(GLenum a0, GLuint a1);
void glBindRenderbuffer(GLenum a0, GLuint a1);
GLenum glCheckFramebufferStatus(GLenum a0);
void glDeleteFramebuffers(GLsizei a0, const GLuint * a1);
void glDeleteRenderbuffers(GLsizei a0, const GLuint * a1);
void glFramebufferRenderbuffer(GLenum a0, GLenum a1, GLenum a2, GLuint a3);
void glFramebufferTexture2D(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4);
void glGenFramebuffers(GLsizei a0, GLuint * a1);
void glGenRenderbuffers(GLsizei a0, GLuint * a1);
void glGenerateMipmap(GLenum a0);
void glGetFramebufferAttachmentParameteriv(GLenum a0, GLenum a1, GLenum a2, GLint * a3);
void glGetRenderbufferParameteriv(GLenum a0, GLenum a1, GLint * a2);
GLboolean glIsFramebuffer(GLuint a0);
GLboolean glIsRenderbuffer(GLuint a0);
void glRenderbufferStorage(GLenum a0, GLenum a1, GLsizei a2, GLsizei a3);
void glFramebufferTexture(GLenum a0, GLenum a1, GLuint a2, GLint a3);
void glGetProgramBinary(GLuint a0, GLsizei a1, GLsizei * a2, GLenum * a3, void * a4);
void glProgramBinary(GLuint a0, GLenum a1, const void * a2, GLsizei a3);
void glGetBufferPointerv(GLenum a0, GLenum a1, void ** a2);
void * glMapBuffer(GLenum a0, GLenum a1);
GLboolean glUnmapBuffer(GLenum a0);
void glPrimitiveBoundingBox(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5, GLfloat a6, GLfloat a7);
void glMinSampleShading(GLfloat a0);
void glPatchParameteri(GLenum a0, GLint a1);
void glCompressedTexImage3D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLint a6, GLsizei a7, const void * a8);
void glCompressedTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLsizei a9, const void * a10);
void glCopyTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLsizei a7, GLsizei a8);
void glFramebufferTexture3D(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLint a5);
void glTexSubImage3D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLenum a9, const void * a10);
void glGetSamplerParameterIiv(GLuint a0, GLenum a1, GLint * a2);
void glGetSamplerParameterIuiv(GLuint a0, GLenum a1, GLuint * a2);
void glGetTexParameterIiv(GLenum a0, GLenum a1, GLint * a2);
void glGetTexParameterIuiv(GLenum a0, GLenum a1, GLuint * a2);
void glSamplerParameterIiv(GLuint a0, GLenum a1, const GLint * a2);
void glSamplerParameterIuiv(GLuint a0, GLenum a1, const GLuint * a2);
void glTexParameterIiv(GLenum a0, GLenum a1, const GLint * a2);
void glTexParameterIuiv(GLenum a0, GLenum a1, const GLuint * a2);
void glTexBuffer(GLenum a0, GLenum a1, GLuint a2);
void glTexBufferRange(GLenum a0, GLenum a1, GLuint a2, GLintptr a3, GLsizeiptr a4);
void glGetTexGenfv(GLenum a0, GLenum a1, GLfloat * a2);
void glGetTexGeniv(GLenum a0, GLenum a1, GLint * a2);
void glTexGenf(GLenum a0, GLenum a1, GLfloat a2);
void glTexGenfv(GLenum a0, GLenum a1, const GLfloat * a2);
void glTexGeni(GLenum a0, GLenum a1, GLint a2);
void glTexGeniv(GLenum a0, GLenum a1, const GLint * a2);
void glTexStorage3DMultisample(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLboolean a6);
void glTextureView(GLuint a0, GLenum a1, GLuint a2, GLenum a3, GLuint a4, GLuint a5, GLuint a6, GLuint a7);
void glBindVertexArray(GLuint a0);
void glDeleteVertexArrays(GLsizei a0, const GLuint * a1);
void glGenVertexArrays(GLsizei a0, GLuint * a1);
GLboolean glIsVertexArray(GLuint a0);
void glDisablei(GLenum a0, GLuint a1);
void glEnablei(GLenum a0, GLuint a1);
void glGetFloati_v(GLenum a0, GLuint a1, GLfloat * a2);
GLboolean glIsEnabledi(GLenum a0, GLuint a1);
void glScissorArrayv(GLuint a0, GLsizei a1, const GLint * a2);
void glScissorIndexed(GLuint a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4);
void glScissorIndexedv(GLuint a0, const GLint * a1);
void glViewportArrayv(GLuint a0, GLsizei a1, const GLfloat * a2);
void glViewportIndexedf(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4);
void glViewportIndexedfv(GLuint a0, const GLfloat * a1);
void glPointParameterf(GLenum a0, GLfloat a1);
void glPointParameterfv(GLenum a0, const GLfloat * a1);
void glAttachObjectARB(GLuint a0, GLuint a1);
GLuint glCreateProgramObjectARB(void);
GLuint glCreateShaderObjectARB(GLenum a0);
void glDeleteObjectARB(GLuint a0);
void glDetachObjectARB(GLuint a0, GLuint a1);
void glGetAttachedObjectsARB(GLuint a0, GLsizei a1, GLsizei* a2, GLuint* a3);
GLuint glGetHandleARB(GLenum a0);
void glGetInfoLogARB(GLuint a0, GLsizei a1, GLsizei* a2, GLchar* a3);
void glGetObjectParameterfvARB(GLuint a0, GLenum a1, GLfloat* a2);
void glGetObjectParameterivARB(GLuint a0, GLenum a1, GLint* a2);
void glUseProgramObjectARB(GLuint a0);
void glDepthRangeArraydvNV(GLuint a0, GLsizei a1, const GLdouble* a2);
void glDepthRangeIndexeddNV(GLuint a0, GLdouble a1, GLdouble a2);
void glDisableIndexedEXT(GLenum a0, GLuint a1);
void glEnableIndexedEXT(GLenum a0, GLuint a1);
void glGetBooleanIndexedvEXT(GLenum a0, GLuint a1, GLboolean* a2);
void glGetIntegerIndexedvEXT(GLenum a0, GLuint a1, GLint* a2);
GLboolean glIsEnabledIndexedEXT(GLenum a0, GLuint a1);
void glColorMaskIndexedEXT(GLuint a0, GLboolean a1, GLboolean a2, GLboolean a3, GLboolean a4);
void glDisableIndexedEXT(GLenum a0, GLuint a1);
void glEnableIndexedEXT(GLenum a0, GLuint a1);
void glGetBooleanIndexedvEXT(GLenum a0, GLuint a1, GLboolean* a2);
void glGetIntegerIndexedvEXT(GLenum a0, GLuint a1, GLint* a2);
GLboolean glIsEnabledIndexedEXT(GLenum a0, GLuint a1);
void glSamplePatternEXT(GLenum a0);
void glFramebufferTexture2DMultisampleEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLsizei a5);
void glActiveProgramEXT(GLuint a0);
GLuint glCreateShaderProgramEXT(GLenum a0, const GLchar* a1);
void glUseShaderProgramEXT(GLenum a0, GLuint a1);
void glActiveStencilFaceEXT(GLenum a0);
void glClearColorIiEXT(GLint a0, GLint a1, GLint a2, GLint a3);
void glClearColorIuiEXT(GLuint a0, GLuint a1, GLuint a2, GLuint a3);
void glBindBufferOffsetEXT(GLenum a0, GLuint a1, GLuint a2, GLintptr a3);
void glBlendBarrierKHR(void);
void glDepthRangeArrayfvOES(GLuint a0, GLsizei a1, const GLfloat* a2);
void glDepthRangeIndexedfOES(GLuint a0, GLfloat a1, GLfloat a2);
} }

extern "C" {
void glMultiDrawArraysIndirectAMD(GLenum a0, const void * a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_AMD_multi_draw_indirect") && !tglmt::CoreFnAvailable("glMultiDrawArraysIndirect")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawArraysIndirect(a0, a1, a2, a3); }
void glMultiDrawElementsIndirectAMD(GLenum a0, GLenum a1, const void * a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_AMD_multi_draw_indirect") && !tglmt::CoreFnAvailable("glMultiDrawElementsIndirect")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawElementsIndirect(a0, a1, a2, a3, a4); }
void glBlitFramebufferANGLE(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLint a7, GLbitfield a8, GLenum a9) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ANGLE_framebuffer_blit") && !tglmt::CoreFnAvailable("glBlitFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlitFramebuffer(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
void glRenderbufferStorageMultisampleANGLE(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ANGLE_framebuffer_multisample") && !tglmt::CoreFnAvailable("glRenderbufferStorageMultisample")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glRenderbufferStorageMultisample(a0, a1, a2, a3, a4); }
void glDrawArraysInstancedANGLE(GLenum a0, GLint a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ANGLE_instanced_arrays") && !tglmt::CoreFnAvailable("glDrawArraysInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawArraysInstanced(a0, a1, a2, a3); }
void glDrawElementsInstancedANGLE(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ANGLE_instanced_arrays") && !tglmt::CoreFnAvailable("glDrawElementsInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstanced(a0, a1, a2, a3, a4); }
void glVertexAttribDivisorANGLE(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ANGLE_instanced_arrays") && !tglmt::CoreFnAvailable("glVertexAttribDivisor")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribDivisor(a0, a1); }
void glFlushMappedBufferRangeAPPLE(GLenum a0, GLintptr a1, GLsizeiptr a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_flush_buffer_range") && !tglmt::CoreFnAvailable("glFlushMappedBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFlushMappedBufferRange(a0, a1, a2); }
void glRenderbufferStorageMultisampleAPPLE(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_framebuffer_multisample") && !tglmt::CoreFnAvailable("glRenderbufferStorageMultisample")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glRenderbufferStorageMultisample(a0, a1, a2, a3, a4); }
GLenum glClientWaitSyncAPPLE(GLsync a0, GLbitfield a1, GLuint64 a2) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glClientWaitSync")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glClientWaitSync(a0, a1, a2); }
void glDeleteSyncAPPLE(GLsync a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glDeleteSync")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteSync(a0); }
GLsync glFenceSyncAPPLE(GLenum a0, GLbitfield a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLsync)0; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glFenceSync")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLsync)0; }
return tglmt::gl::glFenceSync(a0, a1); }
void glGetInteger64vAPPLE(GLenum a0, GLint64 * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glGetInteger64v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetInteger64v(a0, a1); }
void glGetSyncivAPPLE(GLsync a0, GLenum a1, GLsizei a2, GLsizei * a3, GLint * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glGetSynciv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetSynciv(a0, a1, a2, a3, a4); }
GLboolean glIsSyncAPPLE(GLsync a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glIsSync")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsSync(a0); }
void glWaitSyncAPPLE(GLsync a0, GLbitfield a1, GLuint64 a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_sync") && !tglmt::CoreFnAvailable("glWaitSync")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWaitSync(a0, a1, a2); }
void glBindVertexArrayAPPLE(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_vertex_array_object") && !tglmt::CoreFnAvailable("glBindVertexArray")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindVertexArray(a0); }
void glDeleteVertexArraysAPPLE(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_vertex_array_object") && !tglmt::CoreFnAvailable("glDeleteVertexArrays")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteVertexArrays(a0, a1); }
void glGenVertexArraysAPPLE(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_vertex_array_object") && !tglmt::CoreFnAvailable("glGenVertexArrays")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenVertexArrays(a0, a1); }
GLboolean glIsVertexArrayAPPLE(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_APPLE_vertex_array_object") && !tglmt::CoreFnAvailable("glIsVertexArray")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsVertexArray(a0); }
void glPrimitiveBoundingBoxARB(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5, GLfloat a6, GLfloat a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_ES3_2_compatibility") && !tglmt::CoreFnAvailable("glPrimitiveBoundingBox")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPrimitiveBoundingBox(a0, a1, a2, a3, a4, a5, a6, a7); }
void glClampColorARB(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_color_buffer_float") && !tglmt::CoreFnAvailable("glClampColor")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClampColor(a0, a1); }
void glDispatchComputeGroupSizeARB(GLuint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4, GLuint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_compute_variable_group_size") && !tglmt::CoreFnAvailable("glDispatchComputeGroupSize")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDispatchComputeGroupSize(a0, a1, a2, a3, a4, a5); }
void glDebugMessageCallbackARB(GLDEBUGPROC a0, const void * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_debug_output") && !tglmt::CoreFnAvailable("glDebugMessageCallback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDebugMessageCallback(a0, a1); }
void glDebugMessageControlARB(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, const GLuint * a4, GLboolean a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_debug_output") && !tglmt::CoreFnAvailable("glDebugMessageControl")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDebugMessageControl(a0, a1, a2, a3, a4, a5); }
void glDebugMessageInsertARB(GLenum a0, GLenum a1, GLuint a2, GLenum a3, GLsizei a4, const GLchar * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_debug_output") && !tglmt::CoreFnAvailable("glDebugMessageInsert")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDebugMessageInsert(a0, a1, a2, a3, a4, a5); }
GLuint glGetDebugMessageLogARB(GLuint a0, GLsizei a1, GLenum * a2, GLenum * a3, GLuint * a4, GLenum * a5, GLsizei * a6, GLchar * a7) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_debug_output") && !tglmt::CoreFnAvailable("glGetDebugMessageLog")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glGetDebugMessageLog(a0, a1, a2, a3, a4, a5, a6, a7); }
void glDrawBuffersARB(GLsizei a0, const GLenum * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_buffers") && !tglmt::CoreFnAvailable("glDrawBuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawBuffers(a0, a1); }
void glBlendEquationSeparateiARB(GLuint a0, GLenum a1, GLenum a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_buffers_blend") && !tglmt::CoreFnAvailable("glBlendEquationSeparatei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationSeparatei(a0, a1, a2); }
void glBlendEquationiARB(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_buffers_blend") && !tglmt::CoreFnAvailable("glBlendEquationi")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationi(a0, a1); }
void glBlendFuncSeparateiARB(GLuint a0, GLenum a1, GLenum a2, GLenum a3, GLenum a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_buffers_blend") && !tglmt::CoreFnAvailable("glBlendFuncSeparatei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFuncSeparatei(a0, a1, a2, a3, a4); }
void glBlendFunciARB(GLuint a0, GLenum a1, GLenum a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_buffers_blend") && !tglmt::CoreFnAvailable("glBlendFunci")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFunci(a0, a1, a2); }
void glDrawArraysInstancedARB(GLenum a0, GLint a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_instanced") && !tglmt::CoreFnAvailable("glDrawArraysInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawArraysInstanced(a0, a1, a2, a3); }
void glDrawElementsInstancedARB(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_draw_instanced") && !tglmt::CoreFnAvailable("glDrawElementsInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstanced(a0, a1, a2, a3, a4); }
GLboolean glIsProgramARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_fragment_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::CoreFnAvailable("glIsProgram")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsProgram(a0); }
void glFramebufferTextureARB(GLenum a0, GLenum a1, GLuint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_geometry_shader4") && !tglmt::CoreFnAvailable("glFramebufferTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture(a0, a1, a2, a3); }
void glFramebufferTextureFaceARB(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLenum a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_geometry_shader4") && !tglmt::CoreFnAvailable("glFramebufferTextureFace")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTextureFace(a0, a1, a2, a3, a4); }
void glFramebufferTextureLayerARB(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_geometry_shader4") && !tglmt::CoreFnAvailable("glFramebufferTextureLayer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTextureLayer(a0, a1, a2, a3, a4); }
void glProgramParameteriARB(GLuint a0, GLenum a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_geometry_shader4") && !tglmt::CoreFnAvailable("glProgramParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramParameteri(a0, a1, a2); }
void glSpecializeShaderARB(GLuint a0, const GLchar * a1, GLuint a2, const GLuint * a3, const GLuint * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_gl_spirv") && !tglmt::CoreFnAvailable("glSpecializeShader")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSpecializeShader(a0, a1, a2, a3, a4); }
void glMultiDrawArraysIndirectCountARB(GLenum a0, const void * a1, GLintptr a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_indirect_parameters") && !tglmt::CoreFnAvailable("glMultiDrawArraysIndirectCount")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawArraysIndirectCount(a0, a1, a2, a3, a4); }
void glMultiDrawElementsIndirectCountARB(GLenum a0, GLenum a1, const void * a2, GLintptr a3, GLsizei a4, GLsizei a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_indirect_parameters") && !tglmt::CoreFnAvailable("glMultiDrawElementsIndirectCount")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawElementsIndirectCount(a0, a1, a2, a3, a4, a5); }
void glVertexAttribDivisorARB(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_instanced_arrays") && !tglmt::CoreFnAvailable("glVertexAttribDivisor")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribDivisor(a0, a1); }
void glSampleCoverageARB(GLfloat a0, GLboolean a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multisample") && !tglmt::CoreFnAvailable("glSampleCoverage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSampleCoverage(a0, a1); }
void glActiveTextureARB(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glActiveTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glActiveTexture(a0); }
void glClientActiveTextureARB(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glClientActiveTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClientActiveTexture(a0); }
void glMultiTexCoord1dARB(GLenum a0, GLdouble a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1d(a0, a1); }
void glMultiTexCoord1dvARB(GLenum a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1dv(a0, a1); }
void glMultiTexCoord1fARB(GLenum a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1f(a0, a1); }
void glMultiTexCoord1fvARB(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1fv(a0, a1); }
void glMultiTexCoord1iARB(GLenum a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1i(a0, a1); }
void glMultiTexCoord1ivARB(GLenum a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1iv(a0, a1); }
void glMultiTexCoord1sARB(GLenum a0, GLshort a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1s(a0, a1); }
void glMultiTexCoord1svARB(GLenum a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord1sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord1sv(a0, a1); }
void glMultiTexCoord2dARB(GLenum a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2d(a0, a1, a2); }
void glMultiTexCoord2dvARB(GLenum a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2dv(a0, a1); }
void glMultiTexCoord2fARB(GLenum a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2f(a0, a1, a2); }
void glMultiTexCoord2fvARB(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2fv(a0, a1); }
void glMultiTexCoord2iARB(GLenum a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2i(a0, a1, a2); }
void glMultiTexCoord2ivARB(GLenum a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2iv(a0, a1); }
void glMultiTexCoord2sARB(GLenum a0, GLshort a1, GLshort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2s(a0, a1, a2); }
void glMultiTexCoord2svARB(GLenum a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord2sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord2sv(a0, a1); }
void glMultiTexCoord3dARB(GLenum a0, GLdouble a1, GLdouble a2, GLdouble a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3d(a0, a1, a2, a3); }
void glMultiTexCoord3dvARB(GLenum a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3dv(a0, a1); }
void glMultiTexCoord3fARB(GLenum a0, GLfloat a1, GLfloat a2, GLfloat a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3f(a0, a1, a2, a3); }
void glMultiTexCoord3fvARB(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3fv(a0, a1); }
void glMultiTexCoord3iARB(GLenum a0, GLint a1, GLint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3i(a0, a1, a2, a3); }
void glMultiTexCoord3ivARB(GLenum a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3iv(a0, a1); }
void glMultiTexCoord3sARB(GLenum a0, GLshort a1, GLshort a2, GLshort a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3s(a0, a1, a2, a3); }
void glMultiTexCoord3svARB(GLenum a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord3sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord3sv(a0, a1); }
void glMultiTexCoord4dARB(GLenum a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4d(a0, a1, a2, a3, a4); }
void glMultiTexCoord4dvARB(GLenum a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4dv(a0, a1); }
void glMultiTexCoord4fARB(GLenum a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4f(a0, a1, a2, a3, a4); }
void glMultiTexCoord4fvARB(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4fv(a0, a1); }
void glMultiTexCoord4iARB(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4i(a0, a1, a2, a3, a4); }
void glMultiTexCoord4ivARB(GLenum a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4iv(a0, a1); }
void glMultiTexCoord4sARB(GLenum a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4s(a0, a1, a2, a3, a4); }
void glMultiTexCoord4svARB(GLenum a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_multitexture") && !tglmt::CoreFnAvailable("glMultiTexCoord4sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiTexCoord4sv(a0, a1); }
void glBeginQueryARB(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glBeginQuery")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBeginQuery(a0, a1); }
void glDeleteQueriesARB(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glDeleteQueries")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteQueries(a0, a1); }
void glEndQueryARB(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glEndQuery")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEndQuery(a0); }
void glGenQueriesARB(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glGenQueries")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenQueries(a0, a1); }
void glGetQueryObjectivARB(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glGetQueryObjectiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryObjectiv(a0, a1, a2); }
void glGetQueryObjectuivARB(GLuint a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glGetQueryObjectuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryObjectuiv(a0, a1, a2); }
void glGetQueryivARB(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glGetQueryiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryiv(a0, a1, a2); }
GLboolean glIsQueryARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_occlusion_query") && !tglmt::CoreFnAvailable("glIsQuery")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsQuery(a0); }
void glMaxShaderCompilerThreadsARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_parallel_shader_compile") && !tglmt::CoreFnAvailable("glMaxShaderCompilerThreads")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMaxShaderCompilerThreads(a0); }
void glPointParameterfARB(GLenum a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_point_parameters") && !tglmt::CoreFnAvailable("glPointParameterf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameterf(a0, a1); }
void glPointParameterfvARB(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_point_parameters") && !tglmt::CoreFnAvailable("glPointParameterfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameterfv(a0, a1); }
GLenum glGetGraphicsResetStatusARB(void) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetGraphicsResetStatus")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glGetGraphicsResetStatus(); }
void glGetnColorTableARB(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnColorTable")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnColorTable(a0, a1, a2, a3, a4); }
void glGetnCompressedTexImageARB(GLenum a0, GLint a1, GLsizei a2, void * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnCompressedTexImage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnCompressedTexImage(a0, a1, a2, a3); }
void glGetnConvolutionFilterARB(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnConvolutionFilter")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnConvolutionFilter(a0, a1, a2, a3, a4); }
void glGetnHistogramARB(GLenum a0, GLboolean a1, GLenum a2, GLenum a3, GLsizei a4, void * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnHistogram")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnHistogram(a0, a1, a2, a3, a4, a5); }
void glGetnMapdvARB(GLenum a0, GLenum a1, GLsizei a2, GLdouble * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnMapdv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnMapdv(a0, a1, a2, a3); }
void glGetnMapfvARB(GLenum a0, GLenum a1, GLsizei a2, GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnMapfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnMapfv(a0, a1, a2, a3); }
void glGetnMapivARB(GLenum a0, GLenum a1, GLsizei a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnMapiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnMapiv(a0, a1, a2, a3); }
void glGetnMinmaxARB(GLenum a0, GLboolean a1, GLenum a2, GLenum a3, GLsizei a4, void * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnMinmax")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnMinmax(a0, a1, a2, a3, a4, a5); }
void glGetnPixelMapfvARB(GLenum a0, GLsizei a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnPixelMapfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnPixelMapfv(a0, a1, a2); }
void glGetnPixelMapuivARB(GLenum a0, GLsizei a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnPixelMapuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnPixelMapuiv(a0, a1, a2); }
void glGetnPixelMapusvARB(GLenum a0, GLsizei a1, GLushort * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnPixelMapusv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnPixelMapusv(a0, a1, a2); }
void glGetnPolygonStippleARB(GLsizei a0, GLubyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnPolygonStipple")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnPolygonStipple(a0, a1); }
void glGetnSeparableFilterARB(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, void * a4, GLsizei a5, void * a6, void * a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnSeparableFilter")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnSeparableFilter(a0, a1, a2, a3, a4, a5, a6, a7); }
void glGetnTexImageARB(GLenum a0, GLint a1, GLenum a2, GLenum a3, GLsizei a4, void * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnTexImage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnTexImage(a0, a1, a2, a3, a4, a5); }
void glGetnUniformdvARB(GLuint a0, GLint a1, GLsizei a2, GLdouble * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnUniformdv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformdv(a0, a1, a2, a3); }
void glGetnUniformfvARB(GLuint a0, GLint a1, GLsizei a2, GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnUniformfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformfv(a0, a1, a2, a3); }
void glGetnUniformivARB(GLuint a0, GLint a1, GLsizei a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnUniformiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformiv(a0, a1, a2, a3); }
void glGetnUniformuivARB(GLuint a0, GLint a1, GLsizei a2, GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glGetnUniformuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformuiv(a0, a1, a2, a3); }
void glReadnPixelsARB(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, GLsizei a6, void * a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_robustness") && !tglmt::CoreFnAvailable("glReadnPixels")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glReadnPixels(a0, a1, a2, a3, a4, a5, a6, a7); }
void glMinSampleShadingARB(GLfloat a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_sample_shading") && !tglmt::CoreFnAvailable("glMinSampleShading")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMinSampleShading(a0); }
void glCompileShaderARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glCompileShader")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompileShader(a0); }
void glGetActiveUniformARB(GLuint a0, GLuint a1, GLsizei a2, GLsizei * a3, GLint * a4, GLenum * a5, GLchar * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetActiveUniform")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetActiveUniform(a0, a1, a2, a3, a4, a5, a6); }
void glGetShaderSourceARB(GLuint a0, GLsizei a1, GLsizei * a2, GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetShaderSource")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetShaderSource(a0, a1, a2, a3); }
GLint glGetUniformLocationARB(GLuint a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLint)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetUniformLocation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLint)0; }
return tglmt::gl::glGetUniformLocation(a0, a1); }
void glGetUniformfvARB(GLuint a0, GLint a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetUniformfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetUniformfv(a0, a1, a2); }
void glGetUniformivARB(GLuint a0, GLint a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetUniformiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetUniformiv(a0, a1, a2); }
void glLinkProgramARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glLinkProgram")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glLinkProgram(a0); }
void glShaderSourceARB(GLuint a0, GLsizei a1, const GLchar ** a2, const GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glShaderSource")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glShaderSource(a0, a1, a2, a3); }
void glUniform1fARB(GLint a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform1f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform1f(a0, a1); }
void glUniform1fvARB(GLint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform1fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform1fv(a0, a1, a2); }
void glUniform1iARB(GLint a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform1i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform1i(a0, a1); }
void glUniform1ivARB(GLint a0, GLsizei a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform1iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform1iv(a0, a1, a2); }
void glUniform2fARB(GLint a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform2f(a0, a1, a2); }
void glUniform2fvARB(GLint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform2fv(a0, a1, a2); }
void glUniform2iARB(GLint a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform2i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform2i(a0, a1, a2); }
void glUniform2ivARB(GLint a0, GLsizei a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform2iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform2iv(a0, a1, a2); }
void glUniform3fARB(GLint a0, GLfloat a1, GLfloat a2, GLfloat a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform3f(a0, a1, a2, a3); }
void glUniform3fvARB(GLint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform3fv(a0, a1, a2); }
void glUniform3iARB(GLint a0, GLint a1, GLint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform3i(a0, a1, a2, a3); }
void glUniform3ivARB(GLint a0, GLsizei a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform3iv(a0, a1, a2); }
void glUniform4fARB(GLint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform4f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform4f(a0, a1, a2, a3, a4); }
void glUniform4fvARB(GLint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform4fv(a0, a1, a2); }
void glUniform4iARB(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform4i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform4i(a0, a1, a2, a3, a4); }
void glUniform4ivARB(GLint a0, GLsizei a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniform4iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform4iv(a0, a1, a2); }
void glUniformMatrix2fvARB(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniformMatrix2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix2fv(a0, a1, a2, a3); }
void glUniformMatrix3fvARB(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniformMatrix3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix3fv(a0, a1, a2, a3); }
void glUniformMatrix4fvARB(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUniformMatrix4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix4fv(a0, a1, a2, a3); }
void glValidateProgramARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glValidateProgram")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glValidateProgram(a0); }
void glTexBufferARB(GLenum a0, GLenum a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_buffer_object") && !tglmt::CoreFnAvailable("glTexBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexBuffer(a0, a1, a2); }
void glCompressedTexImage1DARB(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLint a4, GLsizei a5, const void * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glCompressedTexImage1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexImage1D(a0, a1, a2, a3, a4, a5, a6); }
void glCompressedTexImage2DARB(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLint a5, GLsizei a6, const void * a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glCompressedTexImage2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexImage2D(a0, a1, a2, a3, a4, a5, a6, a7); }
void glCompressedTexImage3DARB(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLint a6, GLsizei a7, const void * a8) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glCompressedTexImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
void glCompressedTexSubImage1DARB(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLenum a4, GLsizei a5, const void * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glCompressedTexSubImage1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexSubImage1D(a0, a1, a2, a3, a4, a5, a6); }
void glCompressedTexSubImage2DARB(GLenum a0, GLint a1, GLint a2, GLint a3, GLsizei a4, GLsizei a5, GLenum a6, GLsizei a7, const void * a8) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glCompressedTexSubImage2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexSubImage2D(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
void glCompressedTexSubImage3DARB(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLsizei a9, const void * a10) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glCompressedTexSubImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexSubImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void glGetCompressedTexImageARB(GLenum a0, GLint a1, void * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_texture_compression") && !tglmt::CoreFnAvailable("glGetCompressedTexImage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetCompressedTexImage(a0, a1, a2); }
void glLoadTransposeMatrixdARB(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_transpose_matrix") && !tglmt::CoreFnAvailable("glLoadTransposeMatrixd")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glLoadTransposeMatrixd(a0); }
void glLoadTransposeMatrixfARB(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_transpose_matrix") && !tglmt::CoreFnAvailable("glLoadTransposeMatrixf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glLoadTransposeMatrixf(a0); }
void glMultTransposeMatrixdARB(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_transpose_matrix") && !tglmt::CoreFnAvailable("glMultTransposeMatrixd")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultTransposeMatrixd(a0); }
void glMultTransposeMatrixfARB(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_transpose_matrix") && !tglmt::CoreFnAvailable("glMultTransposeMatrixf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultTransposeMatrixf(a0); }
void glBindBufferARB(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glBindBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindBuffer(a0, a1); }
void glBufferDataARB(GLenum a0, GLsizeiptr a1, const void * a2, GLenum a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glBufferData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBufferData(a0, a1, a2, a3); }
void glBufferSubDataARB(GLenum a0, GLintptr a1, GLsizeiptr a2, const void * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glBufferSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBufferSubData(a0, a1, a2, a3); }
void glDeleteBuffersARB(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glDeleteBuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteBuffers(a0, a1); }
void glGenBuffersARB(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glGenBuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenBuffers(a0, a1); }
void glGetBufferParameterivARB(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glGetBufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetBufferParameteriv(a0, a1, a2); }
void glGetBufferPointervARB(GLenum a0, GLenum a1, void ** a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glGetBufferPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetBufferPointerv(a0, a1, a2); }
void glGetBufferSubDataARB(GLenum a0, GLintptr a1, GLsizeiptr a2, void * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glGetBufferSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetBufferSubData(a0, a1, a2, a3); }
GLboolean glIsBufferARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glIsBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsBuffer(a0); }
void * glMapBufferARB(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return (void *)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glMapBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (void *)0; }
return tglmt::gl::glMapBuffer(a0, a1); }
GLboolean glUnmapBufferARB(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_buffer_object") && !tglmt::CoreFnAvailable("glUnmapBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glUnmapBuffer(a0); }
void glDisableVertexAttribArrayARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glDisableVertexAttribArray")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDisableVertexAttribArray(a0); }
void glEnableVertexAttribArrayARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glEnableVertexAttribArray")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEnableVertexAttribArray(a0); }
void glGetVertexAttribPointervARB(GLuint a0, GLenum a1, void ** a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glGetVertexAttribPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribPointerv(a0, a1, a2); }
void glGetVertexAttribdvARB(GLuint a0, GLenum a1, GLdouble * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glGetVertexAttribdv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribdv(a0, a1, a2); }
void glGetVertexAttribfvARB(GLuint a0, GLenum a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glGetVertexAttribfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribfv(a0, a1, a2); }
void glGetVertexAttribivARB(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glGetVertexAttribiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribiv(a0, a1, a2); }
void glVertexAttrib1dARB(GLuint a0, GLdouble a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib1d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1d(a0, a1); }
void glVertexAttrib1dvARB(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib1dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1dv(a0, a1); }
void glVertexAttrib1fARB(GLuint a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib1f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1f(a0, a1); }
void glVertexAttrib1fvARB(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib1fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1fv(a0, a1); }
void glVertexAttrib1sARB(GLuint a0, GLshort a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib1s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1s(a0, a1); }
void glVertexAttrib1svARB(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib1sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1sv(a0, a1); }
void glVertexAttrib2dARB(GLuint a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2d(a0, a1, a2); }
void glVertexAttrib2dvARB(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2dv(a0, a1); }
void glVertexAttrib2fARB(GLuint a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2f(a0, a1, a2); }
void glVertexAttrib2fvARB(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2fv(a0, a1); }
void glVertexAttrib2sARB(GLuint a0, GLshort a1, GLshort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib2s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2s(a0, a1, a2); }
void glVertexAttrib2svARB(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib2sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2sv(a0, a1); }
void glVertexAttrib3dARB(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3d(a0, a1, a2, a3); }
void glVertexAttrib3dvARB(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3dv(a0, a1); }
void glVertexAttrib3fARB(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3f(a0, a1, a2, a3); }
void glVertexAttrib3fvARB(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3fv(a0, a1); }
void glVertexAttrib3sARB(GLuint a0, GLshort a1, GLshort a2, GLshort a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib3s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3s(a0, a1, a2, a3); }
void glVertexAttrib3svARB(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib3sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3sv(a0, a1); }
void glVertexAttrib4NbvARB(GLuint a0, const GLbyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Nbv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Nbv(a0, a1); }
void glVertexAttrib4NivARB(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Niv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Niv(a0, a1); }
void glVertexAttrib4NsvARB(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Nsv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Nsv(a0, a1); }
void glVertexAttrib4NubARB(GLuint a0, GLubyte a1, GLubyte a2, GLubyte a3, GLubyte a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Nub")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Nub(a0, a1, a2, a3, a4); }
void glVertexAttrib4NubvARB(GLuint a0, const GLubyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Nubv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Nubv(a0, a1); }
void glVertexAttrib4NuivARB(GLuint a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Nuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Nuiv(a0, a1); }
void glVertexAttrib4NusvARB(GLuint a0, const GLushort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4Nusv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4Nusv(a0, a1); }
void glVertexAttrib4bvARB(GLuint a0, const GLbyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4bv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4bv(a0, a1); }
void glVertexAttrib4dARB(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4d(a0, a1, a2, a3, a4); }
void glVertexAttrib4dvARB(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4dv(a0, a1); }
void glVertexAttrib4fARB(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4f(a0, a1, a2, a3, a4); }
void glVertexAttrib4fvARB(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4fv(a0, a1); }
void glVertexAttrib4ivARB(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4iv(a0, a1); }
void glVertexAttrib4sARB(GLuint a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4s(a0, a1, a2, a3, a4); }
void glVertexAttrib4svARB(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4sv(a0, a1); }
void glVertexAttrib4ubvARB(GLuint a0, const GLubyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4ubv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4ubv(a0, a1); }
void glVertexAttrib4uivARB(GLuint a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4uiv(a0, a1); }
void glVertexAttrib4usvARB(GLuint a0, const GLushort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttrib4usv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4usv(a0, a1); }
void glVertexAttribPointerARB(GLuint a0, GLint a1, GLenum a2, GLboolean a3, GLsizei a4, const void * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_program") && !tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glVertexAttribPointer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribPointer(a0, a1, a2, a3, a4, a5); }
void glBindAttribLocationARB(GLuint a0, GLuint a1, const GLchar * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glBindAttribLocation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindAttribLocation(a0, a1, a2); }
void glGetActiveAttribARB(GLuint a0, GLuint a1, GLsizei a2, GLsizei * a3, GLint * a4, GLenum * a5, GLchar * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glGetActiveAttrib")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetActiveAttrib(a0, a1, a2, a3, a4, a5, a6); }
GLint glGetAttribLocationARB(GLuint a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLint)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_vertex_shader") && !tglmt::CoreFnAvailable("glGetAttribLocation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLint)0; }
return tglmt::gl::glGetAttribLocation(a0, a1); }
void glWindowPos2dARB(GLdouble a0, GLdouble a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2d(a0, a1); }
void glWindowPos2dvARB(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2dv(a0); }
void glWindowPos2fARB(GLfloat a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2f(a0, a1); }
void glWindowPos2fvARB(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2fv(a0); }
void glWindowPos2iARB(GLint a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2i(a0, a1); }
void glWindowPos2ivARB(const GLint * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2iv(a0); }
void glWindowPos2sARB(GLshort a0, GLshort a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2s(a0, a1); }
void glWindowPos2svARB(const GLshort * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2sv(a0); }
void glWindowPos3dARB(GLdouble a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3d(a0, a1, a2); }
void glWindowPos3dvARB(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3dv(a0); }
void glWindowPos3fARB(GLfloat a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3f(a0, a1, a2); }
void glWindowPos3fvARB(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3fv(a0); }
void glWindowPos3iARB(GLint a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3i(a0, a1, a2); }
void glWindowPos3ivARB(const GLint * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3iv(a0); }
void glWindowPos3sARB(GLshort a0, GLshort a1, GLshort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3s(a0, a1, a2); }
void glWindowPos3svARB(const GLshort * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3sv(a0); }
void glDrawBuffersATI(GLsizei a0, const GLenum * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ATI_draw_buffers") && !tglmt::CoreFnAvailable("glDrawBuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawBuffers(a0, a1); }
void glStencilFuncSeparateATI(GLenum a0, GLenum a1, GLint a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ATI_separate_stencil") && !tglmt::CoreFnAvailable("glStencilFuncSeparate")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glStencilFuncSeparate(a0, a1, a2, a3); }
void glStencilOpSeparateATI(GLenum a0, GLenum a1, GLenum a2, GLenum a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ATI_separate_stencil") && !tglmt::CoreFnAvailable("glStencilOpSeparate")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glStencilOpSeparate(a0, a1, a2, a3); }
void glDrawArraysInstancedBaseInstanceEXT(GLenum a0, GLint a1, GLsizei a2, GLsizei a3, GLuint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_base_instance") && !tglmt::CoreFnAvailable("glDrawArraysInstancedBaseInstance")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawArraysInstancedBaseInstance(a0, a1, a2, a3, a4); }
void glDrawElementsInstancedBaseInstanceEXT(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLuint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_base_instance") && !tglmt::CoreFnAvailable("glDrawElementsInstancedBaseInstance")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstancedBaseInstance(a0, a1, a2, a3, a4, a5); }
void glDrawElementsInstancedBaseVertexBaseInstanceEXT(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLint a5, GLuint a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_base_instance") && !tglmt::CoreFnAvailable("glDrawElementsInstancedBaseVertexBaseInstance")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstancedBaseVertexBaseInstance(a0, a1, a2, a3, a4, a5, a6); }
void glBlendColorEXT(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_color") && !tglmt::CoreFnAvailable("glBlendColor")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendColor(a0, a1, a2, a3); }
void glBlendEquationSeparateEXT(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_equation_separate") && !tglmt::CoreFnAvailable("glBlendEquationSeparate")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationSeparate(a0, a1); }
void glBindFragDataLocationEXT(GLuint a0, GLuint a1, const GLchar * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_func_extended") && !tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glBindFragDataLocation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindFragDataLocation(a0, a1, a2); }
void glBindFragDataLocationIndexedEXT(GLuint a0, GLuint a1, GLuint a2, const GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_func_extended") && !tglmt::CoreFnAvailable("glBindFragDataLocationIndexed")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindFragDataLocationIndexed(a0, a1, a2, a3); }
GLint glGetFragDataIndexEXT(GLuint a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLint)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_func_extended") && !tglmt::CoreFnAvailable("glGetFragDataIndex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLint)0; }
return tglmt::gl::glGetFragDataIndex(a0, a1); }
GLint glGetProgramResourceLocationIndexEXT(GLuint a0, GLenum a1, const GLchar * a2) {
if (!tglmt::Context::CurrentPtr()) { return (GLint)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_func_extended") && !tglmt::CoreFnAvailable("glGetProgramResourceLocationIndex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLint)0; }
return tglmt::gl::glGetProgramResourceLocationIndex(a0, a1, a2); }
void glBlendFuncSeparateEXT(GLenum a0, GLenum a1, GLenum a2, GLenum a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_func_separate") && !tglmt::CoreFnAvailable("glBlendFuncSeparate")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFuncSeparate(a0, a1, a2, a3); }
void glBlendEquationEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_blend_minmax") && !tglmt::CoreFnAvailable("glBlendEquation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquation(a0); }
void glBufferStorageEXT(GLenum a0, GLsizeiptr a1, const void * a2, GLbitfield a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_buffer_storage") && !tglmt::CoreFnAvailable("glBufferStorage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBufferStorage(a0, a1, a2, a3); }
void glClearTexImageEXT(GLuint a0, GLint a1, GLenum a2, GLenum a3, const void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_clear_texture") && !tglmt::CoreFnAvailable("glClearTexImage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClearTexImage(a0, a1, a2, a3, a4); }
void glClearTexSubImageEXT(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLenum a9, const void * a10) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_clear_texture") && !tglmt::CoreFnAvailable("glClearTexSubImage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClearTexSubImage(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void glClipControlEXT(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_clip_control") && !tglmt::CoreFnAvailable("glClipControl")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClipControl(a0, a1); }
void glCopyImageSubDataEXT(GLuint a0, GLenum a1, GLint a2, GLint a3, GLint a4, GLint a5, GLuint a6, GLenum a7, GLint a8, GLint a9, GLint a10, GLint a11, GLsizei a12, GLsizei a13, GLsizei a14) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_copy_image") && !tglmt::CoreFnAvailable("glCopyImageSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyImageSubData(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14); }
void glCopyTexImage1DEXT(GLenum a0, GLint a1, GLenum a2, GLint a3, GLint a4, GLsizei a5, GLint a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_copy_texture") && !tglmt::CoreFnAvailable("glCopyTexImage1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyTexImage1D(a0, a1, a2, a3, a4, a5, a6); }
void glCopyTexImage2DEXT(GLenum a0, GLint a1, GLenum a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLint a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_copy_texture") && !tglmt::CoreFnAvailable("glCopyTexImage2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyTexImage2D(a0, a1, a2, a3, a4, a5, a6, a7); }
void glCopyTexSubImage1DEXT(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_copy_texture") && !tglmt::CoreFnAvailable("glCopyTexSubImage1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyTexSubImage1D(a0, a1, a2, a3, a4, a5); }
void glCopyTexSubImage2DEXT(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLsizei a6, GLsizei a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_copy_texture") && !tglmt::CoreFnAvailable("glCopyTexSubImage2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyTexSubImage2D(a0, a1, a2, a3, a4, a5, a6, a7); }
void glCopyTexSubImage3DEXT(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLsizei a7, GLsizei a8) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_copy_texture") && !tglmt::CoreFnAvailable("glCopyTexSubImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyTexSubImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
void glGetObjectLabelEXT(GLenum a0, GLuint a1, GLsizei a2, GLsizei * a3, GLchar * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_debug_label") && !tglmt::CoreFnAvailable("glGetObjectLabel")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetObjectLabel(a0, a1, a2, a3, a4); }
void glLabelObjectEXT(GLenum a0, GLuint a1, GLsizei a2, const GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_debug_label") && !tglmt::CoreFnAvailable("glLabelObject")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glLabelObject(a0, a1, a2, a3); }
void glInsertEventMarkerEXT(GLsizei a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_debug_marker") && !tglmt::CoreFnAvailable("glInsertEventMarker")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glInsertEventMarker(a0, a1); }
void glPopGroupMarkerEXT(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_debug_marker") && !tglmt::CoreFnAvailable("glPopGroupMarker")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPopGroupMarker(); }
void glPushGroupMarkerEXT(GLsizei a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_debug_marker") && !tglmt::CoreFnAvailable("glPushGroupMarker")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPushGroupMarker(a0, a1); }
GLenum glCheckNamedFramebufferStatusEXT(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glCheckNamedFramebufferStatus")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glCheckNamedFramebufferStatus(a0, a1); }
void glClearNamedBufferDataEXT(GLuint a0, GLenum a1, GLenum a2, GLenum a3, const void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glClearNamedBufferData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClearNamedBufferData(a0, a1, a2, a3, a4); }
void glClearNamedBufferSubDataEXT(GLuint a0, GLenum a1, GLsizeiptr a2, GLsizeiptr a3, GLenum a4, GLenum a5, const void * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glClearNamedBufferSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClearNamedBufferSubData(a0, a1, a2, a3, a4, a5, a6); }
void glDisableVertexArrayAttribEXT(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glDisableVertexArrayAttrib")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDisableVertexArrayAttrib(a0, a1); }
void glEnableVertexArrayAttribEXT(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glEnableVertexArrayAttrib")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEnableVertexArrayAttrib(a0, a1); }
void glFlushMappedNamedBufferRangeEXT(GLuint a0, GLintptr a1, GLsizeiptr a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glFlushMappedNamedBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFlushMappedNamedBufferRange(a0, a1, a2); }
void glGetDoublei_vEXT(GLenum a0, GLuint a1, GLdouble * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetDoublei_v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetDoublei_v(a0, a1, a2); }
void glGetFloati_vEXT(GLenum a0, GLuint a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetFloati_v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetFloati_v(a0, a1, a2); }
void glGetNamedBufferParameterivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetNamedBufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetNamedBufferParameteriv(a0, a1, a2); }
void glGetNamedBufferPointervEXT(GLuint a0, GLenum a1, void ** a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetNamedBufferPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetNamedBufferPointerv(a0, a1, a2); }
void glGetNamedBufferSubDataEXT(GLuint a0, GLintptr a1, GLsizeiptr a2, void * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetNamedBufferSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetNamedBufferSubData(a0, a1, a2, a3); }
void glGetNamedFramebufferAttachmentParameterivEXT(GLuint a0, GLenum a1, GLenum a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetNamedFramebufferAttachmentParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetNamedFramebufferAttachmentParameteriv(a0, a1, a2, a3); }
void glGetNamedFramebufferParameterivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetNamedFramebufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetNamedFramebufferParameteriv(a0, a1, a2); }
void glGetNamedRenderbufferParameterivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glGetNamedRenderbufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetNamedRenderbufferParameteriv(a0, a1, a2); }
void * glMapNamedBufferEXT(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return (void *)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glMapNamedBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (void *)0; }
return tglmt::gl::glMapNamedBuffer(a0, a1); }
void * glMapNamedBufferRangeEXT(GLuint a0, GLintptr a1, GLsizeiptr a2, GLbitfield a3) {
if (!tglmt::Context::CurrentPtr()) { return (void *)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glMapNamedBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (void *)0; }
return tglmt::gl::glMapNamedBufferRange(a0, a1, a2, a3); }
void glNamedBufferDataEXT(GLuint a0, GLsizeiptr a1, const void * a2, GLenum a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedBufferData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedBufferData(a0, a1, a2, a3); }
void glNamedBufferStorageEXT(GLuint a0, GLsizeiptr a1, const void * a2, GLbitfield a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedBufferStorage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedBufferStorage(a0, a1, a2, a3); }
void glNamedBufferSubDataEXT(GLuint a0, GLintptr a1, GLsizeiptr a2, const void * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedBufferSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedBufferSubData(a0, a1, a2, a3); }
void glNamedFramebufferParameteriEXT(GLuint a0, GLenum a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedFramebufferParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedFramebufferParameteri(a0, a1, a2); }
void glNamedFramebufferRenderbufferEXT(GLuint a0, GLenum a1, GLenum a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedFramebufferRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedFramebufferRenderbuffer(a0, a1, a2, a3); }
void glNamedFramebufferTextureEXT(GLuint a0, GLenum a1, GLuint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedFramebufferTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedFramebufferTexture(a0, a1, a2, a3); }
void glNamedFramebufferTextureLayerEXT(GLuint a0, GLenum a1, GLuint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedFramebufferTextureLayer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedFramebufferTextureLayer(a0, a1, a2, a3, a4); }
void glNamedRenderbufferStorageEXT(GLuint a0, GLenum a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedRenderbufferStorage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedRenderbufferStorage(a0, a1, a2, a3); }
void glNamedRenderbufferStorageMultisampleEXT(GLuint a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glNamedRenderbufferStorageMultisample")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glNamedRenderbufferStorageMultisample(a0, a1, a2, a3, a4); }
void glProgramUniform1dEXT(GLuint a0, GLint a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform1d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1d(a0, a1, a2); }
void glProgramUniform1dvEXT(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform1dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1dv(a0, a1, a2, a3); }
void glProgramUniform1fEXT(GLuint a0, GLint a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform1f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1f(a0, a1, a2); }
void glProgramUniform1fvEXT(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform1fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1fv(a0, a1, a2, a3); }
void glProgramUniform1iEXT(GLuint a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform1i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1i(a0, a1, a2); }
void glProgramUniform1ivEXT(GLuint a0, GLint a1, GLsizei a2, const GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform1iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1iv(a0, a1, a2, a3); }
void glProgramUniform1uiEXT(GLuint a0, GLint a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform1ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1ui(a0, a1, a2); }
void glProgramUniform1uivEXT(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform1uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform1uiv(a0, a1, a2, a3); }
void glProgramUniform2dEXT(GLuint a0, GLint a1, GLdouble a2, GLdouble a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2d(a0, a1, a2, a3); }
void glProgramUniform2dvEXT(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2dv(a0, a1, a2, a3); }
void glProgramUniform2fEXT(GLuint a0, GLint a1, GLfloat a2, GLfloat a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2f(a0, a1, a2, a3); }
void glProgramUniform2fvEXT(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2fv(a0, a1, a2, a3); }
void glProgramUniform2iEXT(GLuint a0, GLint a1, GLint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform2i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2i(a0, a1, a2, a3); }
void glProgramUniform2ivEXT(GLuint a0, GLint a1, GLsizei a2, const GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform2iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2iv(a0, a1, a2, a3); }
void glProgramUniform2uiEXT(GLuint a0, GLint a1, GLuint a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform2ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2ui(a0, a1, a2, a3); }
void glProgramUniform2uivEXT(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform2uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform2uiv(a0, a1, a2, a3); }
void glProgramUniform3dEXT(GLuint a0, GLint a1, GLdouble a2, GLdouble a3, GLdouble a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3d(a0, a1, a2, a3, a4); }
void glProgramUniform3dvEXT(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3dv(a0, a1, a2, a3); }
void glProgramUniform3fEXT(GLuint a0, GLint a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3f(a0, a1, a2, a3, a4); }
void glProgramUniform3fvEXT(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3fv(a0, a1, a2, a3); }
void glProgramUniform3iEXT(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3i(a0, a1, a2, a3, a4); }
void glProgramUniform3ivEXT(GLuint a0, GLint a1, GLsizei a2, const GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3iv(a0, a1, a2, a3); }
void glProgramUniform3uiEXT(GLuint a0, GLint a1, GLuint a2, GLuint a3, GLuint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform3ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3ui(a0, a1, a2, a3, a4); }
void glProgramUniform3uivEXT(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform3uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform3uiv(a0, a1, a2, a3); }
void glProgramUniform4dEXT(GLuint a0, GLint a1, GLdouble a2, GLdouble a3, GLdouble a4, GLdouble a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform4d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4d(a0, a1, a2, a3, a4, a5); }
void glProgramUniform4dvEXT(GLuint a0, GLint a1, GLsizei a2, const GLdouble * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniform4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4dv(a0, a1, a2, a3); }
void glProgramUniform4fEXT(GLuint a0, GLint a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform4f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4f(a0, a1, a2, a3, a4, a5); }
void glProgramUniform4fvEXT(GLuint a0, GLint a1, GLsizei a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4fv(a0, a1, a2, a3); }
void glProgramUniform4iEXT(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform4i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4i(a0, a1, a2, a3, a4, a5); }
void glProgramUniform4ivEXT(GLuint a0, GLint a1, GLsizei a2, const GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform4iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4iv(a0, a1, a2, a3); }
void glProgramUniform4uiEXT(GLuint a0, GLint a1, GLuint a2, GLuint a3, GLuint a4, GLuint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform4ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4ui(a0, a1, a2, a3, a4, a5); }
void glProgramUniform4uivEXT(GLuint a0, GLint a1, GLsizei a2, const GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniform4uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniform4uiv(a0, a1, a2, a3); }
void glProgramUniformMatrix2dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix2dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix2fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix2fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix2x3dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix2x3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix2x3dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix2x3fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix2x3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix2x3fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix2x4dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix2x4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix2x4dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix2x4fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix2x4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix2x4fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix3dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix3dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix3fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix3fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix3x2dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix3x2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix3x2dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix3x2fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix3x2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix3x2fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix3x4dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix3x4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix3x4dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix3x4fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix3x4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix3x4fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix4dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix4dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix4fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix4fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix4x2dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix4x2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix4x2dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix4x2fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix4x2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix4x2fv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix4x3dvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLdouble * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glProgramUniformMatrix4x3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix4x3dv(a0, a1, a2, a3, a4); }
void glProgramUniformMatrix4x3fvEXT(GLuint a0, GLint a1, GLsizei a2, GLboolean a3, const GLfloat * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramUniformMatrix4x3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramUniformMatrix4x3fv(a0, a1, a2, a3, a4); }
GLboolean glUnmapNamedBufferEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::CoreFnAvailable("glUnmapNamedBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glUnmapNamedBuffer(a0); }
void glDiscardFramebufferEXT(GLenum a0, GLsizei a1, const GLenum * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_discard_framebuffer") && !tglmt::CoreFnAvailable("glDiscardFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDiscardFramebuffer(a0, a1, a2); }
void glBeginQueryEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glBeginQuery")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBeginQuery(a0, a1); }
void glDeleteQueriesEXT(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glDeleteQueries")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteQueries(a0, a1); }
void glEndQueryEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glEndQuery")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEndQuery(a0); }
void glGenQueriesEXT(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glGenQueries")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenQueries(a0, a1); }
void glGetInteger64vEXT(GLenum a0, GLint64 * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::CoreFnAvailable("glGetInteger64v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetInteger64v(a0, a1); }
void glGetQueryObjecti64vEXT(GLuint a0, GLenum a1, GLint64 * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_timer_query") && !tglmt::CoreFnAvailable("glGetQueryObjecti64v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryObjecti64v(a0, a1, a2); }
void glGetQueryObjectivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::CoreFnAvailable("glGetQueryObjectiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryObjectiv(a0, a1, a2); }
void glGetQueryObjectui64vEXT(GLuint a0, GLenum a1, GLuint64 * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_timer_query") && !tglmt::CoreFnAvailable("glGetQueryObjectui64v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryObjectui64v(a0, a1, a2); }
void glGetQueryObjectuivEXT(GLuint a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glGetQueryObjectuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryObjectuiv(a0, a1, a2); }
void glGetQueryivEXT(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glGetQueryiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetQueryiv(a0, a1, a2); }
GLboolean glIsQueryEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::tglmt_extension_advertised("GL_EXT_occlusion_query_boolean") && !tglmt::CoreFnAvailable("glIsQuery")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsQuery(a0); }
void glQueryCounterEXT(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_disjoint_timer_query") && !tglmt::CoreFnAvailable("glQueryCounter")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glQueryCounter(a0, a1); }
void glDrawBuffersEXT(GLsizei a0, const GLenum * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers") && !tglmt::CoreFnAvailable("glDrawBuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawBuffers(a0, a1); }
void glBlendEquationSeparateiEXT(GLuint a0, GLenum a1, GLenum a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendEquationSeparatei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationSeparatei(a0, a1, a2); }
void glBlendEquationiEXT(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendEquationi")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationi(a0, a1); }
void glBlendFuncSeparateiEXT(GLuint a0, GLenum a1, GLenum a2, GLenum a3, GLenum a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendFuncSeparatei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFuncSeparatei(a0, a1, a2, a3, a4); }
void glBlendFunciEXT(GLuint a0, GLenum a1, GLenum a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendFunci")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFunci(a0, a1, a2); }
void glColorMaskiEXT(GLuint a0, GLboolean a1, GLboolean a2, GLboolean a3, GLboolean a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glColorMaski")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glColorMaski(a0, a1, a2, a3, a4); }
void glDisableiEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glDisablei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDisablei(a0, a1); }
void glEnableiEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glEnablei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEnablei(a0, a1); }
GLboolean glIsEnablediEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glIsEnabledi")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsEnabledi(a0, a1); }
void glDrawElementsBaseVertexEXT(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glDrawElementsBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsBaseVertex(a0, a1, a2, a3, a4); }
void glDrawElementsInstancedBaseVertexEXT(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glDrawElementsInstancedBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstancedBaseVertex(a0, a1, a2, a3, a4, a5); }
void glDrawRangeElementsBaseVertexEXT(GLenum a0, GLuint a1, GLuint a2, GLsizei a3, GLenum a4, const void * a5, GLint a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glDrawRangeElementsBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawRangeElementsBaseVertex(a0, a1, a2, a3, a4, a5, a6); }
void glMultiDrawElementsBaseVertexEXT(GLenum a0, const GLsizei * a1, GLenum a2, const void *const* a3, GLsizei a4, const GLint * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_elements_base_vertex") && !tglmt::tglmt_extension_advertised("GL_OES_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glMultiDrawElementsBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawElementsBaseVertex(a0, a1, a2, a3, a4, a5); }
void glDrawArraysInstancedEXT(GLenum a0, GLint a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_instanced") && !tglmt::tglmt_extension_advertised("GL_EXT_instanced_arrays") && !tglmt::CoreFnAvailable("glDrawArraysInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawArraysInstanced(a0, a1, a2, a3); }
void glDrawElementsInstancedEXT(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_instanced") && !tglmt::tglmt_extension_advertised("GL_EXT_instanced_arrays") && !tglmt::CoreFnAvailable("glDrawElementsInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstanced(a0, a1, a2, a3, a4); }
void glDrawRangeElementsEXT(GLenum a0, GLuint a1, GLuint a2, GLsizei a3, GLenum a4, const void * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_range_elements") && !tglmt::CoreFnAvailable("glDrawRangeElements")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawRangeElements(a0, a1, a2, a3, a4, a5); }
void glDrawTransformFeedbackEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_transform_feedback") && !tglmt::CoreFnAvailable("glDrawTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawTransformFeedback(a0, a1); }
void glDrawTransformFeedbackInstancedEXT(GLenum a0, GLuint a1, GLsizei a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_transform_feedback") && !tglmt::CoreFnAvailable("glDrawTransformFeedbackInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawTransformFeedbackInstanced(a0, a1, a2); }
void glFogCoordPointerEXT(GLenum a0, GLsizei a1, const void * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_fog_coord") && !tglmt::CoreFnAvailable("glFogCoordPointer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFogCoordPointer(a0, a1, a2); }
void glFogCoorddEXT(GLdouble a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_fog_coord") && !tglmt::CoreFnAvailable("glFogCoordd")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFogCoordd(a0); }
void glFogCoorddvEXT(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_fog_coord") && !tglmt::CoreFnAvailable("glFogCoorddv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFogCoorddv(a0); }
void glFogCoordfEXT(GLfloat a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_fog_coord") && !tglmt::CoreFnAvailable("glFogCoordf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFogCoordf(a0); }
void glFogCoordfvEXT(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_fog_coord") && !tglmt::CoreFnAvailable("glFogCoordfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFogCoordfv(a0); }
void glBlitFramebufferEXT(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLint a7, GLbitfield a8, GLenum a9) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_blit") && !tglmt::CoreFnAvailable("glBlitFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlitFramebuffer(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
void glRenderbufferStorageMultisampleEXT(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_multisample") && !tglmt::tglmt_extension_advertised("GL_EXT_multisampled_render_to_texture") && !tglmt::CoreFnAvailable("glRenderbufferStorageMultisample")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glRenderbufferStorageMultisample(a0, a1, a2, a3, a4); }
void glBindFramebufferEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glBindFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindFramebuffer(a0, a1); }
void glBindRenderbufferEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glBindRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindRenderbuffer(a0, a1); }
GLenum glCheckFramebufferStatusEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glCheckFramebufferStatus")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glCheckFramebufferStatus(a0); }
void glDeleteFramebuffersEXT(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glDeleteFramebuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteFramebuffers(a0, a1); }
void glDeleteRenderbuffersEXT(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glDeleteRenderbuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteRenderbuffers(a0, a1); }
void glFramebufferRenderbufferEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glFramebufferRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferRenderbuffer(a0, a1, a2, a3); }
void glFramebufferTexture1DEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glFramebufferTexture1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture1D(a0, a1, a2, a3, a4); }
void glFramebufferTexture2DEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glFramebufferTexture2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture2D(a0, a1, a2, a3, a4); }
void glFramebufferTexture3DEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glFramebufferTexture3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture3D(a0, a1, a2, a3, a4, a5); }
void glGenFramebuffersEXT(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glGenFramebuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenFramebuffers(a0, a1); }
void glGenRenderbuffersEXT(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glGenRenderbuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenRenderbuffers(a0, a1); }
void glGenerateMipmapEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glGenerateMipmap")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenerateMipmap(a0); }
void glGetFramebufferAttachmentParameterivEXT(GLenum a0, GLenum a1, GLenum a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glGetFramebufferAttachmentParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetFramebufferAttachmentParameteriv(a0, a1, a2, a3); }
void glGetRenderbufferParameterivEXT(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glGetRenderbufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetRenderbufferParameteriv(a0, a1, a2); }
GLboolean glIsFramebufferEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glIsFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsFramebuffer(a0); }
GLboolean glIsRenderbufferEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glIsRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsRenderbuffer(a0); }
void glRenderbufferStorageEXT(GLenum a0, GLenum a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_framebuffer_object") && !tglmt::CoreFnAvailable("glRenderbufferStorage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glRenderbufferStorage(a0, a1, a2, a3); }
void glFramebufferTextureEXT(GLenum a0, GLenum a1, GLuint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_geometry_shader") && !tglmt::tglmt_extension_advertised("GL_NV_geometry_program4") && !tglmt::CoreFnAvailable("glFramebufferTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture(a0, a1, a2, a3); }
void glProgramParameteriEXT(GLuint a0, GLenum a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_geometry_shader4") && !tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glProgramParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramParameteri(a0, a1, a2); }
GLint glGetFragDataLocationEXT(GLuint a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLint)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glGetFragDataLocation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLint)0; }
return tglmt::gl::glGetFragDataLocation(a0, a1); }
void glGetUniformuivEXT(GLuint a0, GLint a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glGetUniformuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetUniformuiv(a0, a1, a2); }
void glGetVertexAttribIivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glGetVertexAttribIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribIiv(a0, a1, a2); }
void glGetVertexAttribIuivEXT(GLuint a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glGetVertexAttribIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribIuiv(a0, a1, a2); }
void glUniform1uiEXT(GLint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform1ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform1ui(a0, a1); }
void glUniform1uivEXT(GLint a0, GLsizei a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform1uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform1uiv(a0, a1, a2); }
void glUniform2uiEXT(GLint a0, GLuint a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform2ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform2ui(a0, a1, a2); }
void glUniform2uivEXT(GLint a0, GLsizei a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform2uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform2uiv(a0, a1, a2); }
void glUniform3uiEXT(GLint a0, GLuint a1, GLuint a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform3ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform3ui(a0, a1, a2, a3); }
void glUniform3uivEXT(GLint a0, GLsizei a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform3uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform3uiv(a0, a1, a2); }
void glUniform4uiEXT(GLint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform4ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform4ui(a0, a1, a2, a3, a4); }
void glUniform4uivEXT(GLint a0, GLsizei a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::CoreFnAvailable("glUniform4uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniform4uiv(a0, a1, a2); }
void glVertexAttribI1iEXT(GLuint a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI1i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI1i(a0, a1); }
void glVertexAttribI1ivEXT(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI1iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI1iv(a0, a1); }
void glVertexAttribI1uiEXT(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI1ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI1ui(a0, a1); }
void glVertexAttribI1uivEXT(GLuint a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI1uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI1uiv(a0, a1); }
void glVertexAttribI2iEXT(GLuint a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI2i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI2i(a0, a1, a2); }
void glVertexAttribI2ivEXT(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI2iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI2iv(a0, a1); }
void glVertexAttribI2uiEXT(GLuint a0, GLuint a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI2ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI2ui(a0, a1, a2); }
void glVertexAttribI2uivEXT(GLuint a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI2uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI2uiv(a0, a1); }
void glVertexAttribI3iEXT(GLuint a0, GLint a1, GLint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI3i(a0, a1, a2, a3); }
void glVertexAttribI3ivEXT(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI3iv(a0, a1); }
void glVertexAttribI3uiEXT(GLuint a0, GLuint a1, GLuint a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI3ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI3ui(a0, a1, a2, a3); }
void glVertexAttribI3uivEXT(GLuint a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI3uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI3uiv(a0, a1); }
void glVertexAttribI4bvEXT(GLuint a0, const GLbyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4bv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4bv(a0, a1); }
void glVertexAttribI4iEXT(GLuint a0, GLint a1, GLint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4i(a0, a1, a2, a3, a4); }
void glVertexAttribI4ivEXT(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4iv(a0, a1); }
void glVertexAttribI4svEXT(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4sv(a0, a1); }
void glVertexAttribI4ubvEXT(GLuint a0, const GLubyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4ubv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4ubv(a0, a1); }
void glVertexAttribI4uiEXT(GLuint a0, GLuint a1, GLuint a2, GLuint a3, GLuint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4ui(a0, a1, a2, a3, a4); }
void glVertexAttribI4uivEXT(GLuint a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4uiv(a0, a1); }
void glVertexAttribI4usvEXT(GLuint a0, const GLushort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribI4usv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribI4usv(a0, a1); }
void glVertexAttribIPointerEXT(GLuint a0, GLint a1, GLenum a2, GLsizei a3, const void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_gpu_shader4") && !tglmt::tglmt_extension_advertised("GL_NV_vertex_program4") && !tglmt::CoreFnAvailable("glVertexAttribIPointer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribIPointer(a0, a1, a2, a3, a4); }
void glVertexAttribDivisorEXT(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_instanced_arrays") && !tglmt::CoreFnAvailable("glVertexAttribDivisor")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribDivisor(a0, a1); }
void glFlushMappedBufferRangeEXT(GLenum a0, GLintptr a1, GLsizeiptr a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_map_buffer_range") && !tglmt::CoreFnAvailable("glFlushMappedBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFlushMappedBufferRange(a0, a1, a2); }
void * glMapBufferRangeEXT(GLenum a0, GLintptr a1, GLsizeiptr a2, GLbitfield a3) {
if (!tglmt::Context::CurrentPtr()) { return (void *)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_map_buffer_range") && !tglmt::CoreFnAvailable("glMapBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (void *)0; }
return tglmt::gl::glMapBufferRange(a0, a1, a2, a3); }
void glMultiDrawArraysEXT(GLenum a0, const GLint * a1, const GLsizei * a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multi_draw_arrays") && !tglmt::CoreFnAvailable("glMultiDrawArrays")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawArrays(a0, a1, a2, a3); }
void glMultiDrawElementsEXT(GLenum a0, const GLsizei * a1, GLenum a2, const void *const* a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multi_draw_arrays") && !tglmt::CoreFnAvailable("glMultiDrawElements")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawElements(a0, a1, a2, a3, a4); }
void glMultiDrawArraysIndirectEXT(GLenum a0, const void * a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multi_draw_indirect") && !tglmt::CoreFnAvailable("glMultiDrawArraysIndirect")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawArraysIndirect(a0, a1, a2, a3); }
void glMultiDrawElementsIndirectEXT(GLenum a0, GLenum a1, const void * a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multi_draw_indirect") && !tglmt::CoreFnAvailable("glMultiDrawElementsIndirect")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMultiDrawElementsIndirect(a0, a1, a2, a3, a4); }
void glGetIntegeri_vEXT(GLenum a0, GLuint a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multiview_draw_buffers") && !tglmt::CoreFnAvailable("glGetIntegeri_v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetIntegeri_v(a0, a1, a2); }
void glPointParameterfEXT(GLenum a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_point_parameters") && !tglmt::CoreFnAvailable("glPointParameterf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameterf(a0, a1); }
void glPointParameterfvEXT(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_point_parameters") && !tglmt::CoreFnAvailable("glPointParameterfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameterfv(a0, a1); }
void glPolygonOffsetEXT(GLfloat a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_polygon_offset") && !tglmt::CoreFnAvailable("glPolygonOffset")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPolygonOffset(a0, a1); }
void glPolygonOffsetClampEXT(GLfloat a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_polygon_offset_clamp") && !tglmt::CoreFnAvailable("glPolygonOffsetClamp")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPolygonOffsetClamp(a0, a1, a2); }
void glPrimitiveBoundingBoxEXT(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5, GLfloat a6, GLfloat a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_primitive_bounding_box") && !tglmt::CoreFnAvailable("glPrimitiveBoundingBox")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPrimitiveBoundingBox(a0, a1, a2, a3, a4, a5, a6, a7); }
void glProvokingVertexEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_provoking_vertex") && !tglmt::CoreFnAvailable("glProvokingVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProvokingVertex(a0); }
GLenum glGetGraphicsResetStatusEXT(void) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_robustness") && !tglmt::CoreFnAvailable("glGetGraphicsResetStatus")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glGetGraphicsResetStatus(); }
void glGetnUniformfvEXT(GLuint a0, GLint a1, GLsizei a2, GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_robustness") && !tglmt::CoreFnAvailable("glGetnUniformfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformfv(a0, a1, a2, a3); }
void glGetnUniformivEXT(GLuint a0, GLint a1, GLsizei a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_robustness") && !tglmt::CoreFnAvailable("glGetnUniformiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformiv(a0, a1, a2, a3); }
void glReadnPixelsEXT(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, GLsizei a6, void * a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_robustness") && !tglmt::CoreFnAvailable("glReadnPixels")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glReadnPixels(a0, a1, a2, a3, a4, a5, a6, a7); }
void glSecondaryColor3bEXT(GLbyte a0, GLbyte a1, GLbyte a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3b")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3b(a0, a1, a2); }
void glSecondaryColor3bvEXT(const GLbyte * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3bv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3bv(a0); }
void glSecondaryColor3dEXT(GLdouble a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3d(a0, a1, a2); }
void glSecondaryColor3dvEXT(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3dv(a0); }
void glSecondaryColor3fEXT(GLfloat a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3f(a0, a1, a2); }
void glSecondaryColor3fvEXT(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3fv(a0); }
void glSecondaryColor3iEXT(GLint a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3i(a0, a1, a2); }
void glSecondaryColor3ivEXT(const GLint * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3iv(a0); }
void glSecondaryColor3sEXT(GLshort a0, GLshort a1, GLshort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3s(a0, a1, a2); }
void glSecondaryColor3svEXT(const GLshort * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3sv(a0); }
void glSecondaryColor3ubEXT(GLubyte a0, GLubyte a1, GLubyte a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3ub")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3ub(a0, a1, a2); }
void glSecondaryColor3ubvEXT(const GLubyte * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3ubv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3ubv(a0); }
void glSecondaryColor3uiEXT(GLuint a0, GLuint a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3ui")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3ui(a0, a1, a2); }
void glSecondaryColor3uivEXT(const GLuint * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3uiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3uiv(a0); }
void glSecondaryColor3usEXT(GLushort a0, GLushort a1, GLushort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3us")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3us(a0, a1, a2); }
void glSecondaryColor3usvEXT(const GLushort * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColor3usv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColor3usv(a0); }
void glSecondaryColorPointerEXT(GLint a0, GLenum a1, GLsizei a2, const void * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_secondary_color") && !tglmt::CoreFnAvailable("glSecondaryColorPointer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSecondaryColorPointer(a0, a1, a2, a3); }
void glActiveShaderProgramEXT(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glActiveShaderProgram")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glActiveShaderProgram(a0, a1); }
void glBindProgramPipelineEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glBindProgramPipeline")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindProgramPipeline(a0); }
GLuint glCreateShaderProgramvEXT(GLenum a0, GLsizei a1, const GLchar *const* a2) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glCreateShaderProgramv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glCreateShaderProgramv(a0, a1, a2); }
void glDeleteProgramPipelinesEXT(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glDeleteProgramPipelines")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteProgramPipelines(a0, a1); }
void glGenProgramPipelinesEXT(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glGenProgramPipelines")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenProgramPipelines(a0, a1); }
void glGetProgramPipelineInfoLogEXT(GLuint a0, GLsizei a1, GLsizei * a2, GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glGetProgramPipelineInfoLog")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetProgramPipelineInfoLog(a0, a1, a2, a3); }
void glGetProgramPipelineivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glGetProgramPipelineiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetProgramPipelineiv(a0, a1, a2); }
GLboolean glIsProgramPipelineEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glIsProgramPipeline")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsProgramPipeline(a0); }
void glUseProgramStagesEXT(GLuint a0, GLbitfield a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glUseProgramStages")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUseProgramStages(a0, a1, a2); }
void glValidateProgramPipelineEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glValidateProgramPipeline")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glValidateProgramPipeline(a0); }
void glMemoryBarrierEXT(GLbitfield a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_shader_image_load_store") && !tglmt::CoreFnAvailable("glMemoryBarrier")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMemoryBarrier(a0); }
void glTexSubImage1DEXT(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLenum a4, GLenum a5, const void * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_subtexture") && !tglmt::CoreFnAvailable("glTexSubImage1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexSubImage1D(a0, a1, a2, a3, a4, a5, a6); }
void glTexSubImage2DEXT(GLenum a0, GLint a1, GLint a2, GLint a3, GLsizei a4, GLsizei a5, GLenum a6, GLenum a7, const void * a8) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_subtexture") && !tglmt::CoreFnAvailable("glTexSubImage2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexSubImage2D(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
void glPatchParameteriEXT(GLenum a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_tessellation_shader") && !tglmt::CoreFnAvailable("glPatchParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPatchParameteri(a0, a1); }
void glTexSubImage3DEXT(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLenum a9, const void * a10) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture3D") && !tglmt::CoreFnAvailable("glTexSubImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexSubImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void glFramebufferTextureLayerEXT(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_array") && !tglmt::tglmt_extension_advertised("GL_NV_geometry_program4") && !tglmt::CoreFnAvailable("glFramebufferTextureLayer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTextureLayer(a0, a1, a2, a3, a4); }
void glGetSamplerParameterIivEXT(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::CoreFnAvailable("glGetSamplerParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetSamplerParameterIiv(a0, a1, a2); }
void glGetSamplerParameterIuivEXT(GLuint a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::CoreFnAvailable("glGetSamplerParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetSamplerParameterIuiv(a0, a1, a2); }
void glGetTexParameterIivEXT(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::tglmt_extension_advertised("GL_EXT_texture_integer") && !tglmt::CoreFnAvailable("glGetTexParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTexParameterIiv(a0, a1, a2); }
void glGetTexParameterIuivEXT(GLenum a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::tglmt_extension_advertised("GL_EXT_texture_integer") && !tglmt::CoreFnAvailable("glGetTexParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTexParameterIuiv(a0, a1, a2); }
void glSamplerParameterIivEXT(GLuint a0, GLenum a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::CoreFnAvailable("glSamplerParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSamplerParameterIiv(a0, a1, a2); }
void glSamplerParameterIuivEXT(GLuint a0, GLenum a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::CoreFnAvailable("glSamplerParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSamplerParameterIuiv(a0, a1, a2); }
void glTexParameterIivEXT(GLenum a0, GLenum a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::tglmt_extension_advertised("GL_EXT_texture_integer") && !tglmt::CoreFnAvailable("glTexParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexParameterIiv(a0, a1, a2); }
void glTexParameterIuivEXT(GLenum a0, GLenum a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_border_clamp") && !tglmt::tglmt_extension_advertised("GL_EXT_texture_integer") && !tglmt::CoreFnAvailable("glTexParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexParameterIuiv(a0, a1, a2); }
void glTexBufferEXT(GLenum a0, GLenum a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_buffer") && !tglmt::tglmt_extension_advertised("GL_EXT_texture_buffer_object") && !tglmt::CoreFnAvailable("glTexBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexBuffer(a0, a1, a2); }
void glTexBufferRangeEXT(GLenum a0, GLenum a1, GLuint a2, GLintptr a3, GLsizeiptr a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_buffer") && !tglmt::CoreFnAvailable("glTexBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexBufferRange(a0, a1, a2, a3, a4); }
GLboolean glAreTexturesResidentEXT(GLsizei a0, const GLuint * a1, GLboolean * a2) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_object") && !tglmt::CoreFnAvailable("glAreTexturesResident")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glAreTexturesResident(a0, a1, a2); }
void glBindTextureEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_object") && !tglmt::CoreFnAvailable("glBindTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindTexture(a0, a1); }
void glDeleteTexturesEXT(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_object") && !tglmt::CoreFnAvailable("glDeleteTextures")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteTextures(a0, a1); }
void glGenTexturesEXT(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_object") && !tglmt::CoreFnAvailable("glGenTextures")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenTextures(a0, a1); }
GLboolean glIsTextureEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_object") && !tglmt::CoreFnAvailable("glIsTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsTexture(a0); }
void glTexStorage1DEXT(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_storage") && !tglmt::CoreFnAvailable("glTexStorage1D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexStorage1D(a0, a1, a2, a3); }
void glTexStorage2DEXT(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_storage") && !tglmt::CoreFnAvailable("glTexStorage2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexStorage2D(a0, a1, a2, a3, a4); }
void glTexStorage3DEXT(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_storage") && !tglmt::CoreFnAvailable("glTexStorage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexStorage3D(a0, a1, a2, a3, a4, a5); }
void glTextureViewEXT(GLuint a0, GLenum a1, GLuint a2, GLenum a3, GLuint a4, GLuint a5, GLuint a6, GLuint a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_view") && !tglmt::CoreFnAvailable("glTextureView")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTextureView(a0, a1, a2, a3, a4, a5, a6, a7); }
void glBeginTransformFeedbackEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glBeginTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBeginTransformFeedback(a0); }
void glBindBufferBaseEXT(GLenum a0, GLuint a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glBindBufferBase")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindBufferBase(a0, a1, a2); }
void glBindBufferRangeEXT(GLenum a0, GLuint a1, GLuint a2, GLintptr a3, GLsizeiptr a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glBindBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindBufferRange(a0, a1, a2, a3, a4); }
void glEndTransformFeedbackEXT(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glEndTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEndTransformFeedback(); }
void glGetTransformFeedbackVaryingEXT(GLuint a0, GLuint a1, GLsizei a2, GLsizei * a3, GLsizei * a4, GLenum * a5, GLchar * a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glGetTransformFeedbackVarying")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTransformFeedbackVarying(a0, a1, a2, a3, a4, a5, a6); }
void glTransformFeedbackVaryingsEXT(GLuint a0, GLsizei a1, const GLchar *const* a2, GLenum a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glTransformFeedbackVaryings")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTransformFeedbackVaryings(a0, a1, a2, a3); }
void glArrayElementEXT(GLint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_array") && !tglmt::CoreFnAvailable("glArrayElement")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glArrayElement(a0); }
void glDrawArraysEXT(GLenum a0, GLint a1, GLsizei a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_array") && !tglmt::CoreFnAvailable("glDrawArrays")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawArrays(a0, a1, a2); }
void glGetPointervEXT(GLenum a0, void ** a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_array") && !tglmt::CoreFnAvailable("glGetPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetPointerv(a0, a1); }
void glGetVertexAttribLdvEXT(GLuint a0, GLenum a1, GLdouble * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glGetVertexAttribLdv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribLdv(a0, a1, a2); }
void glVertexAttribL1dEXT(GLuint a0, GLdouble a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL1d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL1d(a0, a1); }
void glVertexAttribL1dvEXT(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL1dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL1dv(a0, a1); }
void glVertexAttribL2dEXT(GLuint a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL2d(a0, a1, a2); }
void glVertexAttribL2dvEXT(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL2dv(a0, a1); }
void glVertexAttribL3dEXT(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL3d(a0, a1, a2, a3); }
void glVertexAttribL3dvEXT(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL3dv(a0, a1); }
void glVertexAttribL4dEXT(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL4d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL4d(a0, a1, a2, a3, a4); }
void glVertexAttribL4dvEXT(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribL4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribL4dv(a0, a1); }
void glVertexAttribLPointerEXT(GLuint a0, GLint a1, GLenum a2, GLsizei a3, const void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_vertex_attrib_64bit") && !tglmt::CoreFnAvailable("glVertexAttribLPointer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribLPointer(a0, a1, a2, a3, a4); }
void glDebugMessageCallbackKHR(GLDEBUGPROC a0, const void * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glDebugMessageCallback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDebugMessageCallback(a0, a1); }
void glDebugMessageControlKHR(GLenum a0, GLenum a1, GLenum a2, GLsizei a3, const GLuint * a4, GLboolean a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glDebugMessageControl")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDebugMessageControl(a0, a1, a2, a3, a4, a5); }
void glDebugMessageInsertKHR(GLenum a0, GLenum a1, GLuint a2, GLenum a3, GLsizei a4, const GLchar * a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glDebugMessageInsert")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDebugMessageInsert(a0, a1, a2, a3, a4, a5); }
GLuint glGetDebugMessageLogKHR(GLuint a0, GLsizei a1, GLenum * a2, GLenum * a3, GLuint * a4, GLenum * a5, GLsizei * a6, GLchar * a7) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glGetDebugMessageLog")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glGetDebugMessageLog(a0, a1, a2, a3, a4, a5, a6, a7); }
void glGetObjectLabelKHR(GLenum a0, GLuint a1, GLsizei a2, GLsizei * a3, GLchar * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glGetObjectLabel")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetObjectLabel(a0, a1, a2, a3, a4); }
void glGetObjectPtrLabelKHR(const void * a0, GLsizei a1, GLsizei * a2, GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glGetObjectPtrLabel")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetObjectPtrLabel(a0, a1, a2, a3); }
void glGetPointervKHR(GLenum a0, void ** a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glGetPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetPointerv(a0, a1); }
void glObjectLabelKHR(GLenum a0, GLuint a1, GLsizei a2, const GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glObjectLabel")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glObjectLabel(a0, a1, a2, a3); }
void glObjectPtrLabelKHR(const void * a0, GLsizei a1, const GLchar * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glObjectPtrLabel")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glObjectPtrLabel(a0, a1, a2); }
void glPopDebugGroupKHR(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glPopDebugGroup")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPopDebugGroup(); }
void glPushDebugGroupKHR(GLenum a0, GLuint a1, GLsizei a2, const GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_debug") && !tglmt::CoreFnAvailable("glPushDebugGroup")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPushDebugGroup(a0, a1, a2, a3); }
void glMaxShaderCompilerThreadsKHR(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_parallel_shader_compile") && !tglmt::CoreFnAvailable("glMaxShaderCompilerThreads")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMaxShaderCompilerThreads(a0); }
GLenum glGetGraphicsResetStatusKHR(void) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_robustness") && !tglmt::CoreFnAvailable("glGetGraphicsResetStatus")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glGetGraphicsResetStatus(); }
void glGetnUniformfvKHR(GLuint a0, GLint a1, GLsizei a2, GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_robustness") && !tglmt::CoreFnAvailable("glGetnUniformfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformfv(a0, a1, a2, a3); }
void glGetnUniformivKHR(GLuint a0, GLint a1, GLsizei a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_robustness") && !tglmt::CoreFnAvailable("glGetnUniformiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformiv(a0, a1, a2, a3); }
void glGetnUniformuivKHR(GLuint a0, GLint a1, GLsizei a2, GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_robustness") && !tglmt::CoreFnAvailable("glGetnUniformuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetnUniformuiv(a0, a1, a2, a3); }
void glReadnPixelsKHR(GLint a0, GLint a1, GLsizei a2, GLsizei a3, GLenum a4, GLenum a5, GLsizei a6, void * a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_robustness") && !tglmt::CoreFnAvailable("glReadnPixels")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glReadnPixels(a0, a1, a2, a3, a4, a5, a6, a7); }
void glFramebufferParameteriMESA(GLenum a0, GLenum a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_framebuffer_flip_y") && !tglmt::CoreFnAvailable("glFramebufferParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferParameteri(a0, a1, a2); }
void glGetFramebufferParameterivMESA(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_framebuffer_flip_y") && !tglmt::CoreFnAvailable("glGetFramebufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetFramebufferParameteriv(a0, a1, a2); }
void glWindowPos2dMESA(GLdouble a0, GLdouble a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2d(a0, a1); }
void glWindowPos2dvMESA(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2dv(a0); }
void glWindowPos2fMESA(GLfloat a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2f(a0, a1); }
void glWindowPos2fvMESA(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2fv(a0); }
void glWindowPos2iMESA(GLint a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2i(a0, a1); }
void glWindowPos2ivMESA(const GLint * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2iv(a0); }
void glWindowPos2sMESA(GLshort a0, GLshort a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2s(a0, a1); }
void glWindowPos2svMESA(const GLshort * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos2sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos2sv(a0); }
void glWindowPos3dMESA(GLdouble a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3d(a0, a1, a2); }
void glWindowPos3dvMESA(const GLdouble * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3dv(a0); }
void glWindowPos3fMESA(GLfloat a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3f(a0, a1, a2); }
void glWindowPos3fvMESA(const GLfloat * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3fv(a0); }
void glWindowPos3iMESA(GLint a0, GLint a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3i")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3i(a0, a1, a2); }
void glWindowPos3ivMESA(const GLint * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3iv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3iv(a0); }
void glWindowPos3sMESA(GLshort a0, GLshort a1, GLshort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3s(a0, a1, a2); }
void glWindowPos3svMESA(const GLshort * a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_MESA_window_pos") && !tglmt::CoreFnAvailable("glWindowPos3sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glWindowPos3sv(a0); }
void glBeginConditionalRenderNV(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_conditional_render") && !tglmt::CoreFnAvailable("glBeginConditionalRender")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBeginConditionalRender(a0, a1); }
void glEndConditionalRenderNV(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_conditional_render") && !tglmt::CoreFnAvailable("glEndConditionalRender")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEndConditionalRender(); }
void glCopyBufferSubDataNV(GLenum a0, GLenum a1, GLintptr a2, GLintptr a3, GLsizeiptr a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_copy_buffer") && !tglmt::CoreFnAvailable("glCopyBufferSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyBufferSubData(a0, a1, a2, a3, a4); }
void glCopyImageSubDataNV(GLuint a0, GLenum a1, GLint a2, GLint a3, GLint a4, GLint a5, GLuint a6, GLenum a7, GLint a8, GLint a9, GLint a10, GLint a11, GLsizei a12, GLsizei a13, GLsizei a14) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_copy_image") && !tglmt::CoreFnAvailable("glCopyImageSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyImageSubData(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14); }
void glDrawBuffersNV(GLsizei a0, const GLenum * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_draw_buffers") && !tglmt::CoreFnAvailable("glDrawBuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawBuffers(a0, a1); }
void glDrawArraysInstancedNV(GLenum a0, GLint a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_draw_instanced") && !tglmt::CoreFnAvailable("glDrawArraysInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawArraysInstanced(a0, a1, a2, a3); }
void glDrawElementsInstancedNV(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_draw_instanced") && !tglmt::CoreFnAvailable("glDrawElementsInstanced")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstanced(a0, a1, a2, a3, a4); }
void glGetMultisamplefvNV(GLenum a0, GLuint a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_explicit_multisample") && !tglmt::CoreFnAvailable("glGetMultisamplefv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetMultisamplefv(a0, a1, a2); }
void glBlitFramebufferNV(GLint a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLint a7, GLbitfield a8, GLenum a9) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_framebuffer_blit") && !tglmt::CoreFnAvailable("glBlitFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlitFramebuffer(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
void glRenderbufferStorageMultisampleNV(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_framebuffer_multisample") && !tglmt::CoreFnAvailable("glRenderbufferStorageMultisample")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glRenderbufferStorageMultisample(a0, a1, a2, a3, a4); }
void glFramebufferTextureFaceEXT(GLenum a0, GLenum a1, GLuint a2, GLint a3, GLenum a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_geometry_program4") && !tglmt::CoreFnAvailable("glFramebufferTextureFace")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTextureFace(a0, a1, a2, a3, a4); }
void glVertexAttribDivisorNV(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_instanced_arrays") && !tglmt::CoreFnAvailable("glVertexAttribDivisor")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttribDivisor(a0, a1); }
void glUniformMatrix2x3fvNV(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_non_square_matrices") && !tglmt::CoreFnAvailable("glUniformMatrix2x3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix2x3fv(a0, a1, a2, a3); }
void glUniformMatrix2x4fvNV(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_non_square_matrices") && !tglmt::CoreFnAvailable("glUniformMatrix2x4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix2x4fv(a0, a1, a2, a3); }
void glUniformMatrix3x2fvNV(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_non_square_matrices") && !tglmt::CoreFnAvailable("glUniformMatrix3x2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix3x2fv(a0, a1, a2, a3); }
void glUniformMatrix3x4fvNV(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_non_square_matrices") && !tglmt::CoreFnAvailable("glUniformMatrix3x4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix3x4fv(a0, a1, a2, a3); }
void glUniformMatrix4x2fvNV(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_non_square_matrices") && !tglmt::CoreFnAvailable("glUniformMatrix4x2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix4x2fv(a0, a1, a2, a3); }
void glUniformMatrix4x3fvNV(GLint a0, GLsizei a1, GLboolean a2, const GLfloat * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_non_square_matrices") && !tglmt::CoreFnAvailable("glUniformMatrix4x3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUniformMatrix4x3fv(a0, a1, a2, a3); }
void glPointParameteriNV(GLenum a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_point_sprite") && !tglmt::CoreFnAvailable("glPointParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameteri(a0, a1); }
void glPointParameterivNV(GLenum a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_point_sprite") && !tglmt::CoreFnAvailable("glPointParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameteriv(a0, a1); }
void glPolygonModeNV(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_polygon_mode") && !tglmt::CoreFnAvailable("glPolygonMode")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPolygonMode(a0, a1); }
void glPrimitiveRestartIndexNV(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_primitive_restart") && !tglmt::CoreFnAvailable("glPrimitiveRestartIndex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPrimitiveRestartIndex(a0); }
void glReadBufferNV(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_read_buffer") && !tglmt::CoreFnAvailable("glReadBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glReadBuffer(a0); }
void glTextureBarrierNV(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_texture_barrier") && !tglmt::CoreFnAvailable("glTextureBarrier")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTextureBarrier(); }
void glBeginTransformFeedbackNV(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback") && !tglmt::CoreFnAvailable("glBeginTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBeginTransformFeedback(a0); }
void glBindBufferBaseNV(GLenum a0, GLuint a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback") && !tglmt::CoreFnAvailable("glBindBufferBase")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindBufferBase(a0, a1, a2); }
void glBindBufferRangeNV(GLenum a0, GLuint a1, GLuint a2, GLintptr a3, GLsizeiptr a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback") && !tglmt::CoreFnAvailable("glBindBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindBufferRange(a0, a1, a2, a3, a4); }
void glEndTransformFeedbackNV(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback") && !tglmt::CoreFnAvailable("glEndTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEndTransformFeedback(); }
void glBindTransformFeedbackNV(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glBindTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindTransformFeedback(a0, a1); }
void glDeleteTransformFeedbacksNV(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glDeleteTransformFeedbacks")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteTransformFeedbacks(a0, a1); }
void glDrawTransformFeedbackNV(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glDrawTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawTransformFeedback(a0, a1); }
void glGenTransformFeedbacksNV(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glGenTransformFeedbacks")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenTransformFeedbacks(a0, a1); }
GLboolean glIsTransformFeedbackNV(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glIsTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsTransformFeedback(a0); }
void glPauseTransformFeedbackNV(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glPauseTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPauseTransformFeedback(); }
void glResumeTransformFeedbackNV(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_transform_feedback2") && !tglmt::CoreFnAvailable("glResumeTransformFeedback")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glResumeTransformFeedback(); }
void glGetProgramivNV(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glGetProgramiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetProgramiv(a0, a1, a2); }
void glGetVertexAttribPointervNV(GLuint a0, GLenum a1, void ** a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glGetVertexAttribPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribPointerv(a0, a1, a2); }
void glGetVertexAttribdvNV(GLuint a0, GLenum a1, GLdouble * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glGetVertexAttribdv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribdv(a0, a1, a2); }
void glGetVertexAttribfvNV(GLuint a0, GLenum a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glGetVertexAttribfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribfv(a0, a1, a2); }
void glGetVertexAttribivNV(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glGetVertexAttribiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetVertexAttribiv(a0, a1, a2); }
GLboolean glIsProgramNV(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glIsProgram")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsProgram(a0); }
void glVertexAttrib1dNV(GLuint a0, GLdouble a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib1d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1d(a0, a1); }
void glVertexAttrib1dvNV(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib1dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1dv(a0, a1); }
void glVertexAttrib1fNV(GLuint a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib1f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1f(a0, a1); }
void glVertexAttrib1fvNV(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib1fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1fv(a0, a1); }
void glVertexAttrib1sNV(GLuint a0, GLshort a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib1s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1s(a0, a1); }
void glVertexAttrib1svNV(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib1sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib1sv(a0, a1); }
void glVertexAttrib2dNV(GLuint a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib2d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2d(a0, a1, a2); }
void glVertexAttrib2dvNV(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib2dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2dv(a0, a1); }
void glVertexAttrib2fNV(GLuint a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib2f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2f(a0, a1, a2); }
void glVertexAttrib2fvNV(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib2fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2fv(a0, a1); }
void glVertexAttrib2sNV(GLuint a0, GLshort a1, GLshort a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib2s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2s(a0, a1, a2); }
void glVertexAttrib2svNV(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib2sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib2sv(a0, a1); }
void glVertexAttrib3dNV(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib3d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3d(a0, a1, a2, a3); }
void glVertexAttrib3dvNV(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib3dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3dv(a0, a1); }
void glVertexAttrib3fNV(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib3f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3f(a0, a1, a2, a3); }
void glVertexAttrib3fvNV(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib3fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3fv(a0, a1); }
void glVertexAttrib3sNV(GLuint a0, GLshort a1, GLshort a2, GLshort a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib3s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3s(a0, a1, a2, a3); }
void glVertexAttrib3svNV(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib3sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib3sv(a0, a1); }
void glVertexAttrib4dNV(GLuint a0, GLdouble a1, GLdouble a2, GLdouble a3, GLdouble a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4d")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4d(a0, a1, a2, a3, a4); }
void glVertexAttrib4dvNV(GLuint a0, const GLdouble * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4dv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4dv(a0, a1); }
void glVertexAttrib4fNV(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4f")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4f(a0, a1, a2, a3, a4); }
void glVertexAttrib4fvNV(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4fv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4fv(a0, a1); }
void glVertexAttrib4sNV(GLuint a0, GLshort a1, GLshort a2, GLshort a3, GLshort a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4s")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4s(a0, a1, a2, a3, a4); }
void glVertexAttrib4svNV(GLuint a0, const GLshort * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4sv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4sv(a0, a1); }
void glVertexAttrib4ubvNV(GLuint a0, const GLubyte * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_vertex_program") && !tglmt::CoreFnAvailable("glVertexAttrib4ubv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glVertexAttrib4ubv(a0, a1); }
void glDisableiNV(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glDisablei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDisablei(a0, a1); }
void glEnableiNV(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glEnablei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEnablei(a0, a1); }
void glGetFloati_vNV(GLenum a0, GLuint a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glGetFloati_v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetFloati_v(a0, a1, a2); }
GLboolean glIsEnablediNV(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glIsEnabledi")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsEnabledi(a0, a1); }
void glScissorArrayvNV(GLuint a0, GLsizei a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glScissorArrayv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glScissorArrayv(a0, a1, a2); }
void glScissorIndexedNV(GLuint a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glScissorIndexed")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glScissorIndexed(a0, a1, a2, a3, a4); }
void glScissorIndexedvNV(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glScissorIndexedv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glScissorIndexedv(a0, a1); }
void glViewportArrayvNV(GLuint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glViewportArrayv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glViewportArrayv(a0, a1, a2); }
void glViewportIndexedfNV(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glViewportIndexedf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glViewportIndexedf(a0, a1, a2, a3, a4); }
void glViewportIndexedfvNV(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_NV_viewport_array") && !tglmt::CoreFnAvailable("glViewportIndexedfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glViewportIndexedfv(a0, a1); }
void glBlendEquationSeparateOES(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_blend_equation_separate") && !tglmt::CoreFnAvailable("glBlendEquationSeparate")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationSeparate(a0, a1); }
void glBlendFuncSeparateOES(GLenum a0, GLenum a1, GLenum a2, GLenum a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_blend_func_separate") && !tglmt::CoreFnAvailable("glBlendFuncSeparate")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFuncSeparate(a0, a1, a2, a3); }
void glBlendEquationOES(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_blend_subtract") && !tglmt::CoreFnAvailable("glBlendEquation")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquation(a0); }
void glCopyImageSubDataOES(GLuint a0, GLenum a1, GLint a2, GLint a3, GLint a4, GLint a5, GLuint a6, GLenum a7, GLint a8, GLint a9, GLint a10, GLint a11, GLsizei a12, GLsizei a13, GLsizei a14) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_copy_image") && !tglmt::CoreFnAvailable("glCopyImageSubData")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyImageSubData(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14); }
void glBlendEquationSeparateiOES(GLuint a0, GLenum a1, GLenum a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendEquationSeparatei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationSeparatei(a0, a1, a2); }
void glBlendEquationiOES(GLuint a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendEquationi")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendEquationi(a0, a1); }
void glBlendFuncSeparateiOES(GLuint a0, GLenum a1, GLenum a2, GLenum a3, GLenum a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendFuncSeparatei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFuncSeparatei(a0, a1, a2, a3, a4); }
void glBlendFunciOES(GLuint a0, GLenum a1, GLenum a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glBlendFunci")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendFunci(a0, a1, a2); }
void glColorMaskiOES(GLuint a0, GLboolean a1, GLboolean a2, GLboolean a3, GLboolean a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::CoreFnAvailable("glColorMaski")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glColorMaski(a0, a1, a2, a3, a4); }
void glDisableiOES(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glDisablei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDisablei(a0, a1); }
void glEnableiOES(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glEnablei")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEnablei(a0, a1); }
GLboolean glIsEnablediOES(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_buffers_indexed") && !tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glIsEnabledi")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsEnabledi(a0, a1); }
void glDrawElementsBaseVertexOES(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glDrawElementsBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsBaseVertex(a0, a1, a2, a3, a4); }
void glDrawElementsInstancedBaseVertexOES(GLenum a0, GLsizei a1, GLenum a2, const void * a3, GLsizei a4, GLint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glDrawElementsInstancedBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawElementsInstancedBaseVertex(a0, a1, a2, a3, a4, a5); }
void glDrawRangeElementsBaseVertexOES(GLenum a0, GLuint a1, GLuint a2, GLsizei a3, GLenum a4, const void * a5, GLint a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_draw_elements_base_vertex") && !tglmt::CoreFnAvailable("glDrawRangeElementsBaseVertex")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDrawRangeElementsBaseVertex(a0, a1, a2, a3, a4, a5, a6); }
void glBindFramebufferOES(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glBindFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindFramebuffer(a0, a1); }
void glBindRenderbufferOES(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glBindRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindRenderbuffer(a0, a1); }
GLenum glCheckFramebufferStatusOES(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLenum)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glCheckFramebufferStatus")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLenum)0; }
return tglmt::gl::glCheckFramebufferStatus(a0); }
void glDeleteFramebuffersOES(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glDeleteFramebuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteFramebuffers(a0, a1); }
void glDeleteRenderbuffersOES(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glDeleteRenderbuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteRenderbuffers(a0, a1); }
void glFramebufferRenderbufferOES(GLenum a0, GLenum a1, GLenum a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glFramebufferRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferRenderbuffer(a0, a1, a2, a3); }
void glFramebufferTexture2DOES(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glFramebufferTexture2D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture2D(a0, a1, a2, a3, a4); }
void glGenFramebuffersOES(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glGenFramebuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenFramebuffers(a0, a1); }
void glGenRenderbuffersOES(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glGenRenderbuffers")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenRenderbuffers(a0, a1); }
void glGenerateMipmapOES(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glGenerateMipmap")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenerateMipmap(a0); }
void glGetFramebufferAttachmentParameterivOES(GLenum a0, GLenum a1, GLenum a2, GLint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glGetFramebufferAttachmentParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetFramebufferAttachmentParameteriv(a0, a1, a2, a3); }
void glGetRenderbufferParameterivOES(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glGetRenderbufferParameteriv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetRenderbufferParameteriv(a0, a1, a2); }
GLboolean glIsFramebufferOES(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glIsFramebuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsFramebuffer(a0); }
GLboolean glIsRenderbufferOES(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glIsRenderbuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsRenderbuffer(a0); }
void glRenderbufferStorageOES(GLenum a0, GLenum a1, GLsizei a2, GLsizei a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_framebuffer_object") && !tglmt::CoreFnAvailable("glRenderbufferStorage")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glRenderbufferStorage(a0, a1, a2, a3); }
void glFramebufferTextureOES(GLenum a0, GLenum a1, GLuint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_geometry_shader") && !tglmt::CoreFnAvailable("glFramebufferTexture")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture(a0, a1, a2, a3); }
void glGetProgramBinaryOES(GLuint a0, GLsizei a1, GLsizei * a2, GLenum * a3, void * a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_get_program_binary") && !tglmt::CoreFnAvailable("glGetProgramBinary")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetProgramBinary(a0, a1, a2, a3, a4); }
void glProgramBinaryOES(GLuint a0, GLenum a1, const void * a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_get_program_binary") && !tglmt::CoreFnAvailable("glProgramBinary")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glProgramBinary(a0, a1, a2, a3); }
void glGetBufferPointervOES(GLenum a0, GLenum a1, void ** a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_mapbuffer") && !tglmt::CoreFnAvailable("glGetBufferPointerv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetBufferPointerv(a0, a1, a2); }
void * glMapBufferOES(GLenum a0, GLenum a1) {
if (!tglmt::Context::CurrentPtr()) { return (void *)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_mapbuffer") && !tglmt::CoreFnAvailable("glMapBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (void *)0; }
return tglmt::gl::glMapBuffer(a0, a1); }
GLboolean glUnmapBufferOES(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_mapbuffer") && !tglmt::CoreFnAvailable("glUnmapBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glUnmapBuffer(a0); }
void glPrimitiveBoundingBoxOES(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4, GLfloat a5, GLfloat a6, GLfloat a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_primitive_bounding_box") && !tglmt::CoreFnAvailable("glPrimitiveBoundingBox")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPrimitiveBoundingBox(a0, a1, a2, a3, a4, a5, a6, a7); }
void glMinSampleShadingOES(GLfloat a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_sample_shading") && !tglmt::CoreFnAvailable("glMinSampleShading")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glMinSampleShading(a0); }
void glPatchParameteriOES(GLenum a0, GLint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_tessellation_shader") && !tglmt::CoreFnAvailable("glPatchParameteri")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPatchParameteri(a0, a1); }
void glCompressedTexImage3DOES(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLint a6, GLsizei a7, const void * a8) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_3D") && !tglmt::CoreFnAvailable("glCompressedTexImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
void glCompressedTexSubImage3DOES(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLsizei a9, const void * a10) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_3D") && !tglmt::CoreFnAvailable("glCompressedTexSubImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCompressedTexSubImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void glCopyTexSubImage3DOES(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLint a6, GLsizei a7, GLsizei a8) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_3D") && !tglmt::CoreFnAvailable("glCopyTexSubImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glCopyTexSubImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
void glFramebufferTexture3DOES(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLint a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_3D") && !tglmt::CoreFnAvailable("glFramebufferTexture3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture3D(a0, a1, a2, a3, a4, a5); }
void glTexSubImage3DOES(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLsizei a5, GLsizei a6, GLsizei a7, GLenum a8, GLenum a9, const void * a10) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_3D") && !tglmt::CoreFnAvailable("glTexSubImage3D")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexSubImage3D(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
void glGetSamplerParameterIivOES(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glGetSamplerParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetSamplerParameterIiv(a0, a1, a2); }
void glGetSamplerParameterIuivOES(GLuint a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glGetSamplerParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetSamplerParameterIuiv(a0, a1, a2); }
void glGetTexParameterIivOES(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glGetTexParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTexParameterIiv(a0, a1, a2); }
void glGetTexParameterIuivOES(GLenum a0, GLenum a1, GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glGetTexParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTexParameterIuiv(a0, a1, a2); }
void glSamplerParameterIivOES(GLuint a0, GLenum a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glSamplerParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSamplerParameterIiv(a0, a1, a2); }
void glSamplerParameterIuivOES(GLuint a0, GLenum a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glSamplerParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSamplerParameterIuiv(a0, a1, a2); }
void glTexParameterIivOES(GLenum a0, GLenum a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glTexParameterIiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexParameterIiv(a0, a1, a2); }
void glTexParameterIuivOES(GLenum a0, GLenum a1, const GLuint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_border_clamp") && !tglmt::CoreFnAvailable("glTexParameterIuiv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexParameterIuiv(a0, a1, a2); }
void glTexBufferOES(GLenum a0, GLenum a1, GLuint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_buffer") && !tglmt::CoreFnAvailable("glTexBuffer")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexBuffer(a0, a1, a2); }
void glTexBufferRangeOES(GLenum a0, GLenum a1, GLuint a2, GLintptr a3, GLsizeiptr a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_buffer") && !tglmt::CoreFnAvailable("glTexBufferRange")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexBufferRange(a0, a1, a2, a3, a4); }
void glGetTexGenfvOES(GLenum a0, GLenum a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_cube_map") && !tglmt::CoreFnAvailable("glGetTexGenfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTexGenfv(a0, a1, a2); }
void glGetTexGenivOES(GLenum a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_cube_map") && !tglmt::CoreFnAvailable("glGetTexGeniv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetTexGeniv(a0, a1, a2); }
void glTexGenfOES(GLenum a0, GLenum a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_cube_map") && !tglmt::CoreFnAvailable("glTexGenf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexGenf(a0, a1, a2); }
void glTexGenfvOES(GLenum a0, GLenum a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_cube_map") && !tglmt::CoreFnAvailable("glTexGenfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexGenfv(a0, a1, a2); }
void glTexGeniOES(GLenum a0, GLenum a1, GLint a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_cube_map") && !tglmt::CoreFnAvailable("glTexGeni")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexGeni(a0, a1, a2); }
void glTexGenivOES(GLenum a0, GLenum a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_cube_map") && !tglmt::CoreFnAvailable("glTexGeniv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexGeniv(a0, a1, a2); }
void glTexStorage3DMultisampleOES(GLenum a0, GLsizei a1, GLenum a2, GLsizei a3, GLsizei a4, GLsizei a5, GLboolean a6) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_storage_multisample_2d_array") && !tglmt::CoreFnAvailable("glTexStorage3DMultisample")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTexStorage3DMultisample(a0, a1, a2, a3, a4, a5, a6); }
void glTextureViewOES(GLuint a0, GLenum a1, GLuint a2, GLenum a3, GLuint a4, GLuint a5, GLuint a6, GLuint a7) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_texture_view") && !tglmt::CoreFnAvailable("glTextureView")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glTextureView(a0, a1, a2, a3, a4, a5, a6, a7); }
void glBindVertexArrayOES(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_vertex_array_object") && !tglmt::CoreFnAvailable("glBindVertexArray")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindVertexArray(a0); }
void glDeleteVertexArraysOES(GLsizei a0, const GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_vertex_array_object") && !tglmt::CoreFnAvailable("glDeleteVertexArrays")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteVertexArrays(a0, a1); }
void glGenVertexArraysOES(GLsizei a0, GLuint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_vertex_array_object") && !tglmt::CoreFnAvailable("glGenVertexArrays")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGenVertexArrays(a0, a1); }
GLboolean glIsVertexArrayOES(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_OES_vertex_array_object") && !tglmt::CoreFnAvailable("glIsVertexArray")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsVertexArray(a0); }
void glGetFloati_vOES(GLenum a0, GLuint a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glGetFloati_v")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetFloati_v(a0, a1, a2); }
void glScissorArrayvOES(GLuint a0, GLsizei a1, const GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glScissorArrayv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glScissorArrayv(a0, a1, a2); }
void glScissorIndexedOES(GLuint a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glScissorIndexed")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glScissorIndexed(a0, a1, a2, a3, a4); }
void glScissorIndexedvOES(GLuint a0, const GLint * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glScissorIndexedv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glScissorIndexedv(a0, a1); }
void glViewportArrayvOES(GLuint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glViewportArrayv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glViewportArrayv(a0, a1, a2); }
void glViewportIndexedfOES(GLuint a0, GLfloat a1, GLfloat a2, GLfloat a3, GLfloat a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glViewportIndexedf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glViewportIndexedf(a0, a1, a2, a3, a4); }
void glViewportIndexedfvOES(GLuint a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glViewportIndexedfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glViewportIndexedfv(a0, a1); }
void glPointParameterfSGIS(GLenum a0, GLfloat a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_SGIS_point_parameters") && !tglmt::CoreFnAvailable("glPointParameterf")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameterf(a0, a1); }
void glPointParameterfvSGIS(GLenum a0, const GLfloat * a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_SGIS_point_parameters") && !tglmt::CoreFnAvailable("glPointParameterfv")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glPointParameterfv(a0, a1); }
void glAttachObjectARB(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glAttachObjectARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glAttachObjectARB(a0, a1); }
GLuint glCreateProgramObjectARB(void) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glCreateProgramObjectARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glCreateProgramObjectARB(); }
GLuint glCreateShaderObjectARB(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glCreateShaderObjectARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glCreateShaderObjectARB(a0); }
void glDeleteObjectARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glDeleteObjectARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDeleteObjectARB(a0); }
void glDetachObjectARB(GLuint a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glDetachObjectARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDetachObjectARB(a0, a1); }
void glGetAttachedObjectsARB(GLuint a0, GLsizei a1, GLsizei * a2, GLuint * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetAttachedObjectsARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetAttachedObjectsARB(a0, a1, a2, a3); }
GLuint glGetHandleARB(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetHandleARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glGetHandleARB(a0); }
void glGetInfoLogARB(GLuint a0, GLsizei a1, GLsizei * a2, GLchar * a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetInfoLogARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetInfoLogARB(a0, a1, a2, a3); }
void glGetObjectParameterfvARB(GLuint a0, GLenum a1, GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetObjectParameterfvARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetObjectParameterfvARB(a0, a1, a2); }
void glGetObjectParameterivARB(GLuint a0, GLenum a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glGetObjectParameterivARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetObjectParameterivARB(a0, a1, a2); }
void glUseProgramObjectARB(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_shader_objects") && !tglmt::CoreFnAvailable("glUseProgramObjectARB")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUseProgramObjectARB(a0); }
void glDepthRangeArraydvNV(GLuint a0, GLsizei a1, const GLdouble * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_viewport_array") && !tglmt::CoreFnAvailable("glDepthRangeArraydvNV")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDepthRangeArraydvNV(a0, a1, a2); }
void glDepthRangeIndexeddNV(GLuint a0, GLdouble a1, GLdouble a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_ARB_viewport_array") && !tglmt::CoreFnAvailable("glDepthRangeIndexeddNV")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDepthRangeIndexeddNV(a0, a1, a2); }
void glDisableIndexedEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers2") && !tglmt::CoreFnAvailable("glDisableIndexedEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDisableIndexedEXT(a0, a1); }
void glEnableIndexedEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers2") && !tglmt::CoreFnAvailable("glEnableIndexedEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glEnableIndexedEXT(a0, a1); }
void glGetBooleanIndexedvEXT(GLenum a0, GLuint a1, GLboolean * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers2") && !tglmt::CoreFnAvailable("glGetBooleanIndexedvEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetBooleanIndexedvEXT(a0, a1, a2); }
void glGetIntegerIndexedvEXT(GLenum a0, GLuint a1, GLint * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers2") && !tglmt::CoreFnAvailable("glGetIntegerIndexedvEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glGetIntegerIndexedvEXT(a0, a1, a2); }
GLboolean glIsEnabledIndexedEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLboolean)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_direct_state_access") && !tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers2") && !tglmt::CoreFnAvailable("glIsEnabledIndexedEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLboolean)0; }
return tglmt::gl::glIsEnabledIndexedEXT(a0, a1); }
void glColorMaskIndexedEXT(GLuint a0, GLboolean a1, GLboolean a2, GLboolean a3, GLboolean a4) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_draw_buffers2") && !tglmt::CoreFnAvailable("glColorMaskIndexedEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glColorMaskIndexedEXT(a0, a1, a2, a3, a4); }
void glSamplePatternEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multisample") && !tglmt::CoreFnAvailable("glSamplePatternEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glSamplePatternEXT(a0); }
void glFramebufferTexture2DMultisampleEXT(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4, GLsizei a5) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_multisampled_render_to_texture") && !tglmt::CoreFnAvailable("glFramebufferTexture2DMultisampleEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glFramebufferTexture2DMultisampleEXT(a0, a1, a2, a3, a4, a5); }
void glActiveProgramEXT(GLuint a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glActiveProgramEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glActiveProgramEXT(a0); }
GLuint glCreateShaderProgramEXT(GLenum a0, const GLchar * a1) {
if (!tglmt::Context::CurrentPtr()) { return (GLuint)0; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glCreateShaderProgramEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return (GLuint)0; }
return tglmt::gl::glCreateShaderProgramEXT(a0, a1); }
void glUseShaderProgramEXT(GLenum a0, GLuint a1) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_separate_shader_objects") && !tglmt::CoreFnAvailable("glUseShaderProgramEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glUseShaderProgramEXT(a0, a1); }
void glActiveStencilFaceEXT(GLenum a0) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_stencil_two_side") && !tglmt::CoreFnAvailable("glActiveStencilFaceEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glActiveStencilFaceEXT(a0); }
void glClearColorIiEXT(GLint a0, GLint a1, GLint a2, GLint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_integer") && !tglmt::CoreFnAvailable("glClearColorIiEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClearColorIiEXT(a0, a1, a2, a3); }
void glClearColorIuiEXT(GLuint a0, GLuint a1, GLuint a2, GLuint a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_texture_integer") && !tglmt::CoreFnAvailable("glClearColorIuiEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glClearColorIuiEXT(a0, a1, a2, a3); }
void glBindBufferOffsetEXT(GLenum a0, GLuint a1, GLuint a2, GLintptr a3) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_EXT_transform_feedback") && !tglmt::CoreFnAvailable("glBindBufferOffsetEXT")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBindBufferOffsetEXT(a0, a1, a2, a3); }
void glBlendBarrierKHR(void) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_KHR_blend_equation_advanced") && !tglmt::CoreFnAvailable("glBlendBarrierKHR")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glBlendBarrierKHR(); }
void glDepthRangeArrayfvOES(GLuint a0, GLsizei a1, const GLfloat * a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glDepthRangeArrayfvOES")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDepthRangeArrayfvOES(a0, a1, a2); }
void glDepthRangeIndexedfOES(GLuint a0, GLfloat a1, GLfloat a2) {
if (!tglmt::Context::CurrentPtr()) { return; }
if (!tglmt::tglmt_extension_advertised("GL_OES_viewport_array") && !tglmt::CoreFnAvailable("glDepthRangeIndexedfOES")) { tglmt::Context::CurrentPtr()->errors.Record(0x0502); return; }
tglmt::gl::glDepthRangeIndexedfOES(a0, a1, a2); }
} // extern "C"

namespace tglmt {
struct ExtAliasEntry { const char* fn; const char* ext; void* ptr; };
extern const ExtAliasEntry kExtAliasTable[] = {
    {"glActiveProgramEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glActiveProgramEXT)},
    {"glActiveShaderProgramEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glActiveShaderProgramEXT)},
    {"glActiveStencilFaceEXT", "GL_EXT_stencil_two_side", reinterpret_cast<void*>(&glActiveStencilFaceEXT)},
    {"glActiveTextureARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glActiveTextureARB)},
    {"glAreTexturesResidentEXT", "GL_EXT_texture_object", reinterpret_cast<void*>(&glAreTexturesResidentEXT)},
    {"glArrayElementEXT", "GL_EXT_vertex_array", reinterpret_cast<void*>(&glArrayElementEXT)},
    {"glAttachObjectARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glAttachObjectARB)},
    {"glBeginConditionalRenderNV", "GL_NV_conditional_render", reinterpret_cast<void*>(&glBeginConditionalRenderNV)},
    {"glBeginQueryARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glBeginQueryARB)},
    {"glBeginQueryEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glBeginQueryEXT)},
    {"glBeginQueryEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glBeginQueryEXT)},
    {"glBeginTransformFeedbackEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glBeginTransformFeedbackEXT)},
    {"glBeginTransformFeedbackNV", "GL_NV_transform_feedback", reinterpret_cast<void*>(&glBeginTransformFeedbackNV)},
    {"glBindAttribLocationARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glBindAttribLocationARB)},
    {"glBindBufferARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glBindBufferARB)},
    {"glBindBufferBaseEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glBindBufferBaseEXT)},
    {"glBindBufferBaseNV", "GL_NV_transform_feedback", reinterpret_cast<void*>(&glBindBufferBaseNV)},
    {"glBindBufferOffsetEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glBindBufferOffsetEXT)},
    {"glBindBufferRangeEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glBindBufferRangeEXT)},
    {"glBindBufferRangeNV", "GL_NV_transform_feedback", reinterpret_cast<void*>(&glBindBufferRangeNV)},
    {"glBindFragDataLocationEXT", "GL_EXT_blend_func_extended", reinterpret_cast<void*>(&glBindFragDataLocationEXT)},
    {"glBindFragDataLocationEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glBindFragDataLocationEXT)},
    {"glBindFragDataLocationIndexedEXT", "GL_EXT_blend_func_extended", reinterpret_cast<void*>(&glBindFragDataLocationIndexedEXT)},
    {"glBindFramebufferEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glBindFramebufferEXT)},
    {"glBindFramebufferOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glBindFramebufferOES)},
    {"glBindProgramPipelineEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glBindProgramPipelineEXT)},
    {"glBindRenderbufferEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glBindRenderbufferEXT)},
    {"glBindRenderbufferOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glBindRenderbufferOES)},
    {"glBindTextureEXT", "GL_EXT_texture_object", reinterpret_cast<void*>(&glBindTextureEXT)},
    {"glBindTransformFeedbackNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glBindTransformFeedbackNV)},
    {"glBindVertexArrayAPPLE", "GL_APPLE_vertex_array_object", reinterpret_cast<void*>(&glBindVertexArrayAPPLE)},
    {"glBindVertexArrayOES", "GL_OES_vertex_array_object", reinterpret_cast<void*>(&glBindVertexArrayOES)},
    {"glBlendBarrierKHR", "GL_KHR_blend_equation_advanced", reinterpret_cast<void*>(&glBlendBarrierKHR)},
    {"glBlendColorEXT", "GL_EXT_blend_color", reinterpret_cast<void*>(&glBlendColorEXT)},
    {"glBlendEquationEXT", "GL_EXT_blend_minmax", reinterpret_cast<void*>(&glBlendEquationEXT)},
    {"glBlendEquationOES", "GL_OES_blend_subtract", reinterpret_cast<void*>(&glBlendEquationOES)},
    {"glBlendEquationSeparateEXT", "GL_EXT_blend_equation_separate", reinterpret_cast<void*>(&glBlendEquationSeparateEXT)},
    {"glBlendEquationSeparateOES", "GL_OES_blend_equation_separate", reinterpret_cast<void*>(&glBlendEquationSeparateOES)},
    {"glBlendEquationSeparateiARB", "GL_ARB_draw_buffers_blend", reinterpret_cast<void*>(&glBlendEquationSeparateiARB)},
    {"glBlendEquationSeparateiEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendEquationSeparateiEXT)},
    {"glBlendEquationSeparateiOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendEquationSeparateiOES)},
    {"glBlendEquationiARB", "GL_ARB_draw_buffers_blend", reinterpret_cast<void*>(&glBlendEquationiARB)},
    {"glBlendEquationiEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendEquationiEXT)},
    {"glBlendEquationiOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendEquationiOES)},
    {"glBlendFuncSeparateEXT", "GL_EXT_blend_func_separate", reinterpret_cast<void*>(&glBlendFuncSeparateEXT)},
    {"glBlendFuncSeparateOES", "GL_OES_blend_func_separate", reinterpret_cast<void*>(&glBlendFuncSeparateOES)},
    {"glBlendFuncSeparateiARB", "GL_ARB_draw_buffers_blend", reinterpret_cast<void*>(&glBlendFuncSeparateiARB)},
    {"glBlendFuncSeparateiEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendFuncSeparateiEXT)},
    {"glBlendFuncSeparateiOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendFuncSeparateiOES)},
    {"glBlendFunciARB", "GL_ARB_draw_buffers_blend", reinterpret_cast<void*>(&glBlendFunciARB)},
    {"glBlendFunciEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendFunciEXT)},
    {"glBlendFunciOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glBlendFunciOES)},
    {"glBlitFramebufferANGLE", "GL_ANGLE_framebuffer_blit", reinterpret_cast<void*>(&glBlitFramebufferANGLE)},
    {"glBlitFramebufferEXT", "GL_EXT_framebuffer_blit", reinterpret_cast<void*>(&glBlitFramebufferEXT)},
    {"glBlitFramebufferNV", "GL_NV_framebuffer_blit", reinterpret_cast<void*>(&glBlitFramebufferNV)},
    {"glBufferDataARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glBufferDataARB)},
    {"glBufferStorageEXT", "GL_EXT_buffer_storage", reinterpret_cast<void*>(&glBufferStorageEXT)},
    {"glBufferSubDataARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glBufferSubDataARB)},
    {"glCheckFramebufferStatusEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glCheckFramebufferStatusEXT)},
    {"glCheckFramebufferStatusOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glCheckFramebufferStatusOES)},
    {"glCheckNamedFramebufferStatusEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glCheckNamedFramebufferStatusEXT)},
    {"glClampColorARB", "GL_ARB_color_buffer_float", reinterpret_cast<void*>(&glClampColorARB)},
    {"glClearColorIiEXT", "GL_EXT_texture_integer", reinterpret_cast<void*>(&glClearColorIiEXT)},
    {"glClearColorIuiEXT", "GL_EXT_texture_integer", reinterpret_cast<void*>(&glClearColorIuiEXT)},
    {"glClearNamedBufferDataEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glClearNamedBufferDataEXT)},
    {"glClearNamedBufferSubDataEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glClearNamedBufferSubDataEXT)},
    {"glClearTexImageEXT", "GL_EXT_clear_texture", reinterpret_cast<void*>(&glClearTexImageEXT)},
    {"glClearTexSubImageEXT", "GL_EXT_clear_texture", reinterpret_cast<void*>(&glClearTexSubImageEXT)},
    {"glClientActiveTextureARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glClientActiveTextureARB)},
    {"glClientWaitSyncAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glClientWaitSyncAPPLE)},
    {"glClipControlEXT", "GL_EXT_clip_control", reinterpret_cast<void*>(&glClipControlEXT)},
    {"glColorMaskIndexedEXT", "GL_EXT_draw_buffers2", reinterpret_cast<void*>(&glColorMaskIndexedEXT)},
    {"glColorMaskiEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glColorMaskiEXT)},
    {"glColorMaskiOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glColorMaskiOES)},
    {"glCompileShaderARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glCompileShaderARB)},
    {"glCompressedTexImage1DARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glCompressedTexImage1DARB)},
    {"glCompressedTexImage2DARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glCompressedTexImage2DARB)},
    {"glCompressedTexImage3DARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glCompressedTexImage3DARB)},
    {"glCompressedTexImage3DOES", "GL_OES_texture_3D", reinterpret_cast<void*>(&glCompressedTexImage3DOES)},
    {"glCompressedTexSubImage1DARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glCompressedTexSubImage1DARB)},
    {"glCompressedTexSubImage2DARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glCompressedTexSubImage2DARB)},
    {"glCompressedTexSubImage3DARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glCompressedTexSubImage3DARB)},
    {"glCompressedTexSubImage3DOES", "GL_OES_texture_3D", reinterpret_cast<void*>(&glCompressedTexSubImage3DOES)},
    {"glCopyBufferSubDataNV", "GL_NV_copy_buffer", reinterpret_cast<void*>(&glCopyBufferSubDataNV)},
    {"glCopyImageSubDataEXT", "GL_EXT_copy_image", reinterpret_cast<void*>(&glCopyImageSubDataEXT)},
    {"glCopyImageSubDataNV", "GL_NV_copy_image", reinterpret_cast<void*>(&glCopyImageSubDataNV)},
    {"glCopyImageSubDataOES", "GL_OES_copy_image", reinterpret_cast<void*>(&glCopyImageSubDataOES)},
    {"glCopyTexImage1DEXT", "GL_EXT_copy_texture", reinterpret_cast<void*>(&glCopyTexImage1DEXT)},
    {"glCopyTexImage2DEXT", "GL_EXT_copy_texture", reinterpret_cast<void*>(&glCopyTexImage2DEXT)},
    {"glCopyTexSubImage1DEXT", "GL_EXT_copy_texture", reinterpret_cast<void*>(&glCopyTexSubImage1DEXT)},
    {"glCopyTexSubImage2DEXT", "GL_EXT_copy_texture", reinterpret_cast<void*>(&glCopyTexSubImage2DEXT)},
    {"glCopyTexSubImage3DEXT", "GL_EXT_copy_texture", reinterpret_cast<void*>(&glCopyTexSubImage3DEXT)},
    {"glCopyTexSubImage3DOES", "GL_OES_texture_3D", reinterpret_cast<void*>(&glCopyTexSubImage3DOES)},
    {"glCreateProgramObjectARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glCreateProgramObjectARB)},
    {"glCreateShaderObjectARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glCreateShaderObjectARB)},
    {"glCreateShaderProgramEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glCreateShaderProgramEXT)},
    {"glCreateShaderProgramvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glCreateShaderProgramvEXT)},
    {"glDebugMessageCallbackARB", "GL_ARB_debug_output", reinterpret_cast<void*>(&glDebugMessageCallbackARB)},
    {"glDebugMessageCallbackKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glDebugMessageCallbackKHR)},
    {"glDebugMessageControlARB", "GL_ARB_debug_output", reinterpret_cast<void*>(&glDebugMessageControlARB)},
    {"glDebugMessageControlKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glDebugMessageControlKHR)},
    {"glDebugMessageInsertARB", "GL_ARB_debug_output", reinterpret_cast<void*>(&glDebugMessageInsertARB)},
    {"glDebugMessageInsertKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glDebugMessageInsertKHR)},
    {"glDeleteBuffersARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glDeleteBuffersARB)},
    {"glDeleteFramebuffersEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glDeleteFramebuffersEXT)},
    {"glDeleteFramebuffersOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glDeleteFramebuffersOES)},
    {"glDeleteObjectARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glDeleteObjectARB)},
    {"glDeleteProgramPipelinesEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glDeleteProgramPipelinesEXT)},
    {"glDeleteQueriesARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glDeleteQueriesARB)},
    {"glDeleteQueriesEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glDeleteQueriesEXT)},
    {"glDeleteQueriesEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glDeleteQueriesEXT)},
    {"glDeleteRenderbuffersEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glDeleteRenderbuffersEXT)},
    {"glDeleteRenderbuffersOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glDeleteRenderbuffersOES)},
    {"glDeleteSyncAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glDeleteSyncAPPLE)},
    {"glDeleteTexturesEXT", "GL_EXT_texture_object", reinterpret_cast<void*>(&glDeleteTexturesEXT)},
    {"glDeleteTransformFeedbacksNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glDeleteTransformFeedbacksNV)},
    {"glDeleteVertexArraysAPPLE", "GL_APPLE_vertex_array_object", reinterpret_cast<void*>(&glDeleteVertexArraysAPPLE)},
    {"glDeleteVertexArraysOES", "GL_OES_vertex_array_object", reinterpret_cast<void*>(&glDeleteVertexArraysOES)},
    {"glDepthRangeArraydvNV", "GL_ARB_viewport_array", reinterpret_cast<void*>(&glDepthRangeArraydvNV)},
    {"glDepthRangeArrayfvOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glDepthRangeArrayfvOES)},
    {"glDepthRangeIndexeddNV", "GL_ARB_viewport_array", reinterpret_cast<void*>(&glDepthRangeIndexeddNV)},
    {"glDepthRangeIndexedfOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glDepthRangeIndexedfOES)},
    {"glDetachObjectARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glDetachObjectARB)},
    {"glDisableIndexedEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glDisableIndexedEXT)},
    {"glDisableIndexedEXT", "GL_EXT_draw_buffers2", reinterpret_cast<void*>(&glDisableIndexedEXT)},
    {"glDisableVertexArrayAttribEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glDisableVertexArrayAttribEXT)},
    {"glDisableVertexAttribArrayARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glDisableVertexAttribArrayARB)},
    {"glDisableVertexAttribArrayARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glDisableVertexAttribArrayARB)},
    {"glDisableiEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glDisableiEXT)},
    {"glDisableiNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glDisableiNV)},
    {"glDisableiOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glDisableiOES)},
    {"glDisableiOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glDisableiOES)},
    {"glDiscardFramebufferEXT", "GL_EXT_discard_framebuffer", reinterpret_cast<void*>(&glDiscardFramebufferEXT)},
    {"glDispatchComputeGroupSizeARB", "GL_ARB_compute_variable_group_size", reinterpret_cast<void*>(&glDispatchComputeGroupSizeARB)},
    {"glDrawArraysEXT", "GL_EXT_vertex_array", reinterpret_cast<void*>(&glDrawArraysEXT)},
    {"glDrawArraysInstancedANGLE", "GL_ANGLE_instanced_arrays", reinterpret_cast<void*>(&glDrawArraysInstancedANGLE)},
    {"glDrawArraysInstancedARB", "GL_ARB_draw_instanced", reinterpret_cast<void*>(&glDrawArraysInstancedARB)},
    {"glDrawArraysInstancedBaseInstanceEXT", "GL_EXT_base_instance", reinterpret_cast<void*>(&glDrawArraysInstancedBaseInstanceEXT)},
    {"glDrawArraysInstancedEXT", "GL_EXT_draw_instanced", reinterpret_cast<void*>(&glDrawArraysInstancedEXT)},
    {"glDrawArraysInstancedEXT", "GL_EXT_instanced_arrays", reinterpret_cast<void*>(&glDrawArraysInstancedEXT)},
    {"glDrawArraysInstancedNV", "GL_NV_draw_instanced", reinterpret_cast<void*>(&glDrawArraysInstancedNV)},
    {"glDrawBuffersARB", "GL_ARB_draw_buffers", reinterpret_cast<void*>(&glDrawBuffersARB)},
    {"glDrawBuffersATI", "GL_ATI_draw_buffers", reinterpret_cast<void*>(&glDrawBuffersATI)},
    {"glDrawBuffersEXT", "GL_EXT_draw_buffers", reinterpret_cast<void*>(&glDrawBuffersEXT)},
    {"glDrawBuffersNV", "GL_NV_draw_buffers", reinterpret_cast<void*>(&glDrawBuffersNV)},
    {"glDrawElementsBaseVertexEXT", "GL_EXT_draw_elements_base_vertex", reinterpret_cast<void*>(&glDrawElementsBaseVertexEXT)},
    {"glDrawElementsBaseVertexOES", "GL_OES_draw_elements_base_vertex", reinterpret_cast<void*>(&glDrawElementsBaseVertexOES)},
    {"glDrawElementsInstancedANGLE", "GL_ANGLE_instanced_arrays", reinterpret_cast<void*>(&glDrawElementsInstancedANGLE)},
    {"glDrawElementsInstancedARB", "GL_ARB_draw_instanced", reinterpret_cast<void*>(&glDrawElementsInstancedARB)},
    {"glDrawElementsInstancedBaseInstanceEXT", "GL_EXT_base_instance", reinterpret_cast<void*>(&glDrawElementsInstancedBaseInstanceEXT)},
    {"glDrawElementsInstancedBaseVertexBaseInstanceEXT", "GL_EXT_base_instance", reinterpret_cast<void*>(&glDrawElementsInstancedBaseVertexBaseInstanceEXT)},
    {"glDrawElementsInstancedBaseVertexEXT", "GL_EXT_draw_elements_base_vertex", reinterpret_cast<void*>(&glDrawElementsInstancedBaseVertexEXT)},
    {"glDrawElementsInstancedBaseVertexOES", "GL_OES_draw_elements_base_vertex", reinterpret_cast<void*>(&glDrawElementsInstancedBaseVertexOES)},
    {"glDrawElementsInstancedEXT", "GL_EXT_draw_instanced", reinterpret_cast<void*>(&glDrawElementsInstancedEXT)},
    {"glDrawElementsInstancedEXT", "GL_EXT_instanced_arrays", reinterpret_cast<void*>(&glDrawElementsInstancedEXT)},
    {"glDrawElementsInstancedNV", "GL_NV_draw_instanced", reinterpret_cast<void*>(&glDrawElementsInstancedNV)},
    {"glDrawRangeElementsBaseVertexEXT", "GL_EXT_draw_elements_base_vertex", reinterpret_cast<void*>(&glDrawRangeElementsBaseVertexEXT)},
    {"glDrawRangeElementsBaseVertexOES", "GL_OES_draw_elements_base_vertex", reinterpret_cast<void*>(&glDrawRangeElementsBaseVertexOES)},
    {"glDrawRangeElementsEXT", "GL_EXT_draw_range_elements", reinterpret_cast<void*>(&glDrawRangeElementsEXT)},
    {"glDrawTransformFeedbackEXT", "GL_EXT_draw_transform_feedback", reinterpret_cast<void*>(&glDrawTransformFeedbackEXT)},
    {"glDrawTransformFeedbackInstancedEXT", "GL_EXT_draw_transform_feedback", reinterpret_cast<void*>(&glDrawTransformFeedbackInstancedEXT)},
    {"glDrawTransformFeedbackNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glDrawTransformFeedbackNV)},
    {"glEnableIndexedEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glEnableIndexedEXT)},
    {"glEnableIndexedEXT", "GL_EXT_draw_buffers2", reinterpret_cast<void*>(&glEnableIndexedEXT)},
    {"glEnableVertexArrayAttribEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glEnableVertexArrayAttribEXT)},
    {"glEnableVertexAttribArrayARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glEnableVertexAttribArrayARB)},
    {"glEnableVertexAttribArrayARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glEnableVertexAttribArrayARB)},
    {"glEnableiEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glEnableiEXT)},
    {"glEnableiNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glEnableiNV)},
    {"glEnableiOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glEnableiOES)},
    {"glEnableiOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glEnableiOES)},
    {"glEndConditionalRenderNV", "GL_NV_conditional_render", reinterpret_cast<void*>(&glEndConditionalRenderNV)},
    {"glEndQueryARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glEndQueryARB)},
    {"glEndQueryEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glEndQueryEXT)},
    {"glEndQueryEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glEndQueryEXT)},
    {"glEndTransformFeedbackEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glEndTransformFeedbackEXT)},
    {"glEndTransformFeedbackNV", "GL_NV_transform_feedback", reinterpret_cast<void*>(&glEndTransformFeedbackNV)},
    {"glFenceSyncAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glFenceSyncAPPLE)},
    {"glFlushMappedBufferRangeAPPLE", "GL_APPLE_flush_buffer_range", reinterpret_cast<void*>(&glFlushMappedBufferRangeAPPLE)},
    {"glFlushMappedBufferRangeEXT", "GL_EXT_map_buffer_range", reinterpret_cast<void*>(&glFlushMappedBufferRangeEXT)},
    {"glFlushMappedNamedBufferRangeEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glFlushMappedNamedBufferRangeEXT)},
    {"glFogCoordPointerEXT", "GL_EXT_fog_coord", reinterpret_cast<void*>(&glFogCoordPointerEXT)},
    {"glFogCoorddEXT", "GL_EXT_fog_coord", reinterpret_cast<void*>(&glFogCoorddEXT)},
    {"glFogCoorddvEXT", "GL_EXT_fog_coord", reinterpret_cast<void*>(&glFogCoorddvEXT)},
    {"glFogCoordfEXT", "GL_EXT_fog_coord", reinterpret_cast<void*>(&glFogCoordfEXT)},
    {"glFogCoordfvEXT", "GL_EXT_fog_coord", reinterpret_cast<void*>(&glFogCoordfvEXT)},
    {"glFramebufferParameteriMESA", "GL_MESA_framebuffer_flip_y", reinterpret_cast<void*>(&glFramebufferParameteriMESA)},
    {"glFramebufferRenderbufferEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glFramebufferRenderbufferEXT)},
    {"glFramebufferRenderbufferOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glFramebufferRenderbufferOES)},
    {"glFramebufferTexture1DEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glFramebufferTexture1DEXT)},
    {"glFramebufferTexture2DEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glFramebufferTexture2DEXT)},
    {"glFramebufferTexture2DMultisampleEXT", "GL_EXT_multisampled_render_to_texture", reinterpret_cast<void*>(&glFramebufferTexture2DMultisampleEXT)},
    {"glFramebufferTexture2DOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glFramebufferTexture2DOES)},
    {"glFramebufferTexture3DEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glFramebufferTexture3DEXT)},
    {"glFramebufferTexture3DOES", "GL_OES_texture_3D", reinterpret_cast<void*>(&glFramebufferTexture3DOES)},
    {"glFramebufferTextureARB", "GL_ARB_geometry_shader4", reinterpret_cast<void*>(&glFramebufferTextureARB)},
    {"glFramebufferTextureEXT", "GL_EXT_geometry_shader", reinterpret_cast<void*>(&glFramebufferTextureEXT)},
    {"glFramebufferTextureEXT", "GL_NV_geometry_program4", reinterpret_cast<void*>(&glFramebufferTextureEXT)},
    {"glFramebufferTextureFaceARB", "GL_ARB_geometry_shader4", reinterpret_cast<void*>(&glFramebufferTextureFaceARB)},
    {"glFramebufferTextureFaceEXT", "GL_NV_geometry_program4", reinterpret_cast<void*>(&glFramebufferTextureFaceEXT)},
    {"glFramebufferTextureLayerARB", "GL_ARB_geometry_shader4", reinterpret_cast<void*>(&glFramebufferTextureLayerARB)},
    {"glFramebufferTextureLayerEXT", "GL_EXT_texture_array", reinterpret_cast<void*>(&glFramebufferTextureLayerEXT)},
    {"glFramebufferTextureLayerEXT", "GL_NV_geometry_program4", reinterpret_cast<void*>(&glFramebufferTextureLayerEXT)},
    {"glFramebufferTextureOES", "GL_OES_geometry_shader", reinterpret_cast<void*>(&glFramebufferTextureOES)},
    {"glGenBuffersARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glGenBuffersARB)},
    {"glGenFramebuffersEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glGenFramebuffersEXT)},
    {"glGenFramebuffersOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glGenFramebuffersOES)},
    {"glGenProgramPipelinesEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glGenProgramPipelinesEXT)},
    {"glGenQueriesARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glGenQueriesARB)},
    {"glGenQueriesEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGenQueriesEXT)},
    {"glGenQueriesEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glGenQueriesEXT)},
    {"glGenRenderbuffersEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glGenRenderbuffersEXT)},
    {"glGenRenderbuffersOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glGenRenderbuffersOES)},
    {"glGenTexturesEXT", "GL_EXT_texture_object", reinterpret_cast<void*>(&glGenTexturesEXT)},
    {"glGenTransformFeedbacksNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glGenTransformFeedbacksNV)},
    {"glGenVertexArraysAPPLE", "GL_APPLE_vertex_array_object", reinterpret_cast<void*>(&glGenVertexArraysAPPLE)},
    {"glGenVertexArraysOES", "GL_OES_vertex_array_object", reinterpret_cast<void*>(&glGenVertexArraysOES)},
    {"glGenerateMipmapEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glGenerateMipmapEXT)},
    {"glGenerateMipmapOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glGenerateMipmapOES)},
    {"glGetActiveAttribARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glGetActiveAttribARB)},
    {"glGetActiveUniformARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetActiveUniformARB)},
    {"glGetAttachedObjectsARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetAttachedObjectsARB)},
    {"glGetAttribLocationARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glGetAttribLocationARB)},
    {"glGetBooleanIndexedvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetBooleanIndexedvEXT)},
    {"glGetBooleanIndexedvEXT", "GL_EXT_draw_buffers2", reinterpret_cast<void*>(&glGetBooleanIndexedvEXT)},
    {"glGetBufferParameterivARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glGetBufferParameterivARB)},
    {"glGetBufferPointervARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glGetBufferPointervARB)},
    {"glGetBufferPointervOES", "GL_OES_mapbuffer", reinterpret_cast<void*>(&glGetBufferPointervOES)},
    {"glGetBufferSubDataARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glGetBufferSubDataARB)},
    {"glGetCompressedTexImageARB", "GL_ARB_texture_compression", reinterpret_cast<void*>(&glGetCompressedTexImageARB)},
    {"glGetDebugMessageLogARB", "GL_ARB_debug_output", reinterpret_cast<void*>(&glGetDebugMessageLogARB)},
    {"glGetDebugMessageLogKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glGetDebugMessageLogKHR)},
    {"glGetDoublei_vEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetDoublei_vEXT)},
    {"glGetFloati_vEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetFloati_vEXT)},
    {"glGetFloati_vNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glGetFloati_vNV)},
    {"glGetFloati_vOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glGetFloati_vOES)},
    {"glGetFragDataIndexEXT", "GL_EXT_blend_func_extended", reinterpret_cast<void*>(&glGetFragDataIndexEXT)},
    {"glGetFragDataLocationEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glGetFragDataLocationEXT)},
    {"glGetFramebufferAttachmentParameterivEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glGetFramebufferAttachmentParameterivEXT)},
    {"glGetFramebufferAttachmentParameterivOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glGetFramebufferAttachmentParameterivOES)},
    {"glGetFramebufferParameterivMESA", "GL_MESA_framebuffer_flip_y", reinterpret_cast<void*>(&glGetFramebufferParameterivMESA)},
    {"glGetGraphicsResetStatusARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetGraphicsResetStatusARB)},
    {"glGetGraphicsResetStatusEXT", "GL_EXT_robustness", reinterpret_cast<void*>(&glGetGraphicsResetStatusEXT)},
    {"glGetGraphicsResetStatusKHR", "GL_KHR_robustness", reinterpret_cast<void*>(&glGetGraphicsResetStatusKHR)},
    {"glGetHandleARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetHandleARB)},
    {"glGetInfoLogARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetInfoLogARB)},
    {"glGetInteger64vAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glGetInteger64vAPPLE)},
    {"glGetInteger64vEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGetInteger64vEXT)},
    {"glGetIntegerIndexedvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetIntegerIndexedvEXT)},
    {"glGetIntegerIndexedvEXT", "GL_EXT_draw_buffers2", reinterpret_cast<void*>(&glGetIntegerIndexedvEXT)},
    {"glGetIntegeri_vEXT", "GL_EXT_multiview_draw_buffers", reinterpret_cast<void*>(&glGetIntegeri_vEXT)},
    {"glGetMultisamplefvNV", "GL_NV_explicit_multisample", reinterpret_cast<void*>(&glGetMultisamplefvNV)},
    {"glGetNamedBufferParameterivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetNamedBufferParameterivEXT)},
    {"glGetNamedBufferPointervEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetNamedBufferPointervEXT)},
    {"glGetNamedBufferSubDataEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetNamedBufferSubDataEXT)},
    {"glGetNamedFramebufferAttachmentParameterivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetNamedFramebufferAttachmentParameterivEXT)},
    {"glGetNamedFramebufferParameterivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetNamedFramebufferParameterivEXT)},
    {"glGetNamedRenderbufferParameterivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glGetNamedRenderbufferParameterivEXT)},
    {"glGetObjectLabelEXT", "GL_EXT_debug_label", reinterpret_cast<void*>(&glGetObjectLabelEXT)},
    {"glGetObjectLabelKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glGetObjectLabelKHR)},
    {"glGetObjectParameterfvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetObjectParameterfvARB)},
    {"glGetObjectParameterivARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetObjectParameterivARB)},
    {"glGetObjectPtrLabelKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glGetObjectPtrLabelKHR)},
    {"glGetPointervEXT", "GL_EXT_vertex_array", reinterpret_cast<void*>(&glGetPointervEXT)},
    {"glGetPointervKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glGetPointervKHR)},
    {"glGetProgramBinaryOES", "GL_OES_get_program_binary", reinterpret_cast<void*>(&glGetProgramBinaryOES)},
    {"glGetProgramPipelineInfoLogEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glGetProgramPipelineInfoLogEXT)},
    {"glGetProgramPipelineivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glGetProgramPipelineivEXT)},
    {"glGetProgramResourceLocationIndexEXT", "GL_EXT_blend_func_extended", reinterpret_cast<void*>(&glGetProgramResourceLocationIndexEXT)},
    {"glGetProgramivNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glGetProgramivNV)},
    {"glGetQueryObjecti64vEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGetQueryObjecti64vEXT)},
    {"glGetQueryObjecti64vEXT", "GL_EXT_timer_query", reinterpret_cast<void*>(&glGetQueryObjecti64vEXT)},
    {"glGetQueryObjectivARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glGetQueryObjectivARB)},
    {"glGetQueryObjectivEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGetQueryObjectivEXT)},
    {"glGetQueryObjectui64vEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGetQueryObjectui64vEXT)},
    {"glGetQueryObjectui64vEXT", "GL_EXT_timer_query", reinterpret_cast<void*>(&glGetQueryObjectui64vEXT)},
    {"glGetQueryObjectuivARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glGetQueryObjectuivARB)},
    {"glGetQueryObjectuivEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGetQueryObjectuivEXT)},
    {"glGetQueryObjectuivEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glGetQueryObjectuivEXT)},
    {"glGetQueryivARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glGetQueryivARB)},
    {"glGetQueryivEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glGetQueryivEXT)},
    {"glGetQueryivEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glGetQueryivEXT)},
    {"glGetRenderbufferParameterivEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glGetRenderbufferParameterivEXT)},
    {"glGetRenderbufferParameterivOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glGetRenderbufferParameterivOES)},
    {"glGetSamplerParameterIivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glGetSamplerParameterIivEXT)},
    {"glGetSamplerParameterIivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glGetSamplerParameterIivOES)},
    {"glGetSamplerParameterIuivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glGetSamplerParameterIuivEXT)},
    {"glGetSamplerParameterIuivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glGetSamplerParameterIuivOES)},
    {"glGetShaderSourceARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetShaderSourceARB)},
    {"glGetSyncivAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glGetSyncivAPPLE)},
    {"glGetTexGenfvOES", "GL_OES_texture_cube_map", reinterpret_cast<void*>(&glGetTexGenfvOES)},
    {"glGetTexGenivOES", "GL_OES_texture_cube_map", reinterpret_cast<void*>(&glGetTexGenivOES)},
    {"glGetTexParameterIivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glGetTexParameterIivEXT)},
    {"glGetTexParameterIivEXT", "GL_EXT_texture_integer", reinterpret_cast<void*>(&glGetTexParameterIivEXT)},
    {"glGetTexParameterIivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glGetTexParameterIivOES)},
    {"glGetTexParameterIuivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glGetTexParameterIuivEXT)},
    {"glGetTexParameterIuivEXT", "GL_EXT_texture_integer", reinterpret_cast<void*>(&glGetTexParameterIuivEXT)},
    {"glGetTexParameterIuivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glGetTexParameterIuivOES)},
    {"glGetTransformFeedbackVaryingEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glGetTransformFeedbackVaryingEXT)},
    {"glGetUniformLocationARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetUniformLocationARB)},
    {"glGetUniformfvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetUniformfvARB)},
    {"glGetUniformivARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glGetUniformivARB)},
    {"glGetUniformuivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glGetUniformuivEXT)},
    {"glGetVertexAttribIivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glGetVertexAttribIivEXT)},
    {"glGetVertexAttribIivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glGetVertexAttribIivEXT)},
    {"glGetVertexAttribIuivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glGetVertexAttribIuivEXT)},
    {"glGetVertexAttribIuivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glGetVertexAttribIuivEXT)},
    {"glGetVertexAttribLdvEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glGetVertexAttribLdvEXT)},
    {"glGetVertexAttribPointervARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribPointervARB)},
    {"glGetVertexAttribPointervARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glGetVertexAttribPointervARB)},
    {"glGetVertexAttribPointervNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribPointervNV)},
    {"glGetVertexAttribdvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribdvARB)},
    {"glGetVertexAttribdvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glGetVertexAttribdvARB)},
    {"glGetVertexAttribdvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribdvNV)},
    {"glGetVertexAttribfvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribfvARB)},
    {"glGetVertexAttribfvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glGetVertexAttribfvARB)},
    {"glGetVertexAttribfvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribfvNV)},
    {"glGetVertexAttribivARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribivARB)},
    {"glGetVertexAttribivARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glGetVertexAttribivARB)},
    {"glGetVertexAttribivNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glGetVertexAttribivNV)},
    {"glGetnColorTableARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnColorTableARB)},
    {"glGetnCompressedTexImageARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnCompressedTexImageARB)},
    {"glGetnConvolutionFilterARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnConvolutionFilterARB)},
    {"glGetnHistogramARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnHistogramARB)},
    {"glGetnMapdvARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnMapdvARB)},
    {"glGetnMapfvARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnMapfvARB)},
    {"glGetnMapivARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnMapivARB)},
    {"glGetnMinmaxARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnMinmaxARB)},
    {"glGetnPixelMapfvARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnPixelMapfvARB)},
    {"glGetnPixelMapuivARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnPixelMapuivARB)},
    {"glGetnPixelMapusvARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnPixelMapusvARB)},
    {"glGetnPolygonStippleARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnPolygonStippleARB)},
    {"glGetnSeparableFilterARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnSeparableFilterARB)},
    {"glGetnTexImageARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnTexImageARB)},
    {"glGetnUniformdvARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnUniformdvARB)},
    {"glGetnUniformfvARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnUniformfvARB)},
    {"glGetnUniformfvEXT", "GL_EXT_robustness", reinterpret_cast<void*>(&glGetnUniformfvEXT)},
    {"glGetnUniformfvKHR", "GL_KHR_robustness", reinterpret_cast<void*>(&glGetnUniformfvKHR)},
    {"glGetnUniformivARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnUniformivARB)},
    {"glGetnUniformivEXT", "GL_EXT_robustness", reinterpret_cast<void*>(&glGetnUniformivEXT)},
    {"glGetnUniformivKHR", "GL_KHR_robustness", reinterpret_cast<void*>(&glGetnUniformivKHR)},
    {"glGetnUniformuivARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glGetnUniformuivARB)},
    {"glGetnUniformuivKHR", "GL_KHR_robustness", reinterpret_cast<void*>(&glGetnUniformuivKHR)},
    {"glInsertEventMarkerEXT", "GL_EXT_debug_marker", reinterpret_cast<void*>(&glInsertEventMarkerEXT)},
    {"glIsBufferARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glIsBufferARB)},
    {"glIsEnabledIndexedEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glIsEnabledIndexedEXT)},
    {"glIsEnabledIndexedEXT", "GL_EXT_draw_buffers2", reinterpret_cast<void*>(&glIsEnabledIndexedEXT)},
    {"glIsEnablediEXT", "GL_EXT_draw_buffers_indexed", reinterpret_cast<void*>(&glIsEnablediEXT)},
    {"glIsEnablediNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glIsEnablediNV)},
    {"glIsEnablediOES", "GL_OES_draw_buffers_indexed", reinterpret_cast<void*>(&glIsEnablediOES)},
    {"glIsEnablediOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glIsEnablediOES)},
    {"glIsFramebufferEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glIsFramebufferEXT)},
    {"glIsFramebufferOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glIsFramebufferOES)},
    {"glIsProgramARB", "GL_ARB_fragment_program", reinterpret_cast<void*>(&glIsProgramARB)},
    {"glIsProgramARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glIsProgramARB)},
    {"glIsProgramNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glIsProgramNV)},
    {"glIsProgramPipelineEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glIsProgramPipelineEXT)},
    {"glIsQueryARB", "GL_ARB_occlusion_query", reinterpret_cast<void*>(&glIsQueryARB)},
    {"glIsQueryEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glIsQueryEXT)},
    {"glIsQueryEXT", "GL_EXT_occlusion_query_boolean", reinterpret_cast<void*>(&glIsQueryEXT)},
    {"glIsRenderbufferEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glIsRenderbufferEXT)},
    {"glIsRenderbufferOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glIsRenderbufferOES)},
    {"glIsSyncAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glIsSyncAPPLE)},
    {"glIsTextureEXT", "GL_EXT_texture_object", reinterpret_cast<void*>(&glIsTextureEXT)},
    {"glIsTransformFeedbackNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glIsTransformFeedbackNV)},
    {"glIsVertexArrayAPPLE", "GL_APPLE_vertex_array_object", reinterpret_cast<void*>(&glIsVertexArrayAPPLE)},
    {"glIsVertexArrayOES", "GL_OES_vertex_array_object", reinterpret_cast<void*>(&glIsVertexArrayOES)},
    {"glLabelObjectEXT", "GL_EXT_debug_label", reinterpret_cast<void*>(&glLabelObjectEXT)},
    {"glLinkProgramARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glLinkProgramARB)},
    {"glLoadTransposeMatrixdARB", "GL_ARB_transpose_matrix", reinterpret_cast<void*>(&glLoadTransposeMatrixdARB)},
    {"glLoadTransposeMatrixfARB", "GL_ARB_transpose_matrix", reinterpret_cast<void*>(&glLoadTransposeMatrixfARB)},
    {"glMapBufferARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glMapBufferARB)},
    {"glMapBufferOES", "GL_OES_mapbuffer", reinterpret_cast<void*>(&glMapBufferOES)},
    {"glMapBufferRangeEXT", "GL_EXT_map_buffer_range", reinterpret_cast<void*>(&glMapBufferRangeEXT)},
    {"glMapNamedBufferEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glMapNamedBufferEXT)},
    {"glMapNamedBufferRangeEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glMapNamedBufferRangeEXT)},
    {"glMaxShaderCompilerThreadsARB", "GL_ARB_parallel_shader_compile", reinterpret_cast<void*>(&glMaxShaderCompilerThreadsARB)},
    {"glMaxShaderCompilerThreadsKHR", "GL_KHR_parallel_shader_compile", reinterpret_cast<void*>(&glMaxShaderCompilerThreadsKHR)},
    {"glMemoryBarrierEXT", "GL_EXT_shader_image_load_store", reinterpret_cast<void*>(&glMemoryBarrierEXT)},
    {"glMinSampleShadingARB", "GL_ARB_sample_shading", reinterpret_cast<void*>(&glMinSampleShadingARB)},
    {"glMinSampleShadingOES", "GL_OES_sample_shading", reinterpret_cast<void*>(&glMinSampleShadingOES)},
    {"glMultTransposeMatrixdARB", "GL_ARB_transpose_matrix", reinterpret_cast<void*>(&glMultTransposeMatrixdARB)},
    {"glMultTransposeMatrixfARB", "GL_ARB_transpose_matrix", reinterpret_cast<void*>(&glMultTransposeMatrixfARB)},
    {"glMultiDrawArraysEXT", "GL_EXT_multi_draw_arrays", reinterpret_cast<void*>(&glMultiDrawArraysEXT)},
    {"glMultiDrawArraysIndirectAMD", "GL_AMD_multi_draw_indirect", reinterpret_cast<void*>(&glMultiDrawArraysIndirectAMD)},
    {"glMultiDrawArraysIndirectCountARB", "GL_ARB_indirect_parameters", reinterpret_cast<void*>(&glMultiDrawArraysIndirectCountARB)},
    {"glMultiDrawArraysIndirectEXT", "GL_EXT_multi_draw_indirect", reinterpret_cast<void*>(&glMultiDrawArraysIndirectEXT)},
    {"glMultiDrawElementsBaseVertexEXT", "GL_EXT_draw_elements_base_vertex", reinterpret_cast<void*>(&glMultiDrawElementsBaseVertexEXT)},
    {"glMultiDrawElementsBaseVertexEXT", "GL_OES_draw_elements_base_vertex", reinterpret_cast<void*>(&glMultiDrawElementsBaseVertexEXT)},
    {"glMultiDrawElementsEXT", "GL_EXT_multi_draw_arrays", reinterpret_cast<void*>(&glMultiDrawElementsEXT)},
    {"glMultiDrawElementsIndirectAMD", "GL_AMD_multi_draw_indirect", reinterpret_cast<void*>(&glMultiDrawElementsIndirectAMD)},
    {"glMultiDrawElementsIndirectCountARB", "GL_ARB_indirect_parameters", reinterpret_cast<void*>(&glMultiDrawElementsIndirectCountARB)},
    {"glMultiDrawElementsIndirectEXT", "GL_EXT_multi_draw_indirect", reinterpret_cast<void*>(&glMultiDrawElementsIndirectEXT)},
    {"glMultiTexCoord1dARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1dARB)},
    {"glMultiTexCoord1dvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1dvARB)},
    {"glMultiTexCoord1fARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1fARB)},
    {"glMultiTexCoord1fvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1fvARB)},
    {"glMultiTexCoord1iARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1iARB)},
    {"glMultiTexCoord1ivARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1ivARB)},
    {"glMultiTexCoord1sARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1sARB)},
    {"glMultiTexCoord1svARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord1svARB)},
    {"glMultiTexCoord2dARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2dARB)},
    {"glMultiTexCoord2dvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2dvARB)},
    {"glMultiTexCoord2fARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2fARB)},
    {"glMultiTexCoord2fvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2fvARB)},
    {"glMultiTexCoord2iARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2iARB)},
    {"glMultiTexCoord2ivARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2ivARB)},
    {"glMultiTexCoord2sARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2sARB)},
    {"glMultiTexCoord2svARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord2svARB)},
    {"glMultiTexCoord3dARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3dARB)},
    {"glMultiTexCoord3dvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3dvARB)},
    {"glMultiTexCoord3fARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3fARB)},
    {"glMultiTexCoord3fvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3fvARB)},
    {"glMultiTexCoord3iARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3iARB)},
    {"glMultiTexCoord3ivARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3ivARB)},
    {"glMultiTexCoord3sARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3sARB)},
    {"glMultiTexCoord3svARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord3svARB)},
    {"glMultiTexCoord4dARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4dARB)},
    {"glMultiTexCoord4dvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4dvARB)},
    {"glMultiTexCoord4fARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4fARB)},
    {"glMultiTexCoord4fvARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4fvARB)},
    {"glMultiTexCoord4iARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4iARB)},
    {"glMultiTexCoord4ivARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4ivARB)},
    {"glMultiTexCoord4sARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4sARB)},
    {"glMultiTexCoord4svARB", "GL_ARB_multitexture", reinterpret_cast<void*>(&glMultiTexCoord4svARB)},
    {"glNamedBufferDataEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedBufferDataEXT)},
    {"glNamedBufferStorageEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedBufferStorageEXT)},
    {"glNamedBufferSubDataEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedBufferSubDataEXT)},
    {"glNamedFramebufferParameteriEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedFramebufferParameteriEXT)},
    {"glNamedFramebufferRenderbufferEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedFramebufferRenderbufferEXT)},
    {"glNamedFramebufferTextureEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedFramebufferTextureEXT)},
    {"glNamedFramebufferTextureLayerEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedFramebufferTextureLayerEXT)},
    {"glNamedRenderbufferStorageEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedRenderbufferStorageEXT)},
    {"glNamedRenderbufferStorageMultisampleEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glNamedRenderbufferStorageMultisampleEXT)},
    {"glObjectLabelKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glObjectLabelKHR)},
    {"glObjectPtrLabelKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glObjectPtrLabelKHR)},
    {"glPatchParameteriEXT", "GL_EXT_tessellation_shader", reinterpret_cast<void*>(&glPatchParameteriEXT)},
    {"glPatchParameteriOES", "GL_OES_tessellation_shader", reinterpret_cast<void*>(&glPatchParameteriOES)},
    {"glPauseTransformFeedbackNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glPauseTransformFeedbackNV)},
    {"glPointParameterfARB", "GL_ARB_point_parameters", reinterpret_cast<void*>(&glPointParameterfARB)},
    {"glPointParameterfEXT", "GL_EXT_point_parameters", reinterpret_cast<void*>(&glPointParameterfEXT)},
    {"glPointParameterfSGIS", "GL_SGIS_point_parameters", reinterpret_cast<void*>(&glPointParameterfSGIS)},
    {"glPointParameterfvARB", "GL_ARB_point_parameters", reinterpret_cast<void*>(&glPointParameterfvARB)},
    {"glPointParameterfvEXT", "GL_EXT_point_parameters", reinterpret_cast<void*>(&glPointParameterfvEXT)},
    {"glPointParameterfvSGIS", "GL_SGIS_point_parameters", reinterpret_cast<void*>(&glPointParameterfvSGIS)},
    {"glPointParameteriNV", "GL_NV_point_sprite", reinterpret_cast<void*>(&glPointParameteriNV)},
    {"glPointParameterivNV", "GL_NV_point_sprite", reinterpret_cast<void*>(&glPointParameterivNV)},
    {"glPolygonModeNV", "GL_NV_polygon_mode", reinterpret_cast<void*>(&glPolygonModeNV)},
    {"glPolygonOffsetClampEXT", "GL_EXT_polygon_offset_clamp", reinterpret_cast<void*>(&glPolygonOffsetClampEXT)},
    {"glPolygonOffsetEXT", "GL_EXT_polygon_offset", reinterpret_cast<void*>(&glPolygonOffsetEXT)},
    {"glPopDebugGroupKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glPopDebugGroupKHR)},
    {"glPopGroupMarkerEXT", "GL_EXT_debug_marker", reinterpret_cast<void*>(&glPopGroupMarkerEXT)},
    {"glPrimitiveBoundingBoxARB", "GL_ARB_ES3_2_compatibility", reinterpret_cast<void*>(&glPrimitiveBoundingBoxARB)},
    {"glPrimitiveBoundingBoxEXT", "GL_EXT_primitive_bounding_box", reinterpret_cast<void*>(&glPrimitiveBoundingBoxEXT)},
    {"glPrimitiveBoundingBoxOES", "GL_OES_primitive_bounding_box", reinterpret_cast<void*>(&glPrimitiveBoundingBoxOES)},
    {"glPrimitiveRestartIndexNV", "GL_NV_primitive_restart", reinterpret_cast<void*>(&glPrimitiveRestartIndexNV)},
    {"glProgramBinaryOES", "GL_OES_get_program_binary", reinterpret_cast<void*>(&glProgramBinaryOES)},
    {"glProgramParameteriARB", "GL_ARB_geometry_shader4", reinterpret_cast<void*>(&glProgramParameteriARB)},
    {"glProgramParameteriEXT", "GL_EXT_geometry_shader4", reinterpret_cast<void*>(&glProgramParameteriEXT)},
    {"glProgramParameteriEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramParameteriEXT)},
    {"glProgramUniform1dEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1dEXT)},
    {"glProgramUniform1dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1dvEXT)},
    {"glProgramUniform1fEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1fEXT)},
    {"glProgramUniform1fEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform1fEXT)},
    {"glProgramUniform1fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1fvEXT)},
    {"glProgramUniform1fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform1fvEXT)},
    {"glProgramUniform1iEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1iEXT)},
    {"glProgramUniform1iEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform1iEXT)},
    {"glProgramUniform1ivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1ivEXT)},
    {"glProgramUniform1ivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform1ivEXT)},
    {"glProgramUniform1uiEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1uiEXT)},
    {"glProgramUniform1uiEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform1uiEXT)},
    {"glProgramUniform1uivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform1uivEXT)},
    {"glProgramUniform1uivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform1uivEXT)},
    {"glProgramUniform2dEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2dEXT)},
    {"glProgramUniform2dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2dvEXT)},
    {"glProgramUniform2fEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2fEXT)},
    {"glProgramUniform2fEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform2fEXT)},
    {"glProgramUniform2fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2fvEXT)},
    {"glProgramUniform2fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform2fvEXT)},
    {"glProgramUniform2iEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2iEXT)},
    {"glProgramUniform2iEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform2iEXT)},
    {"glProgramUniform2ivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2ivEXT)},
    {"glProgramUniform2ivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform2ivEXT)},
    {"glProgramUniform2uiEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2uiEXT)},
    {"glProgramUniform2uiEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform2uiEXT)},
    {"glProgramUniform2uivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform2uivEXT)},
    {"glProgramUniform2uivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform2uivEXT)},
    {"glProgramUniform3dEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3dEXT)},
    {"glProgramUniform3dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3dvEXT)},
    {"glProgramUniform3fEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3fEXT)},
    {"glProgramUniform3fEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform3fEXT)},
    {"glProgramUniform3fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3fvEXT)},
    {"glProgramUniform3fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform3fvEXT)},
    {"glProgramUniform3iEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3iEXT)},
    {"glProgramUniform3iEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform3iEXT)},
    {"glProgramUniform3ivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3ivEXT)},
    {"glProgramUniform3ivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform3ivEXT)},
    {"glProgramUniform3uiEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3uiEXT)},
    {"glProgramUniform3uiEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform3uiEXT)},
    {"glProgramUniform3uivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform3uivEXT)},
    {"glProgramUniform3uivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform3uivEXT)},
    {"glProgramUniform4dEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4dEXT)},
    {"glProgramUniform4dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4dvEXT)},
    {"glProgramUniform4fEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4fEXT)},
    {"glProgramUniform4fEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform4fEXT)},
    {"glProgramUniform4fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4fvEXT)},
    {"glProgramUniform4fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform4fvEXT)},
    {"glProgramUniform4iEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4iEXT)},
    {"glProgramUniform4iEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform4iEXT)},
    {"glProgramUniform4ivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4ivEXT)},
    {"glProgramUniform4ivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform4ivEXT)},
    {"glProgramUniform4uiEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4uiEXT)},
    {"glProgramUniform4uiEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform4uiEXT)},
    {"glProgramUniform4uivEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniform4uivEXT)},
    {"glProgramUniform4uivEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniform4uivEXT)},
    {"glProgramUniformMatrix2dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix2dvEXT)},
    {"glProgramUniformMatrix2fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix2fvEXT)},
    {"glProgramUniformMatrix2fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix2fvEXT)},
    {"glProgramUniformMatrix2x3dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix2x3dvEXT)},
    {"glProgramUniformMatrix2x3fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix2x3fvEXT)},
    {"glProgramUniformMatrix2x3fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix2x3fvEXT)},
    {"glProgramUniformMatrix2x4dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix2x4dvEXT)},
    {"glProgramUniformMatrix2x4fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix2x4fvEXT)},
    {"glProgramUniformMatrix2x4fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix2x4fvEXT)},
    {"glProgramUniformMatrix3dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix3dvEXT)},
    {"glProgramUniformMatrix3fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix3fvEXT)},
    {"glProgramUniformMatrix3fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix3fvEXT)},
    {"glProgramUniformMatrix3x2dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix3x2dvEXT)},
    {"glProgramUniformMatrix3x2fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix3x2fvEXT)},
    {"glProgramUniformMatrix3x2fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix3x2fvEXT)},
    {"glProgramUniformMatrix3x4dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix3x4dvEXT)},
    {"glProgramUniformMatrix3x4fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix3x4fvEXT)},
    {"glProgramUniformMatrix3x4fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix3x4fvEXT)},
    {"glProgramUniformMatrix4dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix4dvEXT)},
    {"glProgramUniformMatrix4fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix4fvEXT)},
    {"glProgramUniformMatrix4fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix4fvEXT)},
    {"glProgramUniformMatrix4x2dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix4x2dvEXT)},
    {"glProgramUniformMatrix4x2fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix4x2fvEXT)},
    {"glProgramUniformMatrix4x2fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix4x2fvEXT)},
    {"glProgramUniformMatrix4x3dvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix4x3dvEXT)},
    {"glProgramUniformMatrix4x3fvEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glProgramUniformMatrix4x3fvEXT)},
    {"glProgramUniformMatrix4x3fvEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glProgramUniformMatrix4x3fvEXT)},
    {"glProvokingVertexEXT", "GL_EXT_provoking_vertex", reinterpret_cast<void*>(&glProvokingVertexEXT)},
    {"glPushDebugGroupKHR", "GL_KHR_debug", reinterpret_cast<void*>(&glPushDebugGroupKHR)},
    {"glPushGroupMarkerEXT", "GL_EXT_debug_marker", reinterpret_cast<void*>(&glPushGroupMarkerEXT)},
    {"glQueryCounterEXT", "GL_EXT_disjoint_timer_query", reinterpret_cast<void*>(&glQueryCounterEXT)},
    {"glReadBufferNV", "GL_NV_read_buffer", reinterpret_cast<void*>(&glReadBufferNV)},
    {"glReadnPixelsARB", "GL_ARB_robustness", reinterpret_cast<void*>(&glReadnPixelsARB)},
    {"glReadnPixelsEXT", "GL_EXT_robustness", reinterpret_cast<void*>(&glReadnPixelsEXT)},
    {"glReadnPixelsKHR", "GL_KHR_robustness", reinterpret_cast<void*>(&glReadnPixelsKHR)},
    {"glRenderbufferStorageEXT", "GL_EXT_framebuffer_object", reinterpret_cast<void*>(&glRenderbufferStorageEXT)},
    {"glRenderbufferStorageMultisampleANGLE", "GL_ANGLE_framebuffer_multisample", reinterpret_cast<void*>(&glRenderbufferStorageMultisampleANGLE)},
    {"glRenderbufferStorageMultisampleAPPLE", "GL_APPLE_framebuffer_multisample", reinterpret_cast<void*>(&glRenderbufferStorageMultisampleAPPLE)},
    {"glRenderbufferStorageMultisampleEXT", "GL_EXT_framebuffer_multisample", reinterpret_cast<void*>(&glRenderbufferStorageMultisampleEXT)},
    {"glRenderbufferStorageMultisampleEXT", "GL_EXT_multisampled_render_to_texture", reinterpret_cast<void*>(&glRenderbufferStorageMultisampleEXT)},
    {"glRenderbufferStorageMultisampleNV", "GL_NV_framebuffer_multisample", reinterpret_cast<void*>(&glRenderbufferStorageMultisampleNV)},
    {"glRenderbufferStorageOES", "GL_OES_framebuffer_object", reinterpret_cast<void*>(&glRenderbufferStorageOES)},
    {"glResumeTransformFeedbackNV", "GL_NV_transform_feedback2", reinterpret_cast<void*>(&glResumeTransformFeedbackNV)},
    {"glSampleCoverageARB", "GL_ARB_multisample", reinterpret_cast<void*>(&glSampleCoverageARB)},
    {"glSamplePatternEXT", "GL_EXT_multisample", reinterpret_cast<void*>(&glSamplePatternEXT)},
    {"glSamplerParameterIivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glSamplerParameterIivEXT)},
    {"glSamplerParameterIivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glSamplerParameterIivOES)},
    {"glSamplerParameterIuivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glSamplerParameterIuivEXT)},
    {"glSamplerParameterIuivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glSamplerParameterIuivOES)},
    {"glScissorArrayvNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glScissorArrayvNV)},
    {"glScissorArrayvOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glScissorArrayvOES)},
    {"glScissorIndexedNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glScissorIndexedNV)},
    {"glScissorIndexedOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glScissorIndexedOES)},
    {"glScissorIndexedvNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glScissorIndexedvNV)},
    {"glScissorIndexedvOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glScissorIndexedvOES)},
    {"glSecondaryColor3bEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3bEXT)},
    {"glSecondaryColor3bvEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3bvEXT)},
    {"glSecondaryColor3dEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3dEXT)},
    {"glSecondaryColor3dvEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3dvEXT)},
    {"glSecondaryColor3fEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3fEXT)},
    {"glSecondaryColor3fvEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3fvEXT)},
    {"glSecondaryColor3iEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3iEXT)},
    {"glSecondaryColor3ivEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3ivEXT)},
    {"glSecondaryColor3sEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3sEXT)},
    {"glSecondaryColor3svEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3svEXT)},
    {"glSecondaryColor3ubEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3ubEXT)},
    {"glSecondaryColor3ubvEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3ubvEXT)},
    {"glSecondaryColor3uiEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3uiEXT)},
    {"glSecondaryColor3uivEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3uivEXT)},
    {"glSecondaryColor3usEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3usEXT)},
    {"glSecondaryColor3usvEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColor3usvEXT)},
    {"glSecondaryColorPointerEXT", "GL_EXT_secondary_color", reinterpret_cast<void*>(&glSecondaryColorPointerEXT)},
    {"glShaderSourceARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glShaderSourceARB)},
    {"glSpecializeShaderARB", "GL_ARB_gl_spirv", reinterpret_cast<void*>(&glSpecializeShaderARB)},
    {"glStencilFuncSeparateATI", "GL_ATI_separate_stencil", reinterpret_cast<void*>(&glStencilFuncSeparateATI)},
    {"glStencilOpSeparateATI", "GL_ATI_separate_stencil", reinterpret_cast<void*>(&glStencilOpSeparateATI)},
    {"glTexBufferARB", "GL_ARB_texture_buffer_object", reinterpret_cast<void*>(&glTexBufferARB)},
    {"glTexBufferEXT", "GL_EXT_texture_buffer", reinterpret_cast<void*>(&glTexBufferEXT)},
    {"glTexBufferEXT", "GL_EXT_texture_buffer_object", reinterpret_cast<void*>(&glTexBufferEXT)},
    {"glTexBufferOES", "GL_OES_texture_buffer", reinterpret_cast<void*>(&glTexBufferOES)},
    {"glTexBufferRangeEXT", "GL_EXT_texture_buffer", reinterpret_cast<void*>(&glTexBufferRangeEXT)},
    {"glTexBufferRangeOES", "GL_OES_texture_buffer", reinterpret_cast<void*>(&glTexBufferRangeOES)},
    {"glTexGenfOES", "GL_OES_texture_cube_map", reinterpret_cast<void*>(&glTexGenfOES)},
    {"glTexGenfvOES", "GL_OES_texture_cube_map", reinterpret_cast<void*>(&glTexGenfvOES)},
    {"glTexGeniOES", "GL_OES_texture_cube_map", reinterpret_cast<void*>(&glTexGeniOES)},
    {"glTexGenivOES", "GL_OES_texture_cube_map", reinterpret_cast<void*>(&glTexGenivOES)},
    {"glTexParameterIivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glTexParameterIivEXT)},
    {"glTexParameterIivEXT", "GL_EXT_texture_integer", reinterpret_cast<void*>(&glTexParameterIivEXT)},
    {"glTexParameterIivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glTexParameterIivOES)},
    {"glTexParameterIuivEXT", "GL_EXT_texture_border_clamp", reinterpret_cast<void*>(&glTexParameterIuivEXT)},
    {"glTexParameterIuivEXT", "GL_EXT_texture_integer", reinterpret_cast<void*>(&glTexParameterIuivEXT)},
    {"glTexParameterIuivOES", "GL_OES_texture_border_clamp", reinterpret_cast<void*>(&glTexParameterIuivOES)},
    {"glTexStorage1DEXT", "GL_EXT_texture_storage", reinterpret_cast<void*>(&glTexStorage1DEXT)},
    {"glTexStorage2DEXT", "GL_EXT_texture_storage", reinterpret_cast<void*>(&glTexStorage2DEXT)},
    {"glTexStorage3DEXT", "GL_EXT_texture_storage", reinterpret_cast<void*>(&glTexStorage3DEXT)},
    {"glTexStorage3DMultisampleOES", "GL_OES_texture_storage_multisample_2d_array", reinterpret_cast<void*>(&glTexStorage3DMultisampleOES)},
    {"glTexSubImage1DEXT", "GL_EXT_subtexture", reinterpret_cast<void*>(&glTexSubImage1DEXT)},
    {"glTexSubImage2DEXT", "GL_EXT_subtexture", reinterpret_cast<void*>(&glTexSubImage2DEXT)},
    {"glTexSubImage3DEXT", "GL_EXT_texture3D", reinterpret_cast<void*>(&glTexSubImage3DEXT)},
    {"glTexSubImage3DOES", "GL_OES_texture_3D", reinterpret_cast<void*>(&glTexSubImage3DOES)},
    {"glTextureBarrierNV", "GL_NV_texture_barrier", reinterpret_cast<void*>(&glTextureBarrierNV)},
    {"glTextureViewEXT", "GL_EXT_texture_view", reinterpret_cast<void*>(&glTextureViewEXT)},
    {"glTextureViewOES", "GL_OES_texture_view", reinterpret_cast<void*>(&glTextureViewOES)},
    {"glTransformFeedbackVaryingsEXT", "GL_EXT_transform_feedback", reinterpret_cast<void*>(&glTransformFeedbackVaryingsEXT)},
    {"glUniform1fARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform1fARB)},
    {"glUniform1fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform1fvARB)},
    {"glUniform1iARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform1iARB)},
    {"glUniform1ivARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform1ivARB)},
    {"glUniform1uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform1uiEXT)},
    {"glUniform1uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform1uivEXT)},
    {"glUniform2fARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform2fARB)},
    {"glUniform2fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform2fvARB)},
    {"glUniform2iARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform2iARB)},
    {"glUniform2ivARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform2ivARB)},
    {"glUniform2uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform2uiEXT)},
    {"glUniform2uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform2uivEXT)},
    {"glUniform3fARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform3fARB)},
    {"glUniform3fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform3fvARB)},
    {"glUniform3iARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform3iARB)},
    {"glUniform3ivARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform3ivARB)},
    {"glUniform3uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform3uiEXT)},
    {"glUniform3uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform3uivEXT)},
    {"glUniform4fARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform4fARB)},
    {"glUniform4fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform4fvARB)},
    {"glUniform4iARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform4iARB)},
    {"glUniform4ivARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniform4ivARB)},
    {"glUniform4uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform4uiEXT)},
    {"glUniform4uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glUniform4uivEXT)},
    {"glUniformMatrix2fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniformMatrix2fvARB)},
    {"glUniformMatrix2x3fvNV", "GL_NV_non_square_matrices", reinterpret_cast<void*>(&glUniformMatrix2x3fvNV)},
    {"glUniformMatrix2x4fvNV", "GL_NV_non_square_matrices", reinterpret_cast<void*>(&glUniformMatrix2x4fvNV)},
    {"glUniformMatrix3fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniformMatrix3fvARB)},
    {"glUniformMatrix3x2fvNV", "GL_NV_non_square_matrices", reinterpret_cast<void*>(&glUniformMatrix3x2fvNV)},
    {"glUniformMatrix3x4fvNV", "GL_NV_non_square_matrices", reinterpret_cast<void*>(&glUniformMatrix3x4fvNV)},
    {"glUniformMatrix4fvARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUniformMatrix4fvARB)},
    {"glUniformMatrix4x2fvNV", "GL_NV_non_square_matrices", reinterpret_cast<void*>(&glUniformMatrix4x2fvNV)},
    {"glUniformMatrix4x3fvNV", "GL_NV_non_square_matrices", reinterpret_cast<void*>(&glUniformMatrix4x3fvNV)},
    {"glUnmapBufferARB", "GL_ARB_vertex_buffer_object", reinterpret_cast<void*>(&glUnmapBufferARB)},
    {"glUnmapBufferOES", "GL_OES_mapbuffer", reinterpret_cast<void*>(&glUnmapBufferOES)},
    {"glUnmapNamedBufferEXT", "GL_EXT_direct_state_access", reinterpret_cast<void*>(&glUnmapNamedBufferEXT)},
    {"glUseProgramObjectARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glUseProgramObjectARB)},
    {"glUseProgramStagesEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glUseProgramStagesEXT)},
    {"glUseShaderProgramEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glUseShaderProgramEXT)},
    {"glValidateProgramARB", "GL_ARB_shader_objects", reinterpret_cast<void*>(&glValidateProgramARB)},
    {"glValidateProgramPipelineEXT", "GL_EXT_separate_shader_objects", reinterpret_cast<void*>(&glValidateProgramPipelineEXT)},
    {"glVertexAttrib1dARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1dARB)},
    {"glVertexAttrib1dARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib1dARB)},
    {"glVertexAttrib1dNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1dNV)},
    {"glVertexAttrib1dvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1dvARB)},
    {"glVertexAttrib1dvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib1dvARB)},
    {"glVertexAttrib1dvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1dvNV)},
    {"glVertexAttrib1fARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1fARB)},
    {"glVertexAttrib1fARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib1fARB)},
    {"glVertexAttrib1fNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1fNV)},
    {"glVertexAttrib1fvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1fvARB)},
    {"glVertexAttrib1fvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib1fvARB)},
    {"glVertexAttrib1fvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1fvNV)},
    {"glVertexAttrib1sARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1sARB)},
    {"glVertexAttrib1sARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib1sARB)},
    {"glVertexAttrib1sNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1sNV)},
    {"glVertexAttrib1svARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1svARB)},
    {"glVertexAttrib1svARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib1svARB)},
    {"glVertexAttrib1svNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib1svNV)},
    {"glVertexAttrib2dARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2dARB)},
    {"glVertexAttrib2dARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib2dARB)},
    {"glVertexAttrib2dNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2dNV)},
    {"glVertexAttrib2dvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2dvARB)},
    {"glVertexAttrib2dvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib2dvARB)},
    {"glVertexAttrib2dvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2dvNV)},
    {"glVertexAttrib2fARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2fARB)},
    {"glVertexAttrib2fARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib2fARB)},
    {"glVertexAttrib2fNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2fNV)},
    {"glVertexAttrib2fvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2fvARB)},
    {"glVertexAttrib2fvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib2fvARB)},
    {"glVertexAttrib2fvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2fvNV)},
    {"glVertexAttrib2sARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2sARB)},
    {"glVertexAttrib2sARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib2sARB)},
    {"glVertexAttrib2sNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2sNV)},
    {"glVertexAttrib2svARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2svARB)},
    {"glVertexAttrib2svARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib2svARB)},
    {"glVertexAttrib2svNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib2svNV)},
    {"glVertexAttrib3dARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3dARB)},
    {"glVertexAttrib3dARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib3dARB)},
    {"glVertexAttrib3dNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3dNV)},
    {"glVertexAttrib3dvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3dvARB)},
    {"glVertexAttrib3dvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib3dvARB)},
    {"glVertexAttrib3dvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3dvNV)},
    {"glVertexAttrib3fARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3fARB)},
    {"glVertexAttrib3fARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib3fARB)},
    {"glVertexAttrib3fNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3fNV)},
    {"glVertexAttrib3fvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3fvARB)},
    {"glVertexAttrib3fvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib3fvARB)},
    {"glVertexAttrib3fvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3fvNV)},
    {"glVertexAttrib3sARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3sARB)},
    {"glVertexAttrib3sARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib3sARB)},
    {"glVertexAttrib3sNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3sNV)},
    {"glVertexAttrib3svARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3svARB)},
    {"glVertexAttrib3svARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib3svARB)},
    {"glVertexAttrib3svNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib3svNV)},
    {"glVertexAttrib4NbvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NbvARB)},
    {"glVertexAttrib4NbvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NbvARB)},
    {"glVertexAttrib4NivARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NivARB)},
    {"glVertexAttrib4NivARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NivARB)},
    {"glVertexAttrib4NsvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NsvARB)},
    {"glVertexAttrib4NsvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NsvARB)},
    {"glVertexAttrib4NubARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NubARB)},
    {"glVertexAttrib4NubARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NubARB)},
    {"glVertexAttrib4NubvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NubvARB)},
    {"glVertexAttrib4NubvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NubvARB)},
    {"glVertexAttrib4NuivARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NuivARB)},
    {"glVertexAttrib4NuivARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NuivARB)},
    {"glVertexAttrib4NusvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4NusvARB)},
    {"glVertexAttrib4NusvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4NusvARB)},
    {"glVertexAttrib4bvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4bvARB)},
    {"glVertexAttrib4bvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4bvARB)},
    {"glVertexAttrib4dARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4dARB)},
    {"glVertexAttrib4dARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4dARB)},
    {"glVertexAttrib4dNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4dNV)},
    {"glVertexAttrib4dvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4dvARB)},
    {"glVertexAttrib4dvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4dvARB)},
    {"glVertexAttrib4dvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4dvNV)},
    {"glVertexAttrib4fARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4fARB)},
    {"glVertexAttrib4fARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4fARB)},
    {"glVertexAttrib4fNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4fNV)},
    {"glVertexAttrib4fvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4fvARB)},
    {"glVertexAttrib4fvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4fvARB)},
    {"glVertexAttrib4fvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4fvNV)},
    {"glVertexAttrib4ivARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4ivARB)},
    {"glVertexAttrib4ivARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4ivARB)},
    {"glVertexAttrib4sARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4sARB)},
    {"glVertexAttrib4sARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4sARB)},
    {"glVertexAttrib4sNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4sNV)},
    {"glVertexAttrib4svARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4svARB)},
    {"glVertexAttrib4svARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4svARB)},
    {"glVertexAttrib4svNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4svNV)},
    {"glVertexAttrib4ubvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4ubvARB)},
    {"glVertexAttrib4ubvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4ubvARB)},
    {"glVertexAttrib4ubvNV", "GL_NV_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4ubvNV)},
    {"glVertexAttrib4uivARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4uivARB)},
    {"glVertexAttrib4uivARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4uivARB)},
    {"glVertexAttrib4usvARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttrib4usvARB)},
    {"glVertexAttrib4usvARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttrib4usvARB)},
    {"glVertexAttribDivisorANGLE", "GL_ANGLE_instanced_arrays", reinterpret_cast<void*>(&glVertexAttribDivisorANGLE)},
    {"glVertexAttribDivisorARB", "GL_ARB_instanced_arrays", reinterpret_cast<void*>(&glVertexAttribDivisorARB)},
    {"glVertexAttribDivisorEXT", "GL_EXT_instanced_arrays", reinterpret_cast<void*>(&glVertexAttribDivisorEXT)},
    {"glVertexAttribDivisorNV", "GL_NV_instanced_arrays", reinterpret_cast<void*>(&glVertexAttribDivisorNV)},
    {"glVertexAttribI1iEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI1iEXT)},
    {"glVertexAttribI1iEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI1iEXT)},
    {"glVertexAttribI1ivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI1ivEXT)},
    {"glVertexAttribI1ivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI1ivEXT)},
    {"glVertexAttribI1uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI1uiEXT)},
    {"glVertexAttribI1uiEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI1uiEXT)},
    {"glVertexAttribI1uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI1uivEXT)},
    {"glVertexAttribI1uivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI1uivEXT)},
    {"glVertexAttribI2iEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI2iEXT)},
    {"glVertexAttribI2iEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI2iEXT)},
    {"glVertexAttribI2ivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI2ivEXT)},
    {"glVertexAttribI2ivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI2ivEXT)},
    {"glVertexAttribI2uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI2uiEXT)},
    {"glVertexAttribI2uiEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI2uiEXT)},
    {"glVertexAttribI2uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI2uivEXT)},
    {"glVertexAttribI2uivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI2uivEXT)},
    {"glVertexAttribI3iEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI3iEXT)},
    {"glVertexAttribI3iEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI3iEXT)},
    {"glVertexAttribI3ivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI3ivEXT)},
    {"glVertexAttribI3ivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI3ivEXT)},
    {"glVertexAttribI3uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI3uiEXT)},
    {"glVertexAttribI3uiEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI3uiEXT)},
    {"glVertexAttribI3uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI3uivEXT)},
    {"glVertexAttribI3uivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI3uivEXT)},
    {"glVertexAttribI4bvEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4bvEXT)},
    {"glVertexAttribI4bvEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4bvEXT)},
    {"glVertexAttribI4iEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4iEXT)},
    {"glVertexAttribI4iEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4iEXT)},
    {"glVertexAttribI4ivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4ivEXT)},
    {"glVertexAttribI4ivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4ivEXT)},
    {"glVertexAttribI4svEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4svEXT)},
    {"glVertexAttribI4svEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4svEXT)},
    {"glVertexAttribI4ubvEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4ubvEXT)},
    {"glVertexAttribI4ubvEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4ubvEXT)},
    {"glVertexAttribI4uiEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4uiEXT)},
    {"glVertexAttribI4uiEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4uiEXT)},
    {"glVertexAttribI4uivEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4uivEXT)},
    {"glVertexAttribI4uivEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4uivEXT)},
    {"glVertexAttribI4usvEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribI4usvEXT)},
    {"glVertexAttribI4usvEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribI4usvEXT)},
    {"glVertexAttribIPointerEXT", "GL_EXT_gpu_shader4", reinterpret_cast<void*>(&glVertexAttribIPointerEXT)},
    {"glVertexAttribIPointerEXT", "GL_NV_vertex_program4", reinterpret_cast<void*>(&glVertexAttribIPointerEXT)},
    {"glVertexAttribL1dEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL1dEXT)},
    {"glVertexAttribL1dvEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL1dvEXT)},
    {"glVertexAttribL2dEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL2dEXT)},
    {"glVertexAttribL2dvEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL2dvEXT)},
    {"glVertexAttribL3dEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL3dEXT)},
    {"glVertexAttribL3dvEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL3dvEXT)},
    {"glVertexAttribL4dEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL4dEXT)},
    {"glVertexAttribL4dvEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribL4dvEXT)},
    {"glVertexAttribLPointerEXT", "GL_EXT_vertex_attrib_64bit", reinterpret_cast<void*>(&glVertexAttribLPointerEXT)},
    {"glVertexAttribPointerARB", "GL_ARB_vertex_program", reinterpret_cast<void*>(&glVertexAttribPointerARB)},
    {"glVertexAttribPointerARB", "GL_ARB_vertex_shader", reinterpret_cast<void*>(&glVertexAttribPointerARB)},
    {"glViewportArrayvNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glViewportArrayvNV)},
    {"glViewportArrayvOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glViewportArrayvOES)},
    {"glViewportIndexedfNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glViewportIndexedfNV)},
    {"glViewportIndexedfOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glViewportIndexedfOES)},
    {"glViewportIndexedfvNV", "GL_NV_viewport_array", reinterpret_cast<void*>(&glViewportIndexedfvNV)},
    {"glViewportIndexedfvOES", "GL_OES_viewport_array", reinterpret_cast<void*>(&glViewportIndexedfvOES)},
    {"glWaitSyncAPPLE", "GL_APPLE_sync", reinterpret_cast<void*>(&glWaitSyncAPPLE)},
    {"glWindowPos2dARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2dARB)},
    {"glWindowPos2dMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2dMESA)},
    {"glWindowPos2dvARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2dvARB)},
    {"glWindowPos2dvMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2dvMESA)},
    {"glWindowPos2fARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2fARB)},
    {"glWindowPos2fMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2fMESA)},
    {"glWindowPos2fvARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2fvARB)},
    {"glWindowPos2fvMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2fvMESA)},
    {"glWindowPos2iARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2iARB)},
    {"glWindowPos2iMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2iMESA)},
    {"glWindowPos2ivARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2ivARB)},
    {"glWindowPos2ivMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2ivMESA)},
    {"glWindowPos2sARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2sARB)},
    {"glWindowPos2sMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2sMESA)},
    {"glWindowPos2svARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos2svARB)},
    {"glWindowPos2svMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos2svMESA)},
    {"glWindowPos3dARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3dARB)},
    {"glWindowPos3dMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3dMESA)},
    {"glWindowPos3dvARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3dvARB)},
    {"glWindowPos3dvMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3dvMESA)},
    {"glWindowPos3fARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3fARB)},
    {"glWindowPos3fMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3fMESA)},
    {"glWindowPos3fvARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3fvARB)},
    {"glWindowPos3fvMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3fvMESA)},
    {"glWindowPos3iARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3iARB)},
    {"glWindowPos3iMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3iMESA)},
    {"glWindowPos3ivARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3ivARB)},
    {"glWindowPos3ivMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3ivMESA)},
    {"glWindowPos3sARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3sARB)},
    {"glWindowPos3sMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3sMESA)},
    {"glWindowPos3svARB", "GL_ARB_window_pos", reinterpret_cast<void*>(&glWindowPos3svARB)},
    {"glWindowPos3svMESA", "GL_MESA_window_pos", reinterpret_cast<void*>(&glWindowPos3svMESA)},
};
extern const unsigned int kExtAliasCount = 854u;
} // namespace tglmt
