// The page that the phone or laptop opens at http://192.168.4.1
#pragma once

static const char WEB_PAGE[] = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Lyrics Player</title>
<style>
body{font:17px/1.45 system-ui,sans-serif;margin:0;background:#f3f5f4;color:#17211d}
main{max-width:520px;margin:auto;padding:20px}
h1{font-size:24px;margin:0 0 16px}
h2{font-size:18px;margin:28px 0 10px}
p{margin:0 0 12px}
label.pick,button{display:block;box-sizing:border-box;width:100%;padding:13px;margin:0 0 12px;
border:1px solid #9db0a7;border-radius:8px;background:#fff;color:inherit;font:inherit;text-align:center;cursor:pointer}
label.main,button.main{background:#0b6b4a;border-color:#0b6b4a;color:#fff;font-weight:600}
input[type=file]{position:absolute;opacity:0;width:1px;height:1px}
label.pick:focus-within,button:focus-visible{outline:3px solid #58a88b;outline-offset:2px}
canvas#tv{width:100%;display:block;background:#000;border-radius:8px;margin:0 0 12px}
video{width:100%;max-height:30vh;background:#000;border-radius:8px;display:none;margin:0 0 12px}
video.sound{height:54px}
#status{min-height:1.5em}
.row{display:grid;grid-template-columns:1fr 1fr;gap:0 12px}
textarea{box-sizing:border-box;width:100%;height:170px;padding:10px;font:15px/1.5 system-ui,sans-serif;border:1px solid #9db0a7;border-radius:8px}
select{font:inherit;padding:8px;margin-left:8px}
input[type=range]{width:45%;margin-left:8px;vertical-align:middle}
input[type=color]{width:52px;height:36px;margin:0 12px 0 6px;vertical-align:middle}
#tapline{font-size:21px;font-weight:600;min-height:2.8em}
#next{padding:30px}
[hidden]{display:none!important}
</style></head><body><main>
<h1>ESP32 Lyrics Player</h1>
<label class="pick main"><input id="file" type="file" accept="audio/*,video/*"><span>Choose a song or video</span></label>
<canvas id="tv" width="320" height="240" aria-label="Preview of the display"></canvas>
<video id="v" controls playsinline></video>
<p id="status" role="status">Connected. Choose a song or video.</p>

<h2>Lyrics</h2>
<div id="edit">
<label class="pick"><input id="lrc" type="file" accept=".lrc,.srt,.vtt,.txt,text/*,application/octet-stream"><span>Add a lyrics file (LRC, SRT, TXT)</span></label>
<p><textarea id="text" aria-label="Lyrics" placeholder="Or paste the lyrics here, one line per row"></textarea></p>
<div class="row"><button id="tap">Match to the song</button><button id="save">Save lyrics file</button></div>
</div>
<div id="sync" hidden>
<p>Press the button at the moment this line begins:</p>
<p id="tapline"></p>
<button id="next" class="main">Line starts now</button>
<div class="row"><button id="undo">Back one line</button><button id="cancel">Cancel</button></div>
</div>
<p><label>Lyrics earlier / later<input id="shift" type="range" min="-3" max="3" step="0.1" value="0"> <output id="sv">0.0 s</output></label></p>

<h2>Background</h2>
<p><label>Style<select id="style">
<option value="auto">Automatic</option><option value="waves">Waves</option><option value="bars">Equaliser</option>
<option value="stars">Stars</option><option value="glow">Glow</option><option value="video">The video itself</option>
<option value="cover">Album cover</option><option value="photo">My photo</option></select></label></p>
<label class="pick"><input id="pic" type="file" accept="image/*"><span>Use my own photo</span></label>
<p><label>Colours<input id="c1" type="color" value="#123a8c" aria-label="Background colour 1"></label><input id="c2" type="color" value="#c2338f" aria-label="Background colour 2">
<label>Lyrics<input id="c3" type="color" value="#ffd84a"></label></p>

<h2>Sound</h2>
<p><label>Speaker volume<input id="vol" type="range" min="0" max="100" value="50"></label></p>
<p><label>Picture delay<input id="delay" type="range" min="0" max="900" step="25" value="400"> <output id="dv">400 ms</output></label></p>
<p><label><input id="here" type="checkbox"> Also play sound on this device</label></p>

<h2>Test and fix</h2>
<div class="row">
<button data-go="/beep">Sound test</button><button data-go="/bars">Colour test</button>
<button data-go="/turn">Turn picture</button><button data-go="/swap">Swap red and blue</button>
<button data-go="/invert">Invert colours</button>
</div>
</main>
<script>
function $(i){return document.getElementById(i)}
var RATE=32000,MAXWAIT=RATE/2,BW=160,BH=120,W=320,H=240;
var v=$('v'),st=$('status');
function say(s){st.textContent=s}

// ---- timer that keeps running when another window is in front ----
var waiting={},waitId=0,clock=null;
try{
  clock=new Worker(URL.createObjectURL(new Blob(['onmessage=function(e){setTimeout(function(){postMessage(e.data.i)},e.data.t)}'])));
  clock.onmessage=function(e){var r=waiting[e.data];delete waiting[e.data];if(r)r()};
}catch(e){clock=null}
function wait(ms){return new Promise(function(r){
  if(!clock){setTimeout(r,ms);return}
  waiting[++waitId]=r;clock.postMessage({i:waitId,t:ms});
})}

// ---- sound: song -> low-pass -> 32 kHz mono 16-bit samples ----
var ac=null,monitor=null,ear=null,spectrum=new Uint8Array(128),sound=[],soundLen=0,pos=0,last=0,frames=[];
function clearQueues(){sound=[];soundLen=0;frames=[]}
function startSound(){
  try{
    if(!ac){
      ac=new (window.AudioContext||window.webkitAudioContext)();
      var src=ac.createMediaElementSource(v),lp=ac.createBiquadFilter(),sp=ac.createScriptProcessor(2048,2,1);
      lp.type='lowpass';lp.frequency.value=13000;
      ear=ac.createAnalyser();ear.fftSize=256;ear.smoothingTimeConstant=0.7;src.connect(ear);
      monitor=ac.createGain();monitor.gain.value=$('here').checked?1:0;
      src.connect(monitor);monitor.connect(ac.destination);
      src.connect(lp);lp.connect(sp);sp.connect(ac.destination);
      sp.onaudioprocess=onSound;
    }
    if(ac.state!=='running')ac.resume();
  }catch(e){say('This browser cannot send the sound. Try Chrome or Safari.')}
}
function onSound(e){
  if(v.paused)return;
  var b=e.inputBuffer,l=b.getChannelData(0),r=b.numberOfChannels>1?b.getChannelData(1):l;
  var g=$('vol').value/100,step=ac.sampleRate/RATE,n=l.length,out=new Int16Array(Math.ceil(n/step)+2),k=0;
  g*=g;
  while(pos<n){
    var i=Math.floor(pos),f=pos-i,x=i?(l[i-1]+r[i-1])/2:last,y=(l[i]+r[i])/2,s=(x+(y-x)*f)*g*32767;
    out[k++]=s>32767?32767:s<-32768?-32768:s;
    pos+=step;
  }
  pos-=n;last=(l[n-1]+r[n-1])/2;
  sound.push(out.subarray(0,k));soundLen+=k;
  while(soundLen>MAXWAIT)soundLen-=sound.shift().length;
}

// ---- lyrics: LRC (also with word times), SRT, VTT or plain text ----
var lines=[],plain=[],timed=false,title='',artist='';
function secs(m,s){return +m*60+parseFloat(String(s).replace(/[,:]/,'.'))}
function stamp(t,a,b){
  var c=Math.round(Math.max(0,t)*100),m=Math.floor(c/6000),s=(c%6000)/100;
  return (a||'[')+(m<10?'0':'')+m+':'+(s<10?'0':'')+s.toFixed(2)+(b||']');
}
function fromSrt(text){
  var out=[],re=/(?:(\d+):)?(\d+):(\d+[.,]\d+)\s*-->\s*(?:(\d+):)?(\d+):(\d+[.,]\d+)/;
  text.split(/\n\s*\n/).forEach(function(block){
    var rows=block.split('\n'),at=-1,m;
    rows.some(function(r,i){m=re.exec(r);if(m)at=i;return m});
    if(at<0)return;
    var words=rows.slice(at+1).join(' ').replace(/<[^>]*>/g,'').trim();
    if(words)out.push({a:(m[1]||0)*3600+secs(m[2],m[3]),b:(m[4]||0)*3600+secs(m[5],m[6]),x:words});
  });
  return out.map(function(o,i){
    var gap=!out[i+1]||out[i+1].a-o.b>2;
    return stamp(o.a)+o.x+(gap?'\n'+stamp(o.b):'');
  }).join('\n');
}
function readLyrics(){
  var text=$('text').value,shift=0;
  lines=[];plain=[];
  text.split(/\r?\n/).forEach(function(row){
    var times=[],m,rest=row.trim(),tag=/^\[(\d+):(\d+(?:[.:]\d+)?)\]\s*/;
    while((m=tag.exec(rest))){times.push(secs(m[1],m[2]));rest=rest.slice(m[0].length)}
    if(!times.length){
      m=/^\[(ti|ar|offset|al|by|length|re|ve|au|la|tool|#)\s*:(.*)\]$/i.exec(rest);
      if(m){
        if(/^ti$/i.test(m[1]))title=m[2].trim();
        if(/^ar$/i.test(m[1]))artist=m[2].trim();
        if(/^offset$/i.test(m[1]))shift=(parseFloat(m[2])||0)/1000;
      }else if(rest)plain.push(rest);
      return;
    }
    var words=[],w=/<(\d+):(\d+(?:[.:]\d+)?)>([^<]*)/g,k;
    while((k=w.exec(rest)))if(k[3].trim())words.push({t:secs(k[1],k[2]),x:k[3].trim()});
    times.forEach(function(t){
      lines.push(words.length?{t:t,w:words,own:true}:
        {t:t,w:rest.split(/\s+/).filter(Boolean).map(function(x){return {t:0,x:x}})});
    });
  });
  timed=lines.length>0;
  if(!timed&&plain.length&&isFinite(v.duration)&&v.duration>0){
    lines=plain.map(function(x,i){
      return {t:v.duration*(0.04+0.92*i/plain.length),w:x.split(/\s+/).map(function(y){return {t:0,x:y}})};
    });
  }
  lines.forEach(function(l){l.t-=shift;if(l.own)l.w=l.w.map(function(x){return {t:x.t-shift,x:x.x}})});
  lines.sort(function(a,b){return a.t-b.t});
  maskKey='';
}
function setLyrics(text){
  text=text.replace(/^\uFEFF/,'').replace(/\r\n?/g,'\n');
  $('text').value=text.indexOf('-->')>0?fromSrt(text):text;
  readLyrics();
}
function lyricsNote(){
  if(!lines.length&&!plain.length)return 'Now add the lyrics below.';
  return timed?'Lyrics ready.':'These lyrics have no times, so they are only spread evenly. Press "Match to the song".';
}

// ---- MP3 tags: title, artist, lyrics and cover picture ----
async function readTags(file){
  var h=new Uint8Array(await file.slice(0,10).arrayBuffer());
  if(h[0]!==73||h[1]!==68||h[2]!==51||h[3]<3||h[3]>4)return {};
  function safe(b,i){return b[i]<<21|b[i+1]<<14|b[i+2]<<7|b[i+3]}
  var b=new Uint8Array(await file.slice(10,10+safe(h,6)).arrayBuffer()),i=0,tags={};
  if(h[5]&64)i=h[3]===4?safe(b,0):(b[0]<<24|b[1]<<16|b[2]<<8|b[3])+4;
  function dec(e,d){
    if(e===1){var be=d[0]===254&&d[1]===255;return new TextDecoder(be?'utf-16be':'utf-16le').decode(d)}
    return new TextDecoder(['latin1','','utf-16be','utf-8'][e]||'latin1').decode(d);
  }
  function endOf(e,d,p){ // position after the zero that ends a text
    var wide=e===1||e===2;
    for(;p<d.length;p+=wide?2:1)if(!d[p]&&(!wide||!d[p+1]))return p+(wide?2:1);
    return d.length;
  }
  while(i+10<b.length&&b[i]){
    var id=String.fromCharCode(b[i],b[i+1],b[i+2],b[i+3]);
    var n=h[3]===4?safe(b,i+4):(b[i+4]<<24|b[i+5]<<16|b[i+6]<<8|b[i+7])>>>0;
    var d=b.subarray(i+10,i+10+n);i+=10+n;
    if(!d.length)continue;
    if(id==='TIT2')tags.title=dec(d[0],d.subarray(1)).replace(/[\0\uFEFF]/g,'').trim();
    if(id==='TPE1')tags.artist=dec(d[0],d.subarray(1)).replace(/\0+$/,'').replace(/[\uFEFF]/g,'').replace(/\0/g,', ').trim();
    if(id==='USLT')tags.lyrics=dec(d[0],d.subarray(endOf(d[0],d,4))).replace(/[\0\uFEFF]/g,'').trim();
    if(id==='APIC'&&!tags.cover){
      var z=endOf(0,d,1),mime=dec(0,d.subarray(1,z-1));
      tags.cover=new Blob([d.subarray(endOf(d[0],d,z+1))],{type:mime.indexOf('/')>0?mime:'image/jpeg'});
    }
  }
  return tags;
}
function loadImage(blob){return new Promise(function(done){
  var im=new Image(),u=URL.createObjectURL(blob);
  im.onload=function(){
    // keep a small copy: quick to draw many times per second
    var s=Math.max(200/im.width,150/im.height),c=document.createElement('canvas');
    c.width=Math.ceil(im.width*s);c.height=Math.ceil(im.height*s);
    c.getContext('2d').drawImage(im,0,0,c.width,c.height);
    URL.revokeObjectURL(u);done(c);
  };
  im.onerror=function(){URL.revokeObjectURL(u);done(null)};
  im.src=u;
})}

// ---- background, 160x120, moves with the music ----
var bgc=document.createElement('canvas');bgc.width=BW;bgc.height=BH;
var bg=bgc.getContext('2d',{willReadFrequently:true});
var cover=null,photo=null,seed=0,stars=[],lastT=0,travel=0;
for(var q=0;q<70;q++)stars.push([Math.random()*2-1,Math.random()*2-1,Math.random()]);
function styleNow(){
  var s=$('style').value;
  if(s==='auto')s=v.videoWidth?'video':cover?'cover':['waves','bars','stars','glow'][seed%4];
  if(s==='video'&&!v.videoWidth||s==='cover'&&!cover||s==='photo'&&!photo)s='waves';
  return s;
}
function band(a,b){var s=0;for(var i=a;i<b;i++)s+=spectrum[i];return s/(b-a)/255}
function fill(im,iw,ih,zoom){
  var s=Math.max(BW/iw,BH/ih)*zoom;
  bg.drawImage(im,(BW-iw*s)/2,(BH-ih*s)/2,iw*s,ih*s);
}
function dark(a){bg.fillStyle='rgba(0,0,0,'+a+')';bg.fillRect(0,0,BW,BH)}
function background(){
  var now=performance.now()/1000,dt=Math.min(0.2,now-lastT),i,x,y;lastT=now;
  if(ear)ear.getByteFrequencyData(spectrum);
  if(v.paused)spectrum.fill(0);
  var bass=band(1,6),mid=band(6,40),a=$('c1').value,b=$('c2').value,s=styleNow();
  travel+=dt*(0.4+2.2*bass);
  if(s==='video'){bg.fillStyle='#000';bg.fillRect(0,0,BW,BH);fill(v,v.videoWidth,v.videoHeight,1);dark(0.3);return}
  if(s==='cover'||s==='photo'){var im=s==='cover'?cover:photo;fill(im,im.width,im.height,1.05+0.03*Math.sin(now*0.4)+0.07*bass);dark(0.4);return}
  var g=bg.createLinearGradient(0,0,BW*0.4,BH);g.addColorStop(0,a);g.addColorStop(1,b);
  bg.fillStyle=g;bg.fillRect(0,0,BW,BH);
  if(s==='waves'){
    for(i=0;i<4;i++){
      bg.beginPath();bg.moveTo(0,BH);
      for(x=0;x<=BW;x+=4){
        y=50+i*18+Math.sin(x*0.035+travel*(1.1+i*0.35)+i*1.7)*(5+14*(i%2?mid:bass)+3*i*bass);
        bg.lineTo(x,y);
      }
      bg.lineTo(BW,BH);bg.fillStyle=i%2?'rgba(255,255,255,.10)':'rgba(0,0,0,.22)';bg.fill();
    }
  }else if(s==='bars'){
    dark(0.45);
    for(i=0;i<20;i++){
      var h=3+band(1+i*3,4+i*3)*100;
      bg.fillStyle=g;bg.fillRect(i*8+1,BH-h,6,h);
      bg.fillStyle='rgba(255,255,255,.55)';bg.fillRect(i*8+1,BH-h-2,6,1);
    }
  }else if(s==='stars'){
    dark(0.6);
    stars.forEach(function(p){
      p[2]-=dt*(0.08+0.7*bass);if(p[2]<=0.04){p[0]=Math.random()*2-1;p[1]=Math.random()*2-1;p[2]=1}
      var z=p[2],r=1+(1-z)*2;
      bg.fillStyle='rgba(255,255,255,'+(1.05-z)+')';
      bg.fillRect(BW/2+p[0]/z*60,BH/2+p[1]/z*45,r,r);
    });
  }else{
    dark(0.5);
    for(i=0;i<4;i++){
      x=BW/2+Math.sin(travel*0.6+i*1.9)*55;y=BH/2+Math.cos(travel*0.5+i*2.3)*38;
      var r=28+34*(i%2?mid:bass)+i*4,rg=bg.createRadialGradient(x,y,0,x,y,r);
      rg.addColorStop(0,i%2?a:b);rg.addColorStop(1,'transparent');
      bg.globalAlpha=0.85;bg.fillStyle=rg;bg.fillRect(0,0,BW,BH);bg.globalAlpha=1;
    }
  }
}

// ---- lyrics, 320x240, sharp. 0 = clear, 1 = outline, 2 = white, 3 = lyrics colour ----
var txc=document.createElement('canvas');txc.width=W;txc.height=H;
var tx=txc.getContext('2d',{willReadFrequently:true});
var ovc=document.createElement('canvas');ovc.width=W;ovc.height=H;
var ov=ovc.getContext('2d'),mask=new Uint8Array(W*H/4),maskKey='';
function font(z){tx.font='700 '+z+'px system-ui,"Noto Sans","Noto Sans Tamil","Noto Sans Devanagari",sans-serif'}
function letters(x){
  if(window.Intl&&Intl.Segmenter)return Array.from(new Intl.Segmenter().segment(x),function(s){return s.segment});
  return Array.from(x);
}
function layout(words,z,room){ // words -> rows that fit the width
  font(z);
  var gap=tx.measureText(' ').width,rows=[[]],width=0;
  words.forEach(function(w,i){
    var parts=tx.measureText(w.x).width>room?letters(w.x):[w.x];
    parts.forEach(function(p,k){
      var pw=tx.measureText(p).width,g=width&&!k?gap:0;
      if(width&&width+g+pw>room){rows.push([]);width=0;g=0}
      rows[rows.length-1].push({x:p,i:i,at:width+g});width+=g+pw;rows[rows.length-1].width=width;
    });
  });
  return rows;
}
function put(words,most,least,maxRows,cy,sung){
  var z=most,rows=layout(words,z,W-24);
  while(rows.length>maxRows&&z>least){z-=2;rows=layout(words,z,W-24)}
  var step=z*1.25,y=cy-(rows.length-1)*step/2;
  tx.textBaseline='middle';tx.textAlign='left';tx.lineJoin='round';
  [0,1].forEach(function(pass){rows.forEach(function(r,n){r.forEach(function(p){
    var x=(W-r.width)/2+p.at;
    if(pass){tx.fillStyle=p.i<sung?'#0f0':'#f00';tx.fillText(p.x,x,y+n*step)}
    else{tx.strokeStyle='#00f';tx.lineWidth=Math.max(4,z/5);tx.strokeText(p.x,x,y+n*step)}
  })})});
}
function asWords(s){return s.split(/\s+/).filter(Boolean).map(function(x){return {x:x}})}
function lyrics(){
  var t=v.currentTime-$('shift').value,at=-1,i,sung=0,key;
  for(i=0;i<lines.length&&lines[i].t<=t;i++)at=i;
  var line=lines[at],intro=!line&&title&&(!lines.length||t<lines[0].t);
  if(line&&line.own)line.w.forEach(function(w){if(w.t<=t)sung++});
  else if(line)sung=line.w.length;
  key=[at,sung,intro,title,artist,lines.length,$('c3').value].join('|');
  if(key===maskKey)return;
  maskKey=key;
  tx.clearRect(0,0,W,H);
  if(intro){
    put(asWords(title),32,16,3,105,0);
    if(artist)put(asWords(artist),18,14,1,195,99);
  }else if(line){
    if(line.w.length)put(line.w,34,16,4,105,sung);
    var nx=lines[at+1];
    if(nx&&nx.w.length)put(nx.w,17,13,1,216,0);
  }
  var p=tx.getImageData(0,0,W,H).data,im=ov.createImageData(W,H),o=im.data,c=parseInt($('c3').value.slice(1),16);
  mask.fill(0);
  for(var j=0,k=0;j<p.length;j+=4,k++){
    if(p[j+3]<110)continue;
    var red=p[j],grn=p[j+1],blu=p[j+2],s=blu>red&&blu>grn?1:grn>red?3:2;
    mask[k>>2]|=s<<(6-(k&3)*2);
    o[j]=s===1?0:s===2?255:c>>16;o[j+1]=s===1?0:s===2?255:c>>8&255;o[j+2]=s===1?0:s===2?255:c&255;o[j+3]=255;
  }
  ov.putImageData(im,0,0);
}

// ---- one picture: 120 blocks of (background row + 2 lyrics rows) ----
var tv=$('tv').getContext('2d');
function picture(){
  background();lyrics();
  tv.drawImage(bgc,0,0,W,H);tv.drawImage(ovc,0,0);
  var p=bg.getImageData(0,0,BW,BH).data,o=new Uint8Array(BH*480),i=0;
  for(var y=0;y<BH;y++){
    var j=y*480;
    for(var x=0;x<BW;x++,i+=4){
      var d=(x+y&1)*4; // light dithering hides colour steps
      var c=(Math.min(255,p[i]+d)>>3)<<11|(Math.min(255,p[i+1]+d/2)>>2)<<5|Math.min(255,p[i+2]+d)>>3;
      o[j++]=c>>8;o[j++]=c&255;
    }
    o.set(mask.subarray(y*160,y*160+160),j);
  }
  return o;
}
function colour565(){
  var c=parseInt($('c3').value.slice(1),16);
  return ((c>>19&31)<<11|(c>>10&63)<<5|c>>3&31).toString(16);
}

// ---- page controls ----
document.addEventListener('click',startSound);
var url=null;
$('file').onchange=async function(){
  var f=this.files[0];if(!f)return;
  endTap();clearQueues();v.pause();
  if(url)URL.revokeObjectURL(url);
  say('Reading the file...');
  var tags={};
  try{tags=await readTags(f)}catch(e){}
  title=tags.title||f.name.replace(/\.[^.]*$/,'').replace(/_/g,' ');artist=tags.artist||'';
  cover=tags.cover?await loadImage(tags.cover):null;
  seed=0;for(var i=0;i<title.length;i++)seed=(seed*31+title.charCodeAt(i))>>>0;
  $('c1').value=hue(seed%360,45,22);$('c2').value=hue((seed+70)%360,60,42);
  if(lyricsFor!==f.name){setLyrics(tags.lyrics||'');lyricsFor=f.name}
  url=URL.createObjectURL(f);v.style.display='block';v.src=url;v.className='sound';
  startSound();
  var p=v.play();if(p)p.catch(function(){if(!v.error)say('Press play. '+lyricsNote())});
};
var lyricsFor='';
function hue(h,s,l){ // colour as #rrggbb
  s/=100;l/=100;
  function f(n){var k=(n+h/30)%12,c=l-s*Math.min(l,1-l)*Math.max(-1,Math.min(k-3,9-k,1));return ('0'+Math.round(c*255).toString(16)).slice(-2)}
  return '#'+f(0)+f(8)+f(4);
}
$('lrc').onchange=async function(){
  if(!this.files[0])return;
  var raw=await this.files[0].arrayBuffer(),b=new Uint8Array(raw),enc='utf-8';
  if(b[0]===255&&b[1]===254)enc='utf-16le';if(b[0]===254&&b[1]===255)enc='utf-16be';
  setLyrics(new TextDecoder(enc).decode(raw));this.value='';say(lyricsNote());
};
$('text').oninput=readLyrics;
$('pic').onchange=async function(){
  if(!this.files[0])return;
  photo=await loadImage(this.files[0]);
  if(photo)$('style').value='photo';else say('That picture could not be opened.');
  this.value='';
};
$('save').onclick=function(){
  if(!$('text').value.trim()){say('There are no lyrics to save yet.');return}
  var a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([$('text').value],{type:'application/octet-stream'}));
  a.download=(title||'lyrics').replace(/[^\p{L}\p{M}\p{N} ._-]/gu,'')+'.lrc';a.click();
};

// ---- match lyrics to the song by tapping ----
var tapRows=null,tapTimes=[];
function showTap(){$('tapline').textContent=tapRows[tapTimes.length]}
function endTap(){tapRows=null;$('sync').hidden=true;$('edit').hidden=false}
$('tap').onclick=function(){
  if(!v.src){say('Choose a song first.');return}
  var rows=$('text').value.split('\n').map(function(r){return r.replace(/\[[^\]]*\]|<\d[^>]*>/g,'').trim()}).filter(Boolean);
  if(!rows.length){say('Paste the lyrics first.');return}
  tapRows=rows;tapTimes=[];$('edit').hidden=true;$('sync').hidden=false;
  $('here').checked=true;$('here').onchange();
  v.currentTime=0;v.play();showTap();
};
$('next').onclick=function(){
  tapTimes.push(Math.max(0,v.currentTime-0.15));
  if(tapTimes.length<tapRows.length){showTap();return}
  $('text').value=tapRows.map(function(r,i){return stamp(tapTimes[i])+r}).join('\n');
  endTap();readLyrics();v.currentTime=0;say('Done. Press "Save lyrics file" to keep it.');
};
$('undo').onclick=function(){if(tapTimes.length){v.currentTime=Math.max(0,tapTimes.pop()-3);showTap()}};
$('cancel').onclick=endTap;

v.onloadedmetadata=function(){v.className=v.videoWidth?'':'sound';readLyrics()};
v.onerror=function(){if(v.src)say('This browser cannot play that file. Try MP3 or MP4 (H.264).')};
v.onpause=function(){if(!v.error)say('Paused. '+lyricsNote())};
v.onseeking=clearQueues;
v.onplaying=function(){startSound();count=0;since=performance.now();say('Playing. '+lyricsNote())};
$('delay').oninput=function(){$('dv').textContent=this.value+' ms'};
$('shift').oninput=function(){$('sv').textContent=(+this.value).toFixed(1)+' s'};
$('here').onchange=function(){if(monitor)monitor.gain.value=this.checked?1:0};
document.querySelectorAll('[data-go]').forEach(function(b){b.onclick=function(){commands.push(b.dataset.go)}});

// ---- send sound and pictures to the ESP32 ----
var commands=[],count=0,since=0,holdUntil=0,lastShot=0,sendMs=50;
async function send(pic){
  var a=soundLen*2,o=new Uint8Array(a+(pic?pic.length:0)),p=0;
  if(!o.length)return;
  sound.forEach(function(s){o.set(new Uint8Array(s.buffer,s.byteOffset,s.length*2),p);p+=s.length*2});
  sound=[];soundLen=0;
  if(pic)o.set(pic,a);
  var r=await fetch('/show/'+a+'/'+colour565(),{method:'POST',body:o});
  if(!r.ok)throw 0;
  await r.text();
}
async function run(){
  while(true){
    try{
      if(commands.length){
        var go=commands.shift();
        await fetch(go,{cache:'no-store'});
        if(go!=='/beep')holdUntil=performance.now()+1200;
        continue;
      }
      var now=performance.now(),due=null,hold=v.paused?0:$('delay').value-sendMs;
      if(v.readyState>=2&&now-lastShot>=(v.paused?250:30)){lastShot=now;frames.push({t:now,d:picture()})}
      // Hold each picture back so that it matches the buffered sound
      while(frames.length&&now-frames[0].t>=hold)due=frames.shift().d;
      if(now<holdUntil)due=null;
      if(!due){
        if(soundLen)await send(null);
        await wait(5);
        continue;
      }
      var began=performance.now();
      await send(due);
      sendMs+=(performance.now()-began-sendMs)*0.1;
      count++;
      var t=performance.now()-since;
      if(t>2000&&!v.paused){
        if(ac&&ac.state!=='running')say('Tap this page to turn on the sound.');
        else if(!tapRows)say('Playing: '+(count*1000/t).toFixed(1)+' pictures per second. '+(timed?'':lyricsNote()));
        count=0;since=performance.now();
      }
    }catch(e){
      say('Lost connection. Check that you are still on the ESP32-TFT Wi-Fi.');
      clearQueues();
      await wait(1000);
    }
  }
}
run();
</script></body></html>)HTML";
