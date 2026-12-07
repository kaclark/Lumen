// Shared by the physical material and volumetric-light passes.
const float PI=3.14159265359;
const vec3 SUN=vec3(0.282216,0.940721,-0.188144);
uniform sampler2D uShadow;
uniform mat4 uLightVP;
float hash31(vec3 p){p=fract(p*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
float noise3(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hash31(i),hash31(i+vec3(1,0,0)),f.x),mix(hash31(i+vec3(0,1,0)),hash31(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash31(i+vec3(0,0,1)),hash31(i+vec3(1,0,1)),f.x),mix(hash31(i+vec3(0,1,1)),hash31(i+vec3(1,1,1)),f.x),f.y),f.z);}
float shadowRaw(vec3 p,float bias){vec4 q=uLightVP*vec4(p,1);vec3 uv=q.xyz/q.w*.5+.5;if(any(lessThan(uv,vec3(0)))||any(greaterThan(uv,vec3(1))))return 1.;return step(uv.z-bias,texture(uShadow,uv.xy).r);}
float shadowSoft(vec3 p,float bias){vec4 q=uLightVP*vec4(p,1);vec3 uv=q.xyz/q.w*.5+.5;if(any(lessThan(uv,vec3(0)))||any(greaterThan(uv,vec3(1))))return 1.;float s=0.;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)s+=step(uv.z-bias,texture(uShadow,uv.xy+vec2(x,y)/2048.).r);return s/9.;}
vec3 glassColor(vec2 q){
 float r=length(q),a=atan(q.y,q.x),sector=floor((a+PI)/(2.*PI)*16.);
 float ring=floor(r*10.);float id=mod(sector*3.+ring,11.);
 vec3 color=vec3(.045,.105,.52);
 if(id>5.)color=vec3(.36,.018,.038);if(id>8.)color=vec3(.34,.17,.035);if(id>9.)color=vec3(.02,.24,.24);
 float lead=smoothstep(.012,.025,abs(sin(a*16.)))*smoothstep(.035,.08,abs(sin(r*32.)));
 // Painted figures inside the outer medallions: halo, face and draped robe.
 float localAngle=mod(a+PI/16.,PI/8.)-PI/16.;vec2 f=vec2(localAngle*r,(r-.65))*vec2(4.8,3.);
 float face=1.-smoothstep(.045,.064,length(f-vec2(0,.20)));
 float halo=(1.-smoothstep(.007,.015,abs(length(f-vec2(0,.20))-.095)));
 float robe=(1.-smoothstep(.10,.13,abs(f.x)))*step(-.29,f.y)*step(f.y,.10);
 color=mix(color,vec3(.51,.34,.12),halo*.9);color=mix(color,vec3(.52,.36,.22),face);color=mix(color,vec3(.18,.035,.24),robe*.6);
 float waviness=.88+.12*noise3(vec3(q*35.,2.));
 return mix(vec3(.003),color*waviness,lead);
}
vec3 windowLight(vec3 p){
 float dx=6.1-p.x;float wy=p.y+dx*3.3333,wz=p.z-dx*.6667;
 float bay=floor((wz-2.)/7.2),x=mod(wz-2.,7.2)-3.6;
 float lancet=step(22.,wy)*step(wy,30.-.12*x*x)*step(abs(x),1.91)*step(0.,bay)*step(bay,11.);
 if(bay==7.||bay==8.)lancet=0.;
 // The large transept rose casts a second, circular pool of colored light.
 float rx=23.-p.x;vec2 rq=vec2(p.z-rx*.6667-60.,p.y+rx*3.3333-22.)/6.55;
 float rose=step(length(rq),.98)*step(p.x,22.9);
 if(lancet<.5&&rose<.5)return vec3(0.);
 vec3 col=lancet>.5?glassColor(vec2(x*.45,(wy-26.)*.23)):vec3(0.);
 vec3 roseColor=rose>.5?glassColor(rq):vec3(0.);

 // Light scatters through glass: the warm sun remains present in every hue.
 return max((col*.72+vec3(.14,.12,.08))*lancet,(roseColor*.8+vec3(.10))*rose);
}
// A low-frequency transmission model keeps volumetric integration clean;
// fine painted glass remains in the surface and projected-light passes.
vec3 volumeLight(vec3 p){
 float dx=6.1-p.x,wy=p.y+dx*3.3333,wz=p.z-dx*.6667;
 float bay=floor((wz-2.)/7.2),x=mod(wz-2.,7.2)-3.6;
 float lancet=smoothstep(21.9,22.6,wy)*(1.-smoothstep(29.,30.,wy))*(1.-smoothstep(1.35,1.95,abs(x)))*step(0.,bay)*step(bay,11.);
 if(bay==7.||bay==8.)lancet=0.;
 float rx=23.-p.x;vec2 rq=vec2(p.z-rx*.6667-60.,p.y+rx*3.3333-22.)/6.55;
 float rose=1.-smoothstep(.86,1.,length(rq));
 vec3 tint=mix(vec3(.17,.22,.38),vec3(.44,.31,.13),.5+.5*sin(wy*.43+wz*.21));
 return tint*lancet+vec3(.19,.18,.31)*rose;
}
