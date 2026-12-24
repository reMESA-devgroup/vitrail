/* SPDX-License-Identifier: MIT
 * Genuine GLES2 API entry-point. Readback is an oracle, not rendering.
 * No driver override, no forced extension. Requires independent SGX receipts. */
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"R139 FAIL line=%d expression=%s GL=%#x EGL=%#x\n",__LINE__,#x,glGetError(),eglGetError());fflush(NULL);_Exit(70);}}while(0)
#define NOERR() CHECK(glGetError()==GL_NO_ERROR)
static GLuint shader(GLenum type,const char *src){
 GLuint s=glCreateShader(type);glShaderSource(s,1,&src,NULL);glCompileShader(s);
 GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){char log[4096];GLsizei n=0;glGetShaderInfoLog(s,sizeof log,&n,log);fprintf(stderr,"%.*s\n",(int)n,log);}
 CHECK(ok); return s;
}
int main(int argc,char **argv){
 const char *confirm=getenv("REMESA_CONFIRM_R139_TWO_R_GLES2");
 if(geteuid()==0||!confirm||strcmp(confirm,"YES")||argc!=4)return 2;
 unsigned blend=(unsigned)atoi(argv[1]),wide=(unsigned)atoi(argv[2]);if(blend>1||wide!=1)return 2;
 unsigned w=wide?1024:64,h=wide?256:64;
 unsigned mode=(unsigned)atoi(argv[3]);if(mode!=1)return 2;
 GLint rect[4]={0,0,(GLint)w,(GLint)h};
 switch(mode){
  case 1: rect[0]=486;rect[1]=3;rect[2]=250;rect[3]=52;break;
  case 2: rect[0]=-9;rect[1]=13;rect[2]=32;rect[3]=50;break;
  case 3: rect[0]=4;rect[1]=4;rect[2]=0;rect[3]=7;break;
  case 4: rect[0]=w+3;rect[1]=h+5;rect[2]=7;rect[3]=7;break;
  case 6: rect[0]=31;rect[1]=31;rect[2]=1;rect[3]=1;break;
  case 7: rect[0]=4;rect[1]=30;rect[2]=997;rect[3]=191;break;
 }
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);EGLint n,maj,min;EGLConfig cf;
 const EGLint a[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
 const EGLint pb[]={EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
 CHECK(d!=EGL_NO_DISPLAY&&eglInitialize(d,&maj,&min)&&eglBindAPI(EGL_OPENGL_ES_API)&&eglChooseConfig(d,a,&cf,1,&n)&&n==1);
 EGLSurface s=eglCreatePbufferSurface(d,cf,pb);EGLContext c=eglCreateContext(d,cf,EGL_NO_CONTEXT,ca);
 CHECK(s!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,s,s,c));
 const char *renderer=(const char*)glGetString(GL_RENDERER),*version=(const char*)glGetString(GL_VERSION);
 CHECK(renderer&&strstr(renderer,"SGX535")&&version&&strstr(version,"OpenGL ES 2."));
 printf("R139 renderer=%s version=%s w=%u h=%u blend=%u mode=%u rect=%d,%d,%d,%d\n",renderer,version,w,h,blend,mode,rect[0],rect[1],rect[2],rect[3]);fflush(stdout);
 GLuint fbo,tex; glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);NOERR();
 CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 GLint depth=1,stencil=1;glGetIntegerv(GL_DEPTH_BITS,&depth);glGetIntegerv(GL_STENCIL_BITS,&stencil);CHECK(!depth&&!stencil);
 GLuint v=shader(GL_VERTEX_SHADER,"attribute vec2 pos;attribute vec3 local;attribute vec4 color;uniform vec4 adjust;varying vec3 v0;varying vec4 v1;void main(){gl_Position=vec4(pos*adjust.xz+adjust.yw,0.0,1.0);v0=local;v1=color;}");
 GLuint f=shader(GL_FRAGMENT_SHADER,"precision highp float;varying vec3 v0;varying vec4 v1;void main(){gl_FragColor=v1*clamp(v0.z*(1.0-length(v0.xy)),0.0,1.0);}");
 GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glBindAttribLocation(p,0,"pos");glBindAttribLocation(p,1,"local");glBindAttribLocation(p,2,"color");glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[4096];GLsizei n=0;glGetProgramInfoLog(p,sizeof log,&n,log);fprintf(stderr,"R139 link %.*s\n",(int)n,log);}CHECK(ok);glUseProgram(p);
 GLint adj=glGetUniformLocation(p,"adjust");CHECK(adj>=0);const float aj[4]={1,0,1,0};glUniform4fv(adj,1,aj);
 GLuint bo;glGenBuffers(1,&bo);glBindBuffer(GL_ARRAY_BUFFER,bo);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,9*sizeof(float),NULL);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,9*sizeof(float),(void*)(2*sizeof(float)));
 glEnableVertexAttribArray(2);glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,9*sizeof(float),(void*)(5*sizeof(float)));
 glViewport(0,0,w,h);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_STENCIL_TEST);
 unsigned char *pixels=malloc((size_t)w*h*4);CHECK(pixels);
 GLuint sample_fbo,sample_tex;
 glGenFramebuffers(1,&sample_fbo);glBindFramebuffer(GL_FRAMEBUFFER,sample_fbo);
 glGenTextures(1,&sample_tex);glBindTexture(GL_TEXTURE_2D,sample_tex);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sample_tex,0);
 CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);NOERR();
 GLuint sv=shader(GL_VERTEX_SHADER,"attribute vec2 pos;attribute vec2 uv;varying vec2 t;void main(){gl_Position=vec4(pos,0.0,1.0);t=uv;}");
 GLuint sf=shader(GL_FRAGMENT_SHADER,"precision highp float;uniform sampler2D tex;varying vec2 t;void main(){gl_FragColor=texture2D(tex,t);}");
 GLuint sp=glCreateProgram();glAttachShader(sp,sv);glAttachShader(sp,sf);glBindAttribLocation(sp,0,"pos");glBindAttribLocation(sp,1,"uv");glLinkProgram(sp);
 GLint sok=0;glGetProgramiv(sp,GL_LINK_STATUS,&sok);CHECK(sok);
 GLuint sample_bo;glGenBuffers(1,&sample_bo);
 glBindFramebuffer(GL_FRAMEBUFFER,fbo);NOERR();
 for(unsigned key=0;key<2;key++){
   glBindFramebuffer(GL_FRAMEBUFFER,fbo);glUseProgram(p);glBindBuffer(GL_ARRAY_BUFFER,bo);
   glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,9*sizeof(float),NULL);
   glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,9*sizeof(float),(void*)(2*sizeof(float)));
   glEnableVertexAttribArray(2);glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,9*sizeof(float),(void*)(5*sizeof(float)));
   glViewport(0,0,w,h);
   const float corners[6][2]={{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}};
   GLfloat vertices[6][9];
   for(unsigned i=0;i<6;i++){
    float sx=(corners[i][0]+1.f)*.5f,sy=(corners[i][1]+1.f)*.5f;
    vertices[i][0]=corners[i][0];vertices[i][1]=corners[i][1];
    vertices[i][2]=.125f+sx*.875f;vertices[i][3]=.125f+sy*.875f;
    vertices[i][4]=key?1.5f:1.f;
    vertices[i][5]=.125f+sx*.25f;vertices[i][6]=.25f+sy*.25f;
    vertices[i][7]=.0625f+sx*.125f+sy*.125f;vertices[i][8]=.5f+sx*.25f;
   }
   glBufferData(GL_ARRAY_BUFFER,sizeof vertices,vertices,GL_STATIC_DRAW);
   glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();NOERR();
   glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels);NOERR();
   unsigned wrong=0;for(unsigned i=0;i<w*h;i++)wrong+=pixels[4*i]!=0||pixels[4*i+1]!=0||pixels[4*i+2]!=255||pixels[4*i+3]!=255;
   CHECK(!wrong);
   if(blend){glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);}
   if(mode){glEnable(GL_SCISSOR_TEST);glScissor(rect[0],rect[1],rect[2],rect[3]);NOERR();}
   glDrawArrays(GL_TRIANGLES,0,6);glFinish();NOERR();
   glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels);NOERR();
   wrong=0;unsigned inside=0,outside=0,wrong_outside=0,left=0,right=0,gradient=0,bins[5]={};
   for(unsigned i=0;i<w*h;i++){
      int x=i%w,y=i/w;
      int hit=!mode||(x>=rect[0]&&x<rect[0]+rect[2]&&y>=rect[1]&&y<rect[1]+rect[3]);
      int bad=0;
      if(hit){
         inside++;float sx=((float)x+.5f)/(float)w,sy=((float)y+.5f)/(float)h;
         float u=.125f+sx*.875f,v=.125f+sy*.875f;
         float c=fminf(1.f,fmaxf(0.f,(key?1.5f:1.f)*(1.f-sqrtf(u*u+v*v))));
         float color[4]={.125f+sx*.25f,.25f+sy*.25f,.0625f+sx*.125f+sy*.125f,.5f+sx*.25f};
         float value[4];for(unsigned j=0;j<4;j++)value[j]=c*color[j];
         left+=c==0;right+=c==1;gradient+=c>0&&c<1;
         unsigned bin=(unsigned)fminf(4.f,c*5.f);bins[bin]++;
         if(blend){value[2]+=1-value[3];value[3]=1;}
         for(unsigned j=0;j<4;j++)bad|=abs((int)pixels[4*i+j]-(int)lroundf(value[j]*255))>2;
      }else{outside++;bad=pixels[4*i]!=0||pixels[4*i+1]!=0||pixels[4*i+2]!=255||pixels[4*i+3]!=255;wrong_outside+=bad;}
      wrong+=bad;
   }
   printf("R139 TWO_R key=%u inside=%u outside=%u left=%u mid=%u right=%u bins=%u/%u/%u/%u/%u wrong_outside=%u mismatch=%u total=%u\n",key,inside,outside,left,gradient,right,bins[0],bins[1],bins[2],bins[3],bins[4],wrong_outside,wrong,w*h);fflush(stdout);
   CHECK(!wrong);
   if(!key){
      /* Reproduce render-target -> sampler -> render-target sequence, with
       * a different FBO for sampling. Constant blue texel is outside scissor.
       * Readback is pixel oracle only. */
      glBindFramebuffer(GL_FRAMEBUFFER,sample_fbo);
      glViewport(0,0,64,64);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);
      glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();NOERR();
      glUseProgram(sp);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);
      GLint u=glGetUniformLocation(sp,"tex");CHECK(u>=0);glUniform1i(u,0);
      const GLfloat q[]={-1,-1,.001f,.001f, 1,-1,.001f,.001f, -1,1,.001f,.001f,
                        -1,1,.001f,.001f, 1,-1,.001f,.001f, 1,1,.001f,.001f};
      glBindBuffer(GL_ARRAY_BUFFER,sample_bo);glBufferData(GL_ARRAY_BUFFER,sizeof q,q,GL_STATIC_DRAW);
      glDisableVertexAttribArray(2);
      glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),NULL);
      glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)(2*sizeof(float)));
      glDrawArrays(GL_TRIANGLES,0,6);glFinish();NOERR();
      glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels);NOERR();
      unsigned bad=0;for(unsigned i=0;i<4096;i++) bad+=pixels[4*i]!=0||pixels[4*i+1]!=0||pixels[4*i+2]!=255||pixels[4*i+3]!=255;
      printf("R139 sample_blue mismatched=%u/4096\n",bad);fflush(stdout);CHECK(!bad);
      glBindTexture(GL_TEXTURE_2D,0);
   }
 }
 glDeleteBuffers(1,&sample_bo);glDeleteProgram(sp);glDeleteShader(sv);glDeleteShader(sf);glDeleteFramebuffers(1,&sample_fbo);glDeleteTextures(1,&sample_tex);
 free(pixels);glDeleteBuffers(1,&bo);glDeleteProgram(p);glDeleteShader(v);glDeleteShader(f);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&tex);
 CHECK(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)&&eglDestroyContext(d,c)&&eglDestroySurface(d,s)&&eglTerminate(d));
 puts("PASS scissor, sample existing render-target, render-target again: independent native receipts required");return 0;
}
