// Art-directed transfer for the film pass. The intersection and all
// image orders still come from the same per-sample relativistic trace.
vec3 filmDisk(vec2 xy, float lambda, float receiver, float order, float localTime) {
    float r=length(xy), x=inner/r;
    vec2 factors=frequency(r,lambda,receiver);
    float doppler=factors.y;
    float angle=atan(xy.y,xy.x)-rotation*localTime/(r*sqrt(r)+spin);
    vec2 v=vec2(cos(angle),sin(angle));
    float R=detail*r;
    // Shear nested patches with the gas, retaining coherent long filaments.
    float clouds=fbm(vec3(v*3.2,R*.73));
    float eddy=fbm(vec3(v*10.,R*2.8+clouds));
    float stream=R+.46*clouds+.11*eddy+.08*sin(.74*R+3.*angle);
    float lanes=fbm(vec3(stream*2.9,v*1.45));
    float fine=fbm(vec3(stream*14.,v*6.));
    float flecks=fbm(vec3(stream*38.,v*24.));
    float structure=3.85*(lanes-.5)+2.6*(fine-.5)+1.8*(flecks-.5)+3.4*(eddy-.5)+2.*(clouds-.5);
    float streaks=exp2(turbulence*structure);
    float knots=pow(max(0.,(eddy+fine)*.89),6.);
    float edge=1.-smoothstep(.50*outer,outer,r);
    float flux=pow(x,2.35)*smoothstep(inner,inner+.34,r);
    float intensity=emission*edge*flux*streaks*(.74+.62*knots);
    // Compress the intensity ratio for a near-symmetric wide-exposure look.
    intensity*=pow(doppler,1.02);
    float heat=clamp(.7*x+.23*lanes+.11*eddy+.09*(factors.x-1.)+.18*log2(temperature/6200.),0.,1.);
    vec3 color=mix(vec3(1.,.27,.072),vec3(1.,.65,.34),smoothstep(.22,.7,heat));
    color=mix(color,vec3(1.,.903,.737),smoothstep(.67,.94,heat));
    return intensity*color*(order>3.?1.23:1.);
}
