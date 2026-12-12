// Shared GLSL/CUDA, geometrized units M=1. The reversed ray uses -spin.
// Gralla & Lupsasca (2020), separated Kerr potentials in Mino time.
// The unit vector n evolves in a frame rotating with the radial drag term,
// avoiding division by sin(theta) in the polar equations.
struct Options {
    float spin,h,rin,rout,height,opacity,temp,emission,clockTime,rotation,detail,contrast;
    int budget;
    bool disk,higher,volume,delay,red,shift,beam;
};
struct State { vec2 uv; vec3 n; vec3 v; float drag; float elapsed; };
struct Constants { float a; float c; float K; float l; bool timed; };
struct Pixel { vec4 hit; vec4 info; };
struct Medium { vec3 light; float transmission; };

FN State rate(State y,Constants k){
    float u=y.uv.x,a2=k.a*k.a;
    float radial=u*((2.f*k.c-k.K)+u*(3.f*k.K+2.f*u*(k.c*k.c-a2*k.K)));
    float ratio=(1.f+k.c*u*u)/max(1.f-2.f*u+a2*u*u,1e-7f);
    float elapsed=k.timed?((1.f/max(u*u,1e-12f)+a2)*ratio+k.a*k.l-a2*(1.f-y.n.z*y.n.z)):0.f;
    State z;
    z.uv=vec2(y.uv.y,radial);
    z.n=y.v;
    z.v=-dot(y.v,y.v)*y.n+a2*y.n.z*(vec3(0,0,1)-y.n.z*y.n);
    z.drag=k.a*(ratio-1.f);
    z.elapsed=elapsed;
    return z;
}
FN State plusStep(State y,State d,float dt){
    y.uv+=dt*d.uv;y.n+=dt*d.n;y.v+=dt*d.v;
    y.drag+=dt*d.drag;y.elapsed+=dt*d.elapsed;
    return y;
}
FN State advance(State y,Constants k,float dt){
    State a=rate(y,k),b=rate(plusStep(y,a,.5f*dt),k);
    State c=rate(plusStep(y,b,.5f*dt),k),d=rate(plusStep(y,c,dt),k);
    float w=dt/6.f;
    y.uv+=w*(a.uv+2.f*(b.uv+c.uv)+d.uv);
    y.n+=w*(a.n+2.f*(b.n+c.n)+d.n);
    y.v+=w*(a.v+2.f*(b.v+c.v)+d.v);
    y.drag+=w*(a.drag+2.f*(b.drag+c.drag)+d.drag);
    y.elapsed+=w*(a.elapsed+2.f*(b.elapsed+c.elapsed)+d.elapsed);
    return y;
}
FN vec3 direction(State y){
    float c=cos(y.drag),s=sin(y.drag);
    return normalize(vec3(c*y.n.x-s*y.n.y,s*y.n.x+c*y.n.y,y.n.z));
}
FN float fade(float x){
    x=min(1.f,max(0.f,x));return x*x*(3.f-2.f*x);
}
// Gray LTE absorption with three samples of B_nu at 650, 550, 450 nm.
// Invariance of I_nu/nu^3 gives B_nu(g*T); no second g^4 factor.
FN vec3 planck(float T){
    vec3 x=vec3(22135.f,26160.f,31973.f)/max(T,500.f);
    return vec3(.606f,1.f,1.826f)*66.f/
        (vec3(exp(x.x),exp(x.y),exp(x.z))-vec3(1.f));
}
FN Medium transfer(Medium m,State mid,Options o,Constants k,float dt,float E){
    float u=mid.uv.x;
    if(u<=1.f/o.rout || u>=1.f/o.rin)return m;
    float r=1.f/u,mu=mid.n.z,z=mu/o.height;
    if(abs(z)>4.f)return m;
    float a=o.spin,sigma=r*r+a*a*mu*mu,st2=max(0.f,1.f-mu*mu);
    float delta=r*r-2.f*r+a*a,A=(r*r+a*a)*(r*r+a*a)-a*a*delta*st2;
    float lapse2=sigma*delta/A,omega=1.f/(r*sqrt(r)+a);
    float relative=omega-2.f*a*r/A;
    float norm=lapse2-A*st2/sigma*relative*relative;
    if(norm<=0.f)return m;
    // -k.U for a circular emitter at fixed latitude, with E_infinity=1.
    float local=(1.f+k.l*omega)/sqrt(norm);
    float gStatic=sqrt(lapse2)/E;
    float gMotion=1.f/(local*sqrt(lapse2));
    float g=(o.red?gStatic:1.f)*(o.shift?gMotion:1.f);
    float gain=(o.beam?gMotion:1.f)/(o.shift?gMotion:1.f);
    vec3 n=direction(mid);
    float t=o.clockTime-mid.elapsed;
    float phi=ATAN2(n.y,n.x)-o.rotation*omega*t;
    // Differential advection and a vertically corrugated spiral density field.
    float R=r*o.detail;
    float warp=sin(3.f*phi+.62f*R+z*.41f)+.52f*cos(7.f*phi-R*.81f+.03f*t);
    float coarse=sin(R*4.1f+warp*1.7f+phi*2.f);
    float fine=sin(R*14.f+3.f*warp+coarse+phi*6.f+z);
    float filaments=cos(28.f*R+2.f*fine+9.f*phi+.04f*t);
    float fluct=o.contrast*(.57f*warp+.54f*coarse+.37f*fine+.18f*filaments);
    float taper=fade((r-o.rin)*2.f)*fade((o.rout-r)/(.18f*o.rout));
    float height=z-.18f*warp*o.contrast;
    float density=o.opacity*taper*exp(fluct-.5f*height*height);
    // dL_em = (-k.U) Sigma dMino, exact formal solution for a homogeneous cell.
    float tau=density*dt*sigma*local;
    float weight=tau<.001f?tau*(1.f-.5f*tau):1.f-exp(-tau);
    float x=o.rin*u;
    float flux=x*x*x*(1.f-sqrt(x))/.05665278f;
    float temp=o.temp*sqrt(sqrt(max(flux,0.f)))*exp(.13f*fluct-.033f*z*z);
    m.light+=m.transmission*weight*planck(temp*g)*(o.emission*gain*gain*gain);
    m.transmission*=1.f-weight;
    return m;
}

FN Pixel transport(vec3 eye,vec3 d,Options o){
    float R=length(eye),a=-o.spin,a2=a*a;
    vec3 er=eye/R,east=normalize(vec3(-er.y,er.x,0)),north=cross(er,east);
    float st=length(vec2(er.x,er.y)),sigma=R*R+a2*er.z*er.z,delta=R*R-2.f*R+a2;
    float A=(R*R+a2)*(R*R+a2)-delta*a2*st*st;
    float L=dot(d,east)*sqrt(A/sigma);
    float E=sqrt(sigma*delta/A)+2.f*a*R/A*L*st;
    float l=L*st/E,pt=dot(d,north)*sqrt(sigma)/E;
    float q=pt*pt+er.z*er.z*(L*L/(E*E)-a2);
    Constants k;
    k.a=a;k.c=a2-a*l;k.K=q+(l-a)*(l-a);k.l=l;k.timed=o.delay;
    State y;
    y.uv=vec2(1.f/R,-dot(d,er)*sqrt(sigma*delta)/(R*R*E));
    y.n=er;y.v=pt*north+L/E*east;y.drag=0.f;y.elapsed=0.f;
    float b=sqrt(max(q+l*l,0.f)),base=min(o.h,.035f)/max(b,3.f);
    float horizon=1.f/(1.f+sqrt(1.f-a2));
    float err=0.f;
    int order=0,i=0;
    Pixel result;
    result.hit=vec4(0.f);
    Medium m;m.light=vec3(0.f);m.transmission=1.f;
    for(;i<o.budget;){
        ++i;
        float dt=base;
        // Resolve coordinate time on the incoming leg and the narrowest
        // density scale along the ray. Do not stall on the outgoing asymptote.
        if(o.delay && y.uv.y>0.f)dt=min(dt,.12f*y.uv.x);
        if(o.volume && y.uv.x>.76f/o.rout && y.uv.x<1.2f/o.rin){
            dt=min(dt,.22f*y.uv.x*y.uv.x);
            dt=min(dt,.45f*o.height/max(abs(y.v.z),.01f));
        }
        State z=advance(y,k,dt);
        if(o.volume){
            if((y.uv.x+z.uv.x)*.5f>1.f/o.rout && (o.higher || order<2)){
                State mid=advance(y,k,.5f*dt);
                m=transfer(m,mid,o,k,dt,E);
            }
            if(y.n.z*z.n.z<=0.f && y.n.z!=0.f)++order;
            if(m.transmission<1e-5f){result.hit.w=3.f;break;}
        }else if(o.disk && (o.higher||order==0) && y.n.z*z.n.z<=0.f && y.n.z!=0.f){
            float lo=0.f,hi=dt;
            for(int j=0;j<17;j++){
                float t=.5f*(lo+hi);
                if(advance(y,k,t).n.z*y.n.z>0.f)lo=t;else hi=t;
            }
            State at=advance(y,k,.5f*(lo+hi));
            if(at.uv.x>=1.f/o.rout && at.uv.x<=1.f/o.rin){
                vec3 n=direction(at);
                result.hit=vec4(normalize(vec2(n.x,n.y))/at.uv.x,-l,float(3+order));
                y=at;
                break;
            }
            ++order;
        }
        float u=z.uv.x;
        if(u>=horizon){result.hit.w=1.f;break;}
        if(u<=0.f){
            State at=advance(y,k,dt*y.uv.x/(y.uv.x-u));
            result.hit=vec4(direction(at),2.f);
            break;
        }
        float P=1.f+k.c*u*u;
        float residual=abs(z.uv.y*z.uv.y-P*P+k.K*u*u*(1.f-2.f*u+a2*u*u));
        float angular=abs(dot(z.v,z.v)-a2*z.n.z*z.n.z-q-l*l)/(1.f+b*b);
        err=max(err,max(residual,angular));
        y=z;
    }
    result.info=o.volume?vec4(m.light,m.transmission):vec4(float(i),err,b,o.delay?y.elapsed:1.f/E);
    return result;
}
