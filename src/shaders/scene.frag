#version 300 es
precision highp float;
precision highp sampler2D;
in vec3 p,n,c;in vec2 uv;flat in int m;
layout(location=0) out vec4 frag;
uniform vec3 uEye,uVest;
uniform float uTime,uSun;
uniform sampler2D uStone,uNormal,uMarble,uWood,uPainting,uStoneARM,uHeight;
#include "common.glsl"
vec2 surfaceUV(vec3 p,vec3 N){if(abs(N.y)>.7)return p.xz*.24;if(abs(N.x)>.6)return p.zy*.24;return p.xy*.24;}
// Eight-step parallax occlusion on the flat ashlar walls. The relief stays in
// centimetres; carved silhouettes come from geometry, not this approximation.
vec2 stoneParallax(vec2 q,vec3 P,vec3 N,vec3 V){
 vec3 dx=dFdx(P),dy=dFdy(P);vec2 tx=dFdx(q),ty=dFdy(q);
 vec3 T=normalize(dx*ty.y-dy*tx.y),B=normalize(dy*tx.x-dx*ty.x);
 vec2 ray=vec2(dot(V,T),dot(V,B))/max(.25,abs(dot(V,N)))*.0035;
 vec2 stepUV=ray/8.,at=q;float layer=0.;
 for(int i=0;i<8;i++){float h=1.-texture(uHeight,at).r;if(layer>=h)break;at-=stepUV;layer+=.125;}
 return at;
}
vec3 stoneGrain(vec3 P,vec3 N){
 vec3 weights=pow(abs(N),vec3(4.));weights/=max(.0001,dot(weights,vec3(1)));
 // Sample inside a dressed block, away from photographed mortar. Blending
 // three projections preserves the grain around curved capitals and shafts.
 vec2 a=fract(P.zy*.72)*vec2(.16,.075)+vec2(.12,.035);
 vec2 b=fract(P.xz*.72)*vec2(.16,.075)+vec2(.12,.035);
 vec2 d=fract(P.xy*.72)*vec2(.16,.075)+vec2(.12,.035);
 return texture(uStone,a).rgb*weights.x+texture(uStone,b).rgb*weights.y+texture(uStone,d).rgb*weights.z;
}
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
 if(m==3){if(length(uv)>.99)discard;emit=pow(glassColor(uv),vec3(2.2))*(3.+uSun*4.);}
 else if(m==7){float arch=1.-pow(abs(uv.x),1.5)*.22;if(uv.y>arch)discard;vec2 panel=vec2(uv.x,uv.y*2.-1.);float lead=smoothstep(.015,.04,abs(sin(uv.x*9.42)))*smoothstep(.018,.05,abs(sin(uv.y*22.)));emit=pow(glassColor(panel),vec3(2.2))*(3.+uSun*4.)*lead;}
 else if(m==4){emit=vec3(14.,5.,.65)*(1.+.12*sin(uTime*7.+p.z*3.));}
 else{
  vec2 q=surfaceUV(p,N);
  if(m==0||m==14){
   q=m==14?uv*.32:surfaceUV(p,N)*(1.0/.75);
   q=stoneParallax(q,p,N,V);
   vec3 photo=pow(texture(uStone,q).rgb,vec3(2.2));float grey=dot(photo,vec3(.2126,.7152,.0722));
   base=mix(photo,vec3(grey),.64)*vec3(1.10,1.07,1.02)*1.35;
   vec3 tn=texture(uNormal,q).xyz*2.-1.;tn.xy*=.65;
   N=normalize(cotangent(N,p,q)*normalize(tn));
   vec3 arm=texture(uStoneARM,q).rgb;rough=clamp(arm.g,.62,.94);base*=mix(.68,1.,arm.r);
  }
  if(m==13){
   vec3 grain=stoneGrain(p,N);float mottling=dot(grain,vec3(.333));
   float wear=noise3(p*.65),fine=noise3(p*95.);
   float patina=.64+.24*wear+.16*noise3(p*4.1);
   float foot=.72+.28*smoothstep(.1,2.8,p.y);
   base=c*.69*patina*foot*(.70+.42*mottling);
   // Mineral specks, a fine toothed-chisel grain and dirt in sheltered beds.
   float tool=sin(p.y*210.+noise3(p*7.)*6.)*.5+.5;
   base*=.94+.06*tool;
   // Derivative bump supplies submillimetre pores without faceting the mesh.
   float h=(noise3(p*23.)*.0025+fine*.0007);
   vec3 dp1=dFdx(p),dp2=dFdy(p),r1=cross(dp2,N),r2=cross(N,dp1);
   float det=dot(dp1,r1);vec3 grad=sign(det)*(dFdx(h)*r1+dFdy(h)*r2);
   N=normalize(abs(det)*N-grad);rough=.76+.12*fine;
  }
  if(m==1){vec2 cell=floor((p.xz*mat2(.707,-.707,.707,.707))*.85),f=fract((p.xz*mat2(.707,-.707,.707,.707))*.85);float check=mod(cell.x+cell.y,2.);vec3 marble=pow(texture(uMarble,p.xz*.16).rgb,vec3(2.2));base=mix(vec3(.018,.022,.026)+marble*.045,marble*.82+vec3(.11,.10,.08),check);float joint=smoothstep(.002,.009,min(min(f.x,1.-f.x),min(f.y,1.-f.y)));base*=mix(.2,1.,joint);rough=.26;
   float border=abs(abs(p.x)-1.46);if(border<.045){base=vec3(.52,.29,.065);metal=.85;rough=.24;}
   vec2 disc=vec2(p.x,p.z-61.);float r=length(disc);float a=atan(disc.y,disc.x);if(r<3.3){float star=step(r,1.15+.72*cos(a*8.));base=mix(vec3(.06,.038,.014),vec3(.54,.33,.09),star);if(abs(r-3.1)<.05||abs(r-2.7)<.025||abs(r-1.9)<.03)base=vec3(.67,.43,.12);rough=.17;}
  }
  if(m==2){base=vec3(.72,.42,.115)*(.86+.14*noise3(p*24.));metal=.94;rough=.32;}
  if(m==6){base=uVest*(.82+.18*sin(p.y*48.+p.x*16.));rough=.95;}
  if(m==8){vec3 marble=pow(texture(uMarble,q*.7).rgb,vec3(2.2));base=marble*c*1.7;rough=.27;}
  if(m==9||(m==0&&c.r>c.g*1.55&&c.r<.35)){base=pow(texture(uWood,q*.55).rgb,vec3(2.2))*.40;rough=.40;}
  if(m==10){base=pow(texture(uPainting,uv).rgb,vec3(2.2));rough=.85;}
  vec3 transmission=windowLight(p);float visibility=dot(transmission,vec3(1))>.001?shadowSoft(p+N*.018,.00032+(.0006*(1.-max(dot(N,SUN),0.)))):1.;
  vec3 irradiance=vec3(15.5,12.8,9.0)*transmission*visibility*uSun;
  float bottomAO=.60+.40*smoothstep(0.,3.,p.y);float columnAO=1.;
  float dz=mod(p.z-2.+3.6,7.2)-3.6;float d=length(vec2(abs(p.x)-6.5,dz));columnAO*=.62+.38*smoothstep(.6,1.8,d);
  vec3 ambient=mix(vec3(.085,.105,.145),vec3(.32,.31,.28),clamp(N.y*.5+.5,0.,1.));
  vec3 C=base*ambient*bottomAO*columnAO*(1.-metal*.72)+brdf(N,V,SUN,base,rough,metal,irradiance);
  // Soft skylight from the clerestory supplies a cool counterpoint to candlelight.
  C+=brdf(N,V,normalize(vec3(-.4,.6,.3)),base,rough,metal,vec3(.18,.25,.39)*uSun);
  for(int i=0;i<8;i++){vec3 delta=candlePos(i)-p;float d2=dot(delta,delta);float intensity=(i==0?65.:20.)/(1.+d2);if(intensity<.022)continue;float flicker=.94+.06*sin(uTime*5.+float(i)*2.);C+=brdf(N,V,normalize(delta),base,rough,metal,vec3(1.,.65,.32)*intensity*flicker);}
  if(m==10)C+=base*.12;
  float haze=1.-exp(-dist*.0035);C=mix(C,vec3(.018,.024,.037),haze);frag=vec4(C,clamp(dist/160.,0.,1.));return;
 }
 frag=vec4(emit,clamp(dist/160.,0.,1.));
}
