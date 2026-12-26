/* SPDX-License-Identifier: MIT */
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static GLuint shader(GLenum k,const char *s){
 GLuint a=glCreateShader(k); GLint ok=0; char log[1024]={0};
 glShaderSource(a,1,&s,0); glCompileShader(a); glGetShaderiv(a,GL_COMPILE_STATUS,&ok);
 if(!ok){glGetShaderInfoLog(a,sizeof(log),0,log); fprintf(stderr,"SHADER_FAIL %s\n",log); exit(3);} return a;
}
static int run(int m,int only_link){
 const char *r=(const char*)glGetString(GL_RENDERER);
 if(!r||!strstr(r,"reMESA")||!strstr(r,"SGX535")) return 4;
 GLint v=0;glGetIntegerv(GL_MAX_VARYING_VECTORS,&v);
 printf("VARYING_PROBE mode=%d cap=%d renderer=%s\n",m,v,r);
 static const char *vs[]={
 "attribute vec4 p; attribute vec4 a; varying mediump vec4 vpack; void main(){gl_Position=p; vpack=a;}",
 "attribute vec4 p; attribute vec4 a; varying mediump vec2 lo; varying mediump vec2 hi; void main(){gl_Position=p; lo=a.xy;hi=a.zw;}",
 "attribute vec4 p; attribute vec4 a; varying mediump vec3 lo; varying mediump vec2 hi; void main(){gl_Position=p; lo=a.xyz;hi=vec2(a.w,a.x*a.z);}",
 "attribute vec4 p; void main(){gl_Position=p;}"};
 static const char *fs[]={
 "precision mediump float; varying mediump vec4 vpack; void main(){gl_FragColor=vpack;}",
 "precision mediump float; varying mediump vec2 lo; varying mediump vec2 hi; void main(){gl_FragColor=vec4(lo,hi);}",
 "precision mediump float; varying mediump vec3 lo; varying mediump vec2 hi; void main(){gl_FragColor=vec4(lo.xy,lo.z*hi.y,hi.x);}",
 "precision mediump float; void main(){gl_FragColor=vec4(1.0,0.0,1.0,1.0);}"};
 GLuint prog=glCreateProgram(); glAttachShader(prog,shader(GL_VERTEX_SHADER,vs[m])); glAttachShader(prog,shader(GL_FRAGMENT_SHADER,fs[m]));
 glBindAttribLocation(prog,0,"p"); glBindAttribLocation(prog,1,"a"); glLinkProgram(prog);
 GLint ok=0;glGetProgramiv(prog,GL_LINK_STATUS,&ok);
 if(!ok){char log[2048]={0};glGetProgramInfoLog(prog,sizeof(log),0,log);fprintf(stderr,"LINK_FAIL %s\n",log);return 3;}
 puts("LINK_PASS"); if(only_link) return 0; glUseProgram(prog);
 GLuint fb,c,z,b; glGenFramebuffers(1,&fb);glBindFramebuffer(GL_FRAMEBUFFER,fb);
 glGenRenderbuffers(1,&c);glBindRenderbuffer(GL_RENDERBUFFER,c);glRenderbufferStorage(GL_RENDERBUFFER,0x8058,1280,800);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,c);
 glGenRenderbuffers(1,&z);glBindRenderbuffer(GL_RENDERBUFFER,z);glRenderbufferStorage(GL_RENDERBUFFER,0x81a6,1280,800);
 glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,z);
 GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER),e=glGetError();
 printf("FBO %#x err=%#x\n",status,e); if(status!=GL_FRAMEBUFFER_COMPLETE||e)return 5;
 /* FIRE #3 archived vertices and colors; the shader receives window XYZW. */
 static const GLfloat data[3][8]={{320,200,.5f,1, 1,0,0,1},
                                 {960,200,.5f,1, 0,1,0,1},
                                 {320,600,.5f,1, 0,0,1,1}};
 const char *ctl=getenv("REMESA_HRE_FIRE3_WINDOW_POS");
 if(!ctl||strcmp(ctl,"1")||m!=0)return 9;
 glGenBuffers(1,&b);glBindBuffer(GL_ARRAY_BUFFER,b);
 glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STATIC_DRAW);
 glVertexAttribPointer(0,4,GL_FLOAT,0,sizeof(data[0]),0);glVertexAttribPointer(1,4,GL_FLOAT,0,sizeof(data[0]),(void*)16);
 glEnableVertexAttribArray(0);if(m!=3)glEnableVertexAttribArray(1);
 glViewport(0,0,1280,800);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);
 glClearDepthf(1);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 e=glGetError(); if(e){printf("CLEAR_ERR %#x\n",e);return 6;}
 puts("DRAW_START");fflush(stdout);
 glDrawArrays(GL_TRIANGLES,0,3);glFinish();e=glGetError();printf("DRAW_END err=%#x\n",e);if(e)return 7;
 const size_t bytes=1280U*800U*4U;
 unsigned char *pix=malloc(bytes); if(!pix)return 10;
 memset(pix,0xcd,bytes);glReadPixels(0,0,1280,800,GL_RGBA,GL_UNSIGNED_BYTE,pix);
 e=glGetError();if(e){printf("READ_ERR %#x\n",e);free(pix);return 8;}
 FILE *raw=fopen("pixels.rgba","wb");
 if(!raw){free(pix);return 11;}
 size_t written=fwrite(pix,1,bytes,raw);
 int closed=fclose(raw);
 if(written!=bytes||closed){free(pix);return 11;}
 unsigned interior=0,outside=0,mismatches=0,covered=0;
 for(int y=0;y<800;y++) for(int x=0;x<1280;x++) {
  const int gx=2*(x-320)+1, by=2*(y-200)+1;
  const int red=512000-400*gx-640*by;
  const unsigned char *p=pix+4*(y*1280+x);
  if(p[0]||p[1]||p[2]||p[3])covered++;
  const int in=gx>4&&by>4&&red>3000;
  const int out=gx< -4||by< -4||red< -3000;
  if(!in&&!out)continue;
  interior+=in;outside+=out;
  const int expect[4]={in?(red*255+256000)/512000:0,
                       in?(gx*255+640)/1280:0,
                       in?(by*255+400)/800:0,
                       in?255:0};
  for(int c=0;c<4;c++)if(abs((int)p[c]-expect[c])>1) {
   if(!mismatches)printf("FIRST_PIXEL_MISMATCH %d,%d c=%d got=%d expect=%d\n",x,y,c,p[c],expect[c]);
   mismatches++;
  }
 }
 printf("PIXELS full1280 interior=%u outside=%u nonzero=%u mismatches=%u\n",interior,outside,covered,mismatches);
 free(pix);
 return !interior||!outside||covered<127000||covered>129000||mismatches;

}
int main(int n,char **a){
 if(n!=3||geteuid()==0)return 2;
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(d==EGL_NO_DISPLAY||!eglInitialize(d,0,0)||!eglBindAPI(EGL_OPENGL_ES_API)){printf("EGL_INIT %#x\n",eglGetError());return 2;}
 EGLint config[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
 EGLint sz[]={EGL_WIDTH,64,EGL_HEIGHT,64,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE},count=0;EGLConfig cfg;
 if(!eglChooseConfig(d,config,&cfg,1,&count)||!count)return 2;
 EGLSurface s=eglCreatePbufferSurface(d,cfg,sz);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);
 if(!eglMakeCurrent(d,s,s,c)){printf("EGL_CURRENT %#x\n",eglGetError());return 2;}
 int mode=!strcmp(a[1],"zero")?3:!strcmp(a[1],"wide")?2:!strcmp(a[1],"two");
 int rc=run(mode,!strcmp(a[2],"link"));
 eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,s);eglTerminate(d);return rc;
}
