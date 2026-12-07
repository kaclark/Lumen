#version 300 es
precision highp float;
precision highp sampler2D;
in vec3 p,n,c;in vec2 uv;flat in int m;
layout(location=0) out vec4 frag;
uniform vec3 uEye,uVest;
uniform float uTime,uSun;
uniform sampler2D uStone,uNormal,uMarble,uWood,uPainting;
#include "common.glsl"
vec2 surfaceUV(vec3 p,vec3 N){if(abs(N.y)>.7)return p.xz*.24;if(abs(N.x)>.6)return p.zy*.24;return p.xy*.24;}
mat3 cotangent(vec3 N,vec3 P,vec2 tex){vec3 a=dFdx(P),b=dFdy(P);vec2 u=dFdx(tex),v=dFdy(tex);vec3 bp=cross(b,N),ap=cross(N,a);vec3 T=bp*u.x+ap*v.x,B=bp*u.y+ap*v.y;float inv=inversesqrt(max(dot(T,T),dot(B,B)));return mat3(T*inv,B*inv,N);}
vec3 fresnel(float cosT,vec3 F0){return F0+(1.-F0)*pow(clamp(1.-cosT,0.,1.),5.);}
vec3 brdf(vec3 N,vec3 V,vec3 L,vec3 base,float rough,float metallic,vec3 light){
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.001),nl=max(dot(N,L),.0),nh=max(dot(N,H),0.),vh=max(dot(V,H),0.);
 float a=rough*rough,a2=a*a,d=nh*nh*(a2-1.)+1.,D=a2/(PI*d*d+.00001);
 float k=(rough+1.)*(rough+1.)/8.;float G=nv/(nv*(1.-k)+k)*nl/(nl*(1.-k)+k);
 vec3 F=fresnel(vh,mix(vec3(.04),base,metallic));vec3 spec=D*G*F/(4.*nv*max(nl,.001)+.0001);
 return ((1.-F)*(1.-metallic)*base/PI+spec)*light*nl;
}
vec3 candlePos(int i){if(i==0)return vec3(0,4,84);if(i==1)return vec3(0,9,30);if(i==2)return vec3(0,9,50);if(i==3)return vec3(0,9,70);if(i==4)return vec3(-8,6,30);if(i==5)return vec3(8,6,30);if(i==6)return vec3(-8,6,62);return vec3(8,6,62);}
void main(){
 float dist=length(p-uEye);vec3 N=normalize(n);if(!gl_FrontFacing)N=-N;vec3 V=normalize(uEye-p);vec3 base=c;float rough=.72,metal=0.;vec3 emit=vec3(0.);
 if(m==5){float edge=pow(max(0.,sin(uv.x*PI)),2.);frag=vec4(vec3(.45,.35,.19)*uSun,edge*.012);return;}
 if(m==12){float d=length(uv-.5);if(d>.5)discard;frag=vec4(vec3(.9,.65,.25)*(1.-d*2.),.14);return;}
 if(m==3){if(length(uv)>.99)discard;emit=pow(glassColor(uv),vec3(2.2))*(4.+uSun*7.);}
 else if(m==7){float arch=1.-pow(abs(uv.x),1.5)*.22;if(uv.y>arch)discard;vec2 panel=vec2(uv.x,uv.y*2.-1.);float lead=smoothstep(.015,.04,abs(sin(uv.x*9.42)))*smoothstep(.018,.05,abs(sin(uv.y*22.)));emit=pow(glassColor(panel),vec3(2.2))*(4.+uSun*7.)*lead;}
 else if(m==4){emit=vec3(14.,5.,.65)*(1.+.12*sin(uTime*7.+p.z*3.));}
 else{
  vec2 q=surfaceUV(p,N);
  if(m==0){vec3 photo=pow(texture(uStone,q).rgb,vec3(2.2));base=photo*mix(vec3(1.05,.96,.79),c*1.7,.3);vec3 tn=texture(uNormal,q).xyz*2.-1.;tn.xy*=.18;N=normalize(cotangent(N,p,q)*normalize(tn));rough=.86;}
  if(m==1){vec2 cell=floor((p.xz*mat2(.707,-.707,.707,.707))*.85),f=fract((p.xz*mat2(.707,-.707,.707,.707))*.85);float check=mod(cell.x+cell.y,2.);vec3 marble=pow(texture(uMarble,p.xz*.16).rgb,vec3(2.2));base=mix(vec3(.018,.022,.026)+marble*.045,marble*.82+vec3(.11,.10,.08),check);float joint=smoothstep(.002,.009,min(min(f.x,1.-f.x),min(f.y,1.-f.y)));base*=mix(.2,1.,joint);rough=.18;
   float border=abs(abs(p.x)-1.46);if(border<.045){base=vec3(.52,.29,.065);metal=.85;rough=.24;}
   vec2 disc=vec2(p.x,p.z-61.);float r=length(disc);float a=atan(disc.y,disc.x);if(r<3.3){float star=step(r,1.15+.72*cos(a*8.));base=mix(vec3(.06,.038,.014),vec3(.54,.33,.09),star);if(abs(r-3.1)<.05||abs(r-2.7)<.025||abs(r-1.9)<.03)base=vec3(.67,.43,.12);rough=.17;}
  }
  if(m==2){base=vec3(.72,.42,.115)*(.86+.14*noise3(p*24.));metal=.96;rough=.27;}
  if(m==6){base=uVest*(.82+.18*sin(p.y*48.+p.x*16.));rough=.95;}
  if(m==8){vec3 marble=pow(texture(uMarble,q*.7).rgb,vec3(2.2));base=marble*c*1.7;rough=.27;}
  if(m==9||(m==0&&c.r>c.g*1.55&&c.r<.35)){base=pow(texture(uWood,q*.55).rgb,vec3(2.2))*.40;rough=.40;}
  if(m==10){base=pow(texture(uPainting,uv).rgb,vec3(2.2));rough=.85;}
  vec3 transmission=windowLight(p);float visibility=dot(transmission,vec3(1))>.001?shadowSoft(p+N*.018,.00032+(.0006*(1.-max(dot(N,SUN),0.)))):1.;
  vec3 irradiance=vec3(15.5,12.8,9.0)*transmission*visibility*uSun;
  float bottomAO=.60+.40*smoothstep(0.,3.,p.y);float columnAO=1.;
  float dz=mod(p.z-2.+3.6,7.2)-3.6;float d=length(vec2(abs(p.x)-6.5,dz));columnAO*=.62+.38*smoothstep(.6,1.8,d);
  vec3 ambient=mix(vec3(.075,.095,.14),vec3(.31,.25,.17),clamp(N.y*.5+.5,0.,1.));
  vec3 C=base*ambient*bottomAO*columnAO*(1.-metal*.72)+brdf(N,V,SUN,base,rough,metal,irradiance);
  // Soft skylight from the clerestory supplies a cool counterpoint to candlelight.
  C+=brdf(N,V,normalize(vec3(-.4,.6,.3)),base,rough,metal,vec3(.18,.25,.39)*uSun);
  for(int i=0;i<8;i++){vec3 delta=candlePos(i)-p;float d2=dot(delta,delta);float intensity=(i==0?90.:30.)/(1.+d2);if(intensity<.022)continue;float flicker=.94+.06*sin(uTime*5.+float(i)*2.);C+=brdf(N,V,normalize(delta),base,rough,metal,vec3(1.,.47,.12)*intensity*flicker);}
  if(m==10)C+=base*.12;
  float haze=1.-exp(-dist*.0035);C=mix(C,vec3(.018,.024,.037),haze);frag=vec4(C,clamp(dist/160.,0.,1.));return;
 }
 frag=vec4(emit,clamp(dist/160.,0.,1.));
}
