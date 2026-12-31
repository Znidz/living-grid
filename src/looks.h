/* More looks, shared by the program and the browser preview (preview/build.sh reads this file). GPL-3.0-or-later.
 * Each one reads the same squares, so the music and the Game of Life drive them all: cells, one dot per square, and hi, the
 * same squares smoothed, with a seamless edge (r = how alive, g = colour, b = just hit). RINGS and SHEETS: how many rings and
 * sheets of stars to draw, fewer on a slow machine; ECHOES: how deep FEEDBACK goes.
 * FEEDBACK, OILLAMP, GLASS, PRISM and MANDALA are only in the preview so far. GL( ) turns the text between its brackets into a string. */
#define GL(...) #__VA_ARGS__
#define TOP GL( \
uniform sampler2D hi,past;uniform float cell;uniform vec4 ring[RINGS];uniform vec3 cursor; \
vec3 Hi(vec2 q){return texture2D(hi,(mod(q,dim)*2.+.5)/(2.*dim+1.)).rgb;} \
vec3 CU(vec2 g){vec3 s=vec3(0.);if(cursor.z>0.){vec2 a=abs(g-cursor.xy-.5);if(max(a.x,a.y)<.5)s+=vec3(1.2)*cursor.z*step(.43,max(a.x,a.y))*step(.2,min(a.x,a.y));}return s;})
/* RIPPLES: rings on dark water, with the squares as lamps under it */
#define RIPPLES GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,n=vec2(0.);float hgt=0.;for(int i=0;i<RINGS;i++){vec4 r=ring[i];if(r.w>.003){vec2 d=g-r.xy;float l=length(d)+.001,p=l-r.z;if(abs(p)<2.){float e=exp(-p*p*1.5)*r.w,w=cos(p*6.);hgt+=e*w;n+=d/l*e*(-sin(p*6.)*6.-3.*p*w)*.13;}}} \
 n+=.05*vec2(sin(g.y*1.7+t*.8)+sin(g.x*.9+g.y*2.3-t*.6),cos(g.x*1.9-t*.7)+cos(g.y*1.1-g.x*1.4+t*.5));vec2 q=g+n*.32;vec2 id=floor(q-.5);vec3 c=vec3(0.); \
 for(int y=0;y<2;y++)for(int x=0;x<2;x++){vec2 o=id+vec2(float(x),float(y));vec4 k=texture2D(cells,(mod(o,dim)+.5)/dim);vec2 d=q-o-.5;float r2=dot(d,d);c+=pal(k.g+h)*k.r*(exp(-r2*8.)*.75+max(exp(-r2*2.2)-.11,0.)*.23)+vec3(k.b*.30)*exp(-r2*14.);} \
 vec3 dp=pal(h+.55);c+=dp*.03;float s=dot(normalize(vec3(-n*1.6,1.)),normalize(vec3(.35,.55,.75)));c+=mix(dp,vec3(1.),.5)*(pow(clamp(s,0.,1.),26.)*.55+max(hgt,0.)*.60);c*=1.+hgt*.35;gl_FragColor=vec4((c+CU(q)*.6)*lit,1.);})
/* PLASMA: slow waves of colour, bent by the squares */
#define PLASMA GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,p=(v-.5)*vec2(asp,1.)*3.2;vec3 k=Hi(g-.5);float s=t*.16;p+=k.r*.30*vec2(cos(k.g*6.28),sin(k.g*6.28)); \
 for(int i=0;i<3;i++){float I=float(i)+1.;p+=vec2(.62*sin(p.y*1.3*I+s*1.7+I*2.1),.55*cos(p.x*1.15*I-s*1.3+I))/I;} \
 float a=sin(p.x*1.1+s)+sin(p.y*1.3-s*.8)+sin((p.x+p.y)*.8+s*.6)+sin(length(p)*1.7-s*2.);float b=.5+.5*sin(a*2.6+bass*1.2); \
 vec3 c=pal(a*.13+h)*(.07+.34*b*b)+pal(k.g+h+.08)*(k.r*k.r*.80)*(.45+.55*b)+vec3(k.b*.40);c+=pal(a*.13+h+.2)*smoothstep(.05,.0,abs(fract(a*1.1)-.5))*.16;gl_FragColor=vec4((c+CU(g)*.7)*lit,1.);})
/* STARFIELD: seven sheets of stars coming nearer. Each star is one of the squares */
#define STARFIELD GL(void main(){vec2 p=(v-.5)*vec2(asp,1.);float an=.12*sin(t*.07);p=mat2(cos(an),-sin(an),sin(an),cos(an))*p;vec3 c=vec3(0.);vec2 np=p*2.2+vec2(t*.02,0.);float n=sin(np.x*1.7+sin(np.y*2.1+t*.05)*1.3)+sin(np.y*1.9-sin(np.x*1.3-t*.04)*1.6); \
 c+=pal(h+n*.06)*.055*(1.2+n)+pal(h+.3)*.04*exp(-dot(p,p)*7.)*(1.+bass); \
 for(int i=0;i<SHEETS;i++){float I=float(i),z=fract(I/float(SHEETS)-t*.030),far=smoothstep(1.,.72,z)*smoothstep(.02,.14,z),sc=1.4+z*11.;vec2 q=p*sc+vec2(I*3.7+.5,I*5.3+.5),id=floor(q),f=fract(q)-.5;vec4 k=texture2D(cells,(mod(id,dim)+.5)/dim);float R=hash(id+I*7.);vec2 j=fract(vec2(R,R*37.7))*.5-.25;vec2 d=f-j;float r=length(d),tw=.75+.25*sin(t*3.+R*40.),e=k.r*tw; \
  float sz=.060+.05*e;vec3 q3=mix(pal(k.g+h),vec3(1.),.30);c+=far*q3*(smoothstep(sz,sz*.35,r)*(.12+1.1*e)+e*.012/(r*r*3.+.02)*smoothstep(.5,.2,r)+k.b*(smoothstep(.022,.0,abs(d.x))+smoothstep(.022,.0,abs(d.y)))*smoothstep(.36,.0,r)*.8);} \
 gl_FragColor=vec4((c+CU((v-.5)*vec2(asp,1.)/cell+dim*.5)*.55)*lit,1.);})
/* MOSAIC: a square splits in 4, then 16, where it is busy, and joins up again where it is calm */
#define MOSAIC GL(float bx(vec2 p,float r,float w){vec2 a=abs(p)-r;return smoothstep(w,-w,max(a.x,a.y));} \
void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g);vec3 c=vec3(0.);if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim); \
 float bz=(Hi(id+vec2(1.,0.)).r+Hi(id-vec2(1.,0.)).r+Hi(id+vec2(0.,1.)).r+Hi(id-vec2(0.,1.)).r)*.25*k.r*1.5+k.b*.5+(hash(id*3.1)-.5)*.16,s1=smoothstep(.20,.34,bz),s2=smoothstep(.42,.58,bz); \
 vec2 a=floor(f*2.),b=floor(f*4.);float m=bx(f-.5,.46,.012);m*=mix(1.,bx(fract(f*2.)-.5,.5-.075*s1,.02),s1);m*=mix(1.,bx(fract(f*4.)-.5,.5-.10*s2,.035),s2); \
 float h1=hash(id+a*.37+.1)-.5,h2=hash(id+b*.29+.7)-.5,fl=1.+s1*.55*sin(t*1.3+h1*30.)*.6+s2*.7*sin(t*2.6+h2*40.)*.7;vec3 q=pal(k.g+h+h1*.22*s1+h2*.25*s2); \
 c=m*(q*(.04+k.r*.88*fl)+vec3(k.b*.45)*(.6+.8*h2));}gl_FragColor=vec4((c+CU(g)*step(0.,id.x)*step(id.x,dim.x-1.)*step(0.,id.y)*step(id.y,dim.y-1.))*lit,1.);})
/* KALEIDOSCOPE: a wedge of the grid, mirrored round and turning */
#define KALEIDOSCOPE GL(void main(){vec2 p=(v-.5)*vec2(asp,1.);float r=length(p),a=atan(p.y,p.x)+t*.035,w=6.28318/8.;a=abs(mod(a,w)-w*.5);vec2 q=vec2(cos(a),sin(a))*r;float tw=t*.05;q=mat2(cos(tw),-sin(tw),sin(tw),cos(tw))*q*(7.4+.5*sin(t*.11))+vec2(t*.11,t*.07); \
 vec2 id=floor(q),f=fract(q)-.5;vec4 k=texture2D(cells,(mod(id,dim)+.5)/dim);float sh=hash(mod(id,dim)+.3),d1=max(abs(f.x),abs(f.y))-.42,d2=(abs(f.x)+abs(f.y))-.52,d3=length(f)-.40,d=sh<.34?d1:sh<.67?d2:d3,e=k.r;vec3 c1=pal(k.g+h),c2=pal(k.g+h+.16); \
 vec3 c=c1*smoothstep(.02,-.02,d)*(.09+.85*e)+c2*smoothstep(.035,.0,abs(d))*(.10+.8*e)+c2*smoothstep(.03,.0,abs(d+.17))*.75*e*e+vec3(k.b*.6)*smoothstep(.35,.0,length(f)); \
 c*=smoothstep(.95,.35,r)*.45+.55;c+=pal(h+r)*.02/(abs(r-.03-.02*bass)+.05)*.35;gl_FragColor=vec4((c+CU((v-.5)*vec2(asp,1.)/cell+dim*.5)*.6)*lit,1.);})
/* FEEDBACK: a camera looking at its own television. Each picture inside the picture is the whole grid again, a little earlier (past: the last 8 states of the squares) */
#define FEEDBACK GL(void main(){vec2 p=(v-.5)*vec2(asp,1.)/cell,g0=p+dim*.5;float A=0.,an=.13*sin(t*.11)+.05*sin(t*.37),cs=cos(an),sn=sin(an),sc=1.27+.05*sin(t*.083),dm=1.,bl=.02;vec3 c=vec3(0.); \
 for(int i=0;i<ECHOES;i++){float I=float(i);vec2 g=p+dim*.5,id=floor(g),f=fract(g)-.5;vec2 b=abs(p)-dim*.5;float fr=max(b.x,b.y); \
  if(fr<0.){vec4 k=texture2D(past,vec2((id.x+.5)/dim.x,(I+(id.y+.5)/dim.y)/8.));vec3 q=pal(k.g+h+I*.055);float e=k.r,d=length(max(abs(f)-.30,0.))-.11,m=smoothstep(bl,-bl,d),l=smoothstep(bl*2.2,0.,abs(d)); \
   c+=(1.-A)*dm*(q*(m*(.03+.80*e*(.8+.4*f.y))+l*(.05+.35*e))+vec3(k.b*.45)*m*(1.-smoothstep(0.,.5,length(f))));A+=(1.-A)*m*min(e*1.25,.94);} \
  c+=(1.-A)*dm*pal(h+.12+I*.055)*smoothstep(.10+bl,0.,abs(fr+.06))*(.16+.14*bass); \
  p=mat2(cs,-sn,sn,cs)*p*sc+vec2(.22*sin(t*.071),.22*cos(t*.093));dm*=.86;bl*=1.32;} \
 gl_FragColor=vec4((c+CU(g0)*.8)*lit,1.);})
/* OILLAMP: a 1960s light show. Each square is a dish of coloured ink on glass, and the ink of living neighbours runs together */
#define OILLAMP GL(void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,q=g;q+=.10*vec2(sin(g.y*1.9+t*.43)+.6*sin(g.y*3.7-g.x*1.3-t*.31),cos(g.x*2.1-t*.37)+.6*cos(g.x*3.3+g.y*1.7+t*.29)); \
 vec2 id=floor(q-.5);float F=0.;float hi2=0.;float S=.0001;vec3 C=vec3(0.);for(int y=0;y<2;y++)for(int x=0;x<2;x++){vec2 o=id+vec2(float(x),float(y));if(o.x>=0.&&o.y>=0.&&o.x<dim.x&&o.y<dim.y){vec4 k=texture2D(cells,(o+.5)/dim);vec2 d=q-o-.5;float w=max(1.-dot(d,d),0.);w*=w;F+=w*k.r;hi2+=w*k.b;C+=pal(k.g+h)*w*(k.r+.03);S+=w*(k.r+.03);}} \
 vec2 e=abs(fract(g)-.5);float dd=length(max(e-.30,0.))-.155,gl=smoothstep(-.045,.02,dd),edge=smoothstep(.030,.0,abs(dd));F*=1.-.42*gl;vec3 ink=C/S;vec2 b=abs(g-dim*.5)-dim*.5;float in1=smoothstep(.03,-.03,max(b.x,b.y)),m=smoothstep(.36,.42,F),rim=smoothstep(.10,.0,abs(F-.40)),rg=.5+.5*sin(F*13.-t*.55+dot(ink,vec3(2.))); \
 vec2 bc=fract(q*1.7+vec2(0.,-t*.05))-.5;float bh=hash(floor(q*1.7+vec2(0.,-t*.05))),br=.07+.13*bh,bd=length(bc-vec2(bh-.5,fract(bh*7.3)-.5)*.5),bub=step(.55,bh)*smoothstep(.05,.0,abs(bd-br))*m; \
 vec3 c=pal(h+.52)*(.035+.02*sin(g.x*.7+t*.2)*sin(g.y*.6-t*.17))+ink*F*.16;c=mix(c,ink*(.34+.42*rg*smoothstep(.4,1.,F)+.30*F),m);c+=ink*rim*m*.55;c*=1.-.55*smoothstep(.05,.0,abs(F-.36));c+=(ink*.5+.2)*bub*.55+vec3(hi2*.38)*m; \
 c*=1.-.62*gl;c+=(pal(h+.1)*.5+.25)*edge*(.19+.30*min(F,1.))+ink*edge*.35*m+vec3(.30)*edge*smoothstep(.1,.5,(fract(g).y-fract(g).x)*.5+.1)*(.15+.5*min(F,1.));c*=.25+.75*in1;gl_FragColor=vec4((c+CU(g)*.7)*lit,1.);})
/* GLASS: translucent tiles of coloured glass over a slow light. Living tiles swell until they overlap, and where they do the light goes through both */
#define GLASS GL(float lamp(vec2 g){float a=sin(g.x*.55+t*.21+1.3*sin(g.y*.40-t*.13)),b=sin(g.y*.62-t*.17+1.1*sin(g.x*.47+t*.11));return .30+.22*(a+b)*.5+.42*pow(.5+.5*sin(g.x*.8+g.y*.8-t*.30+a),6.);} \
void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,b=floor(g-.5);vec3 T=vec3(1.),gl=vec3(0.),sp=vec3(0.);float A=0.,B=0.;vec2 rf=vec2(0.); \
 for(int y=0;y<2;y++)for(int x=0;x<2;x++){vec2 o=b+vec2(float(x),float(y));if(o.x>=0.&&o.y>=0.&&o.x<dim.x&&o.y<dim.y){vec4 k=texture2D(cells,(o+.5)/dim);vec3 q=pal(k.g+h);float e=k.r,sz=.40+.13*e; \
  vec2 f=g-o-.5;float w=(hash(o)-.5)*.16*e,cs=cos(w),sn=sin(w);f=mat2(cs,-sn,sn,cs)*f;vec2 r=abs(f)-(sz-.09);float d=length(max(r,0.))+min(max(r.x,r.y),0.)-.09,m=smoothstep(.012,-.012,d),bv=smoothstep(-.085,-.01,d)*m; \
  vec2 n=r.x>r.y?vec2(sign(f.x),0.):vec2(0.,sign(f.y));if(min(r.x,r.y)>0.)n=normalize(r)*sign(f);rf+=n*bv*.55+m*e*.07*vec2(sin(g.y*9.+k.a*40.),cos(g.x*8.+k.a*30.)); \
  vec3 tn=q*(.30+.75*q)+.03;T*=mix(vec3(1.),mix(tn,vec3(dot(tn,vec3(.4))+.1),.30*(1.-e)),m*(.50+.46*e));A=max(A,m*(.13+.87*e));B+=m*e*(.26+.34*smoothstep(.62,.0,length(f-vec2(-.10,.12))))+m*k.b*.55; \
  float lt=dot(n,vec2(-.55,.83));sp+=m*bv*(max(lt,0.)*(vec3(.55)+q*.35)*(.22+.78*e)-max(-lt,0.)*.10*q)+m*smoothstep(.016,.0,abs(d+.012))*(q*.5+.25)*(.16+.50*e); \
  float gs=fract((f.x+f.y*.8)*.5+t*.035+hash(o+3.)*2.);sp+=m*(1.-bv)*vec3(.12)*smoothstep(.0,.03,gs)*smoothstep(.17,.13,gs)*(.25+.75*e); \
  vec2 u=abs(f-vec2(.14,-.18))-(sz-.16);gl+=q*e*smoothstep(.24,-.10,length(max(u,0.)))*.17;}} \
 float L=lamp(g+rf);vec3 c=mix(gl*(.5+L)+pal(h+.5)*.02,(L+B)*T,A)+max(sp,vec3(-.05));gl_FragColor=vec4((max(c,0.)+CU(g))*lit,1.);})
/* PRISM: every square is a cut prism. Four beams come in from the edges of the screen (bm: from, to), each aimed at the tile of a note, and leave it as a rainbow (bf: which way, how bright, how wide). A fifth light passes slowly over them from above */
#define PRISM GL(uniform vec4 bm[4];uniform vec4 bf[4]; \
vec3 rb(float x){vec3 c=clamp(abs(fract(x*.80+vec3(0.,.667,.333))*6.-3.)-1.,0.,1.);c=mix(c,vec3(dot(c,vec3(.33))),.10);return mix(c,pal(x+h),.55*max(own,tone.x)+.35*tone.y);} \
vec3 beams(vec2 g){vec3 c=vec3(0.);for(int i=0;i<4;i++){vec4 b=bm[i];vec4 a=bf[i];vec2 D=b.zw-b.xy;float l=length(D);D/=l;vec2 p=g-b.xy;float s=dot(p,D),x=abs(dot(p,vec2(-D.y,D.x))),in1=smoothstep(l+.05,l-.10,s); \
  c+=vec3(1.,.98,.94)*in1*a.z*(smoothstep(.115,.035,x)*1.05+.030/(x*x*10.+.10)*.75); \
  vec2 q=g-b.zw;float al=dot(q,a.xy),y=dot(q,vec2(-a.y,a.x))/(.10+max(al,0.)*a.w);if(al>-.1&&abs(y)<1.15)c+=rb(clamp(.5+.5*y,0.,1.))*smoothstep(-.1,.25,al)*smoothstep(1.15,.80,abs(y))*a.z*(.34+1.25/(1.+al*.45));}return c;} \
void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g)-.5;vec3 c=vec3(0.);vec2 P=dim*.5+dim*.42*vec2(sin(t*.131),sin(t*.173+1.));if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim);vec3 q=pal(k.g+h);float e=k.r; \
  vec2 r=abs(f);float mx=max(r.x,r.y),m=smoothstep(.465,.445,mx),tb=smoothstep(.215,.200,mx);vec2 n=r.x>r.y?vec2(sign(f.x),0.):vec2(0.,sign(f.y)); \
  vec3 Lt=beams(g+(n*(1.-tb)*.46+tb*vec2(.12,-.09))*m*e);vec2 o=P-id-.5;float dl=length(o),pool=exp(-dl*dl*.16);o/=dl+.3; \
  float ph=dot(f,o)*1.5+dot(n,o)*.22*(1.-tb)+.5+t*.02+k.a*.35,fc=.5+.5*dot(n,vec2(-.5,.85))*(1.-tb); \
  vec3 gls=q*(.022+e*(.16+.20*fc))+rb(fract(ph))*(pool*(.12+1.05*e)+.24*e+.75*k.b)*(.35+.65*fc)*(1.-.35*tb)+Lt*(.66+.75*e*(.4+.8*fc)); \
  float ed=max(smoothstep(.014,.0,abs(mx-.205)),smoothstep(.014,.0,abs(r.x-r.y))*(1.-tb));gls+=(q*.4+.35)*ed*(.05+.30*e+.45*pool*e)+vec3(.45)*smoothstep(.02,.0,abs(mx-.44))*(.10+.45*e)*fc; \
  c=mix(Lt*.66,gls,m);}else c=beams(g)*.66;vec2 pp=(g-P);c+=vec3(.045,.045,.05)*exp(-dot(pp,pp)*.10);gl_FragColor=vec4((c+CU(g))*lit,1.);})
/* MANDALA: drawn ring by ring from the middle, all its petals at once. Then the next is drawn over it while it fades. The living squares fill the petals. md: which one, how much is drawn, how far it and the last one have turned */
#define MANDALA GL(uniform vec4 md; \
vec4 ring1(float r,float a,float j,float sd,float N,float pr){float h1=hash(vec2(sd*1.7+3.,j*2.3+1.)),h2=hash(vec2(j*5.1+2.,sd*3.1)),n=N*(j>3.5||(h2>.6&&j>1.5)?2.:1.),w=.136,q=clamp(pr*8.-j,0.,1.);if(q<=0.||j<0.||j>6.5)return vec4(0.); \
 float A=a*n/6.28318+.5*mod(j,2.),i=floor(A),u=fract(A)-.5,y=r/w-j,pw=6.28318/n*max(r,.02)/w,x=u*pw,d=9.,s=0.,fi=0.; \
 if(h1<.34){float H=1.42,z=clamp(y/H,0.,1.),W0=min(pw*.47,.62)*sin(3.14159*pow(z,.85));d=abs(abs(x)-W0)*.85+step(H,y)*9.+step(y,0.)*9.;s=z;fi=smoothstep(.04,-.06,abs(x)-W0*.80);if(h2<.55){float d2=abs(abs(x)-W0*.48)*.9+step(H*.72,y)*9.+step(y,0.)*9.;d=min(d,d2);}} \
 else if(h1<.52){vec2 c=vec2(x,y-.52);float R=min(.34,pw*.40);d=abs(length(c)-R);d=min(d,length(c)-.05);s=abs(atan(c.x,-c.y))/3.14159;fi=smoothstep(.04,-.05,length(c)-R*.8);} \
 else if(h1<.70){float yy=.18+.78*cos(3.14159*u),sl=2.45*sin(3.14159*u)/pw;d=abs(y-yy)/sqrt(1.+sl*sl);float y2=yy-.24;d=min(d,abs(y-y2)/sqrt(1.+sl*sl));s=1.-abs(u)*2.;fi=smoothstep(.0,.10,y2-y)*step(.05,y);} \
 else if(h1<.86){float yy=.95-1.7*abs(u),sl=1.7/pw,nm=sqrt(1.+sl*sl);d=abs(y-yy)/nm;s=1.-abs(u)*2.;fi=smoothstep(.02,.12,(yy-y)/nm-.05)*step(.05,y);vec2 c=vec2((.5-abs(u))*pw,y-.62);d=min(d,length(c)-.07);} \
 else{d=max(abs(x),max(.08-y,y-.62));vec2 c=vec2(x,y-.80);d=min(d,abs(length(c)-.15));s=clamp(y*.8,0.,1.);fi=smoothstep(.04,-.04,length(vec2(x,y-.36)/vec2(min(pw*.30,.3),.34))-1.);} \
 float rl=abs(y),sr=abs(u)*2.;float on=smoothstep(q+.02,q-.02,s*.92),ln1=smoothstep(.085,.025,d)*on;ln1=max(ln1,smoothstep(.065,.02,rl)*smoothstep(q*2.+.02,q*2.-.02,sr)*.8); \
 float pen=exp(-(s*.92-q)*(s*.92-q)*260.)*smoothstep(.20,.0,d)*step(q,.995);return vec4(ln1,fi*smoothstep(.80,1.,q),pen,i+n*8.);} \
vec3 mand(vec2 p,float sd,float pr,float tn){float r=length(p);if(r>1.12)return vec3(0.);float a=atan(p.y,p.x)+tn+6.28318*2.,j0=floor(r/.136),hs=hash(vec2(sd,7.7)),N=hs<.25?6.:hs<.6?8.:hs<.8?10.:12.;vec3 c=vec3(0.); \
 for(int k=0;k<2;k++){float j=j0-float(k);vec4 m=ring1(r,a,j,sd,N,pr);if(m.x+m.y+m.z>.003){float i=mod(m.w,8.);vec4 kk=texture2D(cells,(vec2(mod(m.w,dim.x),mod(j+sd*3.,dim.y))+.5)/dim);vec3 q=pal(h+j*.085+hs*.3+mod(i,2.)*.10+kk.g*.35); \
  c+=q*m.y*(.05+.62*kk.r*kk.r+.5*kk.b)*(1.-.5*float(k))+mix(q,vec3(1.),.30)*m.x*(.64+.30*kk.r)+vec3(1.,.98,.92)*m.z*1.3*clamp(r*5.,.25,1.);}}return c;} \
void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,p=(v-.5)*vec2(asp,1.)/(min(asp,1.)*.5)*1.03,id=floor(g),f=abs(fract(g)-.5);vec3 c=vec3(0.); \
 if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim);float b=max(f.x,f.y);c=pal(k.g+h)*smoothstep(.44,.40,b)*(.028+.17*k.r+.16*k.b);} \
 float of=1.-smoothstep(.04,.62,md.y);if(of>.004)c+=mand(p,mod(md.x+96.,97.),1.,md.w)*of*of;c+=mand(p,md.x,md.y,md.z);gl_FragColor=vec4((c+CU(g))*lit,1.);})
