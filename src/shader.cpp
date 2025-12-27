#include "app.hpp"
#include <string>

bool initGPU(){
    p_glCreateShader=(PFNGLCREATESHADERPROC)wglGetProcAddress("glCreateShader");
    p_glShaderSource=(PFNGLSHADERSOURCEPROC)wglGetProcAddress("glShaderSource");
    p_glCompileShader=(PFNGLCOMPILESHADERPROC)wglGetProcAddress("glCompileShader");
    p_glGetShaderiv=(PFNGLGETSHADERIVPROC)wglGetProcAddress("glGetShaderiv");
    p_glGetShaderInfoLog=(PFNGLGETSHADERINFOLOGPROC)wglGetProcAddress("glGetShaderInfoLog");
    p_glCreateProgram=(PFNGLCREATEPROGRAMPROC)wglGetProcAddress("glCreateProgram");
    p_glAttachShader=(PFNGLATTACHSHADERPROC)wglGetProcAddress("glAttachShader");
    p_glLinkProgram=(PFNGLLINKPROGRAMPROC)wglGetProcAddress("glLinkProgram");
    p_glGetProgramiv=(PFNGLGETPROGRAMIVPROC)wglGetProcAddress("glGetProgramiv");
    p_glGetProgramInfoLog=(PFNGLGETPROGRAMINFOLOGPROC)wglGetProcAddress("glGetProgramInfoLog");
    p_glUseProgram=(PFNGLUSEPROGRAMPROC)wglGetProcAddress("glUseProgram");
    p_glDeleteShader=(PFNGLDELETESHADERPROC)wglGetProcAddress("glDeleteShader");
    p_glGetUniformLocation=(PFNGLGETUNIFORMLOCATIONPROC)wglGetProcAddress("glGetUniformLocation");
    p_glUniform1f=(PFNGLUNIFORM1FPROC)wglGetProcAddress("glUniform1f");
    p_glUniform2f=(PFNGLUNIFORM2FPROC)wglGetProcAddress("glUniform2f");
    p_glUniform1i=(PFNGLUNIFORM1IPROC)wglGetProcAddress("glUniform1i");
    p_glUniform3f=(PFNGLUNIFORM3FPROC)wglGetProcAddress("glUniform3f");
    if(!(p_glCreateShader&&p_glShaderSource&&p_glCompileShader&&p_glGetShaderiv&&p_glGetShaderInfoLog&&
         p_glCreateProgram&&p_glAttachShader&&p_glLinkProgram&&p_glGetProgramiv&&p_glGetProgramInfoLog&&
         p_glUseProgram&&p_glDeleteShader&&p_glGetUniformLocation&&p_glUniform1f&&p_glUniform2f&&p_glUniform1i&&p_glUniform3f)){
        return false;
    }
    const char* vsrc=
        "#version 120\n"
        "void main(){\n"
        "  gl_Position = gl_Vertex;\n"
        "}\n";
    const char* fsrc=
        "#version 120\n"
        "uniform float uTime;\n"
        "uniform vec2 uRes;\n"
        "uniform float uAspect;\n"
        "uniform float uFov;\n"
        "uniform vec3 uCamPos;\n"
        "uniform vec3 uFwd;\n"
        "uniform vec3 uRight;\n"
        "uniform vec3 uUp;\n"
        "uniform vec3 uDiskN;\n"
        "vec3 norm3(vec3 a){ float l=length(a); return l>0.0?a/l:a; }\n"
        "float noise(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }\n"
        "float hash(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453123); }\n"
        "void main(){\n"
        "  vec2 uv = (gl_FragCoord.xy/uRes)*2.0-1.0;\n"
        "  uv.x *= uAspect;\n"
        "  float fov = uFov;\n"
        "  vec3 dir = normalize(uFwd + uv.x*uRight*tan(fov*0.5) + uv.y*uUp*tan(fov*0.5));\n"
        "  float M=1.0; float rs=2.0*M; float rin=3.0*rs; float rout=20.0*rs;\n"
        "  vec3 n = normalize(cross(uCamPos, dir));\n"
        "  if(length(n)<1e-6) n = normalize(cross(uFwd,uRight));\n"
        "  vec3 e1 = normalize(cross(n, vec3(0.0,1.0,0.0)));\n"
        "  if(length(e1)<1e-6) e1 = normalize(cross(n, vec3(1.0,0.0,0.0)));\n"
        "  vec3 e2 = cross(n,e1);\n"
        "  float r0 = length(uCamPos); float u = 1.0/r0; float phi = atan(dot(uCamPos,e2), dot(uCamPos,e1));\n"
        "  vec3 rhat = uCamPos/r0; vec3 phihat = -sin(phi)*e1 + cos(phi)*e2;\n"
        "  float vr = dot(dir,rhat); float vphi = dot(dir,phihat); float w = -vr/(r0*max(abs(vphi),1e-6));\n"
        "  float dphi = sign(vphi)*0.002;\n"
        "  vec3 col=vec3(0.0); vec3 ringCol=vec3(0.0); bool hit=false;\n"
        "  vec3 posPrev = uCamPos; float sdPrev = dot(posPrev,uDiskN);\n"
        "  for(int s=0;s<5000;s++){\n"
        "    float k1u=w; float k1w = 3.0*M*u*u - u;\n"
        "    float u2=u+0.5*dphi*k1u; float w2=w+0.5*dphi+k1w;\n"
        "    float k2u=w2; float k2w = 3.0*M*u2*u2 - u2;\n"
        "    float u3=u+0.5*dphi*k2u; float w3=w+0.5*dphi*k2w;\n"
        "    float k3u=w3; float k3w = 3.0*M*u3*u3 - u3;\n"
        "    float u4=u+dphi*k3u; float w4=w+dphi*k3w;\n"
        "    float k4u=w4; float k4w = 3.0*M*u4*u4 - u4;\n"
        "    u += (dphi/6.0)*(k1u+2.0*k2u+2.0*k3u+k4u);\n"
        "    w += (dphi/6.0)*(k1w+2.0*k2w+2.0*k3w+k4w);\n"
        "    phi += dphi;\n"
        "    float r = 1.0/u;\n"
        "    if(r<rs*1.0001){ hit=true; break; }\n"
        "    vec3 pos = e1*(r*cos(phi)) + e2*(r*sin(phi));\n"
        "    float tang = 1.0 - abs(dot(norm3(pos), norm3(phihat)));\n"
        "    float ringBoost = exp(-abs(r-3.0*M)*9.0) * smoothstep(0.85,0.98,tang);\n"
        "    ringCol = max(ringCol, vec3(1.2,1.0,0.5)*ringBoost);\n"
        "    float sd = dot(pos,uDiskN);\n"
        "    if(sdPrev>0.0 && sd<=0.0 || sdPrev<0.0 && sd>=0.0){\n"
        "      float t = abs(sdPrev)/(abs(sdPrev)+abs(sd)); vec3 hitp = mix(posPrev,pos,t);\n"
        "      float rr = length(vec2(hitp.x,hitp.z));\n"
        "      if(rr>rin && rr<rout){\n"
        "        float ang = atan(hitp.z,hitp.x); float omega=0.6; float phase=ang+omega*uTime;\n"
        "        float ring = sin(phase*4.0)*0.5+0.5; float temp = pow((rout-rr)/(rout-rin),0.8);\n"
        "        float base = 0.2+0.8*temp; float blue=base*0.9; float red=base*0.4+ring*0.4; float green=base*0.5+ring*0.2;\n"
        "        vec3 tdir = normalize(cross(uDiskN,hitp)); float dp = max(-dot(normalize(pos),tdir),0.0);\n"
        "        float beta = clamp(sqrt(M/max(rr,rs*3.1)),0.0,0.7); float gamma=1.0/sqrt(max(1e-6,1.0-beta*beta));\n"
        "        float beaming = pow(gamma*(1.0-beta*dp), -3.0); float grav = sqrt(max(1e-6,1.0-2.0*M/max(rr,rs*3.1)));\n"
        "        col = vec3(red,green,blue)*beaming*grav; hit=true; break;\n"
        "      }\n"
        "    }\n"
        "    posPrev=pos; sdPrev=sd;\n"
        "    if(r>200.0) break;\n"
        "  }\n"
        "  if(!hit){\n"
        "    vec2 p = gl_FragCoord.xy/uRes;\n"
        "    vec3 bg = vec3(0.01,0.01,0.07);\n"
        "    float star = 0.0;\n"
        "    vec2 grid = floor(p*vec2(220.0,180.0));\n"
        "    vec2 f = fract(p*vec2(220.0,180.0));\n"
        "    float rnd = hash(grid);\n"
        "    float size = mix(0.001,0.006, hash(grid+0.34));\n"
        "    float d = length(f-vec2(hash(grid+0.11),hash(grid+0.22)));\n"
        "    float s = smoothstep(size, 0.0, d);\n"
        "    float twinkle = 0.8+0.2*sin(rnd*50.0+uTime*2.0);\n"
        "    star = (rnd>0.996 ? s*twinkle : 0.0);\n"
        "    col = bg + vec3(star) + ringCol;\n"
        "  }\n"
        "  gl_FragColor = vec4(col,1.0);\n"
        "}\n";

    GLuint vs=p_glCreateShader(GL_VERTEX_SHADER);
    p_glShaderSource(vs,1,&vsrc,nullptr);
    p_glCompileShader(vs);
    GLint ok=0; p_glGetShaderiv(vs,GL_COMPILE_STATUS,&ok); if(!ok){ return false; }
    GLuint fs=p_glCreateShader(GL_FRAGMENT_SHADER);
    p_glShaderSource(fs,1,&fsrc,nullptr);
    p_glCompileShader(fs);
    p_glGetShaderiv(fs,GL_COMPILE_STATUS,&ok); if(!ok){ return false; }
    gProg=p_glCreateProgram();
    p_glAttachShader(gProg,vs); p_glAttachShader(gProg,fs);
    p_glLinkProgram(gProg);
    p_glGetProgramiv(gProg,GL_LINK_STATUS,&ok); if(!ok){ return false; }
    p_glDeleteShader(vs); p_glDeleteShader(fs);
    uTimeLoc=p_glGetUniformLocation(gProg,"uTime");
    uResLoc=p_glGetUniformLocation(gProg,"uRes");
    uAspectLoc=p_glGetUniformLocation(gProg,"uAspect");
    uFovLoc=p_glGetUniformLocation(gProg,"uFov");
    uCamPosLoc=p_glGetUniformLocation(gProg,"uCamPos");
    uFwdLoc=p_glGetUniformLocation(gProg,"uFwd");
    uRightLoc=p_glGetUniformLocation(gProg,"uRight");
    uUpLoc=p_glGetUniformLocation(gProg,"uUp");
    uDiskNLoc=p_glGetUniformLocation(gProg,"uDiskN");
    gGPU=true; 
    return true;
}

