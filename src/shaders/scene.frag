#version 300 es
precision highp float;
precision highp sampler2D;
in vec3 p,n,c;in float ambientVisibility;in vec2 uv;flat in int m;
layout(location=0) out vec4 frag;
uniform vec3 uEye,uVest;
uniform samplerCube uEnvironment;
uniform int uCapture,uIllustrated;
uniform float uTime,uSun;
uniform sampler2D uDark,uRelief,uMarble,uWood,uPainting,uFresco;
#include "common.glsl"
vec2 surfaceUV(vec3 p,vec3 N){if(abs(N.y)>.7)return p.xz*.24;if(abs(N.x)>.6)return p.zy*.24;return p.xy*.24;}
mat3 cotangent(vec3 N,vec3 P,vec2 tex){vec3 a=dFdx(P),b=dFdy(P);vec2 u=dFdx(tex),v=dFdy(tex);vec3 bp=cross(b,N),ap=cross(N,a);vec3 T=bp*u.x+ap*v.x,B=bp*u.y+ap*v.y;float inv=inversesqrt(max(dot(T,T),dot(B,B)));return mat3(T*inv,B*inv,N);}
vec3 marbleTriplanar(vec3 P,vec3 N){vec3 w=pow(abs(N),vec3(5.));w/=w.x+w.y+w.z;return texture(uMarble,P.zy).rgb*w.x+texture(uMarble,P.xz).rgb*w.y+texture(uMarble,P.xy).rgb*w.z;}
vec3 surfaceBump(vec3 N,float height){
 vec3 dx=dFdx(p),dy=dFdy(p),r1=cross(dy,N),r2=cross(N,dx);float det=dot(dx,r1);
 return normalize(abs(det)*N-sign(det)*(dFdx(height)*r1+dFdy(height)*r2));
}
vec3 fresnel(float cosT,vec3 F0){return F0+(1.-F0)*pow(clamp(1.-cosT,0.,1.),5.);}
vec3 brdf(vec3 N,vec3 V,vec3 L,vec3 base,float rough,float metallic,vec3 light){
 vec3 H=normalize(V+L);float nv=max(dot(N,V),.001),nl=max(dot(N,L),.0),nh=max(dot(N,H),0.),vh=max(dot(V,H),0.);
 float a=rough*rough,a2=a*a,d=nh*nh*(a2-1.)+1.,D=a2/(PI*d*d+.00001);
 float k=(rough+1.)*(rough+1.)/8.;float G=nv/(nv*(1.-k)+k)*nl/(nl*(1.-k)+k);
 vec3 F=fresnel(vh,mix(vec3(.04),base,metallic));vec3 spec=D*G*F/(4.*nv*max(nl,.001)+.0001);
 return ((1.-F)*(1.-metallic)*base/PI+spec)*light*nl;
}
// Parallax-correct the room probe against the enclosing architecture.
vec3 roomReflection(vec3 P,vec3 R,float rough){
 vec3 safe=sign(R)*max(abs(R),vec3(.0001));
 vec3 farBox=(vec3(5.,11.5,18.)-P)/safe,nearBox=(vec3(-5.,0.,0.)-P)/safe;
 vec3 distanceToWall=max(farBox,nearBox);float distance=min(distanceToWall.x,min(distanceToWall.y,distanceToWall.z));
 vec3 corrected=P+R*max(distance,0.)-vec3(0,3.8,9);
 return textureLod(uEnvironment,corrected,rough*6.).rgb;
}
vec3 candlePos(int i){if(i==0)return vec3(0,2.4,15.0);if(i==1)return vec3(0,6.8,8.9);if(i==2)return vec3(-4.09,1.85,8.45);return vec3(4.09,1.85,13.55);}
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
  vec3 glass=mix(vec3(.75,.84,.88),vec3(.43,.52,.57),ring);
  emit=glass*(.8+uSun*1.7)*mix(.16,1.,pane);
 }
 else if(m==4){emit=vec3(14.,5.,.65)*(1.+.12*sin(uTime*7.+p.z*3.));}
 else{
  vec2 q=surfaceUV(p,N);
  if(m==0||m==14){base=c*.70;rough=.8;}
  if(m==13||m==15){base=c*(.92+.06*texture(uMarble,q*3.).r);rough=.82;}
  if(m==19){
   vec4 ornament=texture(uRelief,uv);if(ornament.a<.35)discard;
   float gilding=smoothstep(.22,.45,(ornament.r-ornament.b)/max(ornament.r,.01)),height=dot(ornament.rgb,vec3(.2126,.7152,.0722));
   vec3 palette=mix(vec3(.73,.70,.62),vec3(.68,.41,.105),gilding)*clamp(pow(height,1.2),.16,1.);
   base=mix(pow(ornament.rgb,vec3(2.2)),palette,.35);
   N=surfaceBump(N,height*.002);metal=gilding*.65;rough=mix(.8,.46,gilding);
  }
  if(m==20){base=pow(texture(uDark,q*.8).rgb,vec3(2.2))*.8;rough=.20;}
  if(m==21){vec3 stone=marbleTriplanar(p*.17,N);float vein=clamp(dot(stone,vec3(.333)),0.,1.);base=mix(vec3(.19,.052,.042),vec3(.60,.37,.29),vein*vein);base=mix(base,vec3(.75,.65,.53),smoothstep(.76,.88,vein)*.6);rough=.34;}
  if(m==1){vec2 cell=floor((p.xz*mat2(.707,-.707,.707,.707))*.85),f=fract((p.xz*mat2(.707,-.707,.707,.707))*.85);float check=mod(cell.x+cell.y,2.);vec3 marble=pow(texture(uMarble,p.xz*.16).rgb,vec3(2.2));base=mix(vec3(.018,.022,.026)+marble*.045,marble*.82+vec3(.11,.10,.08),check);float joint=smoothstep(.002,.009,min(min(f.x,1.-f.x),min(f.y,1.-f.y)));base*=mix(.2,1.,joint);rough=.26;
   float border=abs(abs(p.x)-.88);if(border<.045){base=vec3(.52,.29,.065);metal=.85;rough=.34;}
   vec2 disc=vec2(p.x,p.z-12.1);float r=length(disc);float a=atan(disc.y,disc.x);if(r<1.15){float star=step(r,.38+.30*cos(a*8.));base=mix(vec3(.06,.038,.014),vec3(.54,.33,.09),star);if(abs(r-1.08)<.05||abs(r-.94)<.025||abs(r-.72)<.03)base=vec3(.67,.43,.12);rough=.17;}
  }
  if(m==2){base=vec3(.72,.42,.115)*(.86+.14*noise3(p*24.));metal=.94;rough=.38;}
  if(m==28){base=c;rough=.96;}
  if(m==29){base=c;rough=.62;}
  if(m==24){base=vec3(.16,.018,.024)*(.82+.18*sin(p.x*28.));rough=.98;}
  if(m==6){base=uVest*(.82+.18*sin(p.y*48.+p.x*16.));rough=.95;}
  if(m==8){vec3 marble=pow(marbleTriplanar(p*.17,N),vec3(2.2));base=marble*c*1.1;rough=.32;}
  if(m==27){vec3 stone=marbleTriplanar(p*.18,N);base=c*(.82+.18*dot(stone,vec3(.333)));rough=.56;}
  if(m==9||(m==0&&c.r>c.g*1.55&&c.r<.35)){base=pow(texture(uWood,q*.55).rgb,vec3(2.2))*.40;rough=.40;}
  if(m==18){if(length((uv-.5)*2.)>1.)discard;base=pow(texture(uFresco,uv).rgb,vec3(2.2));rough=.92;}
  if(m==10){base=pow(texture(uPainting,uv).rgb,vec3(2.2));rough=.85;}
  vec3 transmission=windowLight(p);float visibility=dot(transmission,vec3(1))>.001?shadowSoft(p+N*.018,.00032+(.0006*(1.-max(dot(N,SUN),0.)))):1.;
  vec3 irradiance=vec3(10.,10.2,10.5)*transmission*visibility*uSun;
  float bottomAO=.68+.32*smoothstep(0.,1.3,p.y);
  float columnAO=.77+.23*smoothstep(.0,.36,4.85-abs(p.x));
  vec3 ambient=mix(vec3(.055,.065,.082),vec3(.29,.28,.25),clamp(N.y*.5+.5,0.,1.));
  float ao=clamp(ambientVisibility,0.,1.);
  vec3 C=base*ambient*bottomAO*columnAO*ao*(1.-metal*.72)+brdf(N,V,SUN,base,rough,metal,irradiance);
  if(uCapture==0){
    vec3 F=fresnel(max(dot(N,V),0.),mix(vec3(.045),base,metal));
    vec3 reflection=roomReflection(p,reflect(-V,N),rough);
    C+=reflection*F*mix(ao,1.,.35)*(1.-rough*.35);
    C+=base*roomReflection(p,N,.95)*.32*ao*(1.-metal);
  }
  // Soft skylight from the clerestory supplies a cool counterpoint to candlelight.
  C+=brdf(N,V,normalize(vec3(.4,.75,-.4)),base,rough,metal,vec3(.7,.8,1.0)*uSun*ao);
  for(int i=0;i<4;i++){vec3 delta=candlePos(i)-p;float d2=dot(delta,delta);float intensity=(i==0?13.:i==1?10.:5.)/(1.+d2);if(intensity<.022)continue;float flicker=.94+.06*sin(uTime*5.+float(i)*2.);C+=brdf(N,V,normalize(delta),base,rough,metal,vec3(1.,.62,.27)*intensity*flicker);}
  if(m==10)C+=base*.12;
  if(m==18)C+=base*.12;
  if(uIllustrated==1&&uCapture==0){
    float lighting=dot(C,vec3(.2126,.7152,.0722));
    float band=floor(sqrt(max(lighting,0.))*5.+.5)/5.;
    C*=band*band/max(lighting,.012);
    float edge=smoothstep(.12,.23,abs(dot(N,V)));
    C=mix(vec3(.012,.008,.006),C,edge);
    float hatch=1.-smoothstep(.07,.14,abs(fract((p.x+p.z)*18.+p.y*23.)-.5));
    C*=1.-hatch*.18*(1.-smoothstep(.05,.22,lighting));
  }
  float haze=1.-exp(-dist*.0035);C=mix(C,vec3(.035,.04,.05),haze);frag=vec4(C,clamp(dist/160.,0.,1.));return;
 }
 frag=vec4(emit,clamp(dist/160.,0.,1.));
}
