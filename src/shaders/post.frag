#version 300 es
precision highp float;
precision highp sampler2D;
in vec2 uv;out vec4 frag;
uniform sampler2D uTex,uGlow,uVolume;
uniform vec2 uSize;
uniform float uTime,uBloom,uSun,uQuality,uExposure,uRays;
uniform vec3 uEye,uForward,uRight,uUp;
uniform mat4 uVP;
#include "common.glsl"
vec3 direction(vec2 q){return normalize(uForward+uRight*(q.x-.5)*1.0190509*uSize.x/uSize.y+uUp*(q.y-.5)*1.0190509);}
// Depth-derived contact occlusion: carved relief and arch reveals retain
// weight even outside the single directional shadow map's useful resolution.
float contactAO(vec3 P,vec3 ray){
 vec3 N=normalize(cross(dFdx(P),dFdy(P)));if(dot(N,-ray)<0.)N=-N;
 float distance=max(1.,length(P-uEye)),ao=0.;int samples=uQuality>1.5?12:8;
 float radius=min(.13,.80/(distance*.51));
 for(int i=0;i<12;i++){
  if(i>=samples)break;float t=(float(i)+.5)/float(samples),a=float(i)*2.399963;
  vec2 q=uv+vec2(cos(a)*uSize.y/uSize.x,sin(a))*radius*sqrt(t);
  if(any(lessThan(q,vec2(0)))||any(greaterThan(q,vec2(1))))continue;
  float depth=texture(uTex,q).a*160.;vec3 delta=uEye+direction(q)*depth-P;
  float r=length(delta);ao+=max(0.,dot(N,delta/max(r,.0001))-.07)*(1.-smoothstep(.1,1.6,r));
 }
 return clamp(1.-ao/float(samples)*2.0,.40,1.);
}
vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
void main(){
 vec4 scene=texture(uTex,uv);vec3 C=scene.rgb,ray=direction(uv),p=uEye+ray*scene.a*160.;
 C*=contactAO(p,ray);
 // Small screen-space reflections preserve a view-dependent sheen on the marble.
 if(uQuality>.5&&p.y<.85&&p.y>-.35&&abs(p.x)<18.){vec3 R=reflect(ray,vec3(0,1,0));vec3 hit=p+vec3(0,.07,0);float last=0.;for(int i=0;i<14;i++){hit+=R*(.35+float(i)*.17);vec4 q=uVP*vec4(hit,1);vec2 st=q.xy/q.w*.5+.5;if(any(lessThan(st,vec2(.01)))||any(greaterThan(st,vec2(.99))))break;vec4 other=texture(uTex,st);float delta=length(hit-uEye)-other.a*160.;if(delta>0.&&delta<.75&&i>1){float fres=.07+.55*pow(1.-abs(ray.y),5.);C=mix(C,other.rgb,clamp(fres,0.,.32)*(1.-float(i)/16.));break;}last=delta;}}
 C+=texture(uVolume,uv).rgb*uSun*uRays*1.8;
 vec3 glow=texture(uGlow,uv).rgb;C+=glow*uBloom*.65;
 // A very soft anamorphic highlight, rather than a screen-space graphic flare.
 C+=(texture(uGlow,uv+vec2(.014,0)).rgb+texture(uGlow,uv-vec2(.014,0)).rgb)*uBloom*.07;
 C=aces(C*uExposure);C=pow(C,vec3(1./2.2));
 float vignette=1.-.24*pow(length((uv-.5)*vec2(1.,.85)),1.4);C*=vignette;
 C+=(hash31(vec3(gl_FragCoord.xy,fract(uTime)))-.5)/700.;frag=vec4(C,1);
}
