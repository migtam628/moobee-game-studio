import {Queue} from "../transfer/queue.ts";
import {resolve} from "node:path";
const origin=new URL(process.env.MOOBEE_ORIGIN??"");
if(origin.username||origin.password||origin.pathname!=="/"||origin.search||origin.hash||!(origin.protocol==="https:"||origin.protocol==="http:"&&["localhost","127.0.0.1","[::1]"].includes(origin.hostname)))throw Error("configure a trusted server origin");
const token=process.env.MOOBEE_TOKEN??"";
if(!/^[a-f0-9]{64}$/.test(token))throw Error("paired device token required");
const workers=Number(process.env.MOOBEE_WORKERS??"2"),limit=Number(process.env.MOOBEE_BYTES_PER_SECOND??"0");
const q=new Queue(resolve(process.env.MOOBEE_QUEUE??"./private-queue"),limit,workers,origin.origin);await q.load();
const [cmd,id]=process.argv.slice(2);
if(cmd==="list")console.log(JSON.stringify(q.list(),null,2));
else if(cmd==="add"){
 if(!id||!/^[a-f0-9]{8}-[a-f0-9]{4}-[a-f0-9]{4}-[a-f0-9]{4}-[a-f0-9]{12}$/.test(id))throw Error("package UUID required");
 const res=await fetch(origin.origin+"/api/v1/catalog",{headers:{Authorization:"Bearer "+token},redirect:"error",signal:AbortSignal.timeout(10000)});if(!res.ok)throw Error("catalog unavailable");
 const data=await res.json();const p=data.packages?.find((x:{id:string})=>x.id===id);if(!p)throw Error("package not authorized");
 console.log(await q.add({url:origin.origin+"/api/v1/packages/"+id+"/download",size:Number(p.size_bytes),sha256:p.sha256}));
}else if(cmd==="resume"&&id)await q.resume(id);
else if(cmd==="run"){let stopping=false;process.once("SIGINT",()=>{stopping=true;q.pause();});while(!stopping){const ran=await Promise.all(Array.from({length:workers},()=>q.runNext(token)));if(!ran.some(Boolean))break;}console.log(JSON.stringify(q.list(),null,2));}
else throw Error("usage: list | add UUID | resume UUID | run");
