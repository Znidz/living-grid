/* More looks, shared by the program and the browser preview (preview/build.sh reads this file). GPL-3.0-or-later.
 * Each one reads the same squares, so the music and the Game of Life drive them all: cells, one dot per square, and hi, the
 * same squares smoothed, with a seamless edge (r = how alive, g = colour, b = just hit). RINGS and SHEETS: how many rings and
 * sheets of stars to draw, fewer on a slow machine; ECHOES: how deep FEEDBACK goes.
 * FEEDBACK, OILLAMP and FLIPDOTS are only in the preview so far. GL( ) turns the text between its brackets into a string. */
#define GL(...) #__VA_ARGS__
#define TOP GL( \
uniform sampler2D hi,past;uniform float cell;uniform vec4 ln[6];uniform vec4 ring[RINGS];uniform vec3 cursor; \
vec3 Hi(vec2 q){return texture2D(hi,(mod(q,dim)*2.+.5)/(2.*dim+1.)).rgb;} \
vec3 HL(vec2 g){vec3 s=vec3(0.);for(int i=0;i<6;i++){vec4 l=ln[i];if(l.z>.01){float x=(l.x<.5?g.x:g.y)-l.y;if(x>=0.&&x<1.)s=max(s,l.z*mix(pal(l.w+h),vec3(1.),.35+.65*tone.x));}}s*=.25;if(cursor.z>0.){vec2 a=abs(g-cursor.xy-.5);if(max(a.x,a.y)<.5)s+=vec3(1.2)*cursor.z*step(.43,max(a.x,a.y))*step(.2,min(a.x,a.y));}return s;})
/* RIPPLES: rings on dark water, with the squares as lamps under it */
#define RIPPLES GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,n=vec2(0.);float hgt=0.;for(int i=0;i<RINGS;i++){vec4 r=ring[i];if(r.w>.003){vec2 d=g-r.xy;float l=length(d)+.001,p=l-r.z;if(abs(p)<2.){float e=exp(-p*p*1.5)*r.w,w=cos(p*6.);hgt+=e*w;n+=d/l*e*(-sin(p*6.)*6.-3.*p*w)*.13;}}} \
 n+=.05*vec2(sin(g.y*1.7+t*.8)+sin(g.x*.9+g.y*2.3-t*.6),cos(g.x*1.9-t*.7)+cos(g.y*1.1-g.x*1.4+t*.5));vec2 q=g+n*.32;vec2 id=floor(q-.5);vec3 c=vec3(0.); \
 for(int y=0;y<2;y++)for(int x=0;x<2;x++){vec2 o=id+vec2(float(x),float(y));vec4 k=texture2D(cells,(mod(o,dim)+.5)/dim);vec2 d=q-o-.5;float r2=dot(d,d);c+=pal(k.g+h)*k.r*(exp(-r2*8.)*.75+max(exp(-r2*2.2)-.11,0.)*.23)+vec3(k.b*.30)*exp(-r2*14.);} \
 vec3 dp=pal(h+.55);c+=dp*.03;float s=dot(normalize(vec3(-n*1.6,1.)),normalize(vec3(.35,.55,.75)));c+=mix(dp,vec3(1.),.5)*(pow(clamp(s,0.,1.),26.)*.55+max(hgt,0.)*.60);c*=1.+hgt*.35;gl_FragColor=vec4((c+HL(q)*.6)*lit,1.);})
/* PLASMA: slow waves of colour, bent by the squares */
#define PLASMA GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,p=(v-.5)*vec2(asp,1.)*3.2;vec3 k=Hi(g-.5);float s=t*.16;p+=k.r*.30*vec2(cos(k.g*6.28),sin(k.g*6.28)); \
 for(int i=0;i<3;i++){float I=float(i)+1.;p+=vec2(.62*sin(p.y*1.3*I+s*1.7+I*2.1),.55*cos(p.x*1.15*I-s*1.3+I))/I;} \
 float a=sin(p.x*1.1+s)+sin(p.y*1.3-s*.8)+sin((p.x+p.y)*.8+s*.6)+sin(length(p)*1.7-s*2.);float b=.5+.5*sin(a*2.6+bass*1.2); \
 vec3 c=pal(a*.13+h)*(.07+.34*b*b)+pal(k.g+h+.08)*(k.r*k.r*.80)*(.45+.55*b)+vec3(k.b*.40);c+=pal(a*.13+h+.2)*smoothstep(.05,.0,abs(fract(a*1.1)-.5))*.16;gl_FragColor=vec4((c+HL(g)*.7)*lit,1.);})
/* STARFIELD: seven sheets of stars coming nearer. Each star is one of the squares */
#define STARFIELD GL(void main(){vec2 p=(v-.5)*vec2(asp,1.);float an=.12*sin(t*.07);p=mat2(cos(an),-sin(an),sin(an),cos(an))*p;vec3 c=vec3(0.);vec2 np=p*2.2+vec2(t*.02,0.);float n=sin(np.x*1.7+sin(np.y*2.1+t*.05)*1.3)+sin(np.y*1.9-sin(np.x*1.3-t*.04)*1.6); \
 c+=pal(h+n*.06)*.055*(1.2+n)+pal(h+.3)*.04*exp(-dot(p,p)*7.)*(1.+bass); \
 for(int i=0;i<SHEETS;i++){float I=float(i),z=fract(I/float(SHEETS)-t*.030),far=smoothstep(1.,.72,z)*smoothstep(.02,.14,z),sc=1.4+z*11.;vec2 q=p*sc+vec2(I*3.7+.5,I*5.3+.5),id=floor(q),f=fract(q)-.5;vec4 k=texture2D(cells,(mod(id,dim)+.5)/dim);float R=hash(id+I*7.);vec2 j=fract(vec2(R,R*37.7))*.5-.25;vec2 d=f-j;float r=length(d),tw=.75+.25*sin(t*3.+R*40.),e=k.r*tw; \
  float sz=.060+.05*e;vec3 q3=mix(pal(k.g+h),vec3(1.),.30);c+=far*q3*(smoothstep(sz,sz*.35,r)*(.12+1.1*e)+e*.012/(r*r*3.+.02)*smoothstep(.5,.2,r)+k.b*(smoothstep(.022,.0,abs(d.x))+smoothstep(.022,.0,abs(d.y)))*smoothstep(.36,.0,r)*.8);} \
 gl_FragColor=vec4((c+HL((v-.5)*vec2(asp,1.)/cell+dim*.5)*.55)*lit,1.);})
/* MOSAIC: a square splits in 4, then 16, where it is busy, and joins up again where it is calm */
#define MOSAIC GL(float bx(vec2 p,float r,float w){vec2 a=abs(p)-r;return smoothstep(w,-w,max(a.x,a.y));} \
void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g);vec3 c=vec3(0.);if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim); \
 float bz=(Hi(id+vec2(1.,0.)).r+Hi(id-vec2(1.,0.)).r+Hi(id+vec2(0.,1.)).r+Hi(id-vec2(0.,1.)).r)*.25*k.r*1.5+k.b*.5+(hash(id*3.1)-.5)*.16,s1=smoothstep(.20,.34,bz),s2=smoothstep(.42,.58,bz); \
 vec2 a=floor(f*2.),b=floor(f*4.);float m=bx(f-.5,.46,.012);m*=mix(1.,bx(fract(f*2.)-.5,.5-.075*s1,.02),s1);m*=mix(1.,bx(fract(f*4.)-.5,.5-.10*s2,.035),s2); \
 float h1=hash(id+a*.37+.1)-.5,h2=hash(id+b*.29+.7)-.5,fl=1.+s1*.55*sin(t*1.3+h1*30.)*.6+s2*.7*sin(t*2.6+h2*40.)*.7;vec3 q=pal(k.g+h+h1*.22*s1+h2*.25*s2); \
 c=m*(q*(.04+k.r*.88*fl)+vec3(k.b*.45)*(.6+.8*h2));}gl_FragColor=vec4((c+HL(g)*step(0.,id.x)*step(id.x,dim.x-1.)*step(0.,id.y)*step(id.y,dim.y-1.))*lit,1.);})
/* KALEIDOSCOPE: a wedge of the grid, mirrored round and turning */
#define KALEIDOSCOPE GL(void main(){vec2 p=(v-.5)*vec2(asp,1.);float r=length(p),a=atan(p.y,p.x)+t*.035,w=6.28318/8.;a=abs(mod(a,w)-w*.5);vec2 q=vec2(cos(a),sin(a))*r;float tw=t*.05;q=mat2(cos(tw),-sin(tw),sin(tw),cos(tw))*q*(7.4+.5*sin(t*.11))+vec2(t*.11,t*.07); \
 vec2 id=floor(q),f=fract(q)-.5;vec4 k=texture2D(cells,(mod(id,dim)+.5)/dim);float sh=hash(mod(id,dim)+.3),d1=max(abs(f.x),abs(f.y))-.42,d2=(abs(f.x)+abs(f.y))-.52,d3=length(f)-.40,d=sh<.34?d1:sh<.67?d2:d3,e=k.r;vec3 c1=pal(k.g+h),c2=pal(k.g+h+.16); \
 vec3 c=c1*smoothstep(.02,-.02,d)*(.09+.85*e)+c2*smoothstep(.035,.0,abs(d))*(.10+.8*e)+c2*smoothstep(.03,.0,abs(d+.17))*.75*e*e+vec3(k.b*.6)*smoothstep(.35,.0,length(f)); \
 c*=smoothstep(.95,.35,r)*.45+.55;c+=pal(h+r)*.02/(abs(r-.03-.02*bass)+.05)*.35;gl_FragColor=vec4((c+HL((v-.5)*vec2(asp,1.)/cell+dim*.5)*.6)*lit,1.);})
/* FEEDBACK: a camera looking at its own television. Each picture inside the picture is the whole grid again, a little earlier (past: the last 8 states of the squares) */
#define FEEDBACK GL(void main(){vec2 p=(v-.5)*vec2(asp,1.)/cell,g0=p+dim*.5;float A=0.,an=.13*sin(t*.11)+.05*sin(t*.37),cs=cos(an),sn=sin(an),sc=1.27+.05*sin(t*.083),dm=1.,bl=.02;vec3 c=vec3(0.); \
 for(int i=0;i<ECHOES;i++){float I=float(i);vec2 g=p+dim*.5,id=floor(g),f=fract(g)-.5;vec2 b=abs(p)-dim*.5;float fr=max(b.x,b.y); \
  if(fr<0.){vec4 k=texture2D(past,vec2((id.x+.5)/dim.x,(I+(id.y+.5)/dim.y)/8.));vec3 q=pal(k.g+h+I*.055);float e=k.r,d=length(max(abs(f)-.30,0.))-.11,m=smoothstep(bl,-bl,d),l=smoothstep(bl*2.2,0.,abs(d)); \
   c+=(1.-A)*dm*(q*(m*(.03+.80*e*(.8+.4*f.y))+l*(.05+.35*e))+vec3(k.b*.45)*m*(1.-smoothstep(0.,.5,length(f))));A+=(1.-A)*m*min(e*1.25,.94);} \
  c+=(1.-A)*dm*pal(h+.12+I*.055)*smoothstep(.10+bl,0.,abs(fr+.06))*(.16+.14*bass); \
  p=mat2(cs,-sn,sn,cs)*p*sc+vec2(.22*sin(t*.071),.22*cos(t*.093));dm*=.86;bl*=1.32;} \
 gl_FragColor=vec4((c+HL(g0)*.8)*lit,1.);})
/* OILLAMP: a 1960s light show. Each square is a dish of coloured ink on glass, and the ink of living neighbours runs together */
#define OILLAMP GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,q=g;q+=.10*vec2(sin(g.y*1.9+t*.43)+.6*sin(g.y*3.7-g.x*1.3-t*.31),cos(g.x*2.1-t*.37)+.6*cos(g.x*3.3+g.y*1.7+t*.29)); \
 vec2 id=floor(q-.5);float F=0.;float hi2=0.;float S=.0001;vec3 C=vec3(0.);for(int y=0;y<2;y++)for(int x=0;x<2;x++){vec2 o=id+vec2(float(x),float(y));if(o.x>=0.&&o.y>=0.&&o.x<dim.x&&o.y<dim.y){vec4 k=texture2D(cells,(o+.5)/dim);vec2 d=q-o-.5;float w=max(1.-dot(d,d),0.);w*=w;F+=w*k.r;hi2+=w*k.b;C+=pal(k.g+h)*w*(k.r+.03);S+=w*(k.r+.03);}} \
 vec2 e=abs(fract(g)-.5);float dd=length(max(e-.30,0.))-.155,gl=smoothstep(-.045,.02,dd),edge=smoothstep(.030,.0,abs(dd));F*=1.-.42*gl;vec3 ink=C/S;vec2 b=abs(g-dim*.5)-dim*.5;float in1=smoothstep(.03,-.03,max(b.x,b.y)),m=smoothstep(.36,.42,F),rim=smoothstep(.10,.0,abs(F-.40)),rg=.5+.5*sin(F*13.-t*.55+dot(ink,vec3(2.))); \
 vec2 bc=fract(q*1.7+vec2(0.,-t*.05))-.5;float bh=hash(floor(q*1.7+vec2(0.,-t*.05))),br=.07+.13*bh,bd=length(bc-vec2(bh-.5,fract(bh*7.3)-.5)*.5),bub=step(.55,bh)*smoothstep(.05,.0,abs(bd-br))*m; \
 vec3 c=pal(h+.52)*(.035+.02*sin(g.x*.7+t*.2)*sin(g.y*.6-t*.17))+ink*F*.16;c=mix(c,ink*(.34+.42*rg*smoothstep(.4,1.,F)+.30*F),m);c+=ink*rim*m*.55;c*=1.-.55*smoothstep(.05,.0,abs(F-.36));c+=(ink*.5+.2)*bub*.55+vec3(hi2*.38)*m; \
 c*=1.-.62*gl;c+=(pal(h+.1)*.5+.25)*edge*(.19+.30*min(F,1.))+ink*edge*.35*m+vec3(.30)*edge*smoothstep(.1,.5,(fract(g).y-fract(g).x)*.5+.1)*(.15+.5*min(F,1.));c*=.25+.75*in1;gl_FragColor=vec4((c+HL(g)*.7)*lit,1.);})
/* FLIPDOTS: an old bus or station sign. Each square is a panel of 4 x 4 discs, which turn over one after another when it comes alive or dies */
#define FLIPDOTS GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g);vec3 c=vec3(0.);if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim);vec2 z=(f-.5)/.91*4.+2.,n=floor(z),w=fract(z)-.5; \
 if(n.x>=0.&&n.y>=0.&&n.x<4.&&n.y<4.){vec3 L=HL(id+.5);float r=hash(id+7.3),o=r<.33?(n.x+n.y)/6.:r<.66?(n.x+3.-n.y)/6.:length(n-1.5)/2.12,T=.07+.27*o,u=smoothstep(T,T+.09,k.r),sw=min(max(L.r,max(L.g,L.b))*4.,1.); \
  float hb=(k.b-.92+.62*o)*4.5;u=abs(u-smoothstep(1.,.0,abs(hb))*step(.02,k.b));u=abs(u-smoothstep(.25,.85,sw)*(1.-k.r)*.999*step(o,sw)); \
  float a=u*3.14159,wd=max(abs(cos(a)),.07);vec2 ax=vec2(.7071,.7071),y=vec2(dot(w,ax),dot(w,vec2(-ax.y,ax.x)));y.x/=wd;float d=length(y)-.43,m=smoothstep(.05,-.05,d); \
  vec3 on=pal(floor(k.g*12.+.5)/12.+h);on=on*.98+.12;vec3 of=vec3(.066,.070,.078)+pal(h+.5)*.018;vec3 col=mix(of,on,step(.5,u))*(.80+.28*(w.y-w.x))*(.55+.45*wd);col+=vec3(.10)*smoothstep(.10,.0,abs(d+.05))*step(0.,w.y-w.x)*(.3+u); \
  col*=1.-.65*smoothstep(.10,.05,length(w-vec2(.30,-.30)));c=vec3(.016,.017,.019)+m*col;}else c=vec3(.004); } \
 vec2 cu=abs(g-cursor.xy-.5);c+=vec3(.8)*cursor.z*step(max(cu.x,cu.y),.5)*step(.45,max(cu.x,cu.y));gl_FragColor=vec4(c*lit,1.);})
