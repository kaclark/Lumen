#version 300 es
precision highp float;
precision highp sampler2D;
in vec2 uv;out vec4 frag;
uniform sampler2D uTex;
uniform vec2 uSize;
uniform float uQuality;
uniform vec3 uEye,uForward,uRight,uUp;
#include "common.glsl"
vec3 direction(vec2 q){return normalize(uForward+uRight*(q.x-.5)*1.0190509*uSize.x/uSize.y+uUp*(q.y-.5)*1.0190509);}
void main(){vec4 scene=texture(uTex,uv);vec3 ray=direction(uv);
 // Window-defined, shadowed volumetric sunlight. Jitter is stable to avoid shimmer.
 float limit=min(scene.a*160.,95.);float samples=uQuality<.5?16.:uQuality>1.5?48.:32.;float stepSize=limit/samples;float jitter=hash31(vec3(gl_FragCoord.xy,0));vec3 scatter=vec3(0.);
 float cosTheta=dot(ray,SUN),g=.42;float phase=(1.-g*g)/pow(max(.01,1.+g*g-2.*g*cosTheta),1.5);
 for(int i=0;i<48;i++){if(float(i)>=samples)break;float t=(float(i)+jitter)*stepSize;vec3 q=uEye+ray*t;vec3 light=volumeLight(q);float density=.028*(.78+.22*sin(q.y*.4+q.z*.13));if(dot(light,vec3(1))>.001){float vis=shadowRaw(q,.0008);scatter+=light*vis*density*stepSize*exp(-t*.015)*phase;}}
 frag=vec4(scatter*vec3(1.25,1.06,.78),1);
}
