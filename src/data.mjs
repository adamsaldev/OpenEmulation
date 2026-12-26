// Values read by eye from graphs in Kodak TI2647 (5219) and TI2397 (2383), 400-700 nm in 20 nm steps.
export const L=[...Array(16)].map((_,i)=>400+20*i);
const N=-9;
export const neg={ // log10 layer sensitivity
 r:[N,N,N,N,N,N,.75,.65,.9,1.6,2.05,2.4,2.43,2.4,1.7,.9],
 g:[N,N,N,1.2,1.7,2.25,2.5,2.75,2.7,2.1,.75,N,N,N,N,N],
 b:[3.2,3.18,3.1,3.07,2.75,2.25,1.3,N,N,N,N,N,N,N,N,N]};
export const dye={ // print dyes, amounts that make a visual neutral of 1.0
 y:[.32,.66,.81,.77,.60,.33,.15,.07,.04,.02,.015,.01,.01,.008,.006,.005],
 m:[.07,.07,.08,.12,.22,.48,.76,.88,.82,.52,.24,.10,.045,.03,.02,.015],
 c:[.27,.19,.10,.06,.04,.04,.05,.10,.24,.43,.66,.88,1.04,1.10,1.03,.85]};
const D65=[82.75,93.43,104.86,117.81,115.92,109.35,104.79,104.41,100,95.79,90.01,87.70,83.70,80.21,78.28,71.61];
const G=(x,m,a,b)=>Math.exp(-.5*((x-m)/(x<m?a:b))**2); // Wyman, Sloan & Shirley 2013 CIE 1931 fit
const cmf=x=>[1.056*G(x,599.8,37.9,31)+.362*G(x,442,16,26.7)-.065*G(x,501.1,20.4,26.2),
 .821*G(x,568.8,46.9,40.5)+.286*G(x,530.9,16.3,31.1),1.217*G(x,437,11.8,36)+.681*G(x,459,26,13.8)];
export const inv=m=>{const[a,b,c,d,e,f,g,h,i]=m.flat(),D=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
 return[[e*i-f*h,c*h-b*i,b*f-c*e],[f*g-d*i,a*i-c*g,c*d-a*f],[d*h-e*g,b*g-a*h,a*e-b*d]].map(r=>r.map(v=>v/D))};
export const mul=(A,B)=>A.map(r=>B[0].map((_,j)=>r.reduce((s,v,k)=>s+v*B[k][j],0)));
const xyz=(x,y)=>[x/y,1,(1-x-y)/y];
export const rgb2xyz=(p,w=[.3127,.329])=>{const P=p.map(q=>xyz(...q)),M=[0,1,2].map(i=>P.map(v=>v[i]));
 const S=mul(inv(M),xyz(...w).map(v=>[v]));return M.map(r=>r.map((v,j)=>v*S[j][0]))};
const R709=rgb2xyz([[.64,.33],[.3,.6],[.15,.06]]);
const gamutList=[null,null,[[.766,.275],[.225,.8],[.089,-.087]],[[.684,.313],[.221,.848],[.0861,-.102]],
 [[.73,.28],[.165,.84],[.1,-.03]],[[.708,.292],[.17,.797],[.131,.046]],[[.8,.313],[.1682,.9877],[.079,-.1155]],
 [[.7177215,.3171181],[.228041,.861569],[.1005841,-.0820452]]].map(p=>p&&mul(inv(R709),rgb2xyz(p)));
// Unknown log is almost always a wide camera gamut. Go 60% of the way to the average of Sony, ARRI and Panasonic.
gamutList[1]=[0,1,2].map(i=>[0,1,2].map(j=>(gamutList[2][i][j]+gamutList[3][i][j]+gamutList[4][i][j])/3*.6+(i==j?.4:0)));
// AP1 (ACEScct) uses a D60 white, so adapt it to D65 with Bradford
const BR=[[.8951,.2664,-.1614],[-.7502,1.7135,.0367],[.0389,-.0685,1.0296]],cone=(x,y)=>mul(BR,xyz(x,y).map(v=>[v])).map(r=>r[0]);
const cw=cone(.32168,.33767),cd=cone(.3127,.329),CAT=mul(inv(BR),mul([0,1,2].map(i=>[0,1,2].map(j=>i==j?cd[i]/cw[i]:0)),BR));
gamutList[8]=mul(inv(R709),mul(CAT,rgb2xyz([[.713,.293],[.165,.83],[.128,.044]],[.32168,.33767])));
gamutList[9]=gamutList[5];                                                              // Rec.2020
gamutList[10]=mul(inv(R709),rgb2xyz([[.68,.32],[.265,.69],[.15,.06]]));                 // P3 D65
gamutList[11]=mul(inv(R709),rgb2xyz([[.73,.28],[.14,.855],[.1,-.05]]));                 // S-Gamut3
gamutList[12]=mul(inv(R709),rgb2xyz([[.7347,.2653],[.1424,.8576],[.0991,-.0308]]));     // ARRI Wide Gamut 4
gamutList[13]=gamutList[14]=mul(inv(R709),rgb2xyz([[.74,.27],[.17,1.14],[.08,-.1]]));   // Canon Cinema Gamut
gamutList[15]=mul(inv(R709),rgb2xyz([[.780308,.304253],[.121595,1.493994],[.095612,-.084589]])); // REDWideGamutRGB
gamutList[16]=gamutList[17]=gamutList[18]=gamutList[5];                                 // N-Gamut and F-Gamut are Rec.2020
gamutList[19]=mul(inv(R709),rgb2xyz([[.71,.31],[.21,.88],[.09,-.08]]));                 // DJI D-Gamut
gamutList[20]=[[1.037088,-.016508,-.02058],[-.133128,1.178218,-.04509],[-.044998,.071473,.973525]]; // first colour mix of lc709Style in engine.c
export const gamuts=gamutList;
export const gamutsOut=[null,inv(gamutList[9]),inv(gamutList[10]),inv(gamutList[8]),inv(gamutList[6])];
// viewing weights: transmittance per band -> linear Rec.709, each row normalised so clear film = white
const V=mul(inv(R709),[0,1,2].map(k=>L.map((l,i)=>cmf(l)[k]*D65[i])));
export const view=V.map(r=>{const s=r.reduce((a,b)=>a+b);return r.map(v=>v/s)});
// scene RGB -> layer exposure via smooth reflectances lit by 3200 K, balanced so white = (1,1,1)
const S=x=>1/(1+Math.exp(-x)),bb=l=>1/(l**5*(Math.exp(1.4388e7/(l*3200))-1));
const basis=l=>{const r=S((l-588)/8),b=1-S((l-492)/8);return[r,1-r-b,b]};
export const expo=['r','g','b'].map(c=>{const o=[0,0,0];L.forEach((l,i)=>{const w=10**neg[c][i]*bb(l);basis(l).forEach((v,k)=>o[k]+=v*w)});
 const s=o[0]+o[1]+o[2];return o.map(v=>v/s)});
// fine-tune the three dye amounts so equal densities read as a true neutral of 1.0 under D65
export const scale=(()=>{let k=[1,1,1];const f=k=>view.map(w=>Math.log10(w.reduce((s,v,i)=>s+v*10**-(k[0]*dye.c[i]+k[1]*dye.m[i]+k[2]*dye.y[i]),0))+1);
 for(let n=0;n<30;n++){const a=f(k),J=[0,1,2].map(i=>[0,1,2].map(j=>{const q=[...k];q[j]+=1e-4;return(f(q)[i]-a[i])/1e-4}));
 const d=mul(inv(J),a.map(v=>[v]));k=k.map((v,i)=>v-d[i][0])}return k})();
