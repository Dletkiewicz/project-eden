// Roots and architecture stay fixed. Each crown responds at its own phase.
float w = XY.x < 0 ? saturate(XY.y) : 0;
float t = Seconds * 1.65 + Phase * 6.283185;
float gust = .65 + .35 * sin(.63 * Seconds);
return w*w*gust*float3(19*sin(t-w)+4*sin(3.2*t), 8*cos(1.3*t-w), -1);
