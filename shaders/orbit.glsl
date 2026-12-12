// Units M=1. State = (u,du/dphi). In flat comparison mode mass=0.
const float PI=3.14159265359;
const int TIMEOUT=0, HOLE=1, SKY=2, DISK=3;
struct Result {int kind; int steps; float phi; float error; float radius; int order;};
float force(float u,float mass){return u*(3.*mass*u-1.);}
vec2 rk4(vec2 y,float h,float mass){
    float u=y.x,v=y.y;
    float a=force(u,mass);
    float v2=v+.5*h*a, a2=force(u+.5*h*v,mass);
    float v3=v+.5*h*a2, a3=force(u+.5*h*v2,mass);
    float v4=v+h*a3, a4=force(u+h*v3,mass);
    return y+h/6.*vec2(v+2.*(v2+v3)+v4,a+2.*(a2+a3)+a4);
}
// The next equator crossing is known in orbital angle, not in radius.
// Stop only at the first opaque, valid intersection.
Result orbit(vec2 y,float b,float mass,float h,int budget,float crossing,
             vec2 bounds,bool higher,bool diagnostics){
    Result r=Result(TIMEOUT,0,0.,0.,0.,0);
    if(b<1e-7){
        r.kind=y.y>0.?HOLE:SKY;
        return r;
    }
    h=min(h,.025*b);
    for(int i=0;i<budget;++i){
        vec2 end=rk4(y,h,mass);
        r.steps=i+1;
        float start=float(i)*h;
        r.phi=float(i+1)*h;
        if(r.phi>=crossing){
            float u=rk4(y,clamp(crossing-start,0.,h),mass).x;
            if(u>0. && u<=1./bounds.x && u>=1./bounds.y){
                r.kind=DISK;r.phi=crossing;r.radius=1./u;
                return r;
            }
            crossing+=higher?PI:1e10;
            ++r.order;
        }
        // Refine the event inside the last step, including at infinity.
        if(end.x<=0. || end.x>=.5){
            bool plunge=end.x>0.;
            float lo=0.,hi=h;
            for(int k=0;k<15;k++){
                float m=.5*(lo+hi);
                float u=rk4(y,m,mass).x;
                if(plunge?u>=.5:u<=0.)hi=m;else lo=m;
            }
            r.phi=start+.5*(lo+hi);
            r.kind=plunge?HOLE:SKY;
            end=rk4(y,r.phi-start,mass);
        }
        if(diagnostics){
            float inv=end.y*end.y+end.x*end.x*(1.-2.*mass*end.x);
            r.error=max(r.error,abs(b*b*inv-1.));
        }
        if(r.kind!=TIMEOUT)break;
        y=end;
    }
    return r;
}
