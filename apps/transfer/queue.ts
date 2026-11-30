import {mkdir,readFile,rename,writeFile,open,statfs,stat} from "node:fs/promises";import {join} from "node:path";import {randomUUID} from "node:crypto";import {download,type Job} from "./download.ts";
export type Entry={id:string;job:Job;status:"queued"|"running"|"paused"|"done"|"failed";error?:string};
export class Queue {
 private entries:Entry[]=[];private active=false;private abort?:AbortController;private chain=Promise.resolve();
 private root:string;private bytesPerSecond:number;
 constructor(root:string,bytesPerSecond=0){this.root=root;this.bytesPerSecond=bytesPerSecond;}
 private path(){return join(this.root,"queue.json");}
 private save(){const snapshot=JSON.stringify(this.entries);const next=this.chain.catch(()=>{}).then(async()=>{const tmp=this.path()+"."+randomUUID()+".tmp";const f=await open(tmp,"wx",0o600);try{await f.writeFile(snapshot);await f.sync();}finally{await f.close();}await rename(tmp,this.path());const dir=await open(this.root,"r");try{await dir.sync();}finally{await dir.close();}});this.chain=next;return next;}
 async load(){await mkdir(this.root,{recursive:true,mode:0o700});try{const raw=JSON.parse(await readFile(this.path(),"utf8"));if(!Array.isArray(raw)||raw.length>1000||raw.some((x:Entry)=>!x||!/^[a-f0-9-]{36}$/.test(x.id)||!["queued","running","paused","done","failed"].includes(x.status)||!x.job||!Number.isSafeInteger(x.job.size)||x.job.size<=0||!/^[a-f0-9]{64}$/.test(x.job.sha256)))throw Error("invalid queue");this.entries=raw;for(const e of this.entries)if(e.status==="running")e.status="queued";await this.save();}catch(e){if((e as NodeJS.ErrnoException).code!=="ENOENT")throw e;}}
 list(){return structuredClone(this.entries);}
 async add(job:Job){if(this.entries.length>=1000)throw Error("queue full");const e:Entry={id:randomUUID(),job:structuredClone(job),status:"queued"};this.entries.push(e);await this.save();return e.id;}
 async resume(id:string){const e=this.entries.find(x=>x.id===id);if(!e||!["paused","failed"].includes(e.status))throw Error("not resumable");e.status="queued";delete e.error;await this.save();}
 pause(){this.abort?.abort();}
 async runNext(token:string){if(this.active)return false;const e=this.entries.find(x=>x.status==="queued");if(!e)return false;this.active=true;this.abort=new AbortController();try{e.status="running";await this.save();const dest=join(this.root,e.id+".pkg");let partial=0;try{partial=(await stat(dest+".part")).size;}catch(err){if((err as NodeJS.ErrnoException).code!=="ENOENT")throw err;}const free=await statfs(this.root,{bigint:true});if(free.bavail*free.bsize<BigInt(Math.max(0,e.job.size-partial)))throw Error("insufficient disk space");await download(e.job,token,dest,this.abort.signal,this.bytesPerSecond);e.status="done";delete e.error;}catch(err){e.status=this.abort.signal.aborted?"paused":"failed";e.error=e.status==="paused"?"paused":"transfer failed";}finally{this.abort=undefined;try{await this.save();}finally{this.active=false;}}return true;}
}
