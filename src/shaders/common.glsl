// Shared by the physical material and volumetric-light passes.
const float PI=3.14159265359;
const vec3 SUN=normalize(vec3(.61,.73,-.30));
uniform sampler2D uShadow;
uniform mat4 uLightVP;
float hash31(vec3 p){p=fract(p*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
float noise3(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hash31(i),hash31(i+vec3(1,0,0)),f.x),mix(hash31(i+vec3(0,1,0)),hash31(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash31(i+vec3(0,0,1)),hash31(i+vec3(1,0,1)),f.x),mix(hash31(i+vec3(0,1,1)),hash31(i+vec3(1,1,1)),f.x),f.y),f.z);}
float shadowRaw(vec3 p,float bias){vec4 q=uLightVP*vec4(p,1);vec3 uv=q.xyz/q.w*.5+.5;if(any(lessThan(uv,vec3(0)))||any(greaterThan(uv,vec3(1))))return 1.;return step(uv.z-bias,texture(uShadow,uv.xy).r);}
float shadowSoft(vec3 p,float bias){vec4 q=uLightVP*vec4(p,1);vec3 uv=q.xyz/q.w*.5+.5;if(any(lessThan(uv,vec3(0)))||any(greaterThan(uv,vec3(1))))return 1.;float s=0.;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)s+=step(uv.z-bias,texture(uShadow,uv.xy+vec2(x,y)/1024.).r);return s/9.;}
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
// The chapel has three round-headed windows along each side. Project the
// afternoon sun through the east wall; geometry and transmission share metres.
vec3 windowLight(vec3 p){
 float dx=4.81-p.x,wy=p.y+dx*(.73/.61),wz=p.z-dx*(.30/.61);
 float nearest=clamp(floor((wz-3.35)/5.1+.5),0.,2.);
 float x=wz-(3.35+nearest*5.1),head=5.57+sqrt(max(0.,.68*.68-x*x));
 float inside=step(abs(x),.66)*step(3.58,wy)*step(wy,head)*step(p.x,4.8);
 float lead=mix(.75,1.,smoothstep(.01,.04,abs(sin(wy*7.3))));
 return vec3(.60,.47,.28)*inside*lead;
}
vec3 volumeLight(vec3 p){
 float dx=4.81-p.x,wy=p.y+dx*(.73/.61),wz=p.z-dx*(.30/.61);
 float nearest=clamp(floor((wz-3.35)/5.1+.5),0.,2.);
 float x=abs(wz-(3.35+nearest*5.1));
 float beam=smoothstep(3.5,3.7,wy)*(1.-smoothstep(5.9,6.22,wy))*(1.-smoothstep(.50,.72,x))*step(p.x,4.8);
 return vec3(.32,.24,.12)*beam;
}
