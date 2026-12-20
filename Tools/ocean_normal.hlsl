float2 p=XY*float2(.56,1.34);
float2 flow=Seconds*float2(.19,-.27);
float2 ripples=float2(E.fb(p+flow),E.fb(p.yx-flow))-.5;
ripples+=.32*(float2(E.fb(.17*p-flow*.32),E.fb(.23*p+flow*.4))-.5);
return normalize(float3(ripples*float2(.19,.28),1));
