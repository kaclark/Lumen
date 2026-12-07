#version 300 es
precision highp float;
precision highp sampler2D;
in vec2 uv;out vec4 frag;
uniform sampler2D uTex,uGlow,uVolume;
uniform vec2 uSize;
uniform float uTime,uBloom,uSun,uQuality,uExposure,uRays;
uniform vec3 uEye,uForward,uRight,uUp;
uniform int uIllustrated;
uniform mat4 uVP;
#include "common.glsl"
vec3 direction(vec2 q){return normalize(uForward+uRight*(q.x-.5)*1.0190509*uSize.x/uSize.y+uUp*(q.y-.5)*1.0190509);}
vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
void main(){
 vec4 scene=texture(uTex,uv);vec3 C=scene.rgb,ray=direction(uv),p=uEye+ray*scene.a*160.;
 // Small screen-space reflections preserve a view-dependent sheen on the marble.
 if(uQuality>1.5&&p.y<.85&&p.y>-.35&&abs(p.x)<18.){vec3 R=reflect(ray,vec3(0,1,0));vec3 hit=p+vec3(0,.07,0);float last=0.;for(int i=0;i<14;i++){hit+=R*(.35+float(i)*.17);vec4 q=uVP*vec4(hit,1);vec2 st=q.xy/q.w*.5+.5;if(any(lessThan(st,vec2(.01)))||any(greaterThan(st,vec2(.99))))break;vec4 other=texture(uTex,st);float delta=length(hit-uEye)-other.a*160.;if(delta>0.&&delta<.75&&i>1){float fres=.07+.55*pow(1.-abs(ray.y),5.);C=mix(C,other.rgb,clamp(fres,0.,.32)*(1.-float(i)/16.));break;}last=delta;}}
 C+=texture(uVolume,uv).rgb*uSun*uRays*1.8;
 vec3 glow=texture(uGlow,uv).rgb;C+=glow*uBloom*.65;
 // A very soft anamorphic highlight, rather than a screen-space graphic flare.
 C+=(texture(uGlow,uv+vec2(.014,0)).rgb+texture(uGlow,uv-vec2(.014,0)).rgb)*uBloom*.07;
 C=aces(C*uExposure);C=pow(C,vec3(1./2.2));
 if(uIllustrated==1){
   vec2 pixel=1.2/uSize;float depth=scene.a,edge=0.;
   edge=max(edge,abs(depth-texture(uTex,uv+vec2(pixel.x,0)).a));
   edge=max(edge,abs(depth-texture(uTex,uv-vec2(pixel.x,0)).a));
   edge=max(edge,abs(depth-texture(uTex,uv+vec2(0,pixel.y)).a));
   edge=max(edge,abs(depth-texture(uTex,uv-vec2(0,pixel.y)).a));
   float ink=smoothstep(.012,.05,edge/max(depth,.015));
   float luma=dot(C,vec3(.2126,.7152,.0722));C=mix(vec3(luma),C,1.18);
   C=floor(clamp(C,0.,1.)*10.+.5)/10.;C=mix(C,vec3(.025,.018,.014),ink*.9);
 }
 float vignette=1.-.24*pow(length((uv-.5)*vec2(1.,.85)),1.4);C*=vignette;
 C+=(hash31(vec3(gl_FragCoord.xy,fract(uTime)))-.5)/700.;frag=vec4(C,1);
}
