// Static mesh fast builds store painted colors in sRGB bytes.
float3 paint = pow(saturate(Weights.rgb),2.2);
float3 source = Texture2DSample(Atlas,AtlasSampler,XY).rgb;
return XY.x < 0 ? paint*.82 : source*.87;
