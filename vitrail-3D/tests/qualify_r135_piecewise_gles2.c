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
#define CHECK(x) do {if(!(x)){fprintf(stderr,"R135 FAIL line=%d expression=%s GL=%#x EGL=%#x\n",__LINE__,#x,glGetError(),eglGetError());fflush(NULL);_Exit(70);}}while(0)
#define NOERR() CHECK(glGetError()==GL_NO_ERROR)
static GLuint shader(GLenum type,const char *src){
 GLuint s=glCreateShader(type);glShaderSource(s,1,&src,NULL);glCompileShader(s);
 GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){char log[4096];GLsizei n=0;glGetShaderInfoLog(s,sizeof log,&n,log);fprintf(stderr,"%.*s\n",(int)n,log);}
 CHECK(ok); return s;
}
int main(int argc,char **argv){
 const char *confirm=getenv("REMESA_CONFIRM_R135_PIECEWISE_GLES2");
 if(geteuid()==0||!confirm||strcmp(confirm,"YES")||argc!=4)return 2;
 unsigned blend=(unsigned)atoi(argv[1]),wide=(unsigned)atoi(argv[2]);if(blend>1||wide>1)return 2;
 unsigned w=wide?1024:64,h=wide?218:64;
 unsigned mode=(unsigned)atoi(argv[3]);if(mode>7)return 2;
 GLint rect[4]={0,0,(GLint)w,(GLint)h};
 switch(mode){
  case 1: rect[0]=7;rect[1]=9;rect[2]=31;rect[3]=27;break;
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
 printf("R135 renderer=%s version=%s w=%u h=%u blend=%u mode=%u rect=%d,%d,%d,%d\n",renderer,version,w,h,blend,mode,rect[0],rect[1],rect[2],rect[3]);fflush(stdout);
 GLuint fbo,tex; glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);NOERR();
 CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 GLint depth=1,stencil=1;glGetIntegerv(GL_DEPTH_BITS,&depth);glGetIntegerv(GL_STENCIL_BITS,&stencil);CHECK(!depth&&!stencil);
 GLuint v=shader(GL_VERTEX_SHADER,"attribute vec2 pos;attribute vec2 localCoord;uniform vec4 adjust;uniform mat3 matrix;varying float scalar;void main(){gl_Position=vec4(pos*adjust.xz+adjust.yw,0.0,1.0);scalar=(matrix*vec3(localCoord,1.0)).x+0.00001;}");
 GLuint f=shader(GL_FRAGMENT_SHADER,"precision highp float;varying float scalar;uniform vec4 thresholds;uniform vec4 scale[5];uniform vec4 bias[5];uniform vec4 leftColor;uniform vec4 rightColor;void main(){if(scalar<0.0){gl_FragColor=leftColor;}else if(scalar>1.0){gl_FragColor=rightColor;}else{vec4 a,b;if(scalar<thresholds.w){a=scalar<thresholds.y?(scalar<thresholds.x?scale[0]:scale[1]):(scalar<thresholds.z?scale[2]:scale[3]);b=scalar<thresholds.y?(scalar<thresholds.x?bias[0]:bias[1]):(scalar<thresholds.z?bias[2]:bias[3]);}else{a=scale[4];b=bias[4];}gl_FragColor=scalar*a+b;}}");
 GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glBindAttribLocation(p,0,"pos");glBindAttribLocation(p,2,"localCoord");glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);CHECK(ok);glUseProgram(p);
 GLint loc[5];const char *const names[]={"thresholds","scale[0]","bias[0]","leftColor","rightColor"};for(unsigned i=0;i<5;i++){loc[i]=glGetUniformLocation(p,names[i]);CHECK(loc[i]>=0);}
 GLuint bo;glGenBuffers(1,&bo);glBindBuffer(GL_ARRAY_BUFFER,bo);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),NULL);
 glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)(2*sizeof(float)));
 GLint adjust=glGetUniformLocation(p,"adjust"),matrix=glGetUniformLocation(p,"matrix");CHECK(adjust>=0&&matrix>=0);
 const float ma[9]={1,0,0,0,1,0,0,0,1};glUniformMatrix3fv(matrix,1,GL_FALSE,ma);
 const float aj[4]={1,0,1,0};glUniform4fv(adjust,1,aj);
 glViewport(0,0,w,h);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_STENCIL_TEST);
 unsigned char *pixels=malloc((size_t)w*h*4);CHECK(pixels);
 for(unsigned key=0;key<2;key++){
   GLfloat vertices[]={-1,-1,-.5f,0,1,-1,1.5f,0,-1,1,-.5f,0,-1,1,-.5f,0,1,-1,1.5f,0,1,1,1.5f,0};
   glBufferData(GL_ARRAY_BUFFER,sizeof vertices,vertices,GL_STATIC_DRAW);
   float th[4]={.2f,.4f,.6f,.8f};float scale[5][4],bias[5][4],leftC[4]={.0625f,.125f,.1875f,.375f},rightC[4]={.25f,.375f,.125f,.625f};
   for(unsigned i=0;i<5;i++)for(unsigned j=0;j<4;j++){scale[i][j]=(float)(i+j+1+key)/32;bias[i][j]=(float)(5*i+j+1+key)/64;}
   if(key){th[0]=.18f;th[1]=.37f;th[2]=.61f;th[3]=.83f;leftC[1]=.1875f;rightC[3]=.5f;}
   glUniform4fv(loc[0],1,th);glUniform4fv(loc[1],5,&scale[0][0]);glUniform4fv(loc[2],5,&bias[0][0]);glUniform4fv(loc[3],1,leftC);glUniform4fv(loc[4],1,rightC);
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
         inside++;float coord=-.5f+2.f*((float)x+.5f)/(float)w+.00001f;float value[4];
         left+=coord<0;right+=coord>1;gradient+=coord>=0&&coord<=1;
         unsigned seg=coord<th[3]?(coord<th[1]?(coord<th[0]?0:1):(coord<th[2]?2:3)):4;if(coord>=0&&coord<=1)bins[seg]++;for(unsigned j=0;j<4;j++)value[j]=coord<0?leftC[j]:coord>1?rightC[j]:fmaf(coord*scale[seg][j],1.f,bias[seg][j]);
         if(blend){value[2]+=1-value[3];value[3]=1;}
         for(unsigned j=0;j<4;j++)bad|=abs((int)pixels[4*i+j]-(int)lroundf(value[j]*255))>2;
      }else{outside++;bad=pixels[4*i]!=0||pixels[4*i+1]!=0||pixels[4*i+2]!=255||pixels[4*i+3]!=255;wrong_outside+=bad;}
      wrong+=bad;
   }
   printf("R135 PIECEWISE key=%u inside=%u outside=%u left=%u mid=%u right=%u bins=%u/%u/%u/%u/%u wrong_outside=%u mismatch=%u total=%u\n",key,inside,outside,left,gradient,right,bins[0],bins[1],bins[2],bins[3],bins[4],wrong_outside,wrong,w*h);fflush(stdout);
   CHECK(!wrong);
 }
 free(pixels);glDeleteBuffers(1,&bo);glDeleteProgram(p);glDeleteShader(v);glDeleteShader(f);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&tex);
 CHECK(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)&&eglDestroyContext(d,c)&&eglDestroySurface(d,s)&&eglTerminate(d));
 puts("PASS piecewise gradient (finite) physical pixel oracle, independent native receipt required");return 0;
}
