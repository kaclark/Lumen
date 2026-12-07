#version 300 es
precision highp float;
precision highp sampler2D;
in vec3 p,n,c;in vec2 uv;flat in int m;
layout(location=0) out vec4 frag;
uniform vec3 uEye,uVest;
uniform float uTime,uSun;
uniform sampler2D uStone,uNormal,uMarble,uWood,uPainting,uFresco;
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
vec3 candlePos(int i){if(i==0)return vec3(0,2.4,15.0);if(i==1)return vec3(0,5.1,8.9);if(i==2)return vec3(-4.25,2.65,8.45);return vec3(4.25,2.65,13.55);}
void main(){
 float dist=length(p-uEye);vec3 N=normalize(n);if(!gl_FrontFacing)N=-N;vec3 V=normalize(uEye-p);vec3 base=c;float rough=.72,metal=0.;vec3 emit=vec3(0.);
 if(m==5){float edge=pow(max(0.,sin(uv.x*PI)),2.);frag=vec4(vec3(.45,.35,.19)*uSun,edge*.012);return;}
 if(m==12){float d=length(uv-.5);if(d>.5)discard;frag=vec4(vec3(.9,.65,.25)*(1.-d*2.),.14);return;}
 if(m==3){if(length(uv)>.99)discard;emit=pow(glassColor(uv),vec3(2.2))*(3.+uSun*4.);}
 else if(m==7){float arch=1.-pow(abs(uv.x),1.5)*.22;if(uv.y>arch)discard;vec2 panel=vec2(uv.x,uv.y*2.-1.);float lead=smoothstep(.015,.04,abs(sin(uv.x*9.42)))*smoothstep(.018,.05,abs(sin(uv.y*22.)));emit=pow(glassColor(panel),vec3(2.2))*(3.+uSun*4.)*lead;}
 else if(m==17){
  float head=1.-.252*(1.-sqrt(max(0.,1.-uv.x*uv.x)));if(uv.y>head)discard;
  float pane=smoothstep(.015,.035,abs(sin(uv.x*PI*2.)))*smoothstep(.012,.03,abs(sin(uv.y*PI*6.)));
  vec2 med=vec2(uv.x, (uv.y-.48)*3.7);float ring=1.-smoothstep(.025,.055,abs(length(med)-.46));
  vec3 glass=mix(vec3(.65,.47,.23),vec3(.30,.17,.055),ring);
  emit=glass*(.8+uSun*1.7)*mix(.16,1.,pane);
 }
 else if(m==4){emit=vec3(14.,5.,.65)*(1.+.12*sin(uTime*7.+p.z*3.));}
 else{
  vec2 q=surfaceUV(p,N);
  if(m==0||m==14){
   vec3 photo=pow(texture(uStone,q*1.3).rgb,vec3(2.2));base=mix(photo,c*.62,.5);
   vec3 tn=texture(uNormal,q*1.3).xyz*2.-1.;tn.xy*=.25;
   N=normalize(cotangent(N,p,q*1.3)*normalize(tn));rough=.82;
  }
  if(m==13||m==15){
   float grain=texture(uStone,q*3.).r;
   base=c*(.66+.10*grain);rough=.86;
  }
  if(m==1){vec2 cell=floor((p.xz*mat2(.707,-.707,.707,.707))*.85),f=fract((p.xz*mat2(.707,-.707,.707,.707))*.85);float check=mod(cell.x+cell.y,2.);vec3 marble=pow(texture(uMarble,p.xz*.16).rgb,vec3(2.2));base=mix(vec3(.018,.022,.026)+marble*.045,marble*.82+vec3(.11,.10,.08),check);float joint=smoothstep(.002,.009,min(min(f.x,1.-f.x),min(f.y,1.-f.y)));base*=mix(.2,1.,joint);rough=.26;
   float border=abs(abs(p.x)-.88);if(border<.045){base=vec3(.52,.29,.065);metal=.85;rough=.24;}
   vec2 disc=vec2(p.x,p.z-12.1);float r=length(disc);float a=atan(disc.y,disc.x);if(r<1.15){float star=step(r,.38+.30*cos(a*8.));base=mix(vec3(.06,.038,.014),vec3(.54,.33,.09),star);if(abs(r-1.08)<.05||abs(r-.94)<.025||abs(r-.72)<.03)base=vec3(.67,.43,.12);rough=.17;}
  }
  if(m==2){base=vec3(.72,.42,.115)*(.86+.14*noise3(p*24.));metal=.94;rough=.32;}
  if(m==6){base=uVest*(.82+.18*sin(p.y*48.+p.x*16.));rough=.95;}
  if(m==8){vec3 marble=pow(texture(uMarble,q*.7).rgb,vec3(2.2));base=marble*c*1.7;rough=.27;}
  if(m==9||(m==0&&c.r>c.g*1.55&&c.r<.35)){base=pow(texture(uWood,q*.55).rgb,vec3(2.2))*.40;rough=.40;}
  if(m==18){if(length((uv-.5)*2.)>1.)discard;base=pow(texture(uFresco,uv).rgb,vec3(2.2));rough=.92;}
  if(m==10){base=pow(texture(uPainting,uv).rgb,vec3(2.2));rough=.85;}
  vec3 transmission=windowLight(p);float visibility=dot(transmission,vec3(1))>.001?shadowSoft(p+N*.018,.00032+(.0006*(1.-max(dot(N,SUN),0.)))):1.;
  vec3 irradiance=vec3(9.5,8.0,6.0)*transmission*visibility*uSun;
  float bottomAO=.68+.32*smoothstep(0.,1.3,p.y);
  float columnAO=.77+.23*smoothstep(.0,.36,4.85-abs(p.x));
  vec3 ambient=mix(vec3(.12,.105,.085),vec3(.35,.30,.22),clamp(N.y*.5+.5,0.,1.));
  vec3 C=base*ambient*bottomAO*columnAO*(1.-metal*.72)+brdf(N,V,SUN,base,rough,metal,irradiance);
  // Soft skylight from the clerestory supplies a cool counterpoint to candlelight.
  C+=brdf(N,V,normalize(vec3(-.4,.6,.3)),base,rough,metal,vec3(.12,.15,.19)*uSun);
  for(int i=0;i<4;i++){vec3 delta=candlePos(i)-p;float d2=dot(delta,delta);float intensity=(i==0?22.:i==1?16.:8.)/(1.+d2);if(intensity<.022)continue;float flicker=.94+.06*sin(uTime*5.+float(i)*2.);C+=brdf(N,V,normalize(delta),base,rough,metal,vec3(1.,.62,.27)*intensity*flicker);}
  if(m==10)C+=base*.12;
  if(m==18)C+=base*.30;
  float haze=1.-exp(-dist*.0035);C=mix(C,vec3(.018,.024,.037),haze);frag=vec4(C,clamp(dist/160.,0.,1.));return;
 }
 frag=vec4(emit,clamp(dist/160.,0.,1.));
}
