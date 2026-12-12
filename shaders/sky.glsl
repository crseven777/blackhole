float hash(vec3 p){
    p=fract(p*.1031);
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise3(vec3 p){
    vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
    vec3 o=vec3(0,1,0);
    return mix(mix(mix(hash(i),hash(i+o.yxx),f.x),mix(hash(i+o),hash(i+o.yyx),f.x),f.y),
               mix(mix(hash(i+o.xxy),hash(i+o.yxy),f.x),mix(hash(i+o.xyy),hash(i+1.),f.x),f.y),f.z);
}
float fbm(vec3 p){
    float w=.52,f=0.;
    for(int i=0;i<5;i++){f+=w*noise3(p);p=p*2.07+13.;w*=.5;}
    return f;
}
vec3 sky(vec3 d){
    float n=fbm(d*8.);
    float band=exp(-7.*abs(dot(d,vec3(.16,.52,.84))+.22+.3*(n-.5)));
    vec3 result=vec3(.0004,.0008,.0016)+vec3(.022,.027,.041)*band*pow(1.5*fbm(d*27.),4.);
    for(int i=0;i<3;i++){
        vec3 x=d*(i==0?40.:i==1?104.:225.);
        vec3 q=floor(x);
        vec3 f=fract(x)-.15-.7*vec3(hash(q),hash(q+3.),hash(q+7.));
        float k=hash(q+21.);
        float l=dot(f,f);
        result+=mix(vec3(.48,.7,1.),vec3(1,.78,.55),hash(q+12.))*
          (.02+3.*pow(k,9.))*exp(-l/(.003+.002*float(i)));
    }
    return result;
}
vec3 grid(vec3 d){
    vec2 g=abs(fract(vec2(atan(d.y,d.x),asin(clamp(d.z,-1.,1.)))*18./PI+.5)-.5);
    return mix(vec3(.006,.022,.043),vec3(.22,.78,.96),1.-smoothstep(.008,.028,min(g.x,g.y)));
}
