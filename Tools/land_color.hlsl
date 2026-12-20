// Select each source triangle, then mix its three pairs of retail tiles.
float2 meters=XY+float2(2000,2600);
float2 cell=meters*.1;
int2 origin=int2(floor(cell));
float2 f=frac(cell);
bool split=Cells.Load(int3(origin,0)).a>.5;
if (split) f.x=1-f.x;
float3 bary=float3(1-max(f.x,f.y),abs(f.x-f.y),min(f.x,f.y));
int2 corners[3]={int2(0,0), f.x>f.y ? int2(1,0) : int2(0,1), int2(1,1)};
float2 uv=meters.yx/160;
float2 tile=(.5+255*frac(uv))/1024;
float2 dx=ddx(uv)*.25, dy=ddy(uv)*.25;
float3 result=0;
[unroll] for (int i=0;i<3;i++)
{
    int2 offset=corners[i];
    if (split) offset.x=1-offset.x;
    float3 pair=Cells.Load(int3(origin+offset,0)).rgb;
    uint2 slots=uint2(round(pair.rg*255));
    float2 a=tile+.25*float2(slots.x%4,slots.x/4);
    float2 b=tile+.25*float2(slots.y%4,slots.y/4);
    float3 first=Texture2DSampleGrad(Atlas,AtlasSampler,a,dx,dy).rgb;
    float3 second=Texture2DSampleGrad(Atlas,AtlasSampler,b,dx,dy).rgb;
    result+=bary[i]*lerp(first,second,pair.b);
}
return result;
