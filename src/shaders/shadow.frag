#version 300 es
precision highp float;
precision highp sampler2D;
flat in int material;flat in int caster;
void main(){if(caster==0||material==3||material==4||material==5||material==7||material==12||material==19||material==17)discard;}
