float2 p = XY;
float broad = E.fb(p*.018);
float small = E.fb(p*.237);
float4 w = float4(Weights.rgb, saturate(1-dot(Weights.rgb,1.0)));
w *= float4(.85+small*.5,1.4-small*.65,1.1,1.05);
w = pow(max(w,0),1.45);
w /= max(.001,dot(w,1.0));
float2 tile = (.02+.96*abs(frac(p*.049)*2-1))*.5;
float2 dx=ddx(p)*.046, dy=ddy(p)*.046;
float4 tex = float4(
Texture2DSampleGrad(Atlas,AtlasSampler,tile,dx,dy).g,
Texture2DSampleGrad(Atlas,AtlasSampler,tile+float2(0,.5),dx,dy).g,
Texture2DSampleGrad(Atlas,AtlasSampler,tile+.5,dx,dy).g,
Texture2DSampleGrad(Atlas,AtlasSampler,tile+float2(.5,0),dx,dy).g);
float3 grass = lerp(float3(.027,.096,.038),float3(.29,.41,.075),saturate(broad*1.6-.28));
float3 soil = float3(.30,.16,.069);
float3 sand = float3(.77,.59,.346);
float3 grit = Texture2DSample(Cliff,CliffSampler,p*.048).rgb;
float3 blocks = Texture2DSample(Cliff,CliffSampler,p*.013+small*.024).rgb;
float3 stone = lerp(float3(.061,.074,.098),float3(.34,.26,.196),broad) * (.36+grit*1.72+blocks*2.35);
float3 base = grass*w.x+soil*w.y+sand*w.z+stone*w.w;
return base*(.6+.53*small+.45*dot(w,tex)+.09*(E.n(p*3)-.5));
