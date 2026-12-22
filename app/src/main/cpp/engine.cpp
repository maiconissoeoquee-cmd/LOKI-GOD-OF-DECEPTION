#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>

namespace {
GLuint program = 0, vao = 0, vbo = 0;
const char* vertexShader = "#version 300 es\nlayout(location=0) in vec3 p; uniform float t; void main(){ float c=cos(t),s=sin(t); vec3 q=vec3(c*p.x-s*p.z,p.y,s*p.x+c*p.z); gl_Position=vec4(q.x*0.72,q.y*0.72,q.z*0.25+0.35,1.0); }";
const char* fragmentShader = "#version 300 es\nprecision mediump float; out vec4 color; void main(){ color=vec4(0.12,0.95,0.48,1.0); }";
GLuint compile(GLenum type,const char* source){ GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s); GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok); if(!ok){ char log[1024]; glGetShaderInfoLog(s,1024,nullptr,log); __android_log_print(ANDROID_LOG_ERROR,"LokiEngine","Shader: %s",log); } return s; }
void init(){ GLuint vs=compile(GL_VERTEX_SHADER,vertexShader), fs=compile(GL_FRAGMENT_SHADER,fragmentShader); program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs); glLinkProgram(program); glDeleteShader(vs); glDeleteShader(fs);
const GLfloat vertices[]={-0.7f,-0.7f,0, 0.7f,-0.7f,0, 0,0.7f,0, -0.7f,-0.7f,0, 0,0.7f,0, -0.7f,0.7f,0};
glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo); glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(GLfloat),nullptr); glBindVertexArray(0); glEnable(GL_DEPTH_TEST); }
}
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeInit(JNIEnv*,jclass){ init(); }
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeResize(JNIEnv*,jclass,jint w,jint h){ glViewport(0,0,w,h); }
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeRender(JNIEnv*,jclass,jfloat time){ glClearColor(0.025f,0.018f,0.045f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); if(!program)return; glUseProgram(program); GLint t=glGetUniformLocation(program,"t"); glUniform1f(t,time); glBindVertexArray(vao); glDrawArrays(GL_TRIANGLES,0,6); glBindVertexArray(0); }
extern "C" JNIEXPORT void JNICALL Java_com_nexus_loki_GameActivity_nativeTouch(JNIEnv*,jclass,jfloat,jfloat){}
