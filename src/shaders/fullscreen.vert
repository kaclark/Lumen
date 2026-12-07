#version 300 es
precision highp float;
layout(location=0) in vec2 aP;
out vec2 uv;
void main(){uv=aP*.5+.5;gl_Position=vec4(aP,0,1);}
