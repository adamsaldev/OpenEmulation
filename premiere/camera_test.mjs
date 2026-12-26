// Checks every added camera format against published numbers. Encoders and matrices here come from the colour-science
// library (BSD) and the makers' documents, separately from the engine's own decoders. node camera_test.mjs
import{execFileSync}from'child_process';import fs from'fs';import{fileURLToPath}from'url';import path from'path';
const dir=path.dirname(fileURLToPath(import.meta.url)),B=path.join(dir,'build');let bad=0;const ok=(n,g,x='')=>{console.log((g?'ok    ':'FAIL  ')+n+' '+x);if(!g)bad++};
const ask=rows=>execFileSync(path.join(B,'camera_test.exe'),{input:rows.map(r=>r.join(' ')).join('\n'),maxBuffer:1e9}).toString().trim().split('\n').map(l=>l.trim().split(/\s+/).map(Number));
const l10=Math.log10,A=(2**18-16)/117.45,b4=928/1023,c4=95/1023,t4=(2**(14*(-c4/b4)+6)-64)/A,s4=7*Math.log(2)*2**(7-14*c4/b4)/(A*b4);
const slog=x=>x>=.01125?(420+l10((x+.01)/.19)*261.5)/1023:(x*(171.2102946929-95)/.01125+95)/1023;
const canon2=v=>{const x=v/.9;return x<0?-.24136077*l10(1-87.09937546*x)+.092864125:.24136077*l10(87.09937546*x+1)+.092864125};
const canon3=v=>{const x=v/.9;return x<-.014?-.36726845*l10(1-14.98325*x)+.12783901:x<=.014?1.9754798*x+.12512219:.36726845*l10(14.98325*x+1)+.12240537};
const red=x=>{x+=.01;return x<0?x*15.1927:.224282*l10(x*155.975327+1)};
const flog=(a,b,c,d,e,f,k)=>x=>x<k?e*x+f:c*l10(a*x+b)+d;
export const cams={11:['Sony S-Log3 / S-Gamut3',slog,.410557184750733],12:['ARRI LogC4',x=>x>=t4?(Math.log2(A*x+64)-6)/14*b4+c4:(x-t4)/s4,.27839583654826527],
13:['Canon Log 2',canon2,.39825469256149191],14:['Canon Log 3',canon3,.34338937037393549],15:['RED Log3G10',red,1/3],
16:['Nikon N-Log',x=>x<.328?650/1023*Math.cbrt(x+.0075):(150*Math.log(x)+619)/1023,.36366777011713869],
17:['Fujifilm F-Log',flog(.555556,.009468,.344676,.790453,8.735631,.092864,.00089),.45931845866162124],18:['Fujifilm F-Log2',flog(5.555556,.064829,.245281,.384316,8.799461,.092864,.000889),.39100724189123004],
19:['DJI D-Log',x=>x<=.0078?6.025*x+.0929:l10(x*.9892+.0108)*.256663+.584555,.3987645561893306]};
const X={11:[[.7064827132,.1288010498,.1151721641],[.2709796708,.7866064112,-.057586082],[-.0096778454,.0046000375,1.0941355587]],12:[[.704858320407232,.129760295170463,.115837311473977],[.254524176404027,.781477732712002,-.036001909116029],[0,0,1.089057750759878]],
15:[[.735275,.068609,.146571],[.286694,.842979,-.129673],[-.079681,-.347343,1.516082]],19:[[.6482,.194,.1082],[.283,.8132,-.0962],[-.0183,-.0832,1.1903]]},toR=[[3.2404542,-1.5371385,-.4985314],[-.969266,1.8760108,.041556],[.0556434,-.2040259,1.0572252]];
const ap=(m,v)=>m.map(r=>r[0]*v[0]+r[1]*v[1]+r[2]*v[2]),d=await import('../src/data.mjs');
for(const s in cams){const[n,enc,grey]=cams[s];
 const g=ask([[s,grey,grey,grey]])[0];ok(n+': published grey code gives 0.18',Math.abs(g[0]-.18)<.0004,g[0].toFixed(5));
 const xs=[...Array(400)].map((_,i)=>i<40?-.004+i*.0004:.012*2**((i-40)/360*11.5)).filter(x=>enc(x)<=1);let m=0,at=0;ask(xs.map(x=>[s,...Array(3).fill(enc(x).toFixed(9))])).forEach((r,i)=>{const e=Math.abs(r[0]-xs[i])/Math.max(Math.abs(xs[i]),.02);if(e>m){m=e;at=xs[i]}});ok(n+': round trip from shadows to clipping',m<.004,`worst ${(m*100).toFixed(3)}% at ${at.toFixed(4)}, brightest ${xs.at(-1).toFixed(1)}`);
 const w=ap(d.gamuts[s],[1,1,1]);ok(n+': white stays white',w.every(v=>Math.abs(v-1)<1e-6));
 if(X[s]){const ref=[0,1,2].map(i=>[0,1,2].map(j=>toR[i].reduce((a,v,k)=>a+v*X[s][k][j],0)));let q=0;ref.forEach((r,i)=>r.forEach((v,j)=>q=Math.max(q,Math.abs(v-d.gamuts[s][i][j]))));ok(n+': colour matrix matches the published one',q<.003,`worst entry off by ${q.toFixed(5)}`)}}
for(const[s,c]of[[13,95],[14,128]]){const v=ask([[s,c/1023,c/1023,c/1023]])[0][0];ok(cams[s][0]+`: Canon's black code ${c} is black`,Math.abs(v)<.0002,v.toFixed(6))}
ok('RED: code 1.0 is 184.322',Math.abs(ask([[15,1,1,1]])[0][0]/184.32234764-1)<1e-4);
// Same scene shot on every camera must give the same finished film picture as S-Log3 / S-Gamut3.Cine
const N=4096,sc=[...Array(N)].map((_,i)=>{const e=2**((i%16)/15*8-5)*.18,q=i>>4,c=[(q&7)/7,(q>>3&7)/7,(q>>6)/3];return c.map(v=>e*(.25+.75*v))}),res={};
for(const s of [2,...Object.keys(cams)]){const enc=s==2?slog:cams[s][1],inv=d.inv(d.gamuts[s]),a=new Float32Array(N*4);sc.forEach((c,i)=>{const m=ap(inv,c).map(enc);a.set([m[2],m[1],m[0],1],i*4)});const f=path.join(B,`cam${s}.raw`),o=path.join(B,`cam${s}o.raw`);fs.writeFileSync(f,Buffer.from(a.buffer));execFileSync(path.join(B,'oe_test.exe'),[f,N,1,o,1,s,0,0,1,0,0,0,0].map(String));const b=fs.readFileSync(o);res[s]=new Float32Array(b.buffer.slice(b.byteOffset,b.byteOffset+b.length));fs.unlinkSync(f);fs.unlinkSync(o)}
for(const s in cams){let m=0;res[s].forEach((v,i)=>m=Math.max(m,Math.abs(v-res[2][i])*255));ok(cams[s][0]+': same scene, same film picture',m<.25,`max ${m.toFixed(4)} of 255`)}
console.log(bad?bad+' FAILED':'all passed');process.exit(bad?1:0);
