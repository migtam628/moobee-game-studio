import {Queue} from "../transfer/queue.ts";
import {acquireQueue,requestStop,writerStatus,quarantineStaleWriter} from "./coordination.ts";
import {resolve} from "node:path";
import {validatePrivateQueue} from "./private-storage.ts";
const root=resolve(process.env.MOOBEE_QUEUE??"./private-queue");const [cmd,id,confirmation]=process.argv.slice(2);
if(cmd==="storage-check"){await validatePrivateQueue(root,true);process.exit(0);}
if(cmd==="pause-owned"){if(!id||! /^[1-9][0-9]{0,9}$/.test(id))throw Error("invalid writer PID");await requestStop(root,Number(id));process.exit(0);}
const origin=new URL(process.env.MOOBEE_ORIGIN??"");
if(origin.username||origin.password||origin.pathname!=="/"||origin.search||origin.hash||!(origin.protocol==="https:"||origin.protocol==="http:"&&["localhost","127.0.0.1","[::1]"].includes(origin.hostname)))throw Error("configure a trusted server origin");
const token=process.env.MOOBEE_TOKEN??"";
if(!/^[a-f0-9]{64}$/.test(token))throw Error("paired device token required");
const workers=Number(process.env.MOOBEE_WORKERS??"2"),limit=Number(process.env.MOOBEE_BYTES_PER_SECOND??"0");
if(cmd==="writer-status"){await validatePrivateQueue(root,true);console.log(await writerStatus(root));process.exit(0);}
if(cmd==="recover-stale"){console.log(await quarantineStaleWriter(root,id==="--confirm"));process.exit(0);}
if(cmd==="pause"){await requestStop(root);process.exit(0);}
const lease=await acquireQueue(root);try{
const q=new Queue(root,limit,workers,origin.origin);await q.load();
if(cmd==="list")console.log(JSON.stringify(q.list(),null,2));
else if(cmd==="add"){
 if(!id||!/^[a-f0-9]{8}-[a-f0-9]{4}-[a-f0-9]{4}-[a-f0-9]{4}-[a-f0-9]{12}$/.test(id))throw Error("package UUID required");
 const res=await fetch(origin.origin+"/api/v1/catalog",{headers:{Authorization:"Bearer "+token},redirect:"error",signal:AbortSignal.timeout(10000)});if(!res.ok)throw Error("catalog unavailable");
 const data=await res.json();const p=data.packages?.find((x:{id:string})=>x.id===id);if(!p)throw Error("package not authorized");
 console.log(await q.add({url:origin.origin+"/api/v1/packages/"+id+"/download",size:Number(p.size_bytes),sha256:p.sha256}));
}else if(cmd==="resume"&&id)await q.resume(id);
else if(cmd==="clean-staging"&&id)await q.cleanStaging(id,confirmation==="--confirm");
else if(cmd==="run"){let stopping=false;const stop=()=>{stopping=true;q.pause();};process.once("SIGINT",stop);const parentPipe=process.env.MOOBEE_GUI_PARENT_PIPE==="1";if(parentPipe){process.stdin.once("end",stop);process.stdin.once("error",stop);process.stdin.resume();}const timer=setInterval(()=>{void lease.stopped().then(v=>{if(v){stopping=true;q.pause();}}).catch(()=>{stopping=true;q.pause();});},250);try{while(!stopping){const ran=await Promise.all(Array.from({length:workers},()=>q.runNext(token)));if(!ran.some(Boolean))break;}}finally{clearInterval(timer);if(parentPipe){process.stdin.pause();process.stdin.removeListener("end",stop);process.stdin.removeListener("error",stop);}}console.log(JSON.stringify(q.list(),null,2));}
else throw Error("usage: list | add UUID | resume UUID | run | pause | writer-status | recover-stale --confirm | clean-staging UUID --confirm");

}finally{await lease.release();}
