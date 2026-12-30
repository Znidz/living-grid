// ---- eight more looks. Each one reads the same squares (cells, and hi: the same squares smoothed, with a seamless edge), so the music and the Game of Life drive them all
// hi: r = how alive, g = colour, b = just hit. wave: the last few hundredths of a second of sound. page and font: a page of teletext
const TOP=HEAD+`uniform sampler2D hi,wave,page,font;uniform float cell;uniform vec4 ln[6];uniform vec4 ring[10];uniform vec2 pg;
vec3 Hi(vec2 q){return texture2D(hi,(mod(q,dim)*2.+.5)/(2.*dim+1.)).rgb;}
vec3 HL(vec2 g){vec3 s=vec3(0.);for(int i=0;i<6;i++){vec4 l=ln[i];if(l.z>.01){float x=(l.x<.5?g.x:g.y)-l.y;if(x>=0.&&x<1.)s=max(s,l.z*mix(pal(l.w+h),vec3(1.),.35+.65*tone.x));}}return .25*s;}
float wv(float x){return (texture2D(wave,vec2(clamp(x,0.,1.),.5)).r-.502)*2.;}
`;
const LOOKS=[
// OSCILLOSCOPE: the real sound wave over the scope's own grid, whose squares glow while they live
`void main(){vec2 g=vec2(v.x*dim.x,v.y*dim.y),id=floor(g),f=fract(g)-.5;vec4 k=texture2D(cells,(id+.5)/dim);vec3 q=pal(k.g+h),lc=pal(cos(t*.05)*.12+h+.05);
 vec2 a=.5-abs(f),w=vec2(.0016*dim.x/asp,.0016*dim.y);float gr=max(smoothstep(w.x*1.6,0.,a.x),smoothstep(w.y*1.6,0.,a.y));vec2 m=abs(v-.5)*vec2(asp,1.);float tick=max(step(m.y,.008)*step(.86,fract(v.x*dim.x*5.+.07)),step(m.x,.008)*step(.86,fract(v.y*dim.y*5.+.07)));
 vec3 c=lc*(gr*.10+tick*.25)+q*(k.r*k.r*.17+k.b*.30)*smoothstep(.5,.44,max(abs(f.x),abs(f.y)));
 float d=1.,e=.0035;for(int i=-3;i<=3;i++){float x=v.x+float(i)*e,y0=.5+.36*wv(x),y1=.5+.36*wv(x+e);vec2 A=vec2((x-v.x)*asp,y0-v.y),B=vec2((x+e-v.x)*asp,y1-v.y),D=B-A;float u=clamp(-dot(A,D)/max(dot(D,D),1e-7),0.,1.);d=min(d,length(A+D*u));}
 c+=lc*(smoothstep(.007,.0015,d)*1.25+.0022/(d+.006))+vec3(.8)*smoothstep(.004,.0,d);
 gl_FragColor=vec4((c+HL(g)*.8)*lit,1.);}`,
// LANDSCAPE: rows of hills from the nearest to the furthest. The first one that reaches as high as this dot hides the rest
`void main(){float hz=.64,x=(v.x-.5)*asp,cz=t*.36,cx=dim.x*.5+.6*sin(t*.05),first=1.-fract(cz*2.),py=-1.,pz=.8;vec3 c=vec3(0.),sky;vec2 s=vec2(x,v.y-hz);
 sky=pal(h+.05)*(.05+.30*exp(-max(s.y,0.)*9.));float r=length(s-vec2(0.,.12)),sun=smoothstep(.165,.160,r)*step(.55*clamp(1.-s.y*4.5,0.,1.),fract(s.y*17.))*step(0.,s.y);
 sky=mix(sky,mix(pal(h+.02),pal(h+.22),clamp(s.y*4.,0.,1.))*(.62+.25*bass),sun);vec2 st=floor(v*vec2(asp,1.)*90.);sky+=step(.993,hash(st))*step(.02,s.y)*(1.-sun)*(.3+.3*sin(t*2.+hash(st+3.)*40.));
 bool hit=false;for(int i=0;i<30;i++){if(hit)break;float z=(first+float(i))*.5+.55,wz=cz+z-.55;vec2 q=vec2(x*z*2.6+cx,wz-.5);vec3 k=Hi(q);float fog=exp(-z*.115),y=hz-(1.12-1.15*k.r*(.4+.6*k.r)-.15*k.b)*.62/z;
  if(v.y<=y){float u=clamp((v.y-py)/max(y-py,1e-4),0.,1.),Z=mix(pz,z,u),X=x*Z*2.6+cx,wd=.0030*Z*2.6;vec3 k2=Hi(vec2(X,cz+Z-1.05)),cq=pal(k2.g+h);float up=(y-v.y)/.0045,l=max(smoothstep(1.3,.2,up),max(step(0.,py)*smoothstep(1.3,.2,(v.y-py)/.0045),smoothstep(wd*1.5,wd*.3,abs(fract(X*2.+.5)-.5)*.5)));
   c=cq*(.03+.38*k2.r*k2.r)+cq*l*(.38+1.1*k2.r)+vec3(k2.b)*l*.7;c+=HL(mod(vec2(X,cz+Z-.55),dim))*1.3;c=mix(sky*.6,c,fog);hit=true;}
  py=max(py,y);pz=z;}
 if(!hit)c=sky;gl_FragColor=vec4(c*lit,1.);}`,
// RIPPLES: rings on dark water, with the squares as lamps under it
`void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,n=vec2(0.);float hgt=0.;for(int i=0;i<10;i++){vec4 r=ring[i];if(r.w>.003){vec2 d=g-r.xy;float l=length(d)+.001,p=l-r.z,e=exp(-p*p*1.5)*r.w,w=cos(p*6.);hgt+=e*w;n+=d/l*e*(-sin(p*6.)*6.-3.*p*w)*.13;}}
 n+=.05*vec2(sin(g.y*1.7+t*.8)+sin(g.x*.9+g.y*2.3-t*.6),cos(g.x*1.9-t*.7)+cos(g.y*1.1-g.x*1.4+t*.5));vec2 q=g+n*.32;vec2 id=floor(q);vec3 c=vec3(0.);
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec2 o=id+vec2(float(x),float(y));vec4 k=texture2D(cells,(mod(o,dim)+.5)/dim);vec2 d=q-o-.5;float r2=dot(d,d);c+=pal(k.g+h)*k.r*(exp(-r2*8.)*.75+exp(-r2*2.2)*.20)+vec3(k.b*.30)*exp(-r2*14.);}
 vec3 dp=pal(h+.55);c+=dp*.03;float s=dot(normalize(vec3(-n*1.6,1.)),normalize(vec3(.35,.55,.75)));c+=mix(dp,vec3(1.),.5)*(pow(clamp(s,0.,1.),26.)*.55+max(hgt,0.)*.60);c*=1.+hgt*.35;gl_FragColor=vec4((c+HL(q)*.6)*lit,1.);}`,
// TELETEXT: a page of characters, 8 colours, letters and blocks of 2 x 3
`void main(){vec2 g=(vec2(v.x,1.-v.y)-.5)*vec2(1.06,1.08)*pg+pg*.5,id=floor(g),f=fract(g);vec4 k=texture2D(page,(id+.5)/pg);float ch=floor(k.r*255.+.5),m=0.;vec3 q=k.g>.99?mix(vec3(1.),pal(h),air.x):pal(floor(k.g*8.)/8.+floor(h*8.)/8.);q=smoothstep(.35,.8,q/max(max(q.r,q.g),max(q.b,.01)));
 if(ch>=128.){vec2 b=floor(f*vec2(2.,3.));m=mod(floor((ch-128.)/pow(2.,b.x+b.y*2.)+.001),2.);vec2 w=fract(f*vec2(2.,3.));m*=step(.06,w.x)*step(.06,w.y);}else if(ch>32.)m=step(.5,texture2D(font,vec2((ch-32.+(f.x*.94+.03))/96.,f.y)).r);
 if(id.x<0.||id.y<0.||id.x>=pg.x||id.y>=pg.y)m=0.,k*=0.;vec3 c=q*k.b*m*(ch>=128.?.80:1.15)+q*k.a*.22*(1.-m);gl_FragColor=vec4((c+HL(vec2(v.x,v.y)*dim)*.8)*lit,1.);}`,
// PLASMA: slow waves of colour, bent by the squares
`void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,p=(v-.5)*vec2(asp,1.)*3.2;vec3 k=Hi(g-.5);float s=t*.16;p+=k.r*.30*vec2(cos(k.g*6.28),sin(k.g*6.28));
 for(int i=0;i<3;i++){float I=float(i)+1.;p+=vec2(.62*sin(p.y*1.3*I+s*1.7+I*2.1),.55*cos(p.x*1.15*I-s*1.3+I))/I;}
 float a=sin(p.x*1.1+s)+sin(p.y*1.3-s*.8)+sin((p.x+p.y)*.8+s*.6)+sin(length(p)*1.7-s*2.);float b=.5+.5*sin(a*2.6+bass*1.2);
 vec3 c=pal(a*.13+h)*(.07+.34*b*b)+pal(k.g+h+.08)*(k.r*k.r*.80)*(.45+.55*b)+vec3(k.b*.40);c+=pal(a*.13+h+.2)*smoothstep(.05,.0,abs(fract(a*1.1)-.5))*.16;gl_FragColor=vec4((c+HL(g)*.7)*lit,1.);}`,
// STARFIELD: seven sheets of stars coming nearer. Each star is one of the squares
`void main(){vec2 p=(v-.5)*vec2(asp,1.);float an=.12*sin(t*.07);p=mat2(cos(an),-sin(an),sin(an),cos(an))*p;vec3 c=vec3(0.);vec2 np=p*2.2+vec2(t*.02,0.);float n=sin(np.x*1.7+sin(np.y*2.1+t*.05)*1.3)+sin(np.y*1.9-sin(np.x*1.3-t*.04)*1.6);
 c+=pal(h+n*.06)*.055*(1.2+n)+pal(h+.3)*.04*exp(-dot(p,p)*7.)*(1.+bass);
 for(int i=0;i<7;i++){float I=float(i),z=fract(I/7.-t*.030),far=smoothstep(1.,.72,z)*smoothstep(.02,.14,z),sc=1.4+z*11.;vec2 q=p*sc+vec2(I*3.7+.5,I*5.3+.5),id=floor(q),f=fract(q)-.5;vec4 k=texture2D(cells,(mod(id,dim)+.5)/dim);vec2 j=vec2(hash(id+I*7.),hash(id+I*7.+31.))*.5-.25;vec2 d=f-j;float r=length(d),tw=.75+.25*sin(t*3.+hash(id)*40.),e=k.r*tw;
  float sz=.060+.05*e;vec3 q3=mix(pal(k.g+h),vec3(1.),.30);c+=far*q3*(smoothstep(sz,sz*.35,r)*(.12+1.1*e)+e*.012/(r*r*3.+.02)*smoothstep(.5,.2,r)+k.b*(smoothstep(.022,.0,abs(d.x))+smoothstep(.022,.0,abs(d.y)))*smoothstep(.36,.0,r)*.8);}
 gl_FragColor=vec4((c+HL((v-.5)*vec2(asp,1.)/cell+dim*.5)*.55)*lit,1.);}`,
// MOSAIC: a square splits in 4, then 16, where it is busy, and joins up again where it is calm
`float bx(vec2 p,float r,float w){vec2 a=abs(p)-r;return smoothstep(w,-w,max(a.x,a.y));}
void main(){vec2 g=(v-.5)*vec2(asp,1.)/cell+dim*.5,id=floor(g),f=fract(g);vec3 c=vec3(0.);if(id.x>=0.&&id.y>=0.&&id.x<dim.x&&id.y<dim.y){vec4 k=texture2D(cells,(id+.5)/dim);
 float bz=(Hi(id+vec2(1.,0.)).r+Hi(id-vec2(1.,0.)).r+Hi(id+vec2(0.,1.)).r+Hi(id-vec2(0.,1.)).r)*.25*k.r*1.5+k.b*.5+(hash(id*3.1)-.5)*.16,s1=smoothstep(.20,.34,bz),s2=smoothstep(.42,.58,bz);
 vec2 a=floor(f*2.),b=floor(f*4.);float m=bx(f-.5,.46,.012);m*=mix(1.,bx(fract(f*2.)-.5,.5-.075*s1,.02),s1);m*=mix(1.,bx(fract(f*4.)-.5,.5-.10*s2,.035),s2);
 float h1=hash(id+a*.37+.1)-.5,h2=hash(id+b*.29+.7)-.5,fl=1.+s1*.55*sin(t*1.3+h1*30.)*.6+s2*.7*sin(t*2.6+h2*40.)*.7;vec3 q=pal(k.g+h+h1*.22*s1+h2*.25*s2);
 c=m*(q*(.04+k.r*.88*fl)+vec3(k.b*.45)*(.6+.8*h2));}gl_FragColor=vec4((c+HL(g)*step(0.,id.x)*step(id.x,dim.x-1.)*step(0.,id.y)*step(id.y,dim.y-1.))*lit,1.);}`,
// KALEIDOSCOPE: a wedge of the grid, mirrored round and turning
`void main(){vec2 p=(v-.5)*vec2(asp,1.);float r=length(p),a=atan(p.y,p.x)+t*.035,w=6.28318/8.;a=abs(mod(a,w)-w*.5);vec2 q=vec2(cos(a),sin(a))*r;float tw=t*.05;q=mat2(cos(tw),-sin(tw),sin(tw),cos(tw))*q*(7.4+.5*sin(t*.11))+vec2(t*.11,t*.07);
 vec2 id=floor(q),f=fract(q)-.5;vec4 k=texture2D(cells,(mod(id,dim)+.5)/dim);float sh=hash(mod(id,dim)+.3),d1=max(abs(f.x),abs(f.y))-.42,d2=(abs(f.x)+abs(f.y))-.52,d3=length(f)-.40,d=sh<.34?d1:sh<.67?d2:d3,e=k.r;vec3 c1=pal(k.g+h),c2=pal(k.g+h+.16);
 vec3 c=c1*smoothstep(.02,-.02,d)*(.09+.85*e)+c2*smoothstep(.035,.0,abs(d))*(.10+.8*e)+c2*smoothstep(.03,.0,abs(d+.17))*.75*e*e+vec3(k.b*.6)*smoothstep(.35,.0,length(f));
 c*=smoothstep(.95,.35,r)*.45+.55;c+=pal(h+r)*.02/(abs(r-.03-.02*bass)+.05)*.35;gl_FragColor=vec4((c+HL((v-.5)*vec2(asp,1.)/cell+dim*.5)*.6)*lit,1.);}`];
