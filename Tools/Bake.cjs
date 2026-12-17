// Regenerate the original circuit, rock formations, turbine jets and pilots with Node.js.
const fs=require('fs'),path=require('path'),zlib=require('zlib');
const out=path.join(__dirname,'../Content/Circuit');
fs.mkdirSync(out,{recursive:true});
let vertices=[],groups=[];
const {sin,cos,abs,PI,sqrt,min,max,pow,floor,exp,atan2}=Math,TAU=2*PI;
const clamp=(x,a=0,b=1)=>max(a,min(b,x)),mix=(a,b,t)=>a+(b-a)*t,sm=x=>(x=clamp(x),x*x*(3-2*x)),mod=(x,n)=>(x%n+n)%n;
const add=(a,b,k=1)=>[a[0]+b[0]*k,a[1]+b[1]*k,a[2]+b[2]*k],sub=(a,b)=>add(a,b,-1),mul=(v,k)=>[v[0]*k,v[1]*k,v[2]*k],dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],unit=a=>mul(a,1/(sqrt(dot(a,a))||1)),lerp=(a,b,t)=>add(a,sub(b,a),t);
const X=[1,0,0],Y=[0,1,0],Z=[0,0,1],O=[0,0,0];
let seed=948112;function rand(a=0,b=1){seed=(Math.imul(1664525,seed)+1013904223)>>>0;return mix(a,b,seed/4294967296)}
function basis(f,roll=0){f=unit(f);let r=unit(cross(Y,f)),u=cross(f,r);return [add(mul(r,cos(roll)),u,sin(roll)),add(mul(u,cos(roll)),r,-sin(roll)),f]}
const local=(p,b,x,y,z)=>add(add(add(p,b[0],x),b[1],y),b[2],z);

const tint=(c,v)=>mul(c,v);
function tri(a,b,c,col,k=0,n=unit(cross(sub(b,a),sub(c,a)))){
 for(let p of [a,b,c]){vertices.push(p[0],p[1],p[2],...(p.groundN||n),...(p.groundColor||col),k)}
}
function quad(a,b,c,d,col,k=0){tri(a,b,c,col,k);tri(a,c,d,col,k)}

// Repeatable, non-periodic domain distortion. UVs and mineral colors are
// functions of the same world position on both sides of every chunk seam.
function hash(x,y,key){
 let t=Math.imul(x,1597334677)^Math.imul(y,3812015801)^Math.imul(key,1117695901);
 t=Math.imul(t^(t>>>16),0x7feb352d);t=Math.imul(t^(t>>>15),0x846ca68b);
 return ((t^(t>>>16))>>>0)/2147483648-1
}
function field(x,y,k){
 let a=floor(x),b=floor(y),u=sm(x-a),v=sm(y-b);
 return mix(mix(hash(a,b,k),hash(a+1,b,k),u),mix(hash(a,b+1,k),hash(a+1,b+1,k),u),v)
}
function mesh(){
 let sections=new Map();
 for(let i=0;i<vertices.length;i+=30){
 let type=vertices[i+9];
 if(!sections.has(type))sections.set(type,[]);
 let sec=sections.get(type),n=vertices.slice(i+3,i+6);
 if(dot(n,n)<.1)continue;
 let axis=n.map(Math.abs),big=axis.indexOf(Math.max(...axis)),u=big===0?2:0,v=big===1?2:1;
 let scl=[6,31,15.72,2.36,3.08,5,5,5,1,1][type];
 // Offset each rock UV island by whole tile counts. This maintains
 // half-precision texture accuracy even on the far side of the circuit.
 let resetU=type===2?Math.round(vertices[i+u]/scl/6)*6:0;
 let resetV=type===2?Math.round(vertices[i+v]/scl/6)*6:0;
 for(let j=0;j<3;j++){
 let k=i+10*j;
 let p=vertices.slice(k,k+3),col=vertices.slice(k+6,k+9);
 let a=p[u],b=p[v];
 if(type===1)n=vertices.slice(k+3,k+6);
 if(type===1||type===2){
    let ground=type===1;
    let x=p[0]+p[1]*.472,z=p[2]+p[1]*.86;
    let basin=field(x*.015,z*.015,50),bars=field(x*.083,z*.079,45),grit=field(x*.23,z*.23,71);
    let layer=field(x*.029+z*.014,p[1]*.174+basin*.43,110);
    let fade=ground?1.+.059*basin+.07*bars+.038*grit:.98+.085*basin+.065*bars+.036*grit+.111*layer;
    let tint0=ground?.085*basin-.073*bars:.142*basin+.071*layer-.083*bars;
    col=[col[0]*fade,col[1]*(fade-tint0*.55),col[2]*(fade-tint0)];

    if(ground){
       // Bounded directional warp. The V gradient is also used by Race.cpp
       // for a seamless tangent frame under the normal map.
       let X=p[0],Z=p[2];
       a=.867*X-.51*Z+3.66*sin(.051*X+.024*Z)+1.04*sin(.073*Z-.039*X)+.29*sin(.22*Z+.139*X);
       b=.51*X+.867*Z+3.21*sin(.045*Z-.031*X)+1.21*sin(.074*X+.033*Z)+.236*sin(.153*X-.19*Z);
    }else{
    let a0=a,b0=b;
    a+=.33*(field(a0/47,b0/47,71)*11.2+field(a0/12,b0/12,77)*2.53+field(a0/5.2,b0/5.2,93)*.49);
    b+=.225*(field(a0/37,b0/37,87)*8.81+field(a0/10,b0/10,80)*2.12+field(a0/4.8,b0/4.8,12)*.42);
    }
 }
 sec.push(p[2],p[0],p[1],-n[2],-n[0],-n[1],a/scl-resetU,b/scl-resetV,...col)
 }
 }
 // Blend only compatible face normals, leaving narrow shelves and ledges sharp.
 for(let key of groups.length>=50?[0,3,4,5]:[2]){
 let buf=sections.get(key);if(!buf)continue;
 let sets=new Map();
 for(let i=0;i<buf.length;i+=11){
 let k=[buf[i],buf[i+1],buf[i+2]].map(a=>Math.round(a*1000)).join('/');
 let set=sets.get(k);if(!set){set=[];sets.set(k,set)}
 set.push([i,[buf[i+3],buf[i+4],buf[i+5]],[buf[i+8],buf[i+9],buf[i+10]]]);
 }
 for(let set of sets.values())for(let [i,n,c] of set){
 let land=groups.length<50;
 let normal=mul(n,land?0:1.35),color=mul(c,land?0:2),w=land?0:2;
 for(let [,other,tint0] of set){
 let h=dot(n,other);if(h<(land?.245:.88))continue;
 if(land)h=1.;
 normal=add(normal,other,h);if(groups.length<50){color=add(color,tint0,h);w+=h;}
 }
 let u=unit(normal);for(let j=0;j<3;j++){buf[i+3+j]=u[j];buf[i+8+j]=color[j]/w}
 }
 }
 // Share vertices inside each rock or sand texture island. Never weld
 // different projections, discontinuous hard edges or vehicle components.
 for(let kind of [1,2]){
    const source=sections.get(kind);if(!source)continue;
    const lookup=new Map(),points=[],indices=new Uint32Array(source.length/11);
    for(let i=0;i<source.length;i+=11){
       let tag='';
       for(let j=0;j<11;j++)tag+=Math.round(source[i+j]*(j<3?2500:j<6?130:j<8?8000:250))+',';
       let key=lookup.get(tag);
       if(key===undefined){key=points.length/11;lookup.set(tag,key);for(let j=0;j<11;j++)points.push(source[i+j])}
       indices[i/11]=key;
    }
    sections.set(kind,{points:new Float32Array(points),indices});
 }
 for(let [kind,verts] of sections)if(!verts.indices)sections.set(kind,new Float32Array(verts));
 groups.push(sections);vertices=[];return {}
}
const world=[X,Y,Z];
function box(p,w,h,d,c,k=0,b=world){
 let q=[];for(let i=0;i<8;i++)q.push(local(p,b,i&1?w/2:-w/2,i&2?h/2:-h/2,i&4?d/2:-d/2));
 for(let [a,m,l,r] of [[0,1,3,2],[4,6,7,5],[0,4,5,1],[2,3,7,6],[0,2,6,4],[1,5,7,3]])quad(q[a],q[m],q[l],q[r],c,k)
}
function tube(p,q,r,s,c,k=0,m=10,cap=true){
 let z=unit(sub(q,p)),x=unit(cross(abs(z[1])>.97?Z:Y,z)),y=cross(z,x),a=add(p,x,r),b=add(q,x,s);
 for(let i=1;i<=m;i++){
 let t=TAU*i/m,u=add(mul(x,cos(t)),y,sin(t)),d=add(p,u,r),e=add(q,u,s);
 quad(a,b,e,d,c,k);if(cap){tri(p,a,d,c,k);tri(q,e,b,c,k)}a=d;b=e;
 }}
const black=[.076,.097,.125],iron=[.23,.265,.29],metal=[.54,.58,.59],cream=[.98,.915,.75],red=[1,.236,.045],gold=[1,.67,.08],blue=[.08,.78,.83],ice=[.52,1,1],white=[1,1,1];
const L=6000, laps=3, end=L*laps;
const frames=[];
function heading(s){let t=TAU*s/L;return t+.45*sin(4*t)-.27*sin(8*t)-.067*sin(10*t)+.08*sin(6*t)}
function height(s){let t=TAU*s/L;return 20*sin(2*t)*sin(2*t)+42*sin(3*t)**2+11*sin(7*t)**2+4*sin(13*t)**2}
function slot(s){s=mod(s,L);return max(sm((s-950)/430)*sm((2430-s)/410),sm((s-3030)/540)*sm((4600-s)/440),.55*sm((s-4960)/220)*sm((5660-s)/260))}
function width(s){return 41-21*slot(s)+3*sin(s*.009)}
let trackPoint=[0,0,0];
for(let s=0;s<=L;s++){
 let a=heading(s);trackPoint[1]=height(s);frames.push({p:trackPoint,r:[cos(a),0,-sin(a)]});
 trackPoint=add(trackPoint,[sin(heading(s+.5)),0,cos(heading(s+.5))]);
}
function point(s,x=0,y=0){
 s=mod(s,L);let i=floor(s),t=s-i,h=frames[i],j=frames[i+1],p=lerp(h.p,j.p,t);
 p[0]+=x*mix(h.r[0],j.r[0],t);p[2]+=x*mix(h.r[2],j.r[2],t);p[1]+=y;return p
}
function along(s,x=0){return unit(sub(point(s+1,x),point(s-1,x)))}
const sand=[.965,.77,.535],stone=[.78,.437,.257],ochre=[.92,.57,.318],chalk=[.99,.81,.584];
const obstacles=[[560,-13,6],[795,13,7],[1120,-3,5],[1790,10,5],[2520,15,9],[2660,-12,8],[2870,3,6],[3395,-12,5],[3930,9,5],[4550,-9,6],[4850,14,7],[5200,-3,6],[5520,13,6]];
const pads=[[300,0],[691,-6],[1040,11],[1510,-7],[2050,6],[2360,0],[2800,-15],[3260,9],[3820,-5],[4290,7],[4700,8],[5140,10],[5600,-8]];
const jumps=[870,2450,4650];
// Distant rocks use connected terraces and branching flutes rather than
// enlarged fragments from the track. The wider base catches slumped debris.
function massif(p,r,h,baseColor){
 const id=seed&65535,rotation=rand(0,TAU),cx=cos(rotation),sz=sin(rotation);
 const district=field(p[0]/277,p[2]/277,614),type=floor(rand(0,6));
 const remote=r>=60;
 const slender=type===1||type===3;
 const high=type===1?1.17:type===2?.72:type===4?.84:1;
 h*=high;
 const color=lerp(baseColor,[.815,.559,.409],.38+.24*district);
 const base=lerp(color,[.685,.568,.542],remote?.255:.044);
 // The track doubles back. Keep even the widest aprons away from
 // every drivable section and the grandstands.
 let clearance=Infinity;
 for(let t=0;t<L;t+=12){
    let q=frames[t].p;
    const dist=(p[0]-q[0])**2+(p[2]-q[2])**2;
    if(dist<240*240)clearance=min(clearance,sqrt(dist)-(min(t,L-t)<140?74:width(t)+6))
 }
 if(clearance<14)return;
 const reach=min(1,clearance/(r*1.96));
 r*=reach;
 h*=.66+.34*reach;
 const aspect=rand(.61,1.)*(type===4?.71:1);
 const strike=rand(-.08,.08),lean=rand(-.121,.11),capHeight=rand(.062,.14);
 const esc=rand(.39,.64),crack=rand(.09,.23),phase=rand(0,TAU);
 const capRock=.93+rand(.043,.124);
 // Each horizontal course has its own depth and relief, shared across the
 // jointed lobes. Two close rows define the hard lips over soft shale.
 const beds=[];
 for(let f=rand(.18,.25);f<.91;f+=rand(.091,.195))
    beds.push({f,span:rand(.014,.042),set:rand(.025,.102),tone:rand(-.088,.061)});
 const shape=(x,y,z)=>add(p,[cx*x-sz*z,y,sz*x+cx*z]);
 const lip=1-capHeight;
 const fade=rand(.79,1.09);
 function bastion(ox,oz,radius,top,w,d,axis,k,main){
   const slices=main?(remote?43:40):19;
   const levels=[0,.15,.30,.385,.501,.64,.707,.799,.865,.962,.992,1];
   if(main)for(let b of beds)levels.push(b.f-b.span,b.f,b.f+b.span*.47);
   levels.push(lip-.023,lip,lip+.017);
   levels.sort((a,b)=>a-b);
   const rows=levels.filter((v,i)=>!i||v-levels[i-1]>.003);
   let prev,prevTone;
   const ct=cos(axis),st=sin(axis),cut=rand(-.28,.68),slope=rand(-.092,.093);
   const angular=rand(2.6,5.3),wide=rand(.63,.89);
   for(let j=0;j<rows.length;j++){
     let f=rows[j],row=[],light=[];
     for(let i=0;i<slices;i++){
       let a=TAU*i/slices,u=cos(a),v=sin(a);
       let sx=u/(abs(u)**angular+abs(v)**angular)**(1/angular),sy=v/(abs(u)**angular+abs(v)**angular)**(1/angular);
       const long=field(u*1.9+.38*f,v*1.94-.27*f,k+1);
       const fiss=field(u*4.19+.541*f,v*4.53+.37*f,k+3);
       const detail=field(u*9.68+f*2.4,v*9.11+f*3.41,k+18);
       const trench=sm(1-abs(fiss+.112*detail)*3.61);
       const crown=sm((f-.665)/.335);
       // Differential retreat produces broken fins and broad flat summits,
       // including asymmetrical stepped shoulders, spurs and saddle notches.
       let shoulder=sm((sx+sy*.31-cut+.19*fiss)*4.2),loss=0;
       if(type===0||type===4)loss=.04*long+.014*detail+.056*trench;
       if(type===1)loss=.21*shoulder+.097*trench+.031*detail;
       if(type===2)loss=.18*abs(sy)+.064*long+.041*detail;
       if(type===3)loss=.133*sm((.36-abs(sx+.18*sy))*3.38)+.09*long+.125*trench;
       if(type===5)loss=.24*shoulder+.02*long+.035*fiss;
       if(!main)loss=.67*loss+.047*detail;
       const t=f*(1-crown*loss);
       let scale=wide+(1.15-wide)*(1-sm((t-.105)/esc));
       if(slender&&main)scale*=1-.44*sm((t-.34)*2.47);
       if(type===2)scale*=1-.25*t;
       let recess=0,tone=0;
       for(let bed of beds){
         const q=(t-bed.f)/bed.span;
         scale-=bed.set*.53*sm((q+.98)*.6);
         recess+=bed.set*sm(1-abs(q+.39));
         tone+=bed.tone*sm((q+1)*.68);
       }
       const ledge=sm((t-lip+.021)*26);
       const ribs=1-sm((t-.78)*4);
       scale+=(.062+.019*long)*ledge-.107*sm((f-.95)*21);
       scale*=1+.224*long+.086*fiss+.045*detail-trench*crack*(.56+.44*ribs);
       scale=max(.116,scale-recess);
       let radial=radius*scale;
       let x=sx*radial*w,z=sy*radial*d;
       let gx=ox+x*ct-z*st+lean*r*t,gz=oz+z*ct+x*st;
       let slant=top*h*(.014*long+.008*fiss+.006*detail+slope*.29*sy);
       let wave=1.26*sin(phase+gx*.053+gz*.028)+.53*sin(gz*.18+.08*gx+phase);
       let y=top*h*t+min(1,f*2.4)*(slant+strike*gx+wave);
       row.push(shape(gx,y,gz));
       let mineral=.98+.049*sin(y*.211+.5*district)+.027*sin(y*.517+phase)+.042*long+.027*detail;
       light.push(clamp((.687+.329*sm(t/.49))*(min(1.12,max(.83,1+tone))+ledge*(capRock-.935)-1.36*recess-.212*trench)*mineral,.48,1.17));
     }
     if(prev)for(let i=0;i<slices;i++){
       let l=(i+1)%slices;
       const shade=.25*(light[i]+light[l]+prevTone[i]+prevTone[l]);
       let col=tint(base,shade*fade);
       quad(prev[i],prev[l],row[l],row[i],col,2);
     }
     prev=row;prevTone=light
   }
   // Close the summit with a stepped inset, avoiding a single sharp apex.
   let center=mul(prev.reduce((a,b)=>add(a,b),[0,0,0]),1/slices);
   center[1]=mix(center[1],max(...prev.map(v=>v[1])),.42);
   let inner=prev.map((v,i)=>add(lerp(v,center,.42),Y,r*.018*hash(i,0,k)));
   for(let i=0;i<slices;i++){
     let l=(i+1)%slices;
     quad(prev[i],prev[l],inner[l],inner[i],tint(base,1.07),2);
     tri(inner[i],inner[l],center,tint(base,1.02),2);
   }
 }
 bastion(0,0,r,1,type===4?1.29:1,aspect,0,id,true);
 // Erosion leaves outlying towers attached at the foot of the escarpment.
 const wings=remote?2:type===1?1:2;
 for(let j=0;j<wings;j++){
   let a=phase+j*2.73,dx=cos(a),dz=sin(a),q=rand(.38,.65);
   let rise=clamp((slender?.69:.578)+rand(-.19,.274),.32,.952);
   bastion(r*dx*q,r*dz*q*aspect,r*rand(.29,.5),rise,1.04,rand(.53,.81),a,id+71+j*49,false)
 }
}
function rock(p,r,h,c,detail=1){
 // Preserve the layout RNG even if the geometry budget or fracture count changes.
 let count0=detail?23:4,m0=detail?23:7,save=seed;
 for(let i=0;i<2+m0+count0*(1+2*m0);i++)rand();
 let next=seed;seed=save;
 const small=!detail,far=r>18,under=r>48&&h<50;
 if(far&&!under){massif(p,r,h,c);seed=next;return}
 const m=small?(r<.9?9:r<1.92?13:18):under?32:far?27:38;
 const count=small?(r<.9?5:r<1.92?7:10):under?15:far?24:39;
 const theta=rand(0,TAU),k=seed&65535,style=floor(rand(0,5)),exponent=rand(1.74,4.76);
 let a0=rand(.66,1.16),b0=rand(.66,1.17),tilt=rand(-.32,.32),bend=rand(-.25,.25);
 if(under){a0=1;b0=1;tilt=bend=0}
 if(!far&&!small){a0=rand(.85,.99);b0=rand(.84,.99);tilt*=.61;bend*=.67}
 const bank=under?0:rand(-.19,.21)*(small?1:.42),strike=rand(.1,TAU),cap=rand(.59,.85);
 let mineral=rand(-.09,.085),color=add(c,[.87,1.08,1.04],mineral),phase=rand(0,4),freq=rand(4.2,8.7);
 const lopsided=rand(.04,.155),shoulder=rand(.31,.74),bevel=rand(.12,.37);
 let last,prevTone;
 for(let j=0;j<count;j++){
    let f=j/(count-1);
    // Denser rings roll over the exposed crown. Some pieces split along a
    // tilted bed while others have convex, worn faces and undercut corners.
    if(!under)f=1-(1-f)**1.24;
    let scale;
    if(small){
      const body=1-abs((f-shoulder)/(f>shoulder?1-shoulder:shoulder))**(2+style*.48);
      scale=(.6+.4*sqrt(max(0,body)))*(1-.28*f)-.23*sm((f-1+bevel)/bevel);
      if(style===2)scale+=.18*sm((f-.46)*8)-.11*sm((f-.63)*6);
      if(style===3)scale+=.13*(1-f)-.21*f;
    }else{
      scale=[1-.51*f,1-.32*f+.16*sm((f-cap)*13),.99-.16*f-.49*sm((f-.71)*4),1-.45*sqrt(f),.94+.111*cos(f*4.8)][style];
      scale*=1-(far?.161+.17*(style%2):.28+.22*(style%2))*sm((f-.86)/.14);
      if(!far)scale=mix(1.,scale,sm(f*3));
    }
    if(under)scale=.94-.16*f;
    const erosion=field(f*5,0,k),layer=field(f*12,3,k);
    const row=[],tones=[];
    for(let i=0;i<m;i++){
       let a=TAU*i/m,cs=cos(a),sn=sin(a),ct=cos(a-strike),st=sin(a-strike);
       let taper=pow(abs(cs)**exponent+abs(sn)**exponent,-1/exponent);
       let lobe=field(1.71*cs+.39*f,1.81*sn+.28*f,k+17);
       let facet=field(3.74*cs+1.42*f,4.41*sn+f,k+7);
       let fine=field(7.73*cs+f*7,7.23*sn+f*5,k+226);
       let beds=f*freq+phase+.15*lobe+.05*facet;
       let notch=sm((.139-abs(mod(beds,1)-.5))/.139);
       let split=sm(1-abs(st+f*.22-.08+facet*.07)*5.69)*sm(.12+ct*.8);
       let shape=scale*(1+erosion*.054+layer*.043+lopsided*lobe+.067*facet+.025*fine);
       shape*=1.-(small?.11:.195)*split-(small?.038:.077)*notch;
       let dist=r*max(.069,shape)*taper;
       let x=a0*cs*dist+r*f*tilt,z=b0*sn*dist+r*f*bend;
       let crown=far?.28+.54*(1-sm((f-.69)*3.25)):1;
       let y=f+crown*((.017*lobe+.009*facet+.003*fine)+f*(bank*ct+.025*facet));
       if(j===0)y=under?.009*lobe:min(0,y);
       row.push(add(p,[cos(theta)*x-sin(theta)*z,h*y,sin(theta)*x+cos(theta)*z]));
       tones.push((.78+.24*sm(f*2.8))*(.99+.043*erosion+.037*layer-.128*notch-.222*split+.034*facet+.026*fine));
    }
    if(last)for(let i=0;i<m;i++){
        let l=(i+1)%m,shade=(tones[i]+tones[l]+prevTone[i]+prevTone[l])*.25;
        quad(last[i],last[l],row[l],row[i],tint(color,shade),2);
    }
    if(j===count-1||(!j&&under)){
      let center=add(p,[r*f*(cos(theta)*tilt-sin(theta)*bend),h*(f+(j?(far?.004:.015):0)),r*f*(sin(theta)*tilt+cos(theta)*bend)]);
      for(let i=0;i<m;i++)tri(row[i],row[(i+1)%m],center,tint(color,j?1.02:.69),2)
    }
    last=row;prevTone=tones;
 }
 seed=next
}
function canyon(s,side){
 s=mod(s,L);
 let p=slot(s),w=width(s),run=(dist,key)=>field(s/dist,side*13,key);
 let shelf=run(78,3),wear=run(34,98),fault=run(16,81),crown=run(71,37),ridge=run(33,61);
 let h=(16+p*78)*(.94+.29*crown+.136*ridge+.073*fault+.016*run(6,8));
 let d=w+3+30*(1-p)+11*(1+wear)+3.5*run(13,5),out=[];
 let base=1.25*run(24,66),cap=.7+.2*run(55,51),tilt=run(100,117);
 for(let i=0;i<66;i++){
 let t=i/64,f=t+t*(1-t)*(.29*run(73,196)+.072*field(s/36+8*side,t*6,84));
 let bed=field(s/58+side*377,t*16,30),block=field(s/18+side*76,t*5,91);
 let groove=field(s/6+side*28,t*7,117),flute=field(s/11+side*9+t*.7,t*1.4,21);
 let talus=sm(f*6),roof=sm((f-cap)*19),spur=sm((f-.85)*7.);
 let seam=field(s/66+side*300,t*28,233);
 let x=3+7*talus+tilt*10*f+3.5*bed+4.1*block+1.32*groove+4.6*flute+5.*shelf*roof+9*spur+1.47*seam;
 let y=i===0?-6:h*(.91*f+.09*f**1.8)+base+.31*groove+.61*block+.28*bed;
 // Thinner beds split near exposed faces. Deposits intersect oblique faults.
 let sediment=f*21+run(92,201)*.83+run(40,214)*.21;
 let bedFrac=mod(sediment,1),ledge=(bedFrac-.5)*1.17+sm((bedFrac-.6)*2.5);
 let fracture=pow(max(0,1-abs(field(s/21+side*27,t*.99,352))*5),2);
 x+=ledge*(.51+.41*run(58,404))+fracture*(2.+2.8*talus)+1.07*field(s/10+side*75,t*27,91);
 // Broad buttresses follow the bedding but vertical channels cut through it.
 let seamFace=field(s/12+side*731+t*1.21,t*1.98,337)+.16*groove;
 let channel=sm(1-abs(seamFace)*4.47);
 let joints=field(s/4.7+side*36+t*.84,t*2.5,463);
 let ravine=sm(1-abs(joints)*3.64);
 let lamina=field(s/34+side*18+f,t*58+.23*wear+.14*groove,512);
 let rind=field(s/2.72+side*78,t*32,518);
 let overhang=sm((field(s/24+side*103,t*4.1,334)-.05)*3.6);
 x+=channel*(2.7+2.2*p)+ravine*1.43+lamina*.63+rind*.43+1.7*joints-4.35*overhang;
 // Joint sets split blocks off below a persistent hard upper bed.
 const bedding=t*7.7+.31*run(71,86)+.135*run(30,27);
 let cut=sm((.173-abs(mod(bedding+.071*groove,1)-.39))/.173);
 const recess=sm((field(s/17+t*.27,t*1.4,758)+.22)*1.9);
 x+=recess*cut*1.73+.95*field(s/4.3+side*16,t*4,777);
 y+=.29*recess*cut;
 y+=.19*rind+.108*lamina+.43*channel;
 if(i===65){x=65;y=h*.81}
 let v=point(s,(d+max(-1.,x))*side,y);
 v.cavity=1-.146*channel-.084*ravine-.032*lamina+.046*overhang-.147*recess*cut;
 out.push(v)
 }return out
}
// A full-width strip. All ground attributes are derived from physical position
// and the same periodic track frame, including at the 120 m batch boundaries.
function sandSample(s,x){
 s=mod(s,L);
 let p=point(s,x),X=p[0],Z=p[2];
 let w=width(s),bank=sm((abs(x)-w*.79)/(.34*w+6)),d=sm((abs(x)-w-1)/18);
 const edge=sm((min(s,L-s)-118)/27);
 const bed=field(X*.036,Z*.029,41),grain=field(X*.132,Z*.15,163);
 let h=.043*bed+.035*grain+.018*field(X*.24,Z*.237,188);
 // Shallow wind drifts meet rubble fans outside the drivable corridor.
 h+=edge*(bank*(.29+.134*bed+.146*field(X*.065,Z*.074,650))+
    d*(1.62+1.07*field(X*.027,Z*.038,8)+.62*field(X*.094,Z*.103,24)));
 h-=14*sm((abs(x)-101)/30);
 p[1]+=h;
 return p
}
function sandRow(s){
 const span=[-131,-105,-87,-74,-64,-56,-50,-46.5];
 for(let j=-30;j<30;j++)span.push((j+.5)*1.5);
 span.push(46.5,50,56,64,74,87,105,131);
 return span.map(x=>{
    const p=sandSample(s,x);
    let across=sub(sandSample(s,x+.69),sandSample(s,x-.69)),along=sub(sandSample(s+.83,x),sandSample(s-.83,x));
    p.groundN=unit(cross(across,along));
    let xx=p[0],zz=p[2];
    let drift=field(xx*.034+zz*.017,zz*.095,22);
    let rust=sm((abs(x)-width(mod(s,L))*.56)/18);
    let f=.979+.031*drift+.026*field(xx*.023,zz*.018,416)-.053*rust;
    p.groundColor=tint(sand,f);
    return p
 })
}
function sandSheet(s0){
 let a=sandRow(s0);
 for(let s=s0+2;s<=s0+120;s+=2){
    let b=sandRow(s);
    for(let j=1;j<a.length;j++)quad(a[j-1],a[j],b[j],b[j-1],sand,1);
    a=b;
 }
}
function flag(s,side,tall=12){
 const w=width(s)+1,b=basis(along(s)),p=point(s,w*side,-.65),up=add(p,Y,tall),top=add(up,b[0],-side*3.2);
 tube(p,up,.161,.096,iron,3,12);tube(up,top,.122,.085,metal,3,10);
 const cloth=(u,v)=>local(up,b,-3.18*side*u,-tall*(.037+(.68-.159*u)*v),u*.34*v+.187*v*sin(u*9+v*6+s*.53)+v*.18);
 for(let i=0;i<8;i++)for(let j=0;j<26;j++){
    let u=i/8,v=j/26,k=(i+1)/8,l=(j+1)/26;
    let band=j===5||j===8||j===11;
    let color=band&&i>0&&i<7?cream:j===0||j===25?iron:side===1?[.92,.181,.053]:[.034,.325,.376];
    quad(cloth(u,v),cloth(k,v),cloth(k,l),cloth(u,l),color,0)
 }
 for(let i=0;i<3;i++)tube(add(p,Y,1.02+i*.69),add(p,Y,1.44+i*.69),.242,.226,metal,3,9);
 tube(up,add(up,Y,.6),.18,.18,gold,6,9)
}
function arch(s,start=false){
 let w=width(s)+3,b=basis(along(s)),at=(x,y,z=0)=>local(point(s),b,x,y,z),h=start?19:15;
 for(let side of [-1,1]){
 let a=at(w*side,-3),p=at((w-4)*side,h);
 tube(a,p,2.3,1.5,iron,3,24);tube(at(w*side,0),at((w-1.5)*side,6),2.7,2.3,red,4,24);
 box(at((w-4.6)*side,h-3,-1.48),1.2,7,.4,ice,6,b);
 for(let i=0;i<4;i++)box(at((w-4)*side,h+2+i*.7),3-.5*i,.38,2.9,metal,3,b)
 }
 for(let side of [-1,1]){
    let a=at(w*side,-3),p=at((w-4)*side,h);
    for(let j=0;j<8;j++){
       let f=.186+j*.099,r=2.398-.777*f;
       tube(lerp(a,p,f),lerp(a,p,f+.018),r,r,metal,3,18)
    }
    tube(at((w-2)*side,5,1.3),at((w-13)*side,h,1.3),.72,.38,metal,3,10);
    for(let j=0;j<6;j++)box(at((w-4.08)*side,h-6.1+j*1.104,-1.788),1.25,.115,.21,iron,3,b);
    tube(at((w-4)*side,h+2),at((w-4)*side,h+8),.136,.086,iron,3,9);
    tube(at((w-4)*side,h+8),at((w-4)*side,h+8.52),.173,.146,red,7,9)
 }
 for(let j=-floor(w/3)+2;j<=floor(w/3)-2;j++){
   tube(at(j*3-1.5,h+1.59),at(j*3,h+2.84),.128,.138,metal,3,7);
   tube(at(j*3,h+2.84),at(j*3+1.5,h+1.59),.138,.128,metal,3,7);
 }
 tube(at(-w+4,h+2.84),at(w-4,h+2.84),.204,.204,iron,3,10);
 box(at(0,h),w*2-4,2.6,2.9,black,3,b);box(at(0,h+1.38),w*2-4,.4,3.1,red,4,b);
 for(let i=-floor(w/3)+2;i<=floor(w/3)-2;i++){
 box(at(i*3,h-1.34),2.69,.24,2.1,ice,6,b);
 if(start){for(let j=0;j<2;j++)box(at(i*3+(j-.5)*1.5,h+.61-j*1.25,-1.47),1.49,1.22,.08,cream,0,b)}
 else box(at(i*3,h,-1.46),2.3,.42,.09,gold,6,b)
 }}
function stands(s,side){
 const b=basis(along(s)),at=(x,y,z=0)=>local(point(s),b,x*side,y,z);
 const team=mod(s+side*40,120)===20?[.071,.442,.473]:[.832,.195,.056];
 const stonework=[.59,.47,.371],canvas=[.91,.784,.581],dark=[.122,.146,.17];
 const lastSeed=seed;
 // Keep every tribune unique, including dress, stance, team pennants and hats.
 seed=(lastSeed^Math.imul(s,13007)^(side*130447))>>>0;
 const clothes=[black,iron,ochre,[.36,.27,.24],cream,[.54,.172,.10],[.16,.25,.33],[.71,.54,.37],team,team,[.648,.707,.695],[.35,.28,.46],gold];
 const skin=[[.86,.612,.421],[.65,.408,.265],[.47,.271,.19],[.933,.736,.563],[.57,.31,.221]];
 const choose=a=>a[floor(rand(0,a.length))];
 for(let i=0;i<7;i++){
   let x=49+i*3,y=2.3*i+.32;
   box(at(x,y-5.6),4,12,39,stonework,0,b);
   box(at(x,y+.47),4.23,.46,39,canvas,0,b);
   box(at(x-2.08,y+.159),.187,.23,39,dark,3,b);
   box(at(x-2.12,y+.335),.138,.047,38,[1,.64,.291],6,b);
   box(at(x+.31,y+1.049),.63,.14,37,iron,3,b);
   for(let j=0;j<37;j++){
     if(j===9||j===27||rand()<.073)continue;
     let z=j-18+rand(-.19,.19),v=x-.48+rand(-.21,.21),scale=rand(.84,1.18);
     let lean=rand(-.19,.069),yaw=rand(-.45,.45),sit=rand()<.18;
     const p=(u,h,w)=>at(v+scale*(u+lean*h+w*yaw),y+.7+scale*(h-(sit?.292:0)),z+scale*(w-u*yaw));
     let jacket=choose(clothes),trousers=choose([black,iron,dark,stonework]),face=choose(skin),hat=rand()<.39,trim=choose([team,cream,dark,gold]);
     const layer=(h,rx,rz)=>Array.from({length:6},(_,l)=>p(rx*cos(TAU*l/6),h,rz*sin(TAU*l/6)));
     let prev;
     for(let [h,u,w,col] of [[.67,.14,.177,jacket],[.845,.166,.202,jacket],[1.292,.143,.278,jacket],[1.387,.105,.129,jacket],[1.419,.089,.089,face],[1.537,.144,.137,face],[1.662,.128,.131,face],[1.717,.049,.067,hat?trim:trousers]]){
       let row=layer(h,u,w);
       if(prev)for(let l=0;l<6;l++)quad(prev[l],prev[(l+1)%6],row[(l+1)%6],row[l],col,0);
       prev=row;
     }
     if(hat)tube(p(0,1.628,0),p(0,1.663,0),.20,.163,trim,0,7,false);
     let pose=rand(),flag=rand()<.048;
     for(let d of [-1,1]){
       let raised=pose>.78||(pose>.49&&d===1)||flag&&d===1;
       const wrist=p(raised?-.28:-.35,raised?rand(1.79,2.12):rand(.853,1.36),d*rand(.24,.43));
       const elbow=p(-.062,raised?1.536:1.03,d*.36);
       tube(p(.01,1.28,d*.19),elbow,.098,.081,jacket,0,5,false);
       tube(elbow,wrist,.078,.061,pose<.3?face:jacket,0,5,false);
       tube(wrist,add(wrist,Y,.112),.067,.05,face,0,5,false);
       const knee=p(sit?-.36:-.042,.405,d*.122);
       tube(p(0,.72,d*.10),knee,.115,.092,trousers,0,5,false);
       tube(knee,p(sit?-.44:rand(-.16,.078),.018+(sit?.29:0),d*.158),.091,.067,trousers,0,5,false);
       if(flag&&d===1){
         let peak=add(wrist,Y,1.15);
         tube(wrist,peak,.018,.014,metal,3,4,false);
         let tail=local(peak,b,.086,.1,.839);
         quad(peak,tail,add(tail,Y,-.353),add(peak,Y,-.475),trim);
       }
     }
   }
   for(let j of [-9,9]){
      for(let step=0;step<5;step++)box(at(x-1.66+step*.6,y-.13+step*.46,j),.605,.47,.97,metal,3,b);
      tube(at(x-2,y+1.084,j+.46),at(x+1,y+3.384,j+.46),.046,.046,cream,3,6);
   }
   for(let rail of [.978,1.53])tube(at(x-1.886,y+rail,-19.5),at(x-1.886,y+rail,19.5),.055,.055,iron,3,7);
   for(let j=-19;j<=19;j+=3.8)box(at(x-1.89,y+1.11,j),.084,.911,.09,iron,3,b);
   for(let j=-16;j<=16;j+=8){
      box(at(x-2.166,y-.31,j),.084,.576,7.87,team,4,b);
      for(let k=-1;k<2;k++){
         let a=at(x-2.24,y-.542,j+k*.45);
         quad(a,add(a,b[2],.24),local(a,b,0,.46,.56),local(a,b,0,.46,.32),cream)
      }
   }
 }
 // Cantilever trusses, scalloped shade sails, light bars and tension cables.
 for(let z of [-18.97,0,18.97]){
    tube(at(68,-2,z),at(70,28,z),.573,.269,metal,3,13);
    tube(at(69,17,z),at(47,24.76,z),.255,.204,dark,3,10);
    tube(at(70,21,z),at(47,24.76,z),.192,.165,metal,3,9);
    tube(at(70,28,z),at(47,24.76,z),.063,.058,iron,3,7);
    for(let j=0;j<9;j++)tube(at(47+j*2.4,24.76-.81*j,z),at(49.4+j*2.4,24.76-.393*(j+1),z),.088,.081,metal,3,6);
    box(at(47,24.49,z),.94,.62,1.34,iron,3,b);
    box(at(47,24.16,z),.87,.151,1.21,cream,6,b);
 }
 const canopy=(i,j)=>at(47+i*2.2,24.84-i*.353-1.28*abs(sin(j*PI/10))+.44*sin(i*.314),j*1.896-18.96);
 for(let j=0;j<20;j++){
   for(let i=0;i<10;i++)quad(canopy(i,j),canopy(i+1,j),canopy(i+1,j+1),canopy(i,j+1),j%10<2||i===0?team:canvas);
   tube(canopy(0,j),canopy(0,j+1),.105,.108,iron,3,7,false);
 }
 seed=lastSeed;for(let j=0;j<7*76;j++)rand();
}
function spire(s,x,h){
 const origin=point(s,x,-7),theta=s*.033,style=mod(floor(s/600)+(x<0?1:0),3);
 const col=[.801,.701,.566],trim=style===0?[.592,.148,.069]:style===1?[.051,.398,.42]:[.849,.434,.099];
 const at=(y,r=0,a=0)=>add(origin,[r*cos(a+theta),y,r*sin(a+theta)],h);
 const turn=(start,end,width,radius,color,k=3,n=40)=>tube(at(start),at(end),width*h,radius*h,color,k,n,false);
 // Stepped reinforced column and exposed service conduits.
 for(let [a,b,r,t,c] of [[0,.17,.158,.119,iron],[.17,.184,.121,.124,metal],[.184,.23,.124,.094,trim],[.23,.695,.094,.067,col],[.69,.724,.081,.091,iron],[.724,.78,.09,.204,iron],[.774,.79,.209,.219,metal],[.79,.803,.22,.22,trim],[.803,.841,.219,.199,col],[.841,.849,.202,.196,metal],[.849,.91,.19,.179,[.039,.135,.186]],[.91,.925,.217,.221,iron],[.925,.942,.221,.199,col],[.942,.95,.2,.161,metal],[.95,.987,.159,.095,trim],[.987,1,.095,.062,iron]])turn(a,b,r,t,c,a===.849?5:c===trim?4:3);
 for(let j=0;j<9;j++)turn(.242+j*.05,.246+j*.05,.097-j*.00289,.097-j*.00289,j%4===0?trim:iron,3,24);
 for(let j=0;j<10;j++){
   const a=TAU*j/10;
   tube(at(.18,.115,a),at(.689,.069,a),h*.009,h*.006,j%3?metal:iron,3,7,false);
   tube(at(.63,.076,a),at(.778,.19,a),h*.012,h*.007,metal,3,7,false);
   tube(at(.704,.086,a),at(.779,.168,a+.212),h*.005,h*.004,iron,3,6,false);
 }
 for(let j=0;j<40;j++){
   let a=TAU*j/40;
   tube(at(.841,.197,a),at(.916,.19,a),.19,.15,j%5?metal:trim,3,6,false);
   if(j%5===0)tube(at(.921,.22,a),at(.925,.222,a),.27,.22,[1,.431,.117],6,7);
   if(j%4!==1)quad(at(.865,.191,a+.024),at(.865,.191,a+.126),at(.884,.188,a+.126),at(.884,.188,a+.024),j%7===2?[.662,.348,.104]:[.075,.237,.302],j%7===2?6:5);
 }
 tube(at(1),at(1.024),.065*h,.044*h,metal,3,32);
 for(let j=0;j<=style+1;j++){
   let a=j*2.71,rad=j?.086:0,top=j?1.062+.04*j:1.29-.047*style;
   tube(at(.957,rad,a),at(top,rad,a),j?.293:.58,.114,iron,3,10);
   for(let i=0;i<3;i++)tube(at(top-.064+i*.026,rad,a),at(top-.055+i*.026,rad,a),.224,.206,i===2?red:cream,4,9);
   tube(at(top,rad,a),at(top+.009,rad,a),.193,.207,[1,.091,.018],7,9)
 }
 if(style!==1){
   const hub=at(1.091,.094,2.94),axis=unit([sin(theta),.56,cos(theta)]),dish=basis(axis);
   const arc=(a,r)=>local(hub,dish,r*h*cos(a),r*h*sin(a),r*r*h*4.8);
   tube(at(.972,.09,2.94),hub,.436,.26,iron,3,9);
   for(let i=0;i<24;i++){
     let a=i*TAU/24,e=(i+1)*TAU/24;
     tri(hub,arc(a,.033),arc(e,.033),metal,3);
     quad(arc(a,.033),arc(e,.033),arc(e,.072),arc(a,.072),i%6?col:trim,3);
     if(i%8===0)tube(arc(a,.072),add(hub,axis,h*.069),.087,.074,iron,3,5)
   }
   tube(add(hub,axis,h*.06),add(hub,axis,h*.079),.391,.242,metal,3,8)
 }
}
function arrow(s,x,side){
 const b=basis(along(s)),p=point(s,x,4),v=(u,y,z)=>local(p,b,u*side,y,z);
 // Folded aluminium chevron enclosure on shock-mounted legs.
 for(let d of [-1,1]){
   box(v(-.82*d,-2.57,.26),.38,5.5,.36,iron,3,b);
   box(v(-.82*d,-3.22,.26),.57,1.56,.61,metal,3,b);
   box(v(-.82*d,-2.55,.26),.59,.21,.63,gold,4,b);
   let a=v(-3,d*2.54,0),e=v(.045,0,0),c=v(3.18,0,0),f=v(.12,d*2.54,0);
   let face=[a,e,c,f];
   for(let i=0;i<4;i++){
     const q=face[i],r=face[(i+1)%4];
     quad(q,r,add(r,b[2],.52),add(q,b[2],.52),metal,3)
   }
   quad(a,e,c,f,black,3);
   quad(...face.map(k=>add(k,b[2],.52)),iron,3);
   for(let j=0;j<6;j++){
     let t=j/6,u=t+.151;
     let lamp=(f,k)=>v(.51-2.9*f+k,d*2.35*f,-.051);
     quad(lamp(t,0),lamp(t,1.95),lamp(u,1.95),lamp(u,0),[1,.69,.16],6)
   }
 }
}
function buildCourse(){
 const chunks=[];
 for(let s0=0;s0<L;s0+=120){
 const apron=s0===0||s0===L-120;
 sandSheet(s0);
 for(let side of [-1,1]){
 for(let s=s0;s<s0+120;s+=6){
 let t=s+6,w=width(s),v=width(t);
 for(let u=s;u<t;u+=3){
 const step=slot(u)>.26||s0<120||s0>=5880?1.5:3;
 for(let part=u;part<u+3;part+=step){
 let a=canyon(part,side),b=canyon(part+step,side);

 for(let i=1;i<a.length;i++){
 let relief=abs(a[i][1]-a[i-1][1]),expose=dot(sub(a[i],a[i-1]),mul(frames[u].r,side));
 let ao=clamp(.97+expose*.047,.74,1.07)*(a[i].cavity+a[i-1].cavity+b[i].cavity+b[i-1].cavity)*.25;
 let shade=(.858+.139*sm(i/7)+.103*field(part/42,i*.247+side*80,90)+.052*field(part/12,i*.487,146))*ao;
 let hue=field(part/150,i*.062+side*70,514);
 quad(a[i-1],b[i-1],b[i],a[i],tint([.852+.051*hue,.559+.11*hue,.38+.13*hue],shade),2)
 }
 }
 }
 for(let j=0;j<3;j++){
 let cluster=field(s/26,side*6,32);let r=rand(.38,2.4)*(.98+.66*cluster),x=side*(w+rand(1,12)+r*.8);rock(point(s+rand(0,5),x+(apron?side*42:0),-.32),r,rand(.39,1.65)*r,stone,0)
 }
 for(let j=0;j<13;j++){
 let x=rand(.12,1)*side*w,u=rand(.038,.32)*(.32+abs(x)/w),p=point(s+rand(0,6),x,-.035);
 let v=[add(p,X,u),add(p,Z,u*1.46),add(p,X,-u*.87),add(p,Z,-u)],t0=add(p,Y,u*.81),c=tint(stone,rand(.68,1.25));
 for(let n=0;n<4;n++)tri(v[n],v[(n+1)%4],t0,c,2)
 }
 if(s%60==0){
 let d=side*(w+.25),p=point(s,d,-.2);
 tube(p,add(p,Y,3.3),.37,.22,iron,3,10);
 tube(p,add(p,Y,.79),.58,.405,metal,3,10);
 tube(add(p,Y,2.1),add(p,Y,3.36),.31,.24,side==1?gold:ice,6,10);
 for(let y of [2.06,2.51,3.29])tube(add(p,Y,y),add(p,Y,y+.104),.338,.333,iron,3,10,false);
 let curve=heading(s+80)-heading(s);
 if(curve*side<-.148)arrow(s,d,-side);
 }
 if(s%120==0&&slot(s)<.42)flag(s,side,rand(9,16));
 }
 if(slot(s0)<.85){
 for(let i=0;i<4;i++){
 let s=s0+rand(0,120),x=rand(apron?167:96,308)*side;
 rock(point(s,x,-32),rand(22,65),rand(64,158),i%2?stone:ochre)}
 }
 if(s0==0||s0==L-120){for(let j=0;j<3;j++)stands(s0+j*40+20,side);spire(s0+100,side*87,66)}
 if(s0%600==0)spire(s0+50,side*(apron?92:60),rand(58,100))
 // Survey lamps illuminate the braces inside the two covered galleries.
 if([1680,1800,1920,3960,4080].includes(s0))for(let j=0;j<4;j++){
 let s=s0+15+j*30,b=basis(along(s)),at=(x,y,z=0)=>local(point(s),b,x*side,y,z);
 let w=width(s)-1;
 tube(at(w+2,-.6),at(w,8),.38,.31,iron,3,8);
 tube(at(w,8),at(w-2.2,10),.34,.28,iron,3,8);
 box(at(w-2.25,10),.93,.45,2.72,black,3,b);
 box(at(w-2.29,9.69),.88,.19,2.58,[1,.51,.136],6,b);
 for(let i=0;i<4;i++)box(at(w+.54-.07*i,3+i*.63),.37,.36,.6,red,4,b)
 }
 }
 if(s0==0)arch(50,true);
 if([1200,3000,4560].includes(s0))arch(s0+34);
 if([1680,1800,1920,3960,4080].includes(s0)){
 for(let j=0;j<3;j++){let s=s0+j*40;
 rock(point(s,0,17+rand(1,6)),59,rand(22,42),stone);
 for(let side of [-1,1])rock(point(s,side*32,-3),13,49,stone)}
 }
 for(let [s,x,r] of obstacles)if(s>=s0&&s<s0+120){
 rock(point(s,x,-2),r,rand(21,49),stone);
 let b=basis(along(s));for(let side of [-1,1]){let p=point(s-r-1,x+side*r*.69,0);tube(p,add(p,Y,4.8),.31,.229,iron,3,12);
 tube(p,add(p,Y,1.),.53,.33,metal,3,12);
 for(let j=0;j<5;j++)tube(add(p,Y,1.011+.664*j),add(p,Y,1.556+.664*j),.321,.297,red,6,12,false);
 box(add(p,Y,4.56),1.655,.66,.67,iron,3,b);
 box(local(p,b,0,4.56,-.343),1.408,.394,.091,gold,6,b)}
 }
 for(let [s,x] of pads)if(s>=s0&&s<s0+120){
 let at=(z,a,h)=>point(s+z,x+a,h);
 for(let i=-12;i<12;i+=3)quad(at(i,-6,.14),at(i,6,.14),at(i+3,6,.14),at(i+3,-6,.14),[.075,.27,.27],3);
 for(let side of [-1,1]){
 for(let i=-10;i<=6;i+=5)quad(at(i,side*5,.22),at(i+2,side*5,.22),at(i+5,0,.22),at(i+3,0,.22),ice,6);
 for(let i=-12;i<12;i+=4)tube(at(i,side*6,.24),at(i+4,side*6,.24),.16,.16,blue,6,5);
 }}
 // Broken fins and caprock fragments at the canyon foot, in irregular groups.
 let savedScatter=seed;
 if(slot(s0)>.22)for(let side of [-1,1]){
   for(let j=0;j<3;j++){
     let s=s0+rand(0,120),r=rand(4,11),w=width(s)+r+rand(4,13);
     let tint0=tint([.86,.575,.405],rand(.79,1.07));
     rock(point(s,w*side,-3.6),r,r*rand(1.51,3.45),tint0);
     for(let l=0;l<6;l++){
       let f=rand(.19,.77)*r;
       rock(point(s+rand(-14,14),side*max(width(s)+f+4,w-r*rand(.25,.89)),-1.18),f,f*rand(.56,1.35),tint0,0)
     }
   }
 }
 seed=savedScatter;
 // Talus clusters, exposed basalt striations and distant buttes
 for(let side of [-1,1]){
 for(let j=0;j<16;j++){
 let s=s0+rand(0,120),d=width(s)+rand(5,22),r=rand(.6,4.5);
 rock(point(s,side*(d+(apron?42:0)),-1),r,r*rand(.85,2.55),tint(stone,rand(.65,1.08)),0)
 }
 if(slot(s0)<.5)for(let j=0;j<3;j++){
 let s=s0+rand(0,120),x=side*rand(295,480);
 rock(point(s,x,-62),rand(75,112),rand(144,268),tint(stone,.85))
 }}
 chunks.push({s:s0+60,...mesh()})
 }return chunks
}
// Reject any mesh change that reintroduces the center split or alters
// a normal, UV or color at a streaming boundary, including lap wrap.
function checkSand(count){
 const key=(v,k)=>v[k]+','+v[k+1]+','+v[k+2];
 let first,previous,seams=0,faces=0;
 function compare(a,b){
   let matches=0;
   for(let [where,value] of a)if(b.has(where)){
     if(b.get(where)!==value)throw new Error('Mismatched sand shading at '+where);
     matches++
   }
   if(matches!==sandRow(0).length)throw new Error('Missing sand boundary vertices');
   seams+=matches
 }
 for(let j=0;j<count;j++){
   let {points:P,indices:I}=groups[j].get(1),here=new Map();
   for(let i=0;i<P.length;i+=11){
      const k=key(P,i);
      if(here.has(k)||P[i+5]<=0)throw new Error('Split or inverted sand at '+k);
      here.set(k,P.subarray(i+3,i+11).join(','))
   }
   for(let i=0;i<I.length;i+=3){
      let a=11*I[i],b=11*I[i+1],c=11*I[i+2];
      const det=t=>(P[b+t]-P[a+t])*(P[c+t+1]-P[a+t+1])-(P[c+t]-P[a+t])*(P[b+t+1]-P[a+t+1]);
      if(!(det(0)<0&&det(6)>0))throw new Error('Ground winding or UV fold in section '+j);
      faces++
   }
   if(previous)compare(previous,here);else first=here;
   previous=here
 }
 compare(previous,first);
 console.log('Verified',faces,'sand faces and',seams,'shared boundary positions')
}
if(process.argv.includes('--check-sand')){
 for(let s=0;s<L;s+=120){sandSheet(s);mesh()}
 checkSand(groups.length);process.exit(0);
}
const chunks=buildCourse();checkSand(chunks.length);
// The fuselage, wings and turbine assemblies are modeled in craft coordinates.
function ship(paint,id){
 const heated=id===2||id===5,ion=id===1||id===3;
 const accent=id===0?cream:[white,gold,red,blue,cream][id-1],details=true;
 function hull(rows,col,kind=4){
 let prev;
 for(let [z,w,b,t,x=0] of rows){
 let r=[[.65,1],[1,.73],[.86,.22],[.52,0],[-.52,0],[-.86,.22],[-1,.73],[-.65,1]].map(([u,v])=>[x+u*w,mix(b,t,v),z]);
 if(prev)for(let i=0;i<8;i++){let j=(i+1)%8;quad(prev[i],prev[j],r[j],r[i],col,kind)}
 if(!prev||z==rows[rows.length-1][0])for(let i=1;i<7;i++)tri(r[0],r[i],r[i+1],col,kind);
 prev=r
 }}
 hull([[-2.7,.55,-.27,.29],[-1.7,1,-.52,.46],[.8,1.03,-.44,.52],[3.8,.21,-.27,.12]],black,3);
 hull([[-2.51,.66,-.18,.47],[-1.85,.96,-.36,.61],[.15,1.06,-.33,.69],[2.1,.67,-.29,.46],[4.16,.14,-.22,.05]],paint);
 hull([[-2.56,.32,.24,.5],[-1.86,.5,.44,.64],[-1.1,.42,.59,.86],[-.8,.36,.88,1.26]],accent);

 for(let side of [-1,1]){
 const S=(x,y,z)=>[x*side,y,z],dx=id===0?2.48:2.26+id*.088;
 function panel(a,b,c,d,t,col,k=4){
 let e=add(a,Y,-t),f=add(b,Y,-t),g=add(c,Y,-t),h=add(d,Y,-t);
 quad(a,b,c,d,col,k);quad(e,f,g,h,iron,3);quad(a,b,f,e,col,k);quad(c,d,h,g,col,k);quad(d,a,e,h,iron,3);quad(b,c,g,f,col,k)
 }
 panel(S(.53,.2,-1.67),S(2.58,.24,-.24),S(2.85,.27,1.79),S(.66,.25,.43),.27,iron,3);
 panel(S(.81,.27,-.97),S(2.42,.29,-.04),S(2.49,.31,.9),S(.74,.39,.09),.13,paint);
 for(let j=0;j<3;j++)tube(S(.72,.05,-2.1+j*.27),S(dx,.04,-.82+j*.27),.096,.108,j===1?accent:black,3,8);
 if(details)for(let j=0;j<6;j++)box(S(.77,.51,-1.65+j*.18),.25,.09,.1,iron,3);
 panel(S(.62,.36,-2.21),S(1.17,1.22,-2.64),S(1.14,1.15,-1.85),S(.73,.39,-.51),.1,paint);
 panel(S(1.015,1.018,-2.55),S(1.17,1.231,-2.64),S(1.14,1.161,-1.85),S(1.02,.984,-1.52),.032,accent);
 // Distinct tailplanes, nacelle fairings and trim for the five teams.
 if(id===1||id===4){
    const height=id===1?1.66:1.94;
    const c=S(dx+.51,height,-1.27),d=S(dx+.47,height,-.63);
    panel(S(dx+.14,.89,-.83),c,d,S(dx+.09,1.02,1.81),.11,paint);
    panel(lerp(S(dx+.14,.89,-.83),c,.75),add(c,Y,.014),add(d,Y,.014),lerp(S(dx+.09,1.02,1.81),d,.75),.055,accent);
    tube(S(dx+.14,.85,-.85),c,.062,.032,metal,3,8);
    if(id===1)panel(S(dx+.55,.27,-.33),S(dx+1.69,.05,-1.72),S(dx+1.63,.095,-.91),S(dx+.44,.41,1.11),.14,accent);
 }
 if(id===2||id===4){
    let high=id===2?1.18:1.37,edge=id===2?1.65:2.32;
    panel(S(0,high,-2.86),S(edge,high+.124,-3.02),S(edge,high+.123,-2.54),S(0,high,-2.217),.128,paint);
    tube(S(.54,.39,-2.41),S(1.11,high,-2.63),.079,.064,iron,3,8);
    tube(S(0,high,-2.864),S(edge,high+.125,-3.02),.048,.037,accent,4,9);
    box(S(edge,high+.128,-2.8),.07,.336,.81,metal,3);
 }
 if(id===3||id===5){
    const e=id===3?1.73:1.03,h=id===3?.24:1.77;
    panel(S(dx+.54,.54,-.91),S(dx+e,h,-1.52),S(dx+e-.02,h,-.62),S(dx+.55,.68,2.21),.15,paint);
    tube(S(dx+.54,.46,-.91),S(dx+e,h-.063,-1.52),.085,.052,metal,3,8);
    tube(S(dx+e,h,-1.52),S(dx+e-.02,h,-.62),.089,.073,accent,4,8);
    hull([[-1.43,.035,.94,1.04,dx*side],[.22,.42,1.,1.43,dx*side],[1.09,.454,1.1,1.49,dx*side],[3.66,.144,.91,1.09,dx*side]],paint);
    for(let i=0;i<5;i++)box(S(dx,1.463-.029*i,1.25+i*.185),.417,.064,.104,i?black:accent,3);
 }
 let at=(z,y=.28)=>S(dx,y,z),count=details?48:24;
 function seg(z,end,r,t,c,k=3){tube(at(z),at(end),r,t,c,k,count)}
 seg(-1.36,3.86,.58,.62,black);
 seg(-1.28,-1.17,.76,.8,metal);seg(-1.16,-.38,.74,.84,iron);
 seg(-.56,-.41,.84,.88,black);
 seg(-.4,.48,.84,.87,paint,4);seg(.48,.72,.87,.89,accent,4);
 seg(.72,1.15,.89,.89,iron);seg(1.15,2.71,.929,.87,paint,4);
 seg(2.71,2.92,.88,.85,accent,4);seg(2.92,3.7,.86,.76,paint,4);
 seg(3.7,3.96,.77,.69,metal);seg(3.97,4,.583,.583,black);
 seg(-1.4,-1.29,.67,.74,black);seg(-1.45,-1.41,.605,.61,metal);
 seg(-1.48,-1.46,.54,.54,[.055,.198,.245]);
 for(let j=0;j<(details?16:8);j++){
 let a=TAU*j/(details?16:8),p=(z,r)=>S(dx+cos(a)*r,.28+sin(a)*r,z);
 tube(p(-1.32,.766),p(-.51,.82),.047,.067,j%2?black:metal,3,5);
 if(details){tube(p(.7,.88),p(1.15,.93),.052,.065,metal,3,6);
 tube(p(-1.42,.636),p(-1.19,.727),.032,.039,black,3,4)}
 }
 panel(S(dx+.55,.36,.3),S(dx+1.5,.64,-.22),S(dx+1.35,.64,.58),S(dx+.56,.44,2.41),.16,paint);
 tube(S(dx+1.49,.58,-.17),S(dx+1.38,.59,.25),.085,.086,ice,6,6);
 box(S(dx,1.155,1.78),.49,.106,1.11,iron,3);
 for(let j=0;j<5;j++)box(S(dx,1.214,1.38+j*.196),.38,.035,.098,black,3);
 if(details){

 tube(S(1,.25,1.05),S(dx-.29,.77,3.57),.075,.055,metal,3,8);
 tube(S(.73,.32,-1.57),S(.78,1.35,-1.91),.034,.015,iron,3,5)
 }
 }
 // Brushed metal turbine blades, inspection panels, cooling fins, ceramic rails and fasteners.
 for(let side of [-1,1]){
 let dx=id===0?2.48:2.26+id*.088;
 let ring=(a,r,z)=>[side*(dx+r*cos(a)),.28+r*sin(a),z];
 for(let i=0;i<36;i++){
 let a=i*TAU/36;
 tube(ring(a,.733,-1.315),ring(a,.595,-1.49),.026,.022,metal,3,7);
 tube(ring(a,.68,-1.42),ring(a,.678,-1.458),.019,.018,black,3,7);
 tube(ring(a,.608,3.985),ring(a+.37,.17,4.01),.032,.043,iron,3,5);
 if(i%2===0)tube(ring(a,.88,.76),ring(a,.92,1.21),.041,.051,black,3,7);
 }
 for(let i=0;i<9;i++){
 let a=.5+i*.07;
 tube(ring(a,.94,1.29),ring(a,.908,2.31),.019,.022,iron,3,7);
 }
 for(let a of [1.94,2.09,2.36,2.61]){
 for(let [z,t,r,s] of [[-.86,-.22,.83,.94],[-.22,.67,.94,.97],[.67,1.73,.97,.95]]){
 tube(ring(a,r,z),ring(a,s,t),.038,.038,a===2.09?gold:metal,3,9);
 tube(ring(a,r+.014,z),ring(a,r+.014,z+.072),.065,.069,iron,3,8)
 }}
 for(let i=0;i<11;i++){
 let x=.44+i*.037;
 tube([side*x,.62,-1.77],[side*x,.614,-1.38],.012,.012,metal,3,6)
 }
 }
 // The cockpit roof follows an elliptical cross section. Glazing, pressure
 // frames and sealing beads have separate materials and real depth.
 const Ti=[.67,.654,.582],brass=[.76,.441,.203],rubber=[.049,.059,.073],steel=[.402,.453,.492],ink=[.082,.109,.119];
 const profile=[[-1.23,.29,.67,.17],[-1.03,.485,.66,.484],[-.76,.566,.655,.691],[-.39,.602,.64,.806],[.11,.6,.622,.838],[.51,.565,.598,.767],[1.03,.49,.54,.605],[1.72,.35,.48,.329],[2.23,.19,.37,.088]];
 function archP(index,angle,lift=0){let [z,r,y,h]=profile[index];return [(r+lift)*sin(angle),y+(h+lift)*cos(angle),z]}
 for(let i=1;i<profile.length;i++){
   for(let j=-11;j<11;j++){
     let a=j*PI/22,b=(j+1)*PI/22,frame=i<=2||i===8;
     quad(archP(i-1,a),archP(i-1,b),archP(i,b),archP(i,a),frame?steel:[.087,.211,.247],frame?3:5)
     if([2,3,6,7].includes(i)){
        let u=archP(i,a,.009),v=archP(i,b,.009);
        tube(u,v,.033,.033,black,3,6,false);tube(add(u,Y,.018),add(v,Y,.018),.017,.017,Ti,3,5,false)
     }
   }
   for(let a of [-1.36,-1.03,1.03,1.36])tube(archP(i-1,a,.009),archP(i,a,.009),.025,.025,a>1.3||a< -1.3?paint:iron,3,6,false)
 }
 // Rear intercooler, recessed twin light clusters and underbody vanes.
 box([0,.11,-2.69],1.22,.58,.28,steel,3);
 box([0,.13,-2.851],1.128,.425,.095,rubber,3);
 for(let i=0;i<9;i++)box([0,-.039+i*.04,-2.91],.622,.016,.065,steel,3);
 for(let i=-4;i<=4;i++){
    let x=i*.142;
    box([x,-.214+abs(x)*.113,-2.585],.036,.193,.765,ink,3);
    box([x,-.27+abs(x)*.11,-2.947],.029,.074,.05,Ti,3)
 }
 for(let s of [-1,1]){
    for(let i=0;i<3;i++){
      box([s*(.435-i*.012),.269-.109*i,-2.923],.19+i*.009,.064,.064,[1,.155,.035],6)
    }
    tube([.272*s,.322,-2.932],[.282*s,.322,-2.951],.024,.022,Ti,3,6);
    tube([.272*s,-.057,-2.932],[.282*s,-.057,-2.951],.024,.022,Ti,3,6);
    for(let i=0;i<5;i++){
      let z=-2.44+i*.164,y=.53+i*.041;
      box([s*.26,y,z],.415,.066,.135,rubber,3);
      box([s*.26,y+.035,z-.037],.382,.048,.049,Ti,3)
    }
    let anchor=[s*.203,.76,-1.58],high=[s*.216,1.232,-.925];
    tube(anchor,high,.065,.072,iron,3,9);
    tube(add(anchor,Y,.036),add(high,Y,.042),.024,.025,brass,3,9);
    for(let i=0;i<5;i++){
       let corner=lerp(anchor,high,.04+.202*i);
       tube(corner,add(corner,unit(sub(high,anchor)),.046),.079,.08,metal,3,8)
    }
 }
 box([0,.739,-1.46],.42,.295,.102,iron,3);
 box([0,.749,-1.527],.344,.226,.06,rubber,3);
 for(let j=0;j<3;j++)box([-.091+j*.09,.749,-1.562],.052,.115,.01,[.05,.62,.76],6);
 for(let side of [-1,1]){
  const dx=id===0?2.48:2.26+id*.088,S=(x,y,z)=>[x*side,y,z];
  const at=(a,r,z)=>S(dx+r*cos(a),.28+r*sin(a),z);
  function shell(a,b,z,t,r,q,c,k=3,m=6,sweep=0){
    for(let j=0;j<m;j++){
      let u=mix(a,b,j/m),v=mix(a,b,(j+1)/m);
      quad(at(u,r,z),at(v,r,z),at(v+sweep,q,t),at(u+sweep,q,t),c,k)
    }
  }
  // Serrated variable nozzle petals surround a recessed throat. The annular
  // emitter leaves the inner cone and the nozzle actuators visible from behind.
  const band=(z,t,r,q,c,k=3)=>shell(0,TAU,z,t,r,q,c,k,64);
  band(-1.19,-1.54,.765,.714,iron);band(-1.54,-1.62,.714,.66,Ti);
  band(-1.62,-1.82,.655,.613,ink);band(-1.82,-1.865,.613,.571,Ti);
  band(-1.865,-1.87,.572,.533,black);band(-1.87,-1.79,.533,.496,brass);
  band(-1.79,-1.479,.496,.452,iron);band(-1.76,-1.738,.499,.504,heated?[1,.392,.065]:ion?[.03,.866,.584]:[.035,.49,.87],6);
  band(-1.69,-1.64,.47,.467,heated?gold:blue,6);
  band(-1.515,-1.52,.457,.294,heated?[1,.55,.161]:ion?[.128,1,.714]:[.034,.757,1],6);
  band(-1.52,-1.544,.296,.214,heated?[1,.834,.443]:ion?[.447,1,.886]:[.324,.933,1],7);
  band(-1.54,-1.694,.209,.14,steel);band(-1.695,-1.727,.14,.11,ink);
  tube(S(dx,.28,-1.727),S(dx,.28,-1.737),.113,.091,heated?[1,.6,.168]:[.139,.629,.88],6,32);
  for(let j=0;j<24;j++){
    let a=TAU*j/24,b=a+TAU/24;
    let petal=j%3===2?steel:j%3===1?Ti:metal;
    shell(a+.015,b-.015,-1.477,-1.804-(j%2)*.064,.739,.638,petal,3,3,.022);
    shell(a+.022,b-.022,-1.787,-1.811,.646,.638,iron,3,2,.009);
    tube(at(a+.124,.729,-1.51),at(a+.135,.696,-1.621),.029,.021,rubber,3,6);
    tube(at(a+.118,.767,-1.322),at(a+.134,.769,-1.391),.033,.033,Ti,3,6);
    shell(a+.03,b-.03,-1.754,-1.51,.508,.318,j%2?iron:ink,3,2,.237);
    if(j%2===0){
      shell(a+.044,b-.044,-1.321,-1.377,.78,.77,j%4===0?brass:Ti,3,2);
      shell(a+.06,b-.05,-1.597,-1.683,.687,.673,j%4===0?gold:paint,4,2);
    }
  }
  // Access panels, spine markings, ceramic heat shields and radial locks.
  for(let [z,r,q] of [[-.39,.857,.85],[.37,.893,.89],[1.245,.952,.946],[2.55,.898,.9],[3.36,.847,.825]]){
    band(z,z+.052,r,q,ink);band(z+.053,z+.082,r,q,Ti);
    for(let i=0;i<14;i++){
       let a=TAU*i/14;
       shell(a-.061,a+.061,z-.027,z+.139,r+.006,q+.009,i%3===1?brass:steel,3,2);
       tube(at(a,r+.011,z+.017),at(a,r+.047,z+.017),.021,.022,Ti,3,6)
    }
  }
  for(let j=0;j<7;j++){
    let a=-.23+j*.203;
    shell(a,a+.156,-1.14,-.62,.813,.856,j%2?iron:steel,3,3);
    shell(a+.027,a+.128,-1.097,-.682,.823,.865,rubber,3,2);
    for(let f=0;f<4;f++){
      let z=-1.053+.094*f,r=.835+.01*f;
      shell(a+.014,a+.14,z,z+.021,r,r+.014,Ti,3,2)
    }
  }
  for(let a of [.93,1.01,2.03,2.11]){
    shell(a,a+.04,-.28,.37,.87,.892,accent,4,3,.014);
    shell(a,a+.04,1.31,2.502,.96,.906,accent,4,3,.035)
  }
  // A contrasting serial number stencil wraps onto the shell.
  let number=[27,14,83,36,49,65][id],format=['abcdef','bc','abged','abgcd','fgbc','afgcd','afgecd','abc','abcdefg','abcdfg'];
  shell(1.218,1.919,-.259,.355,.873,.9,black,3,14);
  for(let k=0;k<2;k++){
    let num=k?number%10:floor(number/10);
    for(let [seg,x,y,w,h] of [['a',0,0,5,1],['b',4,0,1,5],['c',4,4,1,5],['d',0,8,5,1],['e',0,4,1,5],['f',0,0,1,5],['g',0,4,5,1]]){
      if(!format[num].includes(seg))continue;
      let a=PI/2+side*(5.5-k*6-x)*.052,b=a-side*w*.052;
      let z=.291-.054*y,t=z-.054*h;
      shell(a,b,z,t,.905+.045*z,.905+.045*t,cream,0,4)
    }
  }
  // Twin flexible supply lines, metal collars, engine mounting brackets.
  for(let l=0;l<3;l++){
     let hose=[S(.71,.38+l*.071,-1.963+l*.1),S(1.126,.461+l*.089,-1.539+l*.135),S(1.42,.628+l*.091,-.987+l*.146),S(dx-.573,.894+l*.082,-.752+l*.151)];
     for(let j=1;j<hose.length;j++){
       let a=hose[j-1],b=hose[j];
       tube(a,b,.069,.069,l===1?brass:rubber,3,9);
       for(let f of [.05,.25,.84])tube(lerp(a,b,f),lerp(a,b,f+.072),.082,.082,Ti,3,8)
     }
  }
  for(let i=0;i<3;i++){
     let q=S(.81,.431,-1.91+i*.248),v=S(dx-.786,.466,-.924+i*.311);
     tube(q,v,.089,.067,steel,3,10);tube(lerp(q,v,.32),lerp(q,v,.74),.132,.137,paint,4,10)
  }
  let cap=S(1.172,1.245,-2.645),base=S(.659,.427,-2.228);
  tube(base,cap,.03,.031,metal,3,8);
  tube(lerp(base,cap,.81),cap,.036,.034,[1,.158,.023],6,7);
  for(let j=0;j<3;j++){
    let f=.33+j*.124;
    let a=lerp(base,cap,f),b=lerp(base,cap,f+.057);
    quad(a,b,add(b,[side*.032,.044,.535]),add(a,[side*.029,.04,.562]),cream,0)
  }
 }
 return mesh()
}
const liveries=[[.94,.213,.072],[.02,.66,.68],[.36,.18,.69],[.99,.97,.83],[.14,.23,.26],[.99,.63,.045]],ships=liveries.map(ship);

for(let i=0;i<11;i++){
 let r=t=>.39*(1-t)**.73*(1+.18*sin(t*27));
 tube([0,0,-i*.29],[0,0,-(i+1)*.29],r(i/11),max(.003,r((i+1)/11)),[.52*exp(-i*.67),.82*exp(-i*.29),.95-i*.063],7,24,false)
}mesh();
let list=[];function num(n){let b=Buffer.alloc(4);b.writeInt32LE(n);list.push(b)}
function floats(arr){list.push(Buffer.from(new Float32Array(arr).buffer))}
num(32468);floats(frames.map(f=>[f.p[2],f.p[0],f.p[1]]).flat());
for(let a of [pads.map(p=>[...p,6]),obstacles]){num(a.length);floats(a.flat())}
num(groups.length);
for(let g of groups){
 num(g.size);
 for(let [k,verts] of g){num(k);if(verts.indices){num(verts.points.length/11);num(verts.indices.length);list.push(Buffer.from(verts.points.buffer),Buffer.from(verts.indices.buffer))}else{num(verts.length/11);list.push(Buffer.from(verts.buffer))}}
}
let raw=Buffer.concat(list);list=[];num(raw.length);list.push(zlib.deflateSync(raw,{level:5}));
fs.writeFileSync(path.join(out,'Caldera.bin'),Buffer.concat(list));
console.log('Baked',groups.length,'batches',raw.length/1e6,'MB before compression');
