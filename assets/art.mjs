// Deterministic landscape studies. Run with Node, then encode the BMPs as quality-94 JPEG.
import { writeFileSync } from 'node:fs'
const W=3840, H=2160
let seed=112331
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
const {sin,cos,abs,pow,max,min,exp,sqrt}=Math
const clamp = x=>max(0,min(x,1))
const rgb = s=>s.match(/../g).map(x=>parseInt(x,16))
const mix=(a,b,t)=>a.map((c,i)=>c+(b[i]-c)*clamp(t))
const palette=s=>s.split(' ').map(rgb)
function gradient(colors,t){
  t=clamp(t)*(colors.length-1)
  let i=min(colors.length-2,Math.floor(t))
  return mix(colors[i],colors[i+1],t-i)
}
const data=Buffer.alloc(54+W*H*3)
data.write('BM')
for (const [i,n] of [[2,data.length],[10,54],[14,40],[18,W],[22,-H],[26,0x180001]])data.writeInt32LE(n,i)
function pixel(x,y,c,g=0){
  if(x<0||y<0||x>=W||y>=H)return
  let i=54+((H-1-(H-1-y))*W+x)*3
  for(let k=2;k>=0;k--)data[i++]=min(255,max(0,c[k]+g+.5))
}
function save(name){writeFileSync(new URL(name+'.bmp',import.meta.url),data)}
function peaks(name,sky,ridges,light,sun,night){
  const cx=night?.33:.685, cy=night?.29:.355
  for(let j=0;j<H;j++){
    let c=gradient(sky,j/H*1.53)
    for(let i=0;i<W;i++){
      const x=i/W, y=j/H, d=sqrt(((x-cx)*W/H)**2+(y-cy)**2)
      const haze=sin(17*y+2*cos(7*x))+sin(36*y+sin(10*x))
      const fog=exp(-d*d*7)*(.48+haze*.035)
      let tone=mix(c,light,fog)
      if(d<.084)tone=sun
      if(night && rand()<.00053 && j<H*.48)tone=mix(tone,sun,rand()*.9)
      pixel(i,j,tone,rand()*3-1.5)
    }
  }
  for(let k=0;k<ridges.length;k++){
    const ridge=new Float64Array(W), slope=k%2?1:-1
    for(let x=0;x<W;x++){
      let t=x/W
      ridge[x]=(.44+k*.087+.095*sin(4.3*t+1.97*k)+slope*.05*sin(12*t+k)+.017*cos(28*t+k))*H
    }
    for(let step=320;step>1;step=Math.floor(step/2)){
      let a=0,b=rand()-.5
      for(let x=0;x<W;x++){
        if(x%step===0){a=b;b=rand()-.5}
        ridge[x]+=(a+(b-a)*(x%step/step))*pow(step,.82)*.93
      }
    }
    const c=ridges[k], mist=k===ridges.length-1?c:mix(c,sky.at(-1),.44)
    for(let i=0;i<W;i++){
      let start=Math.floor(ridge[i])
      for(let j=start;j<H;j++){
        const fog=clamp((j-start)/470)
        pixel(i,j,mix(c,mist,fog*fog),rand()*3-1.5)
      }
      if(k>=2&&rand()<.25){
        const h=Math.floor((.1+rand()*.9)*pow(2.3,k-1)*6)
        for(let a=0;a<h;a++){
          let width=Math.floor(a*(.03+rand()*.13))
          for(let x=-width;x<=width;x++)pixel(i+x,start-h+a+Math.floor(abs(x)*.4),c)
        }
      }
    }
  }
  save(name)
}
peaks('Ember',palette('564d91 c87999 ffac7a ffd99c'),palette('df7371 b64e66 743561 3c2854 201e41 10152b 0a0c1c'),rgb('ffb455'),rgb('fff6c4'),false)
peaks('Solstice',palette('07142e 154776 339891 b9ebcc'),palette('34728c 245974 164064 122c4b 101e39 091327 060f21'),rgb('5be5d4'),rgb('ecfff8'),true)
for(const [name,colors] of [['Tide','050e24 153585 577dff 96f1ff 1982ae 13225c 090f2a'],['Petal','280f36 ac3056 f99b7e ffe8b0 fe7257 801345 361134']]){
  const pal=palette(colors)
  for(let j=0;j<H;j++)for(let i=0;i<W;i++){
    let x=i/W,y=j/H, z=0
    for(let k=0;k<6;k++){
      let d=y-(.45+.26*sin(4.9*x+.65*k+1.6)+.095*k+.12*cos(7*x+.32*k))
      if(d>0)z=.5+.48*(1-exp(-d*9))
      else if(!k)z=.5*exp(d*6)
    }
    pixel(i,j,gradient(pal,z),rand()*3-1.5)
  }
  save(name)
}
