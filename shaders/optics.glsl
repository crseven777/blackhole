// Gaussian reconstruction at each octave prevents square mip footprints.
vec3 spread(vec2 uv,float lod){
    vec2 offset=1.12/vec2(textureSize(hdr,int(lod)));
    vec3 result=textureLod(hdr,uv,lod).rgb*4.;
    for(int i=-1;i<=1;i+=2){
        result+=2.*textureLod(hdr,uv+vec2(i,0)*offset,lod).rgb;
        result+=2.*textureLod(hdr,uv+vec2(0,i)*offset,lod).rgb;
        result+=textureLod(hdr,uv+vec2(i,1)*offset,lod).rgb;
        result+=textureLod(hdr,uv+vec2(i,-1)*offset,lod).rgb;
    }
    return result/16.;
}
vec3 filmPrint(vec3 src,vec2 uv,ivec2 n){
    float base=log2(float(n.y)/800.);
    vec3 veil=vec3(0.);
    for(int i=0;i<7;i++){
        float lod=clamp(round(base)+float(i)+1.,1.,float(textureQueryLevels(hdr)-1));
        vec3 halo=spread(uv,lod);
        veil+=halo*(.27*exp(-.39*float(i)));
    }
    vec2 xy=uv-.5;
    float vignette=1.-.86*dot(xy,xy);
    vec3 c=(src+bloom*vec3(1.,.73,.44)*veil*smoothstep(.006,.23,veil.r))*exposure*vignette;
    // Continuous shoulder with a long highlight rolloff.
    c=max(c-.00035,vec3(0)); c=c/(.74+c);
    c=pow(c,vec3(.50,.51,.525));
    float grain=fract(52.982*fract(dot(gl_GlobalInvocationID.xy,vec2(.06711056,.00583715))))-.5;
    return clamp(c+vec3(.006,.008,.012)+grain*.008,0.,1.);
}
