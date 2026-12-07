#version 300 es
precision highp float;
layout(location=0) in vec3 aP;
layout(location=4) in float aM;
layout(location=5) in float aCast;
uniform mat4 uVP;
flat out int material;flat out int caster;
void main(){material=int(aM+.5);caster=int(aCast+.5);gl_Position=uVP*vec4(aP,1);}
