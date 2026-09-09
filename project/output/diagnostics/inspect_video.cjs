const fs = require('fs');
const path = require('path');
const { chromium } = require('C:/Users/yjs10/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async () => {
  const browser = await chromium.launch({executablePath:'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true});
  try {
    const page = await browser.newPage({viewport:{width:1280,height:1600}});
    await page.setContent('<body style="margin:0;background:#ddd"><video muted></video><canvas></canvas></body>');
    const data = fs.readFileSync('C:/Users/yjs10/Downloads/KakaoTalk_20260907_213352572.mp4').toString('base64');
    const meta = await page.evaluate(async data => {
      const v=document.querySelector('video');
      await new Promise((resolve,reject)=>{v.onloadeddata=resolve;v.onerror=()=>reject(new Error('video decode failed'));v.src='data:video/mp4;base64,'+data;});
      const count=28,w=320,h=Math.round(320*v.videoHeight/v.videoWidth),cellH=h+24;
      const c=document.querySelector('canvas');c.width=w*4;c.height=cellH*7;
      const ctx=c.getContext('2d');ctx.fillStyle='#ddd';ctx.fillRect(0,0,c.width,c.height);
      for(let i=0;i<count;i++){
        const t=Math.min(v.duration-0.05,(i+0.1)*v.duration/count);
        await new Promise(resolve=>{v.onseeked=resolve;v.currentTime=t;});
        const x=i%4*w,y=Math.floor(i/4)*cellH;
        ctx.drawImage(v,x,y,w,h);ctx.fillStyle='#111';ctx.font='16px monospace';ctx.fillText(t.toFixed(2)+' s',x+8,y+h+18);
      }
      v.style.display='none';
      return {duration:v.duration,width:v.videoWidth,height:v.videoHeight,image:c.toDataURL('image/png')};
    },data);
    fs.writeFileSync(path.join(__dirname,'video-contact-sheet.png'),Buffer.from(meta.image.split(',')[1],'base64'));
    delete meta.image;console.log(JSON.stringify(meta));
  } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exit(1);});
