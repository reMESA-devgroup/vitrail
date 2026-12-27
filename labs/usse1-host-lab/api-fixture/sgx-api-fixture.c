/* SPDX-License-Identifier: MIT
 * Standalone standard EGL/GLES2 acceptance fixture for an authorized SGX
 * tester. A pixel match alone does not identify native encodings or prove
 * hardware execution. Never tries software or alternative renderer.
 */
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void fail(const char *s) { fprintf(stderr,"FAIL %s EGL=0x%x GL=0x%x\n",s,eglGetError(),glGetError()); exit(1); }
static GLuint shader(GLenum stage,const char *src)
{
   GLuint sh=glCreateShader(stage); GLint ok=0;
   glShaderSource(sh,1,&src,NULL);glCompileShader(sh);
   glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
   if(!ok){char log[1024]={0};glGetShaderInfoLog(sh,sizeof(log),NULL,log);fprintf(stderr,"%s\n",log);fail("shader");}
   return sh;
}
int main(int argc,char **argv)
{
   if(argc!=2 || !strstr(argv[1],"SGX")) { fprintf(stderr,"Usage: %s 'exact SGX GL_RENDERER'\n",argv[0]); return 2; }
   EGLDisplay display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
   EGLint major=0,minor=0,count=0;
   EGLConfig config;
   const EGLint cfg[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
   const EGLint pbuf[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};
   const EGLint ctxt[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
   if(display==EGL_NO_DISPLAY || !eglInitialize(display,&major,&minor) ||
      !eglBindAPI(EGL_OPENGL_ES_API) || !eglChooseConfig(display,cfg,&config,1,&count) || count!=1)fail("EGL setup");
   EGLSurface surface=eglCreatePbufferSurface(display,config,pbuf);
   EGLContext context=eglCreateContext(display,config,EGL_NO_CONTEXT,ctxt);
   if(surface==EGL_NO_SURFACE || context==EGL_NO_CONTEXT ||
      !eglMakeCurrent(display,surface,surface,context))fail("pbuffer context");
   const char *renderer=(const char*)glGetString(GL_RENDERER);
   if(!renderer)fail("renderer missing");
   printf("EGL=%d.%d GL_VENDOR=%s GL_RENDERER=%s GL_VERSION=%s GLSL=%s\n",major,minor,
      (const char*)glGetString(GL_VENDOR),renderer,(const char*)glGetString(GL_VERSION),(const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));
   if(!strstr(renderer,"SGX") || strcmp(renderer,argv[1]))fail("unexpected SGX renderer");
   const char *vs="attribute vec2 p;attribute vec2 t;varying vec2 uv;void main(){uv=t;gl_Position=vec4(p,0.0,1.0);}";
   const char *fs="precision mediump float;varying vec2 uv;uniform sampler2D tex;void main(){gl_FragColor=texture2D(tex,uv);}";
   GLuint s0=shader(GL_VERTEX_SHADER,vs),s1=shader(GL_FRAGMENT_SHADER,fs),prog=glCreateProgram();
   glAttachShader(prog,s0);glAttachShader(prog,s1);glBindAttribLocation(prog,0,"p");glBindAttribLocation(prog,1,"t");glLinkProgram(prog);
   GLint linked=0;glGetProgramiv(prog,GL_LINK_STATUS,&linked);if(!linked)fail("link");
   glUseProgram(prog);
   const GLubyte colors[4][4]={{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,0,255}};
   GLuint tex[2],fbo,vbo,ibo;glGenTextures(2,tex);
   glActiveTexture(GL_TEXTURE0);
   for(unsigned i=0;i<2;i++){
      glBindTexture(GL_TEXTURE_2D,tex[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
      glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,i?16:2,i?16:2,0,GL_RGBA,GL_UNSIGNED_BYTE,i?NULL:colors);
   }
   glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)fail("FBO");
   glBindTexture(GL_TEXTURE_2D,tex[0]);GLint sampler=glGetUniformLocation(prog,"tex");if(sampler<0)fail("sampler");glUniform1i(sampler,0);
   const GLfloat v[]={-1,-1,0,0, 1,-1,1,0, 1,1,1,1, -1,1,0,1};
   const GLushort idx[]={0,1,2,0,2,3};
   glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
   glGenBuffers(1,&ibo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(idx),idx,GL_STATIC_DRAW);
   glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);
   glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(const void*)(2*sizeof(GLfloat)));
   glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
   glViewport(0,0,16,16);glDisable(GL_DITHER);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
   glClearColor(1,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
   glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,0);glFinish();
   GLubyte pixel[16*16*4]={0};glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
   GLenum err=glGetError();
   if(err!=GL_NO_ERROR){fprintf(stderr,"FAIL draw/readback GL=0x%x\n",err);return 1;}
   unsigned bad=0;
   for(unsigned y=0;y<16;y++)for(unsigned x=0;x<16;x++)
      if(memcmp(pixel+4*(y*16+x),colors[(y>=8)*2+(x>=8)],4))bad++;
   FILE *fp=fopen("sgx-readback.rgba","wb");if(!fp)fail("capture open");
   if(fwrite(pixel,1,sizeof(pixel),fp)!=sizeof(pixel) || fclose(fp))fail("capture save");
   printf("RGBA pixels=256 mismatches=%u (API pixel result only; require physical execution evidence separately)\n",bad);
   glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);glDeleteFramebuffers(1,&fbo);glDeleteTextures(2,tex);glDeleteProgram(prog);glDeleteShader(s0);glDeleteShader(s1);
   eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
   eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
   return bad?2:0;
}
