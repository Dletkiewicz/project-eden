float2 p = XY;
float amp = .14+.25*saturate(1-dot(Weights.rgb,1.0));
return normalize(float3((float2(E.fb(p*.86),E.fb(p*1.41+42))-.5)*amp*2,1));
