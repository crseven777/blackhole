uniform float spin,time,inner,outer,temperature,emission,detail,turbulence,rotation,observer;
uniform bool red,shift,beam;

// Split g into static gravitational and orbital factors for A/B controls.
// lambda = Lz/E of the future-directed emitter-to-observer photon.
vec2 frequency(float r,float lambda,float obsFactor){
    float f=1.-2./r;
    if(spin!=0.){
        float root=sqrt(r);
        float omega=1./(r*root+spin);
        float ut=(1.+spin/(r*root))*inversesqrt(1.-3./r+2.*spin/(r*root));
        float lapse=sqrt((r*r-2.*r+spin*spin)/(r*r+spin*spin+2.*spin*spin/r));
        float staticPart=lapse*obsFactor;
        float orbital=1./(ut*(1.-omega*lambda)*lapse);
        return (red?staticPart:1.)*vec2(shift?orbital:1.,beam?orbital:1.);
    }
    float gravitational=red?sqrt(f/(1.-2./observer)):1.;
    float orbital=sqrt((1.-3./r)/f)/(1.-lambda/(r*sqrt(r)));
    return gravitational*vec2(shift?orbital:1.,beam?orbital:1.);
}
vec3 gas(vec2 xy,float lambda,float obsFactor,float localTime,out float g){
    float r=length(xy);
    vec2 factors=frequency(r,lambda,obsFactor);
    g=factors.x;
    float x=inner/r;
    // Zero-torque inner edge, normalized to the peak at r=49 rin/36.
    float power=max(0.,x*x*x*(1.-sqrt(x))/.05665278);
    float angle=atan(xy.y,xy.x)-localTime*rotation/(r*sqrt(r)+spin);
    vec2 v=vec2(cos(angle),sin(angle));
    float radial=detail*r;
    float warp=radial+.54*fbm(vec3(v*2.,radial*.65))+.075*noise3(vec3(v*5.,radial*3.));
    float structure=fbm(vec3(warp*2.1,v*2.5));
    float grains=fbm(vec3(warp*13.,v*8.));
    float flicker=noise3(vec3(v*4.,r+localTime*.035));
    float tex=mix(1.,pow(max(.12,.12+structure*1.18+grains*.48),3.8)*(.7+.6*flicker),turbulence);
    // Display palette only. The scalar emission is bolometric, hence g^4.
    float T=temperature*pow(power,.25)*g;
    vec3 rgb=mix(vec3(1.,.085,.009),vec3(1.,.47,.095),smoothstep(1500.,5100.,T));
    rgb=mix(rgb,vec3(1.,.88,.62),smoothstep(4800.,8000.,T));
    rgb=mix(rgb,vec3(.66,.8,1.),smoothstep(8500.,15000.,T));
    float edge=1.-smoothstep(mix(inner,outer,.68),outer,r);
    return rgb*tex*power*emission*edge*pow(temperature/6200.*factors.y,4.);
}
