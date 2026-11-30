import {createHash} from "node:crypto";
import {createReadStream,createWriteStream} from "node:fs";
import {stat,lstat,rename,rm,writeFile,readFile,open,link} from "node:fs/promises";
import {pipeline} from "node:stream/promises";
import {Readable} from "node:stream";
import {setTimeout as delay} from "node:timers/promises";
import {dirname} from "node:path";
import {performance} from "node:perf_hooks";
export type Job={url:string;sha256:string;size:number};
export async function download(job:Job,token:string,dest:string,signal?:AbortSignal,bytesPerSecond=0){
 if(!Number.isSafeInteger(bytesPerSecond)||bytesPerSecond<0)throw Error("invalid bandwidth limit");
 const url=new URL(job.url);
 if(url.username||url.password||url.hash||!(url.protocol==="https:"||(url.protocol==="http:"&&["localhost","127.0.0.1","[::1]"].includes(url.hostname))))throw Error("HTTPS required outside loopback");
 if(!/^[a-f0-9]{64}$/.test(job.sha256)||!Number.isSafeInteger(job.size)||job.size<=0)throw Error("invalid job");
 const part=dest+".part",state=dest+".json",etag='"'+job.sha256+'"';
 const expected=JSON.stringify(job);
 // Recover a file finalized before queue state was committed; never overwrite existing output.
 try{const st=await lstat(dest);if(!st.isFile()||st.size!==job.size||await fileHash(dest)!==job.sha256)throw Error("destination conflict");await syncDirectory(dirname(dest));await rm(part,{force:true});await rm(state,{force:true});await syncDirectory(dirname(dest));return;}catch(e){if((e as NodeJS.ErrnoException).code!=="ENOENT")throw e;}
 let old="";try{old=await readFile(state,"utf8");}catch(e){if((e as NodeJS.ErrnoException).code!=="ENOENT")throw e;}
 if(old!==expected){await rm(part,{force:true});await writeFile(state,expected,{mode:0o600});}
 let offset=0;try{offset=(await stat(part)).size;}catch(e){if((e as NodeJS.ErrnoException).code!=="ENOENT")throw e;}
 if(offset>job.size){await rm(part,{force:true});offset=0;}
 if(offset<job.size){
  const headers:Record<string,string>={Authorization:"Bearer "+token,"Accept-Encoding":"identity"};
  if(offset){headers.Range="bytes="+offset+"-";headers["If-Range"]=etag;}
  const response=await fetch(url,{headers,redirect:"error",signal});
  if(response.headers.get("etag")!==etag||!response.body){await response.body?.cancel();throw Error("unexpected validator");}
  const append=offset>0&&response.status===206;
  if(append){if(response.headers.get("content-range")!=="bytes "+offset+"-"+(job.size-1)+"/"+job.size){await response.body.cancel();throw Error("invalid content range");}}
  else if(response.status===200)offset=0;
  else{await response.body.cancel();throw Error("unexpected status "+response.status);}
  if(response.headers.get("content-length")!==String(job.size-offset)){await response.body.cancel();throw Error("invalid length");}
  let count=offset;const initial=offset,started=performance.now();
  const stream=Readable.fromWeb(response.body as import("node:stream/web").ReadableStream<Uint8Array>);
  async function* bounded(input:AsyncIterable<Buffer>){for await(const chunk of input){count+=chunk.length;if(count>job.size)throw Error("oversized response");if(bytesPerSecond){const wait=(count-initial)*1000/bytesPerSecond-(performance.now()-started);if(wait>0)await delay(wait,undefined,{signal});}yield chunk;}}
  await pipeline(stream,bounded,createWriteStream(part,{flags:append?"a":"w",mode:0o600}),{signal});
 }
 const hash=createHash("sha256");for await(const chunk of createReadStream(part))hash.update(chunk);
 if((await stat(part)).size!==job.size||hash.digest("hex")!==job.sha256){await rm(part,{force:true});throw Error("integrity failure");}
 const fd=await open(part,"r");try{await fd.sync();}finally{await fd.close();}
 await link(part,dest);await syncDirectory(dirname(dest));await rm(part,{force:true});await rm(state,{force:true});await syncDirectory(dirname(dest));
}

async function fileHash(path:string){const h=createHash("sha256");for await(const chunk of createReadStream(path))h.update(chunk);return h.digest("hex");}
async function syncDirectory(path:string){const f=await open(path,"r");try{await f.sync();}finally{await f.close();}}
