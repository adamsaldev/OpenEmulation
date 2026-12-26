// Frame-accurate video export. Reads MP4/MOV, decodes with WebCodecs, grades every frame, writes H.264.
// Sound is copied byte for byte.
const FCC=(v,o)=>String.fromCharCode(v.getUint8(o),v.getUint8(o+1),v.getUint8(o+2),v.getUint8(o+3));
const U64=(v,o)=>v.getUint32(o)*4294967296+v.getUint32(o+4);
function boxes(v,a,b){const r=[];while(a+8<=b){let s=v.getUint32(a),h=8;const t=FCC(v,a+4);if(s==1){s=U64(v,a+8);h=16}else if(s==0)s=b-a;if(s<h||a+s>b)break;r.push({t,a,d:a+h,e:a+s});a+=s}return r}
const kid=(v,b,...path)=>{for(const t of path){b=b&&boxes(v,b.d,b.e).find(x=>x.t==t)}return b};
class Unsupported extends Error{}
async function readMovie(file){
 let p=0,moov=null,brand='',frag=false;
 while(p+8<=file.size){const v=new DataView(await file.slice(p,p+16).arrayBuffer());let s=v.getUint32(0);const t=FCC(v,4);if(s==1)s=U64(v,8);else if(s==0)s=file.size-p;if(s<8)break;
  if(t=='ftyp')brand=FCC(v,8);if(t=='moof')frag=true;if(t=='moov')moov=new DataView(await file.slice(p,p+s).arrayBuffer());p+=s}
 if(!moov)throw new Unsupported('Video export reads MP4 and MOV files. Convert this clip to MP4 first.');
 if(frag)throw new Unsupported('This is a fragmented MP4, which export cannot read yet. Re-save it as a normal MP4 first.');
 const v=moov,root={d:8,e:v.byteLength},mv=kid(v,root,'mvhd'),V1=v.getUint8(mv.d),scale=v.getUint32(mv.d+(V1?20:12));
 const out={brand,scale,moov:v,file,video:null,audio:null};
 for(const tk of boxes(v,root.d,root.e).filter(b=>b.t=='trak')){const mdia=kid(v,tk,'mdia'),kind=FCC(v,kid(v,mdia,'hdlr').d+8);if(kind=='vide'&&!out.video)out.video=videoTrack(v,tk,mdia,scale);else if(kind=='soun'&&!out.audio)out.audio=audioTrack(v,tk,mdia)}
 if(!out.video||!out.video.samples.length)throw new Unsupported('No video track was found in this file.');
 return out}
function chunkMap(v,st){const co=kid(v,st,'stco'),c6=kid(v,st,'co64'),b=co||c6,n=v.getUint32(b.d+4),off=[];for(let i=0;i<n;i++)off.push(co?v.getUint32(b.d+8+i*4):U64(v,b.d+8+i*8));
 const sc=kid(v,st,'stsc'),m=v.getUint32(sc.d+4),per=new Array(n);for(let i=0;i<m;i++){const f=v.getUint32(sc.d+8+i*12)-1,c=v.getUint32(sc.d+12+i*12),e=i+1<m?v.getUint32(sc.d+20+i*12)-1:n;for(let k=f;k<e;k++)per[k]=c}return{off,per}}
function videoTrack(v,tk,mdia,scale){
 const th=kid(v,tk,'tkhd'),mo=th.d+(v.getUint8(th.d)?52:40),mx=[0,4,12,16].map(o=>Math.round(v.getInt32(mo+o)/65536));
 const rot={'1,0,0,1':0,'0,1,-1,0':90,'-1,0,0,-1':180,'0,-1,1,0':270}[mx.join()]??0;
 const mh=kid(v,mdia,'mdhd'),ts=v.getUint32(mh.d+(v.getUint8(mh.d)?20:12)),st=kid(v,mdia,'minf','stbl'),sd=kid(v,st,'stsd'),en=boxes(v,sd.d+8,sd.e)[0];
 const w=v.getUint16(en.d+24),h=v.getUint16(en.d+26),ex=boxes(v,en.d+78,en.e),H=n=>n.toString(16).padStart(2,'0'),raw=b=>new Uint8Array(v.buffer.slice(v.byteOffset+b.d,v.byteOffset+b.e));let codec,description;
 const a=ex.find(b=>b.t=='avcC'),c=ex.find(b=>b.t=='hvcC'),o=ex.find(b=>b.t=='av1C');
 if(a){description=raw(a);codec=en.t+'.'+H(description[1])+H(description[2])+H(description[3])}
 else if(c){description=raw(c);const d=description;let f=((d[2]<<24|d[3]<<16|d[4]<<8|d[5])>>>0),r=0;for(let i=0;i<32;i++){r=(r<<1|f&1)>>>0;f>>>=1}const k=[...d.slice(6,12)];while(k.length&&!k.at(-1))k.pop();codec=`${en.t}.${['','A','B','C'][d[1]>>6]}${d[1]&31}.${r.toString(16)}.${d[1]>>5&1?'H':'L'}${d[12]}${k.map(x=>'.'+x.toString(16)).join('')}`}
 else if(o){const d=raw(o);codec=`av01.${d[1]>>5}.${String(d[1]&31).padStart(2,'0')}${d[2]>>7?'H':'M'}.${d[2]>>6&1?(d[2]>>5&1?12:10):'08'}`}
 else throw new Unsupported(`Browsers cannot decode this video format (${en.t.trim()}). Convert it to H.264 or HEVC first, or use the Resolve effect.`);
 const {off,per}=chunkMap(v,st),sz=kid(v,st,'stsz'),fix=v.getUint32(sz.d+4),n=v.getUint32(sz.d+8),S=[];let i=0;
 off.forEach((q,k)=>{for(let j=0;j<per[k]&&i<n;j++,i++){const s=fix||v.getUint32(sz.d+12+i*4);S.push({off:q,size:s,key:false});q+=s}});
 const tt=kid(v,st,'stts');let t=0;i=0;for(let k=0,m=v.getUint32(tt.d+4);k<m;k++){const c=v.getUint32(tt.d+8+k*8),d=v.getUint32(tt.d+12+k*8);for(let j=0;j<c&&i<S.length;j++){S[i].pts=t;S[i].dur=d;i++;t+=d}}
 const ct=kid(v,st,'ctts');if(ct){i=0;for(let k=0,m=v.getUint32(ct.d+4);k<m;k++){const c=v.getUint32(ct.d+8+k*8),d=v.getInt32(ct.d+12+k*8);for(let j=0;j<c&&i<S.length;j++)S[i++].pts+=d}}
 const ss=kid(v,st,'stss');if(ss)for(let k=0,m=v.getUint32(ss.d+4);k<m;k++)S[v.getUint32(ss.d+8+k*4)-1].key=true;else S.forEach(s=>s.key=true);
 // edit list: skip trimmed lead-in, honour a delayed start
 let start=S.reduce((m,s)=>Math.min(m,s.pts),Infinity),delay=0,len=Infinity;const el=kid(v,tk,'edts','elst');
 if(el){const V=v.getUint8(el.d),m=v.getUint32(el.d+4);let q=el.d+8;for(let k=0;k<m;k++){const du=V?U64(v,q):v.getUint32(q),neg=v.getInt32(q+(V?8:4))<0,me=V?U64(v,q+8):v.getUint32(q+4);if(neg)delay+=du;else{start=me;if(du)len=du/scale*ts;break}q+=V?20:12}}
 return{w,h,rot,ts,codec,description,samples:S,start,delay,len}}
function audioTrack(v,tk,mdia){const st=kid(v,mdia,'minf','stbl'),sd=kid(v,st,'stsd'),en=boxes(v,sd.d+8,sd.e)[0];if(!en||!kid(v,st,'stsz'))return null;
 const {off,per}=chunkMap(v,st),sz=kid(v,st,'stsz'),fix=v.getUint32(sz.d+4),pcm=/^(sowt|twos|in24|in32|lpcm|fl32|fl64|ipcm|fpcm|raw |NONE)$/.test(en.t);let i=0,unit=fix;
 if(pcm&&fix<=1){const ver=v.getUint16(en.d+8);unit=ver==1?v.getUint32(en.d+28)/Math.max(1,v.getUint32(en.d+20)):ver==0?v.getUint16(en.d+16)*v.getUint16(en.d+18)/8:v.getUint32(en.d+56)}
 const chunks=off.map((o,k)=>{let s=0;if(unit)s=unit*per[k];else for(let j=0;j<per[k];j++)s+=v.getUint32(sz.d+12+4*i++);return{off:o,size:s}});
 const th=kid(v,tk,'tkhd');return{tk,chunks,mp4:en.t=='mp4a'||en.t=='ac-3'||en.t=='Opus',id:v.getUint32(th.d+(v.getUint8(th.d)?20:12)),dur:v.getUint8(th.d)?U64(v,th.d+28):v.getUint32(th.d+20)}}
// --- writing
const cat=a=>{const o=new Uint8Array(a.reduce((s,x)=>s+x.length,0));let p=0;for(const x of a){o.set(x,p);p+=x.length}return o};
const enc=(...f)=>cat(f.map(x=>{if(x instanceof Uint8Array)return x;if(typeof x=='string')return Uint8Array.from(x,c=>c.charCodeAt(0));const[n,b]=x,o=new Uint8Array(b);let k=n;for(let i=b-1;i>=0;i--){o[i]=k%256;k=Math.floor(k/256)}return o}));
const u4=n=>[n<0?n+4294967296:n,4],u2=n=>[n,2],u1=n=>[n,1],u8=n=>[n,8],zero=n=>new Uint8Array(n);
const box=(t,...f)=>{const b=enc(...f);return enc(u4(b.length+8),t,b)};
const table=(n,w,fill)=>{const o=new Uint8Array(n*w),d=new DataView(o.buffer);for(let i=0;i<n;i++)fill(d,i*w,i);return o};
const co64=o=>box('co64',u4(0),u4(o.length),table(o.length,8,(d,p,i)=>{d.setUint32(p,Math.floor(o[i]/4294967296));d.setUint32(p+4,o[i]>>>0)}));
const MATRIX=enc(u4(65536),zero(12),u4(65536),zero(12),u4(0x40000000));
function copyTrack(v,b,offs){if(b.t=='stco'||b.t=='co64')return co64(offs);if(['trak','mdia','minf','stbl'].includes(b.t))return box(b.t,...boxes(v,b.d,b.e).map(k=>copyTrack(v,k,offs)));return new Uint8Array(v.buffer,v.byteOffset+b.a,b.e-b.a)}
function writeMoov(m,frames,cfg,w,h,aOff){
 const V=m.video,ts=V.ts,end=frames.at(-1),len=end.t+end.dur,mdur=Math.round(len/ts*m.scale),id=m.audio&&m.audio.id==1?2:1,cs=cfg.colorSpace||{};
 const code=(k,o,d)=>o[cs[k]]??d,colr=box('colr','nclx',u2(code('primaries',{bt709:1,bt470bg:5,smpte170m:6,bt2020:9},1)),u2(code('transfer',{bt709:1,smpte170m:6,'iec61966-2-1':13},1)),u2(code('matrix',{rgb:0,bt709:1,bt470bg:5,smpte170m:6},1)),u1(cs.fullRange?128:0));
 const entry=box('avc1',zero(6),u2(1),zero(16),u2(w),u2(h),u4(72*65536),u4(72*65536),u4(0),u2(1),zero(32),u2(24),u2(65535),box('avcC',new Uint8Array(cfg.description)),colr);
 const runs=[];for(const f of frames){const r=runs.at(-1);if(r&&r[1]==f.dur)r[0]++;else runs.push([1,f.dur])}const keys=frames.flatMap((f,i)=>f.key?[i+1]:[]);
 const stbl=box('stbl',box('stsd',u4(0),u4(1),entry),box('stts',u4(0),u4(runs.length),...runs.flatMap(r=>[u4(r[0]),u4(r[1])])),box('stss',u4(0),u4(keys.length),table(keys.length,4,(d,p,i)=>d.setUint32(p,keys[i]))),box('stsc',u4(0),u4(1),u4(1),u4(1),u4(1)),box('stsz',u4(0),u4(0),u4(frames.length),table(frames.length,4,(d,p,i)=>d.setUint32(p,frames[i].size))),co64(frames.map(f=>f.off)));
 const lead=V.delay+Math.round(frames[0].t0/ts*m.scale),edits=[...(lead?[[lead,-1]]:[]),[mdur,0]];
 const trak=box('trak',box('tkhd',u4(3),u4(0),u4(0),u4(id),u4(0),u4(lead+mdur),zero(8),u2(0),u2(0),u2(0),u2(0),MATRIX,u4(w*65536),u4(h*65536)),box('edts',box('elst',u4(0),u4(edits.length),...edits.flatMap(e=>[u4(e[0]),u4(e[1]),u4(65536)]))),
  box('mdia',box('mdhd',u4(0),u4(0),u4(0),u4(ts),u4(len),u2(0x55c4),u2(0)),box('hdlr',u4(0),u4(0),'vide',zero(12),'Video\0'),box('minf',box('vmhd',u4(1),zero(8)),box('dinf',box('dref',u4(0),u4(1),box('url ',u4(1)))),stbl)));
 const a=m.audio?[copyTrack(m.moov,m.audio.tk,aOff)]:[];
 return box('moov',box('mvhd',u4(0),u4(0),u4(0),u4(m.scale),u4(Math.max(lead+mdur,m.audio?m.audio.dur:0)),u4(65536),u2(256),zero(10),MATRIX,zero(24),u4(id+(m.audio?m.audio.id:0)+1)),trak,...a)}
const reader=file=>{let a=0,buf=new Uint8Array(0);return async(o,n)=>{if(o<a||o+n>a+buf.length){a=o;buf=new Uint8Array(await file.slice(o,o+Math.max(n,8<<20)).arrayBuffer());if(buf.length<n)throw Error('The source file ended early. It may be damaged.')}return buf.slice(o-a,o-a+n)}};
// draw(frame, rotation, index) must leave the finished picture on `canvas`
async function exportVideo(file,canvas,draw,progress,signal){
 if(!('VideoEncoder'in window&&'VideoDecoder'in window))throw new Unsupported('This browser cannot encode video. Use a current version of Chrome or Edge.');
 const m=await readMovie(file),V=m.video,w=canvas.width&~1,h=canvas.height&~1;
 const dcfg={codec:V.codec,codedWidth:V.w,codedHeight:V.h,...(V.description&&{description:V.description})};
 if(!(await VideoDecoder.isConfigSupported(dcfg).catch(()=>({}))).supported)throw new Unsupported(`This computer cannot decode ${V.codec} in the browser. Convert the clip to H.264 first, or use the Resolve effect.`);
 const keep=V.samples.filter(s=>s.pts>=V.start&&s.pts<V.start+V.len),secs=keep.reduce((s,f)=>s+f.dur,0)/V.ts,fps=keep.length/secs;
 const bitrate=Math.round(Math.min(120e6,Math.max(4e6,w*h*fps*.35)));let ecfg=null;
 for(const codec of['avc1.640028','avc1.64002a','avc1.640033','avc1.640034','avc1.4d0034','avc1.42e034']){const c={codec,width:w,height:h,bitrate,framerate:Math.round(fps),latencyMode:'quality',avc:{format:'avc'}};if((await VideoEncoder.isConfigSupported(c).catch(()=>({}))).supported){ecfg=c;break}}
 if(!ecfg)throw new Unsupported(`This computer cannot encode ${w} x ${h} H.264 in the browser.`);
 const mov=m.brand=='qt  '||(m.audio&&!m.audio.mp4),head=mov?box('ftyp','qt  ',u4(512),'qt  '):box('ftyp','isom',u4(512),'isomiso2avc1mp41');
 let pos=head.length+16,parts=[],hold=[],held=0,fail=null,cfg=null,n=0,lastKey=-Infinity;const frames=[],times=[],aOff=[],get=reader(file),getA=reader(file);
 const put=b=>{hold.push(b);held+=b.length;pos+=b.length;if(held>32<<20){parts.push(new Blob(hold));hold=[];held=0}};
 const durs=new Map(V.samples.map(s=>[Math.round(s.pts/V.ts*1e6),s]));
 const en=new VideoEncoder({error:e=>fail??=e,output:(c,meta)=>{if(meta?.decoderConfig&&!cfg)cfg=meta.decoderConfig;const b=new Uint8Array(c.byteLength);c.copyTo(b);frames.push({off:pos,size:b.length,key:c.type=='key',ts:c.timestamp});put(b)}});
 const de=new VideoDecoder({error:e=>fail??=e,output:f=>{try{const s=durs.get(f.timestamp);if(!fail&&s&&s.pts>=V.start&&s.pts<V.start+V.len){draw(f,V.rot,n);const o=new VideoFrame(canvas,{timestamp:f.timestamp,visibleRect:{x:0,y:0,width:w,height:h}}),key=f.timestamp-lastKey>=2e6;if(key)lastKey=f.timestamp;en.encode(o,{keyFrame:key});o.close();times.push(s);n++}}catch(e){fail??=e}finally{f.close()}}});
 const check=()=>{if(signal.aborted)throw new DOMException('Cancelled','AbortError');if(fail)throw fail};
 const sound=async upTo=>{while(m.audio&&aOff.length<upTo){const c=m.audio.chunks[aOff.length];aOff.push(pos);put(await getA(c.off,c.size))}};
 try{en.configure(ecfg);de.configure(dcfg);
  for(let i=0;i<V.samples.length;i++){const s=V.samples[i];check();de.decode(new EncodedVideoChunk({type:s.key?'key':'delta',timestamp:Math.round(s.pts/V.ts*1e6),data:await get(s.off,s.size)}));
   while(de.decodeQueueSize>6||en.encodeQueueSize>6){check();await new Promise(r=>setTimeout(r,2))}
   if(i%12==0){progress(n/keep.length);if(m.audio)await sound(Math.floor(i/V.samples.length*m.audio.chunks.length));await new Promise(r=>setTimeout(r,0))}}
  await de.flush();check();await en.flush();check();if(m.audio)await sound(m.audio.chunks.length);
  if(n!=keep.length||frames.length!=n)throw Error(`Only ${Math.min(n,frames.length)} of ${keep.length} frames could be processed, so nothing was saved.`);
  const byTs=new Map(times.map(s=>[Math.round(s.pts/V.ts*1e6),s]));const t0=times[0].pts-V.start;frames.forEach((f,i)=>{const s=byTs.get(f.ts),nx=times[i+1];if(s!==times[i])throw Error('The encoder returned frames out of order.');f.t0=t0;f.t=s.pts-times[0].pts;f.dur=nx?nx.pts-s.pts:s.dur});
  if(hold.length)parts.push(new Blob(hold));const moov=writeMoov(m,frames,cfg,w,h,aOff);progress(1);
  return{blob:new Blob([head,enc(u4(1),'mdat',u8(pos-head.length)),...parts,moov],{type:mov?'video/quicktime':'video/mp4'}),ext:mov?'mov':'mp4',frames:n,fps,w,h,audio:!!m.audio,codec:ecfg.codec}
 }finally{for(const c of[de,en])if(c.state!='closed')c.close()}}
