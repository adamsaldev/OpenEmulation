// Draws docs/images/dye-density.svg from the same dye data the plugin uses. Run: node docs/dye-chart.mjs
import fs from'fs';import*as d from'../src/data.mjs';
const D=['c','m','y'].map((k,i)=>d.dye[k].map(v=>v*d.scale[i])),ink='#e8eaed',sub='#a3a9b3',grid='#2b2f36',bg='#14161a';
const clear=(c,m,y)=>d.view.map(w=>w.reduce((s,v,i)=>s+v*10**-(c*D[0][i]+m*D[1][i]+y*D[2][i]),0));
const soft=v=>{const mx=Math.max(...v),t=.97;return v.map(c=>{const q=(mx-c)/mx;if(q<t)return c;const x=(q-t)/(1-t);return mx*(1-(t+(1-t)*x/(1+x)))})}; // screen roll-off, as in engine.c
const hex=v=>'#'+soft(v).map(x=>Math.round(255*Math.min(1,Math.max(0,x))**(1/2.2)).toString(16).padStart(2,'0')).join('');
const X=l=>70+(l-400)/300*1090,Y=v=>370-v/1.2*280,o=[];const T=(x,y,s,f=sub,z=18,a='start',w=400)=>o.push(`<text x="${x}" y="${y}" fill="${f}" font-size="${z}" text-anchor="${a}" font-weight="${w}">${s}</text>`);
T(40,42,'How much light each print dye blocks',ink,24,'start',600);T(40,68,'Density by wavelength. Values read from Kodak’s published 2383 graph, scaled as the plugin uses them.');
for(const v of[0,.4,.8,1.2]){o.push(`<path d="M70 ${Y(v)}H1160" stroke="${grid}"/>`);T(58,Y(v)+6,v.toFixed(1),sub,16,'end')}
for(const l of[400,450,500,550,600,650,700])T(X(l),396,l+(l==700?' nm':''),sub,16,'middle');
[['#22add0','Cyan dye blocks red',0,652,1.13],['#c4307f','Magenta dye blocks green',1,545,.95],['#b58a00','Yellow dye blocks blue',2,446,.95]].forEach(([c,n,i,l,v])=>{
 const p=D[i].map((v,j)=>[X(d.L[j]),Y(v)]);let s=`M${p[0]}`;for(let j=0;j<15;j++){const a=p[j-1]||p[j],b=p[j],e=p[j+1],f=p[j+2]||e;s+=`C${[b[0]+(e[0]-a[0])/6,b[1]+(e[1]-a[1])/6,e[0]-(f[0]-b[0])/6,e[1]-(f[1]-b[1])/6].map(q=>q.toFixed(1))} ${e.map(q=>q.toFixed(1))}`}
 o.push(`<path d="${s}" fill="none" stroke="${c}" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/>`);const w=n.length*8.6+22,x=X(l)-w/2;o.push(`<path d="M${x} ${Y(v)-6}h14" stroke="${c}" stroke-width="4"/>`);T(x+22,Y(v),n,ink,17)});
T(40,462,'More dye makes a color deeper and darker together',ink,24,'start',600);T(40,488,'What the plugin’s dye stage puts out. The number is the amount of dye.');
const q=[.25,.5,.75,1,1.5,2,3];q.forEach((a,i)=>T(170+i*142+70,520,a,sub,16,'middle'));
[['Red',[0,1,1]],['Green',[1,0,1]],['Blue',[1,1,0]]].forEach(([n,m],r)=>{T(40,568+r*66,n,ink,18);q.forEach((a,i)=>o.push(`<rect x="${171+i*142}" y="${532+r*66}" width="138" height="58" rx="4" fill="${hex(clear(...m.map(z=>z*a)))}"/>`))});
const alt='Top: density curves of the cyan, magenta and yellow print dyes from 400 to 700 nm. They overlap. Bottom: red, green and blue swatches that get deeper and darker as dye density rises from 0.25 to 3.';
fs.writeFileSync(new URL('images/dye-density.svg',import.meta.url),`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1200 746" role="img" font-family="system-ui,-apple-system,'Segoe UI',Helvetica,Arial,sans-serif"><title>${alt}</title><rect width="1200" height="746" rx="12" fill="${bg}"/>${o.join('')}</svg>\n`);
const lum=v=>v[0]*.2126+v[1]*.7152+v[2]*.0722;console.log('red luminance at density .5, 1, 2:',[.5,1,2].map(a=>lum(clear(0,a,a)).toFixed(3)));
