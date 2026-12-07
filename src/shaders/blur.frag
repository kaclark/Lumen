#version 300 es
precision highp float;
precision highp sampler2D;
in vec2 uv;out vec4 frag;
uniform sampler2D uTex;
uniform vec2 uDirection;
uniform int uExtract;
vec3 tap(vec2 p){vec3 c=texture(uTex,p).rgb;if(uExtract==1){float b=max(c.r,max(c.g,c.b));return c*max(b-.9,0.)/max(b,.001);}return c;}
void main(){vec3 c=tap(uv)*.227027;c+=(tap(uv+uDirection*1.384615)+tap(uv-uDirection*1.384615))*.316216;c+=(tap(uv+uDirection*3.230769)+tap(uv-uDirection*3.230769))*.070270;frag=vec4(c,1);}
