struct EdenNoise {
    float hash(float2 pointXY) {
        float3 p = frac(pointXY.xyx * float3(.1031,.1030,.0973));
        p += dot(p,p.yzx+33.33);
        return frac((p.x+p.y)*p.z);
    }
    float n(float2 p) {
        float2 i=floor(p), f=frac(p);
        f=f*f*(3-2*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
    }
    float fb(float2 p) {
        return n(p)*.57+n(float2(p.x-p.y,p.y+p.x)*1.71)*.28+n(6.51*p)*.15;
    }
};
EdenNoise E;
