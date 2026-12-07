#version 300 es
precision highp float;
precision highp sampler2D;
in vec2 uv;out vec4 frag;
uniform sampler2D uTex,uDepth;
uniform vec2 uDirection;
void main(){float depth=texture(uDepth,uv).a*160.;vec3 sum=texture(uTex,uv).rgb*.25;float weight=.25;for(int i=1;i<=4;i++){float w=exp(-float(i*i)/7.);for(int sign=-1;sign<=1;sign+=2){vec2 q=uv+uDirection*float(i*sign);float other=texture(uDepth,q).a*160.;float k=w*exp(-abs(depth-other)*1.8);sum+=texture(uTex,q).rgb*k;weight+=k;}}frag=vec4(sum/weight,1);}
