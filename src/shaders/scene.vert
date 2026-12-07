#version 300 es
precision highp float;
layout(location=0) in vec3 aP;
layout(location=1) in vec3 aN;
layout(location=2) in vec3 aC;
layout(location=3) in vec2 aUV;
layout(location=4) in float aM;
layout(location=5) in float aCast;
uniform mat4 uVP;
uniform float uTime;
out vec3 p,n,c;
out float ambientVisibility;
out vec2 uv;
flat out int m;
void main(){p=aP;ambientVisibility=abs(aCast);n=aN;c=aC;uv=aUV;m=int(aM+.5);if(m==12){p.x+=.08*sin(uTime*.13+p.z);p.y+=.12*sin(uTime*.19+p.x);}gl_Position=uVP*vec4(p,1.);}
