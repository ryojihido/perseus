
const el=id=>document.getElementById(id),canvas=el('sky'),ctx=canvas.getContext('2d'),photo=new Image(),mask=new Image();
const stars=sourceTable.trim().split('\n').map(row=>row.split(',').map((x,i)=>i==7?x:+x));
let z=1,cx=2250,cy=1500,scale=1,heat=false,chosen=null,drag=null,ready=false;
const clamp=(x,l,h)=>Math.min(h,Math.max(l,x));
const density=document.createElement('canvas');density.width=900;density.height=600;
function draw(){
 el('notice').style.display='none';
 if(!ready)return;
 const w=canvas.width,h=canvas.height;
 scale=Math.min(w/4500,h/3000)*z;
 const hw=Math.min(2250,w/2/scale),hh=Math.min(1500,h/2/scale);
 cx=clamp(cx,hw,4500-hw);cy=clamp(cy,hh,3000-hh);
 const x=w/2-cx*scale,y=h/2-cy*scale;
 ctx.fillStyle='#030811';ctx.fillRect(0,0,w,h);
 if(heat)ctx.drawImage(density,x,y,4500*scale,3000*scale);
 ctx.globalAlpha=heat ? .36 : 1;ctx.drawImage(photo,x,y,4500*scale,3000*scale);ctx.globalAlpha=1;
 if(chosen){
 let m=x+chosen[2]*scale,n=y+chosen[3]*scale;
 const unit=w/canvas.clientWidth;
 ctx.beginPath();ctx.arc(m,n,Math.max(12*unit,9*scale),0,Math.PI*2);
 ctx.lineWidth=3*unit;ctx.strokeStyle='#050913a0';ctx.stroke();ctx.lineWidth=1.4*unit;ctx.strokeStyle='#fff1c4';ctx.stroke();
 }
 el('zoom').innerText=z.toFixed(1)+' ×';
}
function show(s,focus=false){
 chosen=s;
 if(focus){cx=s[2];cy=s[3];z=3}
 el('readings').innerHTML=s?
 [['見かけの色温度','約 '+(Math.round(s[4]/100)*100).toLocaleString()+' K','測光品質　'+s[7]],['周辺の密度 ／ 平方分',s[8].toFixed(2)+' 個','うち明るい点源　'+s[9].toFixed(2)+' 個'],['近赤外線の等級','J　'+s[5].toFixed(2),'Ks　'+s[6].toFixed(2)],['赤経 ・ 赤緯',s[0].toFixed(5)+'°','+'+s[1].toFixed(5)+'°']].map(([a,b,c])=>'<div><span>'+a+'</span><b>'+b+'</b><span>'+c+'</span></div>').join(''):
 ['画面内の点源|13,119 個','明るい点源|2,387 個','左上　NGC 884|χ Persei','右下　NGC 869|h Persei'].map(k=>'<div><span>'+k.split('|')[0]+'</span><b>'+k.split('|')[1]+'</b></div>').join('');
 draw();
}
function resize(){const d=Math.min(devicePixelRatio,3);canvas.width=Math.round(canvas.clientWidth*d);canvas.height=Math.round(canvas.clientHeight*d);draw()}
function mode(t){heat=t;el('ir').setAttribute('aria-pressed',!t);el('den').setAttribute('aria-pressed',t);el('heat').style.display=t?'block':'none';el('tip').style.display=t?'none':'block';draw()}
el('ir').onclick=()=>mode(false);el('den').onclick=()=>mode(true);
el('reset').onclick=()=>{mode(false);cx=2250;cy=1500;z=1;show(null)};
el('plus').onclick=()=>{z=Math.min(12,z*1.65);draw()};el('minus').onclick=()=>{z=Math.max(1,z/1.65);draw()};
for(const [id,x] of [['chi',1424.81],['h',3047.36],['red',1194.30]])el(id).onclick=()=>show(stars.find(s=>s[2]===x),true);
canvas.onpointerdown=e=>{if(!e.isPrimary)return;canvas.setPointerCapture(e.pointerId);drag=[e.clientX,e.clientY,cx,cy]};
canvas.onpointermove=e=>{if(!drag||!e.isPrimary)return;let k=canvas.width/canvas.clientWidth/scale;cx=drag[2]+(drag[0]-e.clientX)*k;cy=drag[3]+(drag[1]-e.clientY)*k;draw()};
canvas.onpointercancel=()=>drag=null;
canvas.onpointerup=e=>{
 if(!drag||!e.isPrimary)return;const moved=Math.hypot(e.clientX-drag[0],e.clientY-drag[1]);drag=null;if(moved>6)return;
 let b=canvas.getBoundingClientRect(),k=canvas.width/b.width/scale;
 let x=cx+(e.clientX-b.left-b.width/2)*k,y=cy+(e.clientY-b.top-b.height/2)*k;
 if(x<0||x>4500||y<0||y>3000)return;
 let best=Infinity,pick;for(const s of stars){const d=Math.hypot(x-s[2],y-s[3])/(1+Math.max(0,12-s[6])*.22);if(d<best){best=d;pick=s}}show(pick)
};
const hosted=/^https?:$/.test(location.protocol);
el('share').hidden=!hosted;
if(location.hostname.endsWith('.github.io')){
 const owner=location.hostname.split('.')[0],repo=location.pathname.split('/')[1];
 if(repo){el('repo').href='https://github.com/'+owner+'/'+repo;el('repo').hidden=false}
}
el('share').onclick=async()=>{
 const u=new URL(location.href);
 u.hash='';
 u.search=new URLSearchParams({x:cx.toFixed(2),y:cy.toFixed(2),z:z.toFixed(4),d:+heat,s:stars.indexOf(chosen)});
 const note=el('notice');note.style.display='block';
 try{await navigator.clipboard.writeText(u.href);note.textContent='表示中の位置と選択した星のリンクをコピーしました。'}
 catch{note.textContent=u.href}
};
function restore(){
 const q=new URLSearchParams(location.search);
 const num=(n,min,max,fallback)=>q.has(n)&&Number.isFinite(+q.get(n))?clamp(+q.get(n),min,max):fallback;
 cx=num('x',0,4500,2250);cy=num('y',0,3000,1500);z=num('z',1,12,1);
 const index=num('s',-1,stars.length-1,-1);
 mode(q.get('d')==='1');show(stars[index]||null)
}
el('compare').onclick=()=>{el('reset').click();mode(true);el('sky').parentElement.parentElement.previousElementSibling.scrollIntoView()};
const steps=[...document.querySelectorAll('#steps button')];
steps.forEach((button,index)=>button.onclick=()=>{
 steps.forEach((b,i)=>{
  b.setAttribute('aria-pressed',i===index);
  el('frame').children[i].hidden=i!==index;
  el('snippet').children[i].hidden=i!==index;
 })
});
el('copycode').onclick=async()=>{
 const code=document.querySelector('#cpp code');
 try{await navigator.clipboard.writeText(code.textContent);el('copycode').textContent='コピーしました'}
 catch{const sel=window.getSelection();sel.removeAllRanges();sel.selectAllChildren(code);el('copycode').textContent='全文を選択しました'}
};
window.onresize=resize;
photo.src='assets/map.jpg';mask.src=densityURL;
Promise.all([photo.decode(),mask.decode()]).then(()=>{
 const dc=density.getContext('2d');dc.drawImage(mask,0,0);
 let pixels=dc.getImageData(0,0,900,600),d=pixels.data,p=[[7,18,42],[20,102,154],[66,195,189],[255,202,110],[255,253,228]];
 for(let i=0;i<d.length;i+=4){let t=d[i]*4/255,k=Math.min(3,Math.floor(t));for(let j=0;j<3;j++)d[i+j]=p[k][j]+(t-k)*(p[k+1][j]-p[k][j])}
 dc.putImageData(pixels,0,0);ready=true;resize();restore()
}).catch(()=>{el('tip').innerText='星図を読み込めませんでした。再読み込みしてください。'});
