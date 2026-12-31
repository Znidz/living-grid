/* Five more looks, shared by the program and the browser preview (preview/build.sh reads this file). GPL-3.0-or-later.
 * Each one reads the same squares, so the music and the Game of Life drive them all: cells, one dot per square, and hi, the
 * same squares smoothed, with a seamless edge (r = how alive, g = colour, b = just hit). RINGS and SHEETS: how many rings and
 * sheets of stars to draw, fewer on a slow machine. GL( ) turns the text between its brackets into a string. */
#define GL(...) #__VA_ARGS__
#define TOP GL( \
uniform sampler2D hi;uniform float cell;uniform vec4 ln[6];uniform vec4 ring[RINGS];uniform vec3 cursor; \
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
