import {validatePrivateQueue} from "./private-storage.ts";
import {syncDirectory} from "../transfer/durability.ts";
import {mkdir,lstat,writeFile,readFile,rm,rename} from "node:fs/promises";import {join} from "node:path";import {randomUUID} from "node:crypto";
const ownerPattern=/^[1-9][0-9]{0,10}:[a-f0-9-]{36}$/;
async function ownerOf(dir:string){const st=await lstat(dir);if(!st.isDirectory()||st.isSymbolicLink())throw Error("invalid writer");const path=join(dir,"owner"),meta=await lstat(path);if(!meta.isFile()||meta.isSymbolicLink()||meta.size>64)throw Error("invalid owner");const owner=await readFile(path,"utf8");if(!ownerPattern.test(owner))throw Error("invalid owner");return owner;}
const privateRoot=validatePrivateQueue;
export async function acquireQueue(root:string){
 await privateRoot(root,true);
 const dir=join(root,".writer"),owner=String(process.pid)+":"+randomUUID();await mkdir(dir,{mode:0o700});try{await writeFile(join(dir,"owner"),owner,{flag:"wx",mode:0o600,flush:true});await syncDirectory(dir);await syncDirectory(root);}catch(e){await rm(dir,{recursive:true,force:true});throw e;}
 return {async stopped(){try{return (await readFile(join(dir,"stop-"+owner.split(":")[1]),"utf8"))===owner;}catch(e){if((e as NodeJS.ErrnoException).code==="ENOENT")return false;throw e;}},async release(){if(await ownerOf(dir)!==owner)throw Error("writer ownership changed");await rm(dir,{recursive:true,force:true});await syncDirectory(root);}};
}
export async function requestStop(root:string,expectedPid?:number){await privateRoot(root);const dir=join(root,".writer"),owner=await ownerOf(dir);if(expectedPid!==undefined&&Number(owner.split(":")[0])!==expectedPid)throw Error("writer ownership changed");try{await writeFile(join(dir,"stop-"+owner.split(":")[1]),owner,{mode:0o600,flag:"wx",flush:true});await syncDirectory(dir);}catch(e){if((e as NodeJS.ErrnoException).code!=="EEXIST")throw e;}}
export async function writerStatus(root:string):Promise<"active"|"absent"|"stale"|"unknown">{const dir=join(root,".writer");try{await lstat(dir);}catch(e){return (e as NodeJS.ErrnoException).code==="ENOENT"?"absent":"unknown";}try{const owner=await ownerOf(dir),pid=Number(owner.split(":")[0]);if(!Number.isSafeInteger(pid)||pid<=0||pid>2147483647)return "unknown";try{process.kill(pid,0);return "active";}catch(e){return (e as NodeJS.ErrnoException).code==="ESRCH"?"stale":"unknown";}}catch{return "unknown";}}

 // Explicit operator recovery only, local filesystem, same host. Never remove queue data.
export async function quarantineStaleWriter(root:string,confirmed:boolean){if(!confirmed)throw Error("confirmation required");await privateRoot(root);const guard=join(root,".recovery");await mkdir(guard,{mode:0o700});try{const dir=join(root,".writer"),owner=await ownerOf(dir);if(await writerStatus(root)!=="stale"||await ownerOf(dir)!==owner)throw Error("writer not confirmed stale");const name=".writer-quarantine-"+randomUUID();await rename(dir,join(root,name));await syncDirectory(root);return name;}finally{await rm(guard,{recursive:true,force:true});}}
