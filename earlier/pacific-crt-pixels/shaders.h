/* The picture: one shader per look, then X3 Wrapper's trails and glow, then the old television. GLES 2. */
#define HEAD "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n" \
"varying vec2 v; uniform float t,asp,h,lit,space,bass; uniform vec2 dim,px;\n" \
"uniform vec2 tone;\n" \
"vec3 pal(float x){vec3 c=.5+.5*cos(6.283*(x+vec3(0.,.33,.67)));float w=.5+.5*cos(6.283*x);c=mix(c,mix(vec3(dot(c,vec3(.33))),c,.5)*.9+vec3(.09,.06,.05),tone.y);return mix(c,mix(vec3(.05,.36,.82),vec3(.93,.98,1.),w*w),tone.x);}\n" \
"float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5);}\n"
static const char *VS = "attribute vec2 p; varying vec2 v; void main(){ v=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0); }";
/* ln: the moving highlights, one row or column thick: which way, which one, how bright (1 = a quarter of full), colour */
/* cells: one dot per square. r = how alive, g = colour, b = just hit, a = a number of its own (which creature it is) */
#define GRID HEAD "uniform sampler2D cells; uniform float cell; uniform vec3 cursor; uniform vec4 ln[6];\n" \
"void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g)-.5;vec3 c=vec3(0.);\n" \
" if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim);vec3 q=pal(k.g+h);float e=k.r,hit=k.b;\n"
#define GRID_END " if(cursor.z>0.&&abs(id.x-cursor.x)<.5&&abs(id.y-cursor.y)<.5)c+=vec3(.8)*cursor.z*step(.43,max(abs(f.x),abs(f.y)))*step(.2,min(abs(f.x),abs(f.y)));}\n if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec3 s=vec3(0.);for(int i=0;i<6;i++){vec4 l=ln[i];if(l.z>.01){float x=(l.x<.5?g.x:g.y)-l.y;if(x>=0.&&x<1.)s=max(s,l.z*mix(pal(l.w+h),vec3(1.),.35+.65*tone.x));}}c+=.25*s;}\n gl_FragColor=vec4(c*lit,1.);}"
static const char *const FS_LOOK[] = {
/* TILES */ GRID
"float R=.27+.05*e-.09*tone.x;vec2 b=abs(f)-R;float d=length(max(b,0.))+min(max(b.x,b.y),0.)-.06-.09*tone.x;float m=smoothstep(.02,-.02,d);\n"
"c=m*(q*(.045+e*(.75+.35*(f.y+.5)))+vec3(hit*.55)*smoothstep(.4,.0,length(f)))+q*smoothstep(.03,.0,abs(d))*(.05+.35*e);\n" GRID_END,
/* SPRITES: half of an 8 x 8 creature is made up from its number, and mirrored */ GRID
"vec2 z=(f+.5)*10.,s=floor(z)-1.;c=q*.03*step(max(abs(f.x),abs(f.y)),.47);\n"
"if(s.x>=0.&&s.x<8.&&s.y>=0.&&s.y<8.){float mx=s.x<4.?s.x:7.-s.x,S=floor(k.a*255.+.5),bob=mod(floor(t*1.2+S),2.);\n"
" float on=step(.47+.055*(3.-mx)-.02*(s.y>1.&&s.y<6.?3.:0.),hash(vec2(mx+S*3.,s.y+S*7.)+(s.y<1.5?bob*13.:0.)));if(mx==2.&&s.y==4.)on=0.;if(mx==3.&&s.y>2.&&s.y<6.)on=1.;\n"
" vec2 w=fract(z)-.5;on*=smoothstep(.52,.42,max(abs(w.x),abs(w.y)));c+=on*(pal(k.g+h+s.y*.025)*(.05+.95*e)+hit*.6);}\n" GRID_END };
static const char *FS_TRAIL = HEAD "uniform sampler2D cur,prev; uniform mat3 hue; uniform float keep,beat;\n"
"void main(){vec2 p=v-.5;float a=.004*sin(t*.13);p=vec2(p.x-p.y*a,p.y+p.x*a)*(.9915-.004*bass-.014*beat);vec3 o=hue*texture2D(prev,p+.5).rgb*keep-.005,c=texture2D(cur,v).rgb;float m=max(c.r,max(c.g,c.b));gl_FragColor=vec4(clamp(max(o,c*smoothstep(.15,.6,m)),0.,1.),1.);}";
/* the sky behind the PACIFIC mood: made small and stretched, which suits clouds */
static const char *FS_SKY = HEAD
"void main(){vec2 p=vec2(v.x*asp,v.y);vec3 c=mix(vec3(.70,.88,.96),vec3(.13,.47,.83),smoothstep(0.,1.,v.y));float n=0.,a=.5;vec2 q=p*vec2(1.7,3.4)+vec2(t*.022,0.);\n"
" for(int i=0;i<4;i++){vec2 b=floor(q),f=fract(q);f=f*f*(3.-2.*f);n+=a*mix(mix(hash(b),hash(b+vec2(1.,0.)),f.x),mix(hash(b+vec2(0.,1.)),hash(b+vec2(1.,1.)),f.x),f.y);q=q*2.03+vec2(t*.013,7.);a*=.5;}\n"
" gl_FragColor=vec4(mix(c,vec3(1.),.88*smoothstep(.42,.78,n)),1.);}\n";
static const char *FS_BRIGHT = HEAD "uniform sampler2D cur;\nvec3 C(vec2 p){return texture2D(cur,p).rgb;}\n"
"void main(){vec3 c=(C(v+px*vec2(-1.,-1.))+C(v+px*vec2(1.,-1.))+C(v+px*vec2(-1.,1.))+C(v+px))*.25;float m=max(c.r,max(c.g,c.b));gl_FragColor=vec4(c*smoothstep(.12,.6,m),1.);}";
static const char *FS_BLUR = HEAD "uniform sampler2D cur;\n"
"void main(){vec3 c=texture2D(cur,v).rgb*.227+(texture2D(cur,v+px*1.385).rgb+texture2D(cur,v-px*1.385).rgb)*.316+(texture2D(cur,v+px*3.231).rgb+texture2D(cur,v-px*3.231).rgb)*.0703;gl_FragColor=vec4(c,1.);}";
/* lo: for PACIFIC the picture is first made very small, ten pixels to a square (z = 1), and FS_CRT then shows it. fx: bloom, trails, rainbow, scanlines. tube, noise: the rest of the old television. TRAILS, RAINBOW, TUBE and NOISE are only compiled in when used. */
static const char *FS_MIX = HEAD "uniform sampler2D cur,trail,glow,sky; uniform vec3 lo; uniform vec4 fx; uniform float tube,noise; \n"
"vec3 S(vec2 u){vec3 c=texture2D(cur,u).rgb;\n#ifdef TRAILS\n float m=max(c.r,max(c.g,c.b));c=max(c,texture2D(trail,u).rgb*fx.y*(1.-.5*m));\n#endif\n return c;}\n"
"void main(){vec2 d=(v-.5)*lo.xy,u=.5+d;float r=dot(d,d);\n"
"#ifdef TUBE\n u=.5+d*(1.+r*.22*tube)*(1.+.02*tube);\n#endif\n"
"#ifdef NOISE\n float tk=mod(floor(t*14.),61.);float ln=floor(v.y*120.);u.x+=(hash(vec2(ln,tk))-.5)*.0035*noise;float tb=hash(vec2(floor(t*.7),3.))*1.4;u.x+=smoothstep(.03,.0,abs(v.y-tb))*.02*(hash(vec2(ln,tk+1.))-.3)*noise;\n#endif\n"
" vec3 c=S(u),g=texture2D(glow,u).rgb*fx.x*(1.05+.5*bass+.4*max(space,0.));\n"
"#ifdef RAINBOW\n vec2 k=(u-.5)*fx.z*.022;vec3 a=S(u+k),b=S(u-k);c=max(vec3(a.r,c.g,b.b),vec3(a.r*.35,0.,b.b*.35));g*=.75+.5*pal(length(u-.5)*1.4-t*.05);\n#endif\n"
" c+=g*(1.-min(c,1.)*.6);\n"
"#ifdef SKY\n"
" vec3 ky=texture2D(sky,u).rgb*1.12*(.25+.75*min(lit,1.));if(lo.z>.5)ky=floor(ky*11.+.5+.35*(mod(floor(gl_FragCoord.x)+floor(gl_FragCoord.y),2.)-.5))/11.;float mm=max(c.r,max(c.g,c.b)),mk=smoothstep(.05,.62,mm);c=mix(c,mix(ky,min(c/max(mm,.02)*(.80+.25*mm),1.),mk),tone.x);\n"
"#endif\n"
" float l=.5+.5*cos(6.2832*v.y*px.y);c*=(1.-fx.w*.55*(1.-l))*(1.+.22*fx.w);\n"
"#ifdef TUBE\n float x=mod(gl_FragCoord.x,3.);c*=mix(vec3(1.),vec3(x<1.?1.25:.85,x>=1.&&x<2.?1.25:.85,x>=2.?1.25:.85),.55*tube);vec2 e=smoothstep(vec2(0.),vec2(.012),u)*smoothstep(vec2(0.),vec2(.012),1.-u);c*=e.x*e.y*(1.-r*.9);\n#endif\n"
" c*=step(max(abs(u.x-.5),abs(u.y-.5)),.5);\n"
"#ifdef NOISE\n vec2 z=floor(gl_FragCoord.xy*.5);float y=dot(c,vec3(.33));c+=(hash(z+vec2(tk*1.7,tk*3.1))-.42)*(.07+.22*y)*noise;c=mix(c,floor(c*7.+hash(z*1.3+7.))/7.,.5*noise);c*=1.-.10*noise*smoothstep(.25,.0,abs(fract(v.y+t*.06)-.5));\n#endif\n"
" gl_FragColor=vec4(c,1.);}";
/* shows a very small picture the way a real tube does: each row is a soft beam that gets thicker where it is brighter, neighbours melt together sideways, behind a grille of red, green and blue */
static const char *FS_CRT = HEAD "uniform sampler2D cur;\n"
"uniform vec2 res,map; uniform float tube,scan,noise;\n"
"void main(){vec2 d=v-.5;float r=dot(d,d);vec2 u=.5+d*(1.+r*.22*tube)*(1.+.02*tube),p=((u-.5)*map+.5)*res-.5,i=floor(p),f=p-i;\n"
" float x=(i.x+.5+f.x*f.x*(3.-2.*f.x))/res.x;vec3 a=texture2D(cur,vec2(x,(i.y+.5)/res.y)).rgb,b=texture2D(cur,vec2(x,(i.y+1.5)/res.y)).rgb;\n"
" vec2 s=.27+.10*vec2(max(a.r,max(a.g,a.b)),max(b.r,max(b.g,b.b))),y=vec2(f.y,1.-f.y),w=exp(-y*y/(2.*s*s)),n=vec2(1.-f.y,f.y);w=mix(n*n*(3.-2.*n),w,scan);\n"
" vec3 c=(a*w.x+b*w.y)*(1.+.06*scan);\n"
" float m=mod(gl_FragCoord.x,3.);c*=mix(vec3(1.),vec3(m<1.?1.3:.85,m>=1.&&m<2.?1.3:.85,m>=2.?1.3:.85),.6*tube);c+=(hash(floor(gl_FragCoord.xy*.5)+mod(floor(t*14.),61.)*1.7)-.5)*.05*noise;\n"
" vec2 q=abs(u-.5)*vec2(asp,1.)-.5*vec2(asp,1.)+.07;gl_FragColor=vec4(c*smoothstep(.006,-.006,length(max(q,0.))-.07)*(1.-r*.6*tube),1.);}\n";
static const char *VS_TXT = "attribute vec4 p; varying vec2 v; void main(){ v=p.zw; gl_Position=vec4(p.x*2.0-1.0,1.0-p.y*2.0,0.0,1.0); }";
static const char *FS_TXT = "precision mediump float; varying vec2 v; uniform sampler2D cur; uniform vec4 col; void main(){ float a=v.x<0.0?1.0:texture2D(cur,v).r; gl_FragColor=vec4(col.rgb,col.a*a); }";
