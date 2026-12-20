float2 p=XY;
float t=Seconds;
float ripple=E.fb(p*float2(.115,.31)+float2(.12,-.16)*t);
float shoal=saturate(Weights.r+.14*(E.fb(p*.026)-.5)+.095*(ripple-.5));
float3 sea=lerp(float3(.009,.058,.132),float3(.012,.33,.36),smoothstep(.0,.72,shoal));
sea=lerp(sea,float3(.18,.68,.59),smoothstep(.46,1.,shoal));
float surf=saturate(Weights.g+(ripple-.5)*.49);
float wash=smoothstep(.70,.89,surf+.08*sin(35*surf-1.6*t));
return lerp(sea*(.83+.35*ripple),float3(.85,.96,.91),wash);
