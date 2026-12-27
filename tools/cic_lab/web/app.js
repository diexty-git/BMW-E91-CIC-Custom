"use strict";
const $=id=>document.getElementById(id);
const token=document.querySelector('meta[name=lab-token]').content;
let logName="events",lastFrame=-1,busy=false;
const names={idle:"Ожидание",preparing:"Подготовка",ready:"Готово",booting:"Загрузка CIC",running:"Работает",stopping:"Остановка",stopped:"Остановлен",error:"Ошибка"};
async function post(path,body,raw=false){
  const res=await fetch("/api/"+path,{method:"POST",headers:{"X-CIC-Lab-Token":token,"Content-Type":raw?"application/octet-stream":"application/json"},body:raw?body:JSON.stringify(body)});
  if(!res.ok){let a=await res.json();throw Error(a.error||res.status);}
  return res;
}
async function run(fn){try{await fn();await refresh()}catch(e){$("message").textContent=e.message;}}
async function refresh(){
  if(busy)return;busy=true;
  try{
    const res=await fetch("/api/status");if(!res.ok)throw Error("HTTP "+res.status);const s=await res.json();
    $("status").textContent=names[s.state]||s.state;
    const active=["booting","running"].includes(s.state),locked=active||["preparing","stopping"].includes(s.state);
    $("prepare").disabled=locked;$("start").disabled=!["ready","stopped"].includes(s.state);$("stop").disabled=!active&&s.state!=="error";
    $("progress").value=s.boot_pct||0;$("uptime").textContent=Math.floor(s.uptime||0)+" с";$("fps").textContent=Number(s.fps||0).toFixed(1);
    $("fw-state").textContent=names[s.state]||s.state;if(s.error)$("message").textContent=s.error;
    document.querySelectorAll("[data-key],[data-rotor]").forEach(b=>b.disabled=!active||s.engine?.interactive===false);
    if(active&&s.frame_seq>0&&s.frame_seq!==lastFrame){lastFrame=s.frame_seq;$("frame").src="/api/screen?seq="+lastFrame;$("frame").hidden=false;$("placeholder").hidden=true;}
    if(!active){lastFrame=-1;$("frame").hidden=true;$("placeholder").hidden=false;}
    $("packages").replaceChildren(...(s.reviews||[]).map(r=>{const li=document.createElement("li");li.textContent=(r.sha256||"").slice(0,16)+" — карантин";return li;}));
  }catch(e){$("message").textContent=e.message;}finally{busy=false;}
}
async function logs(){try{const r=await fetch("/api/logs");const a=await r.json();const item=logName==="events"?(await (await fetch("/api/status")).json()).events:a[logName];$("log").textContent=typeof item==="string"?item:JSON.stringify(item??a,null,2);}catch(e){$("log").textContent=e.message;}}
$("prepare").onclick=()=>run(()=>post("prepare",{folder:$("firmware").value}));
$("start").onclick=()=>run(()=>post("start",{}));
$("stop").onclick=()=>run(()=>post("stop",{}));
$("review").onclick=()=>run(async()=>{const file=$("plugin").files[0];if(!file)throw Error("Выберите ZIP");await post("review",file,true);$("message").textContent="Пакет проверен и помещён в карантин";});
$("report").onclick=()=>run(async()=>{const r=await post("report",{description:$("description").value});const u=URL.createObjectURL(await r.blob());const a=document.createElement("a");a.href=u;a.download="CIC-Lab-report.zip";a.click();setTimeout(()=>URL.revokeObjectURL(u),1000);});
document.querySelectorAll("[data-key],[data-rotor]").forEach(b=>b.onclick=()=>run(()=>post("control",{action:b.dataset.key?"key":"rotor",value:Number(b.dataset.key||b.dataset.rotor)})));
document.querySelectorAll("[data-log]").forEach(b=>b.onclick=()=>{logName=b.dataset.log;logs();});
$("refresh-logs").onclick=logs;refresh();logs();setInterval(refresh,500);setInterval(logs,3000);
