/* The picture: one shader per look, then X3 Wrapper's trails and glow, then the old television. GLES 2. */
#define HEAD "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n" \
"varying vec2 v; uniform float t,asp,h,lit,space,bass; uniform vec2 dim,px;\n" \
"uniform vec2 tone; uniform vec4 form;uniform vec3 air,c0,c1,c2;uniform float own;\n" \
"vec3 pal(float x){vec3 c=.5+.5*cos(6.283*(x+vec3(0.,.33,.67)));float w=.5+.5*cos(6.283*x);c=mix(c,mix(vec3(dot(c,vec3(.33))),c,.5)*.9+vec3(.09,.06,.05),tone.y);c=mix(c,floor(c*2.+.5)*.5,form.x);c=mix(c,mix(mix(c0,c1,smoothstep(0.,.5,w)),c2,smoothstep(.5,1.,w)),own);return mix(c,mix(vec3(.05,.36,.82),vec3(.93,.98,1.),w*w),tone.x);}\n" \
"float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5);}\n"
static const char *VS = "attribute vec2 p; varying vec2 v; void main(){ v=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0); }";
/* ln: the moving highlights, one row or column thick: which way, which one, how bright (1 = a quarter of full), colour */
/* cells: one dot per square. r = how alive, g = colour, b = just hit, a = a number of its own (which creature it is) */
#define GRID HEAD "uniform sampler2D cells; uniform float cell; uniform vec3 cursor; uniform vec4 ln[6];\n" \
"void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g)-.5;vec3 c=vec3(0.);\n" \
" if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim);vec3 q=pal(k.g+h);float e=k.r,hit=k.b;\n"
#define GRID_END " if(cursor.z>0.&&abs(id.x-cursor.x)<.5&&abs(id.y-cursor.y)<.5)c+=vec3(.8)*cursor.z*step(.43,max(abs(f.x),abs(f.y)))*step(.2,min(abs(f.x),abs(f.y)));}\n if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec3 s=vec3(0.);for(int i=0;i<6;i++){vec4 l=ln[i];if(l.z>.01){float x=(l.x<.5?g.x:g.y)-l.y;if(x>=0.&&x<1.)s=max(s,l.z*mix(pal(l.w+h),vec3(1.),.35+.65*tone.x));}}c+=.25*s;}\n gl_FragColor=vec4(c*lit,1.);}"
#include "looks.h"
#define MORE HEAD "uniform sampler2D cells;" TOP "\n"
#define LOOKS 7
static const char *const look_name[LOOKS] = { "TILES", "SPRITES", "RIPPLES", "PLASMA", "STARFIELD", "MOSAIC", "KALEIDOSCOPE" };
static const char *const FS_LOOK[LOOKS] = {
/* TILES */ GRID
"float R=.27+.05*e;vec2 b=abs(f)-R;float d=length(max(b,0.))+min(max(b.x,b.y),0.)-.06;float m=smoothstep(.02,-.02,d);\n"
"c=m*(q*(.045+e*(.75+.35*(f.y+.5)))+vec3(hit*.55)*smoothstep(.4,.0,length(f)))+q*smoothstep(.03,.0,abs(d))*(.05+.35*e);\n"
/* the NEW AGE mood: cut crystal, four facets and a gleam that passes now and then */
"if(form.y>.01){float fa=f.y>abs(f.x)?.42:f.x>abs(f.y)?.10:-f.x>abs(f.y)?.22:0.,gl=fract(t*.09+hash(id)*3.);c+=form.y*m*(vec3(fa*e)+vec3(1.,.97,.9)*(.25+.75*e)*smoothstep(.09,.0,abs(f.x+f.y*.6+1.-gl*9.)));}\n"
/* the 8-BIT mood: a block of 8 x 8 dots with a light and a dark edge, which glows in steps */
"if(form.x>.01){vec2 z=floor((f+.5)*10.);float E=floor(e*4.+.5)*.25,B=step(1.,min(z.x,z.y))*step(max(z.x,z.y),8.),hi=max(step(z.x,1.),step(8.,z.y)),lo=max(step(8.,z.x),step(z.y,1.));vec3 w=q*(.05+E*(.62+.38*hi-.34*lo*(1.-hi)))+vec3(.55*E+.2*hit)*step(abs(z.x-3.),.5)*step(abs(z.y-6.),.5)+vec3(.45*floor(hit*3.+.5)/3.);c=mix(c,B*w,form.x);}\n"
/* NIGHT DRIVE: a neon tube. DEEP SEA: a jellyfish */
"if(form.z>.01)c=mix(c,q*(smoothstep(.055,.0,abs(d))*(.10+1.15*e)+smoothstep(.16,.0,abs(d))*.30*e+m*.10*e)+vec3(hit*.6)*smoothstep(.05,.0,abs(d)),form.z);if(form.w>.01){float ph=t*1.1+hash(id)*6.28;vec2 p=f;p*=.78;p.y-=.04*sin(ph)*e+.05;float R=.25+.03*sin(ph+1.)*e,D=length(vec2(p.x,p.y*1.15))-R,dm=smoothstep(.05,-.05,D)*smoothstep(-.05,.01,p.y+.02*cos(p.x*48.)),rim=smoothstep(.06,.0,abs(D))*smoothstep(-.02,.02,p.y);float x=p.x+.025*sin(p.y*20.+ph*2.),tn=smoothstep(.34,.05,abs(fract(x*11.)-.5))*smoothstep(R,R*.6,abs(p.x))*smoothstep(-.42,-.04,p.y)*step(p.y,.0);c=mix(c,q*((.06+1.25*e)*(dm*.72+rim*.70+tn*.62)+.35*e*e*smoothstep(.5,.1,length(p)))+vec3(hit*.5)*dm,form.w);}\n" GRID_END,
/* SPRITES: half of an 8 x 8 creature is made up from its number, and mirrored */ GRID
"vec2 z=(f+.5)*10.,s=floor(z)-1.;c=q*.03*step(max(abs(f.x),abs(f.y)),.47);\n"
"if(s.x>=0.&&s.x<8.&&s.y>=0.&&s.y<8.){float mx=s.x<4.?s.x:7.-s.x,S=floor(k.a*255.+.5),bob=mod(floor(t*1.2+S),2.);\n"
" float on=step(.47+.055*(3.-mx)-.02*(s.y>1.&&s.y<6.?3.:0.),hash(vec2(mx+S*3.,s.y+S*7.)+(s.y<1.5?bob*13.:0.)));if(mx==2.&&s.y==4.)on=0.;if(mx==3.&&s.y>2.&&s.y<6.)on=1.;\n"
" vec2 w=fract(z)-.5;on*=smoothstep(.52,.42,max(abs(w.x),abs(w.y)));c+=on*(pal(k.g+h+s.y*.025)*(.05+.95*e)+hit*.6);}\n" GRID_END, MORE RIPPLES, MORE PLASMA, MORE STARFIELD, MORE MOSAIC, MORE KALEIDOSCOPE };
static const char *FS_TRAIL = HEAD "uniform sampler2D cur,prev; uniform mat3 hue; uniform float keep,beat;\n"
"void main(){vec2 p=v-.5;float a=.004*sin(t*.13);p=vec2(p.x-p.y*a,p.y+p.x*a)*(.9915-.004*bass-.014*beat);vec3 o=hue*texture2D(prev,p+.5).rgb*keep-.005,c=texture2D(cur,v).rgb;float m=max(c.r,max(c.g,c.b));gl_FragColor=vec4(clamp(max(o,c*smoothstep(.15,.6,m)),0.,1.),1.);}";
/* the sky behind the PACIFIC mood, and the sunrise behind NEW AGE: made small and stretched, which suits clouds */
static const char *FS_SKY = HEAD "uniform vec3 s0,s1,s2;\n"
"void main(){vec2 p=vec2(v.x*asp,v.y);vec3 c=mix(vec3(.70,.88,.96),vec3(.13,.47,.83),smoothstep(0.,1.,v.y));float n=0.,a=.5;vec2 q=p*vec2(1.7,3.4)+vec2(t*.022,0.);\n"
" for(int i=0;i<4;i++){vec2 b=floor(q),f=fract(q);f=f*f*(3.-2.*f);n+=a*mix(mix(hash(b),hash(b+vec2(1.,0.)),f.x),mix(hash(b+vec2(0.,1.)),hash(b+vec2(1.,1.)),f.x),f.y);q=q*2.03+vec2(t*.013,7.);a*=.5;}\n"
" vec3 e=mix(s0,s1,smoothstep(.0,.42,v.y));e=mix(e,s2,smoothstep(.32,1.,v.y));e+=air.y*vec3(.34,.24,.12)*exp(-7.*dot((v-vec2(.5,.06))*vec2(asp,1.6),(v-vec2(.5,.06))*vec2(asp,1.6)));e=mix(e,mix(vec3(1.,.80,.66),vec3(.62,.40,.62),v.y),.5*smoothstep(.46,.80,n));c=mix(c,vec3(1.),.88*smoothstep(.42,.78,n));gl_FragColor=vec4(mix(c,e,air.x/max(air.x+tone.x,.001)),1.);}\n";
static const char *FS_BRIGHT = HEAD "uniform sampler2D cur;\nvec3 C(vec2 p){return texture2D(cur,p).rgb;}\n"
"void main(){vec3 c=(C(v+px*vec2(-1.,-1.))+C(v+px*vec2(1.,-1.))+C(v+px*vec2(-1.,1.))+C(v+px))*.25;float m=max(c.r,max(c.g,c.b));gl_FragColor=vec4(c*smoothstep(.12,.6,m),1.);}";
static const char *FS_BLUR = HEAD "uniform sampler2D cur;\n"
"void main(){vec3 c=texture2D(cur,v).rgb*.227+(texture2D(cur,v+px*1.385).rgb+texture2D(cur,v-px*1.385).rgb)*.316+(texture2D(cur,v+px*3.231).rgb+texture2D(cur,v-px*3.231).rgb)*.0703;gl_FragColor=vec4(c,1.);}";
/* fx: bloom, trails, rainbow, scanlines. px: how big a dot of the old screen is, and how many scanlines there are. tube, noise: the rest of the old television. TRAILS, RAINBOW, TUBE and NOISE are only compiled in when used. */
static const char *FS_MIX = HEAD "uniform sampler2D cur,trail,glow,sky; uniform vec4 fx; uniform float tube,noise; \n"
"vec3 S(vec2 u){vec3 c=texture2D(cur,u).rgb;\n#ifdef TRAILS\n float m=max(c.r,max(c.g,c.b));c=max(c,texture2D(trail,u).rgb*fx.y*(1.-.5*m));\n#endif\n return c;}\n"
"void main(){vec2 d=v-.5,u=.5+d;float r=dot(d,d);\n"
"#ifdef TUBE\n u=.5+d*(1.+r*.22*tube)*(1.+.02*tube);\n#endif\n"
"#ifdef NOISE\n float tk=mod(floor(t*14.),61.);float ln=floor(v.y*120.);u.x+=(hash(vec2(ln,tk))-.5)*.0035*noise;float tb=hash(vec2(floor(t*.7),3.))*1.4;u.x+=air.z*noise*(.006*sin(v.y*7.+t*1.9)+.0025*sin(v.y*31.-t*5.3)+.016*smoothstep(.10,.0,abs(fract(v.y-t*.06)-.5))*sin(v.y*160.+t*40.));u.y+=air.z*noise*.005*sin(t*2.3);u.x+=smoothstep(.03,.0,abs(v.y-tb))*.02*(hash(vec2(ln,tk+1.))-.3)*noise;\n#endif\n"
" vec3 c=S(u),g=texture2D(glow,u).rgb*fx.x*(1.05+.5*bass+.4*max(space,0.));\n"
"#ifdef RAINBOW\n vec2 k=(u-.5)*fx.z*.022;vec3 a=S(u+k),b=S(u-k);c=max(vec3(a.r,c.g,b.b),vec3(a.r*.35,0.,b.b*.35));g*=.75+.5*pal(length(u-.5)*1.4-t*.05);\n#endif\n"
" c+=g*(1.-min(c,1.)*.6);\n"
"#ifdef SKY\n"
" vec3 ky=texture2D(sky,u).rgb*1.12*(.25+.75*min(lit,1.));float mm=max(c.r,max(c.g,c.b)),mk=smoothstep(.05,.62,mm);c=mix(c,mix(ky,min(c/max(mm,.02)*(.80+.25*mm),1.),mk),max(tone.x,air.x));\n"
"#endif\n"
" float l=.5+.5*cos(6.2832*v.y*px.y);c*=(1.-fx.w*.55*(1.-l))*(1.+.22*fx.w);\n"
"#ifdef TUBE\n float x=mod(floor(gl_FragCoord.x/px.x),3.);c*=mix(vec3(1.),vec3(x<1.?1.25:.85,x>=1.&&x<2.?1.25:.85,x>=2.?1.25:.85),.55*tube);vec2 e=smoothstep(vec2(0.),vec2(.012),u)*smoothstep(vec2(0.),vec2(.012),1.-u);c*=e.x*e.y*(1.-r*.9);\n#endif\n"
" c*=step(max(abs(u.x-.5),abs(u.y-.5)),.5);\n"
"#ifdef NOISE\n vec2 z=floor(gl_FragCoord.xy*.5/px.x);float y=dot(c,vec3(.33));c+=(hash(z+vec2(tk*1.7,tk*3.1))-.42)*(.07+.22*y)*noise;c=mix(c,floor(c*7.+hash(z*1.3+7.))/7.,.5*noise);c*=1.-.10*noise*smoothstep(.25,.0,abs(fract(v.y+t*.06)-.5));\n#endif\n"
" gl_FragColor=vec4(c,1.);}";
static const char *FS_COPY = HEAD "uniform sampler2D cur; void main(){gl_FragColor=texture2D(cur,v);}";
static const char *VS_TXT = "attribute vec4 p; varying vec2 v; void main(){ v=p.zw; gl_Position=vec4(p.x*2.0-1.0,1.0-p.y*2.0,0.0,1.0); }";
static const char *FS_TXT = "precision mediump float; varying vec2 v; uniform sampler2D cur; uniform vec4 col; void main(){ float a=v.x<0.0?1.0:smoothstep(.25,.75,texture2D(cur,v).r); gl_FragColor=vec4(col.rgb,col.a*a); }";
