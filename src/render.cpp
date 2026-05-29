#include "app.hpp"
#include <vector>
#include <thread>
#include <cmath>

static uint32_t packRGB(double r,double g,double b){
    auto clamp=[](double v){return v<0?0:(v>1?1:v);};
    uint8_t R=(uint8_t)std::round(clamp(r)*255.0);
    uint8_t G=(uint8_t)std::round(clamp(g)*255.0);
    uint8_t B=(uint8_t)std::round(clamp(b)*255.0);
    return (uint32_t(R)<<16)|(uint32_t(G)<<8)|uint32_t(B);
}

static Color addColor(Color a,Color b){
    return {a.r+b.r,a.g+b.g,a.b+b.b};
}

static Color mulColor(Color c,double s){
    return {c.r*s,c.g*s,c.b*s};
}

static Color maxColor(Color a,Color b){
    return {std::max(a.r,b.r),std::max(a.g,b.g),std::max(a.b,b.b)};
}

static double observerDopplerFactor(const Vec3& rayDir){
    double beta2=dot(gPhysicalFrame.velocity,gPhysicalFrame.velocity);
    if(beta2<1e-12) return 1.0;
    double denom=std::max(0.05,1.0-dot(gPhysicalFrame.velocity,rayDir));
    return std::sqrt(std::max(1e-9,1.0-beta2))/denom;
}

static double clamp01(double v){
    return std::max(0.0,std::min(1.0,v));
}

static double smoothstep(double edge0,double edge1,double x){
    double t=clamp01((x-edge0)/(edge1-edge0));
    return t*t*(3.0-2.0*t);
}

static Color shadeDiskCPU(const Vec3& hitp,const Vec3& rayStep,double rr,double M,double rs,double rin,double rout,double timeSec){
    Vec3 diskP=sub(hitp,mul(gDiskN,dot(hitp,gDiskN)));
    DiskBasis basis=makeDiskBasis(gDiskN);
    Vec3 tangent=norm(cross(gDiskN,diskP));
    if(len(tangent)<1e-8) tangent={1,0,0};
    double radial=clamp01((rr-rin)/(rout-rin));
    double heat=std::pow(1.0-radial,1.65);
    double ang=std::atan2(dot(diskP,basis.v),dot(diskP,basis.u));
    double spiral=0.78+0.22*std::sin(ang*4.0-std::pow(rr/rin,0.62)*8.0+timeSec*1.6);
    double emissivity=(1.25*std::pow(std::max(rin/rr,0.0),2.80))*spiral;
    double beta=std::min(0.58,std::sqrt(M/std::max(rr,6.0*M)));
    double gamma=1.0/std::sqrt(std::max(1e-5,1.0-beta*beta));
    double approach=dot(tangent,norm(mul(rayStep,-1.0)));
    double doppler=1.0/std::max(0.20,gamma*(1.0-beta*approach));
    double beaming=std::min(12.0,std::max(0.08,std::pow(doppler,3.0)));
    double grav=std::sqrt(std::max(0.018,1.0-rs/std::max(rr,rs*1.01)));
    double edge=smoothstep(0.0,0.08,radial)*(1.0-smoothstep(0.60,1.0,radial));
    Color palette=applyRelativisticColorShift(radioIntensityPalette(heat*0.86),doppler*grav);
    return mulColor(palette,emissivity*beaming*grav*edge);
}

void renderCPU(std::vector<uint8_t>&buf,double timeSec){
    buf.resize(size_t(gWidth)*size_t(gHeight)*3);
    double aspect=double(gWidth)/double(gHeight);
    double M=gMass;
    double rs=2.0*M;
    double rin=3.05*rs;
    double rout=7.0*rs;
    double dphiBase=0.0025;

    unsigned tc=std::thread::hardware_concurrency();
    if(tc==0) tc=4;
    int threads=(int)tc;
    if(threads>gHeight) threads=gHeight;
    int rowsPer=std::max(1,gHeight/threads);
    std::vector<std::thread> ths;
    ths.reserve(threads);
    for(int ti=0; ti<threads; ++ti){
        int y0=ti*rowsPer;
        int y1=(ti==threads-1)?gHeight:(y0+rowsPer);
        ths.emplace_back([&,y0,y1]{
            for(int y=y0;y<y1;y++){
                for(int x=0;x<gWidth;x++){
                    double uvx=( (x+0.5)/double(gWidth)*2.0-1.0 )*aspect;
                    double uvy=( (y+0.5)/double(gHeight)*2.0-1.0 );
                    Vec3 dir=norm(add(add(gFwd,mul(gRight,uvx*std::tan(gFov*0.5))),
                                      mul(gUp,uvy*std::tan(gFov*0.5))));
                    dir=aberrateDirectionToStaticFrame(dir,gPhysicalFrame.velocity);
                    double observerShift=observerDopplerFactor(dir);
                    RayPlaneBasis basis=makeRayPlaneBasis(gCamPos,dir,gFwd,gRight);
                    Vec3 e1=basis.e1;
                    Vec3 e2=basis.e2;

                    double r0=len(gCamPos);
                    bool observerInsideHorizon=r0<rs*1.0005;
                    double u=1.0/r0;
                    double phi=std::atan2(dot(gCamPos,e2),dot(gCamPos,e1));
                    Vec3 rhat=mul(gCamPos,1.0/r0);
                    Vec3 phihat=sub(mul(e2,std::cos(phi)),mul(e1,std::sin(phi)));
                    double vr=dot(dir,rhat);
                    double vphi=dot(dir,phihat);
                    double vAbs=std::abs(vphi);
                    double stepSign=vphi>=0.0?1.0:-1.0;
                    double w=-vr/(r0*std::max(vAbs,1e-12));

                    bool sawDisk=false;
                    bool captured=false;
                    bool escaped=false;
                    Color col{0,0,0};
                    Color ring{0,0,0};
                    double transmittance=1.0;
                    Vec3 escapeDir=dir;
                    Vec3 posPrev=gCamPos;

                    if(vAbs<1e-7){
                        if(vr<0.0) captured=true;
                        else {
                            col=gControls.showStars?sampleStarField(dir,timeSec,gControls.starDensity):Color{0.0006,0.0007,0.0012};
                            escaped=true;
                        }
                    }
                    int maxStepsLocal=600+gControls.quality*300;
                    for(int s=0;!captured && !escaped && vAbs>=1e-7 && s<maxStepsLocal && s<2600;s++){
                        double curR=1.0/u;
                        double stepPhi=stepSign*dphiBase*std::min(22.0,std::max(1.0,curR/(3.0*M)));
                        double k1u=w, k1w=3.0*M*u*u-u;
                        double u2=u+0.5*stepPhi*k1u, w2=w+0.5*stepPhi*k1w;
                        double k2u=w2, k2w=3.0*M*u2*u2-u2;
                        double u3=u+0.5*stepPhi*k2u, w3=w+0.5*stepPhi*k2w;
                        double k3u=w3, k3w=3.0*M*u3*u3-u3;
                        double u4=u+stepPhi*k3u, w4=w+stepPhi*k3w;
                        double k4u=w4, k4w=3.0*M*u4*u4-u4;
                        u+=(stepPhi/6.0)*(k1u+2*k2u+2*k3u+k4u);
                        w+=(stepPhi/6.0)*(k1w+2*k2w+2*k3w+k4w);
                        phi+=stepPhi;
                        if(u<=0){
                            escaped=true;
                            break;
                        }
                        double r=1.0/u;
                        if((!observerInsideHorizon && r<rs*1.0005) || r<singularityGuardRadius(M)){
                            captured=true;
                            break;
                        }
                        Vec3 pos=add(mul(e1,r*std::cos(phi)),mul(e2,r*std::sin(phi)));
                        Vec3 seg=sub(pos,posPrev);
                        double segLen=len(seg);
                        Vec3 rayStep=segLen>1e-12?mul(seg,1.0/segLen):dir;
                        double tangency=1.0-std::abs(dot(norm(pos),rayStep));
                        double ringBoost=std::exp(-std::pow((r-3.0*M)/(0.060*M),2.0))*smoothstep(0.78,0.99,tangency);
                        ring=maxColor(ring,mulColor(radioIntensityPalette(0.76),ringBoost*0.95));
                        double h=dot(pos,gDiskN);
                        Vec3 diskP=sub(pos,mul(gDiskN,h));
                        double rr=len(diskP);
                        if(rr>rin && rr<rout){
                            double H=std::min(7.0*M,std::max(0.5*M,0.09*rr));
                            if(std::abs(h)<2.6*H){
                                double vert=std::exp(-std::pow(h/H,2.0));
                                double tau=vert*segLen*(1.5/H);
                                double a=1.0-std::exp(-tau);
                                col=addColor(col,mulColor(shadeDiskCPU(pos,rayStep,rr,M,rs,rin,rout,timeSec),transmittance*a));
                                transmittance*=1.0-a;
                                sawDisk=true;
                                if(transmittance<0.02) break;
                            }
                        }
                        if(r>std::max(240.0*M,len(gCamPos)*2.8)){
                            escapeDir=rayStep;
                            escaped=true;
                            break;
                        }
                        posPrev=pos;
                    }
                    Color bg=gControls.showStars?sampleStarField(escapeDir,timeSec,gControls.starDensity):Color{0.0006,0.0007,0.0012};
                    if(sawDisk){
                        if(!captured) col=addColor(col,mulColor(bg,transmittance));
                        col=addColor(col,mulColor(ring,0.35));
                    } else if(!captured){
                        col=addColor(bg,ring);
                    }
                    col=applyRelativisticColorShift(col,observerShift);
                    col=toneMap(col,gControls.exposure*std::min(3.0,std::max(0.35,observerShift)));
                    uint32_t rgb=packRGB(col.r,col.g,col.b);
                    size_t idx=(size_t(y)*size_t(gWidth)+size_t(x))*3;
                    buf[idx+0]=(rgb>>16)&0xFF;
                    buf[idx+1]=(rgb>>8)&0xFF;
                    buf[idx+2]=rgb&0xFF;
                }
            }
        });
    }
    for(auto &t:ths) t.join();
}

void ensureTexture(){
    static int texW=0;
    static int texH=0;
    if(!gTexInit || texW!=gWidth || texH!=gHeight){
        if(gTexInit && gTex){
            glDeleteTextures(1,&gTex);
            gTex=0;
        }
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
        texW=gWidth;
        texH=gHeight;
    }
}

void setupGLState(){
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
}

void drawFullscreenPass(){
    glDisable(GL_TEXTURE_2D);
    static const float verts[]={
        -1.f,-1.f,  1.f,-1.f,  1.f, 1.f,
        -1.f,-1.f,  1.f, 1.f, -1.f, 1.f
    };
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2,GL_FLOAT,0,verts);
    glDrawArrays(GL_TRIANGLES,0,6);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void drawQuad(){
    setupGLState();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,gTex);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    static const float verts[]={
        -1.f,-1.f,  1.f,-1.f,  1.f, 1.f,
        -1.f,-1.f,  1.f, 1.f, -1.f, 1.f
    };
    static const float uvs[]={
        0.f,0.f,  1.f,0.f,  1.f,1.f,
        0.f,0.f,  1.f,1.f,  0.f,1.f
    };
    glVertexPointer(2,GL_FLOAT,0,verts);
    glTexCoordPointer(2,GL_FLOAT,0,uvs);
    glEnableClientState(GL_VERTEX_ARRAY);
    glDrawArrays(GL_TRIANGLES,0,6);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}

