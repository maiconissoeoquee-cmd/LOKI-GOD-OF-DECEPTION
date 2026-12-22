#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <vector>

namespace {
struct V { float p[3], n[3], c[3]; };
GLuint program=0, vao=0, vbo=0;
GLint uMvp=-1, uLight=-1;
std::vector<V> world;
const char* vs=R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec3 aNormal; layout(location=2) in vec3 aColor;
uniform mat4 uMvp; uniform vec3 uLight; out vec3 vColor; out float vLight;
void main(){ gl_Position=uMvp*vec4(aPos,1.0); vec3 n=normalize(aNormal); vLight=0.42+0.58*max(dot(n,normalize(uLight)),0.0); vColor=aColor; })";
const char* fs=R"(#version 300 es
precision highp float; in vec3 vColor; in float vLight; out vec4 frag;
void main(){ vec3 col=vColor*(0.42+0.58*vLight); frag=vec4(col,1.0); })";
GLuint shader(GLenum type,const char* src){ GLuint s=glCreateShader(type); glShaderSource(s,1,&src,nullptr); glCompileShader(s); GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok); if(!ok){char log[2048];glGetShaderInfoLog(s,sizeof(log),nullptr,log);__android_log_print(ANDROID_LOG_ERROR,"LokiEngine","shader: %s",log);} return s; }
void addTri(const float*a,const float*b,const float*c,const float*col){
 float ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2],vx=c[0]-a[0],vy=c[1]-a[1],vz=c[2]-a[2];
 float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;float l=std::sqrt(nx*nx+ny*ny+nz*nz);if(l<1e-6f)return;nx/=l;ny/=l;nz/=l;
 for(const float*p:{a,b,c}){V v{};for(int k=0;k<3;k++){v.p[k]=p[k];v.c[k]=col[k];}v.n[0]=nx;v.n[1]=ny;v.n[2]=nz;world.push_back(v);}
}
void box(float x,float y,float z,float sx,float sy,float sz,const float*c){
 float x0=x-sx*.5f,x1=x+sx*.5f,y0=y-sy*.5f,y1=y+sy*.5f,z0=z-sz*.5f,z1=z+sz*.5f;
 float p[8][3]={{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
 const int f[6][4]={{0,1,2,3},{5,4,7,6},{4,0,3,7},{1,5,6,2},{3,2,6,7},{4,5,1,0}};
 for(auto &q:f){addTri(p[q[0]],p[q[1]],p[q[2]],c);addTri(p[q[0]],p[q[2]],p[q[3]],c);}
}
void buildWorld(){
 world.clear(); const float floor[]={0.105f,0.115f,0.13f}, stone[]={0.20f,0.22f,0.25f}, edge[]={0.30f,0.32f,0.34f}, green[]={0.08f,0.42f,0.24f}, dark[]={0.075f,0.085f,0.10f};
 box(0,-.22f,0,30,.35f,30,floor);
 box(0,-.015f,0,7.8f,.16f,7.8f,stone); box(0,.08f,0,6.6f,.08f,6.6f,edge); box(0,.14f,0,5.9f,.05f,5.9f,dark);
 for(int x:{-1,1}) for(int z:{-1,1}){float px=x*7.2f,pz=z*7.2f;box(px,1.7f,pz,1.15f,3.8f,1.15f,stone);box(px,3.55f,pz,1.55f,.32f,1.55f,edge);box(px,1.15f,pz,1.20f,.16f,1.20f,green);}
 box(0,2.0f,-10.0f,19.0f,4.3f,.75f,dark);box(0,4.25f,-10.0f,20.0f,.38f,1.05f,stone);
 for(int x:{-1,1}){box(x*9.0f,1.35f,0,0.65f,2.8f,12.0f,stone);box(x*9.0f,2.8f,0,.9f,.18f,12.0f,edge);}
 box(-3.1f,2.2f,-9.45f,.55f,4.4f,.65f,edge);box(3.1f,2.2f,-9.45f,.55f,4.4f,.65f,edge);box(0,4.35f,-9.45f,6.7f,.55f,.75f,edge);
 box(-3.1f,2.2f,-9.05f,.12f,3.7f,.10f,green);box(3.1f,2.2f,-9.05f,.12f,3.7f,.10f,green);box(0,4.25f,-9.05f,5.9f,.12f,.10f,green);
 for(int i=-2;i<=2;i+=2)box(i*2.5f,.42f,5.4f,2.0f,.85f,.85f,stone);
 for(int x:{-1,1})box(x*2.2f,-.015f,-2.0f,.10f,.035f,8.5f,green);
}
void perspective(float*m,float fovy,float aspect,float n,float f){float t=1.0f/std::tan(fovy*.5f);for(int i=0;i<16;i++)m[i]=0;m[0]=t/aspect;m[5]=t;m[10]=(f+n)/(n-f);m[11]=-1;m[14]=(2*f*n)/(n-f);}
void lookAt(float*m,const float*eye,const float*center,const float*up){float f[3]={center[0]-eye[0],center[1]-eye[1],center[2]-eye[2]};float l=std::sqrt(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);for(float&v:f)v/=l;float s[3]={f[1]*up[2]-f[2]*up[1],f[2]*up[0]-f[0]*up[2],f[0]*up[1]-f[1]*up[0]};l=std::sqrt(s[0]*s[0]+s[1]*s[1]+s[2]*s[2]);for(float&v:s)v/=l;float u[3]={s[1]*f[2]-s[2]*f[1],s[2]*f[0]-s[0]*f[2],s[0]*f[1]-s[1]*f[0]};float a[16]={s[0],u[0],-f[0],0,s[1],u[1],-f[1],0,s[2],u[2],-f[2],0,0,0,0,1};a[12]=-(s[0]*eye[0]+s[1]*eye[1]+s[2]*eye[2]);a[13]=-(u[0]*eye[0]+u[1]*eye[1]+u[2]*eye[2]);a[14]=f[0]*eye[0]+f[1]*eye[1]+f[2]*eye[2];for(int i=0;i<16;i++)m[i]=a[i];}
void mul(float*out,const float*a,const float*b){for(int c=0;c<4;c++)for(int r=0;r<4;r++){out[c*4+r]=0;for(int k=0;k<4;k++)out[c*4+r]+=a[k*4+r]*b[c*4+k];}}
void init(){GLuint a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);program=glCreateProgram();glAttachShader(program,a);glAttachShader(program,b);glLinkProgram(program);glDeleteShader(a);glDeleteShader(b);uMvp=glGetUniformLocation(program,"uMvp");uLight=glGetUniformLocation(program,"uLight");buildWorld();glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,world.size()*sizeof(V),world.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(V),(void*)offsetof(V,p));glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(V),(void*)offsetof(V,n));glEnableVertexAttribArray(2);glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(V),(void*)offsetof(V,c));glBindVertexArray(0);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);}
}
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeInit(JNIEnv*,jclass){init();}
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeResize(JNIEnv*,jclass,jint w,jint h){glViewport(0,0,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeRender(JNIEnv*,jclass,jfloat){glClearColor(.018f,.025f,.032f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(!program||world.empty())return;float p[16],v[16],vp[16];perspective(p,0.88f,1.0f,0.1f,70.0f);const float eye[]={0.0f,5.2f,13.5f},center[]={0.0f,1.15f,-1.8f},up[]={0,1,0};lookAt(v,eye,center,up);mul(vp,p,v);glUseProgram(program);glUniformMatrix4fv(uMvp,1,GL_FALSE,vp);glUniform3f(uLight,-.35f,.85f,.42f);glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,(GLsizei)world.size());glBindVertexArray(0);}
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeTouch(JNIEnv*,jclass,jfloat,jfloat){}
