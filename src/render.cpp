#include "app.hpp"
#include <vector>
#include <thread>
#include <cmath>

static uint32_t packRGB(double r,double g,double b){
    auto clamp=[](double v){return v<0?0:(v>1?1:v);} ;
    uint8_t R=(uint8_t)std::round(clamp(r)*255.0);
    uint8_t G=(uint8_t)std::round(clamp(g)*255.0);
    uint8_t B=(uint8_t)std::round(clamp(b)*255.0);
    return (uint32_t(R)<<16)|(uint32_t(G)<<8)|uint32_t(B);
}

static double noise(double x,double y){
    double s=std::sin(x*12.9898+y*78.233)*43758.5453; return s-std::floor(s);
}

void renderCPU(std::vector<uint8_t>&buf,double timeSec){
    buf.resize(size_t(gWidth)*size_t(gHeight)*3);
    Vec3 cam{0,0,10};
    double fov=1.2;
    double aspect=double(gWidth)/double(gHeight);
    double M=1.0; double rs=2.0*M;
    double k=0.75;
    double rin=3.0*rs; double rout=20.0*rs;
    int maxSteps=3000; double dt=0.03;
    unsigned tc=std::thread::hardware_concurrency(); if(tc==0) tc=4; int threads=(int)tc;
    if(threads>gHeight) threads=gHeight;
    int rowsPer=std::max(1,gHeight/threads);
    std::vector<std::thread> ths; ths.reserve(threads);
    for(int ti=0; ti<threads; ++ti){
        int y0=ti*rowsPer; int y1=(ti==threads-1)?gHeight:(y0+rowsPer);
        ths.emplace_back([&,y0,y1]{
            for(int y=y0;y<y1;y++){
                for(int x=0;x<gWidth;x++){
                    double nx=( (x+0.5)/double(gWidth)*2.0-1.0 )*aspect*std::tan(fov*0.5);
                    double ny=( (y+0.5)/double(gHeight)*2.0-1.0 )*std::tan(fov*0.5);
                    Vec3 dir=norm({nx,ny,-1.0});
                    Vec3 p=cam; Vec3 v=dir;
                    bool hit=false; double colR=0,colG=0,colB=0;
                    for(int s=0;s<maxSteps;s++){
                        double r=len(p);
                        if(r<rs*1.0001){colR=0;colG=0;colB=0; hit=true; break;}
                        if(r>200.0){break;}
                        Vec3 a=mul(p,-k*M/(r*r*r+1e-9));
                        v=norm(add(v,mul(a,dt)));
                        Vec3 pn=add(p,mul(v,dt));
                        if((p.y>0 && pn.y<=0) || (p.y<0 && pn.y>=0)){
                            double t=std::abs(p.y)/(std::abs(p.y)+std::abs(pn.y));
                            Vec3 hitp=add(p,mul(sub(pn,p),t));
                            double rr=std::sqrt(hitp.x*hitp.x+hitp.z*hitp.z);
                            if(rr>rin && rr<rout){
                                double ang=std::atan2(hitp.z,hitp.x);
                                double omega=0.6;
                                double phase=ang+omega*timeSec;
                                double ring=std::sin(phase*4.0)*0.5+0.5;
                                double temp=std::pow((rout-rr)/(rout-rin),0.8);
                                double base=0.2+0.8*temp;
                                double blue=base*0.9;
                                double red=base*0.4+ring*0.4;
                                double green=base*0.5+ring*0.2;
                                double dp=-dot(v,norm({-hitp.z,0,hitp.x}));
                                if(dp<0.0) dp=0.0;
                                double beaming=0.5+0.5*dp;
                                colR=red*beaming; colG=green*beaming; colB=blue*beaming; hit=true; break;
                            }
                        }
                        p=pn;
                    }
                    if(!hit){
                        double bx=nx*0.5+0.5; double by=ny*0.5+0.5;
                        double stars=0.0;
                        for(int i=0;i<3;i++) stars+=noise(bx*50.0+i*13.0,by*50.0-i*7.0);
                        stars/=3.0;
                        double mask=stars>0.995?1.0:0.0;
                        colR=0.02+0.98*0.02; colG=0.02+0.98*0.02; colB=0.05+0.95*0.1;
                        colR=colR+mask; colG=colG+mask; colB=colB+mask;
                    }
                    uint32_t rgb=packRGB(colR,colG,colB);
                    size_t idx=(size_t(y)*size_t(gWidth)+size_t(x))*3;
                    buf[idx+0]=(rgb>>16)&0xFF; buf[idx+1]=(rgb>>8)&0xFF; buf[idx+2]=rgb&0xFF;
                }
            }
        });
    }
    for(auto &t:ths) t.join();
}

void ensureTexture(){
    if(!gTexInit){
        glGenTextures(1,&gTex);
        glBindTexture(GL_TEXTURE_2D,gTex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
        std::vector<uint8_t> z(size_t(gWidth)*size_t(gHeight)*3);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,gWidth,gHeight,0,GL_RGB,GL_UNSIGNED_BYTE,z.data());
        glEnable(GL_TEXTURE_2D);
        gTexInit=true;
    }
}

void drawQuad(){
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glBindTexture(GL_TEXTURE_2D,gTex);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0); glVertex2f(-1,-1);
    glTexCoord2f(1,0); glVertex2f(1,-1);
    glTexCoord2f(1,1); glVertex2f(1,1);
    glTexCoord2f(0,1); glVertex2f(-1,1);
    glEnd();
}

void drawRay(double timeSec){
    double M=1.0; double fov=1.2; double aspect=double(gWidth)/double(gHeight);
    Vec3 dir=gFwd;
    Vec3 n=norm(cross(gCamPos,dir)); if(len(n)<1e-9) n=norm(cross(gFwd,gRight));
    Vec3 ref{0,1,0}; if(std::abs(dot(n,ref))>0.99) ref={1,0,0};
    Vec3 e1=norm(cross(n,ref)); Vec3 e2=cross(n,e1);
    double r0=len(gCamPos); double u=1.0/r0;
    double phi=std::atan2(dot(gCamPos,e2),dot(gCamPos,e1));
    Vec3 rhat=mul(gCamPos,1.0/r0); Vec3 phihat=sub(mul(e2,std::cos(phi)),mul(e1,std::sin(phi)));
    double vr=dot(dir,rhat); double vphi=dot(dir,phihat); double w=-vr/(r0*(std::abs(vphi)+1e-9));
    double dphi= (vphi>=0?1:-1)*0.003; double phiMax=phi + (vphi>=0?6.0:-6.0);
    std::vector<float> pts; pts.reserve(8192);
    for(int s=0; (dphi>0? phi<=phiMax: phi>=phiMax); phi+=dphi, ++s){
        double k1u=w;
        double k1w=3.0*M*u*u - u;
        double u2=u+0.5*dphi*k1u; double w2=w+0.5*dphi*k1w;
        double k2u=w2;
        double k2w=3.0*M*u2*u2 - u2;
        double u3=u+0.5*dphi*k2u; double w3=w+0.5*dphi*k2w;
        double k3u=w3;
        double k3w=3.0*M*u3*u3 - u3;
        double u4=u+dphi*k3u; double w4=w+dphi*k3w;
        double k4u=w4;
        double k4w=3.0*M*u4*u4 - u4;
        u += (dphi/6.0)*(k1u+2.0*k2u+2.0*k3u+k4u);
        w += (dphi/6.0)*(k1w+2.0*k2w+2.0*k3w+k4w);
        if(u<=0.0) continue;
        double r=1.0/u;
        if(r<2.0*M*1.0001) break;
        if(r>1e6) continue;
        Vec3 world=add(mul(e1,r*std::cos(phi)),mul(e2,r*std::sin(phi)));
        Vec3 rel=sub(world,gCamPos);
        double zcam=dot(rel,gFwd);
        if(zcam>=0.0) continue;
        double xcam=dot(rel,gRight);
        double ycam=dot(rel,gUp);
        double ndcx=(xcam/-zcam)/std::tan(fov*0.5);
        double ndcy=(ycam/-zcam)/std::tan(fov*0.5);
        ndcx/=aspect;
        if(ndcx<-1.2||ndcx>1.2||ndcy<-1.2||ndcy>1.2) continue;
        pts.push_back((float)ndcx);
        pts.push_back((float)ndcy);
    }
    if(pts.size()<4) return;
    glDisable(GL_TEXTURE_2D);
    glColor3f(1.0f,1.0f,0.2f);
    size_t np=pts.size()/2;
    size_t idx=(size_t)std::fmod(gPrevTime*40.0,(double)np);
    glBegin(GL_LINE_STRIP);
    for(size_t i=0;i<=idx && i<np; ++i){ glVertex2f(pts[i*2],pts[i*2+1]); }
    glEnd();
    float px=pts[idx*2]; float py=pts[idx*2+1];
    glPointSize(6.0f);
    glBegin(GL_POINTS); glVertex2f(px,py); glEnd();
}

