#include "app.hpp"
#include <string>
#include <vector>

static void logShaderError(const char* stage,const char* log){
    OutputDebugStringA(stage);
    OutputDebugStringA(": ");
    OutputDebugStringA(log);
    OutputDebugStringA("\n");
}

bool initGPU(){
    gGPU=false;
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
    const char* fsrc=R"GLSL(
#version 120
uniform float uTime;
uniform vec2 uRes;
uniform float uAspect;
uniform float uFov;
uniform vec3 uCamPos;
uniform vec3 uFwd;
uniform vec3 uRight;
uniform vec3 uUp;
uniform vec3 uCamVel;
uniform vec3 uDiskN;
uniform float uMass;
uniform float uExposure;
uniform float uStarDensity;
uniform int uShowStars;
uniform int uQuality;

const float PI = 3.14159265358979323846;

vec3 norm3(vec3 a){ float l=length(a); return l>0.0?a/l:a; }
vec3 safeNorm3(vec3 a, vec3 fallback){
  float l=length(a);
  if(l>1e-8) return a/l;
  float fl=length(fallback);
  return fl>1e-8 ? fallback/fl : vec3(1.0,0.0,0.0);
}
float rayAngularStep(float tangentialComponent, float baseStep){
  float av=abs(tangentialComponent);
  if(av<1e-12) return 0.0;
  float step=min(abs(baseStep),av*0.08);
  return tangentialComponent>=0.0 ? step : -step;
}
vec3 aberrateToStaticFrame(vec3 localDir, vec3 velocity){
  float beta2=dot(velocity,velocity);
  if(beta2<1e-8) return normalize(localDir);
  float beta=sqrt(beta2);
  vec3 b=velocity/beta;
  float gamma=1.0/sqrt(max(1e-6,1.0-beta2));
  float parallel=dot(localDir,b);
  vec3 nParallel=b*parallel;
  vec3 nPerp=localDir-nParallel;
  float denom=1.0+beta*parallel;
  return normalize(b*((parallel+beta)/denom)+nPerp/(gamma*denom));
}
float hash(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453123); }
float noise(vec2 p){
  vec2 i=floor(p), f=fract(p);
  f=f*f*(3.0-2.0*f);
  float a=hash(i);
  float b=hash(i+vec2(1.0,0.0));
  float c=hash(i+vec2(0.0,1.0));
  float d=hash(i+vec2(1.0,1.0));
  return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);
}

vec3 radioPalette(float x){
  x=clamp(x,0.0,1.0);
  vec3 deep=vec3(0.020,0.004,0.000);
  vec3 red=vec3(0.420,0.050,0.010);
  vec3 orange=vec3(0.960,0.310,0.045);
  vec3 gold=vec3(1.000,0.720,0.260);
  vec3 white=vec3(1.000,0.930,0.760);
  if(x<0.32) return mix(deep,red,x/0.32);
  if(x<0.64) return mix(red,orange,(x-0.32)/0.32);
  if(x<0.88) return mix(orange,gold,(x-0.64)/0.24);
  return mix(gold,white,(x-0.88)/0.12);
}

vec3 spectralShift(vec3 color, float dopplerFactor){
  float d=clamp(dopplerFactor,0.20,4.0);
  if(d>=1.0){
    float t=clamp((d-1.0)/0.65,0.0,1.0);
    float sourceMax=max(max(color.r,color.g),color.b);
    vec3 shifted=color;
    shifted.b=shifted.b*(1.0+1.80*t)+sourceMax*1.60*t;
    shifted.g=shifted.g*(1.0+0.20*t)+sourceMax*0.16*t;
    shifted.r*=1.0-0.14*t;
    return shifted;
  }
  float t=clamp((1.0-d)/0.75,0.0,1.0);
  vec3 shifted=color;
  shifted.b*=1.0-0.82*t;
  shifted.g*=1.0-0.46*t;
  shifted.r*=1.0+0.10*t;
  return shifted;
}

float observerDopplerFactor(vec3 rayDir){
  float beta2=dot(uCamVel,uCamVel);
  if(beta2<1e-8) return 1.0;
  return sqrt(max(1e-6,1.0-beta2))/max(0.05,1.0-dot(uCamVel,rayDir));
}

float diskImageWeight(int imageIndex){
  if(imageIndex==0) return 1.0;
  if(imageIndex==1) return 0.34;
  if(imageIndex==2) return 0.13;
  return 0.0;
}

vec3 starField(vec3 direction){
  if(uShowStars==0) return vec3(0.0006,0.0007,0.0012);
  vec3 d=norm3(direction);
  float lon=atan(d.z,d.x)/(2.0*PI)+0.5;
  float lat=asin(clamp(d.y,-1.0,1.0))/PI+0.5;
  vec3 col=vec3(0.00012,0.00014,0.00022);
  float bandCenter=0.07*sin(5.0*lon+0.35)+0.03*sin(17.0*lon);
  float band=exp(-pow((lat-0.5-bandCenter)/0.090,2.0));
  float dust=0.65+0.35*noise(vec2(lon*18.0,lat*7.0));
  col += vec3(0.0045,0.0032,0.0020)*band*dust*uStarDensity;

  vec2 p=vec2(lon,lat);
  vec2 grid=floor(p*vec2(620.0,310.0));
  vec2 local=fract(p*vec2(620.0,310.0));
  float rnd=hash(grid);
  if(rnd>1.0-0.0055*uStarDensity){
    vec2 starPos=vec2(hash(grid+vec2(19.0,3.0)),hash(grid+vec2(7.0,23.0)));
    float dist=length(local-starPos);
    float size=mix(0.018,0.060,hash(grid+vec2(31.0,47.0)));
    float glow=smoothstep(size,0.0,dist);
    float twinkle=0.88+0.12*sin(uTime*1.4+rnd*80.0);
    vec3 warm=vec3(1.0,0.82,0.58);
    vec3 cool=vec3(0.68,0.78,1.0);
    vec3 star=mix(cool,warm,hash(grid+vec2(5.0,11.0)));
    col += star*glow*twinkle*2.4;
  }

  vec2 bigGrid=floor(p*vec2(110.0,55.0));
  vec2 bigLocal=fract(p*vec2(110.0,55.0));
  float bigRnd=hash(bigGrid+41.0);
  if(bigRnd>1.0-0.0012*uStarDensity){
    vec2 pos=vec2(hash(bigGrid+13.0),hash(bigGrid+29.0));
    float g=exp(-80.0*dot(bigLocal-pos,bigLocal-pos));
    col += vec3(1.0,0.88,0.68)*g*4.0;
  }
  return col;
}

vec3 diskEmission(vec3 hitp, vec3 rayStep, float rr, float M, float rs, float rin, float rout){
  vec3 diskP=hitp-uDiskN*dot(hitp,uDiskN);
  vec3 diskRef = abs(dot(uDiskN,vec3(0.0,0.0,1.0)))>0.92 ? vec3(1.0,0.0,0.0) : vec3(0.0,0.0,1.0);
  vec3 diskU = normalize(cross(diskRef,uDiskN));
  vec3 diskV = normalize(cross(uDiskN,diskU));
  vec3 tangent=norm3(cross(uDiskN,diskP));
  if(length(tangent)<1e-5) tangent=vec3(1.0,0.0,0.0);
  float radial=clamp((rr-rin)/(rout-rin),0.0,1.0);
  float heat=pow(1.0-radial,1.65);
  float ang=atan(dot(diskP,diskV),dot(diskP,diskU));
  float spiral=0.78+0.22*sin(ang*4.0-pow(rr/rin,0.62)*8.0+uTime*1.6);
  float turb=0.72+0.28*noise(vec2(ang*2.3+uTime*0.18,rr*0.055));
  float emissivity=(1.25*pow(max(rin/rr,0.0),2.80))*spiral*turb;
  float beta=clamp(sqrt(M/max(rr,6.0*M)),0.0,0.58);
  float gamma=1.0/sqrt(max(1e-5,1.0-beta*beta));
  float approach=dot(tangent,norm3(-rayStep));
  float doppler=1.0/max(0.20,gamma*(1.0-beta*approach));
  float beaming=clamp(pow(doppler,3.0),0.08,12.0);
  float grav=sqrt(max(0.018,1.0-rs/max(rr,rs*1.01)));
  float edge=smoothstep(0.0,0.08,radial)*(1.0-smoothstep(0.60,1.0,radial));
  return spectralShift(radioPalette(heat*0.86),doppler*grav)*emissivity*beaming*grav*edge;
}

void main(){
  vec2 safeRes=max(uRes,vec2(1.0));
  vec2 uv=(gl_FragCoord.xy/safeRes)*2.0-1.0;
  uv.x*=uAspect;
  vec3 dir=normalize(uFwd + uv.x*uRight*tan(uFov*0.5) + uv.y*uUp*tan(uFov*0.5));
  dir=aberrateToStaticFrame(dir,uCamVel);
  float observerShift=observerDopplerFactor(dir);
  float M=max(uMass,1.0);
  float rs=2.0*M;
  float rin=3.05*rs;
  float rout=7.0*rs;
  float farR=max(240.0*M,length(uCamPos)*2.8);

  vec3 fallbackNormal=safeNorm3(cross(uFwd,uRight),vec3(0.0,1.0,0.0));
  vec3 n=safeNorm3(cross(uCamPos,dir),fallbackNormal);
  vec3 e1=safeNorm3(cross(n,vec3(0.0,1.0,0.0)),cross(n,vec3(1.0,0.0,0.0)));
  vec3 e2=safeNorm3(cross(n,e1),uUp);

  float r0=length(uCamPos);
  bool observerInsideHorizon = r0 < rs*1.0005;
  float u=1.0/r0;
  float phi=atan(dot(uCamPos,e2),dot(uCamPos,e1));
  vec3 rhat=uCamPos/r0;
  vec3 phihat=-sin(phi)*e1+cos(phi)*e2;
  float vr=dot(dir,rhat);
  float vphi=dot(dir,phihat);
  float vAbs=abs(vphi);
  float stepSign=vphi>=0.0?1.0:-1.0;
  float w=-vr/(r0*max(vAbs,1e-12));

  vec3 col=vec3(0.0);
  vec3 ringCol=vec3(0.0);
  vec3 escapeDir=dir;
  vec3 posPrev=uCamPos;
  float transmittance=1.0;
  bool sawDisk=false;
  bool captured=false;
  bool escaped=false;

  if(vAbs<1e-7){
    if(vr<0.0) captured=true;
    else { col=starField(dir); escaped=true; }
  }

  // Adaptive-step geodesic march: fine near the photon sphere, coarse far away
  // so a single step budget can follow strongly-lensed rays all the way around
  // the shadow without running out of steps and leaving a gap in the disk.
  float baseStep=0.0025;
  int maxSteps=600+uQuality*300;
  for(int s=0;s<2600;s++){
    if(captured || escaped || s>=maxSteps) break;
    float curR=1.0/u;
    float dphi=stepSign*baseStep*clamp(curR/(3.0*M),1.0,22.0);
    float k1u=w; float k1w=3.0*M*u*u-u;
    float u2=u+0.5*dphi*k1u; float w2=w+0.5*dphi*k1w;
    float k2u=w2; float k2w=3.0*M*u2*u2-u2;
    float u3=u+0.5*dphi*k2u; float w3=w+0.5*dphi*k2w;
    float k3u=w3; float k3w=3.0*M*u3*u3-u3;
    float u4=u+dphi*k3u; float w4=w+dphi*k3w;
    float k4u=w4; float k4w=3.0*M*u4*u4-u4;
    u += (dphi/6.0)*(k1u+2.0*k2u+2.0*k3u+k4u);
    w += (dphi/6.0)*(k1w+2.0*k2w+2.0*k3w+k4w);
    phi += dphi;
    if(u<=0.0){ escaped=true; break; }
    float r=1.0/u;
    if((!observerInsideHorizon && r<rs*1.0005) || r<0.35*M){ captured=true; break; }
    vec3 pos=e1*(r*cos(phi))+e2*(r*sin(phi));
    vec3 seg=pos-posPrev;
    float segLen=length(seg);
    vec3 rayStep=segLen>1e-12?seg/segLen:dir;
    float tangency=1.0-abs(dot(norm3(pos),rayStep));
    float ringBoost=exp(-pow((r-3.0*M)/(0.060*M),2.0))*smoothstep(0.78,0.99,tangency);
    ringCol=max(ringCol,radioPalette(0.76)*ringBoost*0.95);

    // Finite-thickness volumetric disk with front-to-back emission/absorption.
    // Marching a soft slab around the disk plane (instead of a single razor-thin
    // crossing) removes the edge-on gap and reads as a solid disk. Tracking
    // transmittance lets an opaque near-side disk terminate the ray early, which
    // is the key performance win, while wrap-around lensed rays still march on.
    float h=dot(pos,uDiskN);
    vec3 diskP=pos-uDiskN*h;
    float rr=length(diskP);
    if(rr>rin && rr<rout){
      float H=clamp(0.09*rr,0.5*M,7.0*M);
      if(abs(h)<2.6*H){
        float vert=exp(-pow(h/H,2.0));
        float tau=vert*segLen*(1.5/H);
        float a=1.0-exp(-tau);
        col += diskEmission(pos,rayStep,rr,M,rs,rin,rout)*transmittance*a;
        transmittance *= 1.0-a;
        sawDisk=true;
        if(transmittance<0.02) break;
      }
    }

    if(r>farR){
      escapeDir=rayStep;
      escaped=true;
    }
    posPrev=pos;
  }

  if(sawDisk){
    if(!captured) col += starField(escapeDir)*transmittance;
    col += ringCol*0.35;
  } else if(!captured){
    col += starField(escapeDir)+ringCol;
  }

  col=spectralShift(col,observerShift);
  col*=uExposure*clamp(observerShift,0.35,3.0);
  col=col/(col+vec3(1.0));
  col=pow(clamp(col,0.0,1.0),vec3(1.0/2.2));
  gl_FragColor=vec4(col,1.0);
}
)GLSL";

    GLuint vs=p_glCreateShader(GL_VERTEX_SHADER);
    p_glShaderSource(vs,1,&vsrc,nullptr);
    p_glCompileShader(vs);
    GLint ok=0; p_glGetShaderiv(vs,GL_COMPILE_STATUS,&ok);
    if(!ok){
        GLint n=0; p_glGetShaderiv(vs,0x8B84,&n);
        std::vector<char> log(n+1);
        p_glGetShaderInfoLog(vs,n,nullptr,log.data());
        logShaderError("vertex shader",log.data());
        return false;
    }
    GLuint fs=p_glCreateShader(GL_FRAGMENT_SHADER);
    p_glShaderSource(fs,1,&fsrc,nullptr);
    p_glCompileShader(fs);
    p_glGetShaderiv(fs,GL_COMPILE_STATUS,&ok);
    if(!ok){
        GLint n=0; p_glGetShaderiv(fs,0x8B84,&n);
        std::vector<char> log(n+1);
        p_glGetShaderInfoLog(fs,n,nullptr,log.data());
        logShaderError("fragment shader",log.data());
        return false;
    }
    gProg=p_glCreateProgram();
    p_glAttachShader(gProg,vs); p_glAttachShader(gProg,fs);
    p_glLinkProgram(gProg);
    p_glGetProgramiv(gProg,GL_LINK_STATUS,&ok);
    if(!ok){
        GLint n=0; p_glGetProgramiv(gProg,0x8B84,&n);
        std::vector<char> log(n+1);
        p_glGetProgramInfoLog(gProg,n,nullptr,log.data());
        logShaderError("program link",log.data());
        return false;
    }
    p_glDeleteShader(vs); p_glDeleteShader(fs);
    uTimeLoc=p_glGetUniformLocation(gProg,"uTime");
    uResLoc=p_glGetUniformLocation(gProg,"uRes");
    uAspectLoc=p_glGetUniformLocation(gProg,"uAspect");
    uFovLoc=p_glGetUniformLocation(gProg,"uFov");
    uMassLoc=p_glGetUniformLocation(gProg,"uMass");
    uCamPosLoc=p_glGetUniformLocation(gProg,"uCamPos");
    uFwdLoc=p_glGetUniformLocation(gProg,"uFwd");
    uRightLoc=p_glGetUniformLocation(gProg,"uRight");
    uUpLoc=p_glGetUniformLocation(gProg,"uUp");
    uCamVelLoc=p_glGetUniformLocation(gProg,"uCamVel");
    uDiskNLoc=p_glGetUniformLocation(gProg,"uDiskN");
    uExposureLoc=p_glGetUniformLocation(gProg,"uExposure");
    uStarDensityLoc=p_glGetUniformLocation(gProg,"uStarDensity");
    uShowStarsLoc=p_glGetUniformLocation(gProg,"uShowStars");
    uQualityLoc=p_glGetUniformLocation(gProg,"uQuality");
    gGPU=true; 
    return true;
}

