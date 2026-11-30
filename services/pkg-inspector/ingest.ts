import {inspect} from "./inspect.ts";
import {parseSfo} from "./sfo.ts";
import {open} from "node:fs/promises";
import {constants} from "node:fs";
import {realpath,copyFile,rename,rm,writeFile,mkdir,link} from "node:fs/promises";
import {resolve,sep,join} from "node:path";
import {randomUUID} from "node:crypto";
const [flag,source,title,provenance,sfoPath]=process.argv.slice(2);
if(flag!=="--authorized"||!source||!title?.trim()||title.length>160||!provenance?.trim()||provenance.length>500)throw Error("usage: --authorized relative.pkg title provenance");
const root=await realpath("/library"), input=await realpath(resolve(root,source));
if(!input.startsWith(root+sep))throw Error("outside library");
let metadata:Record<string,string|number>|undefined;
if(sfoPath){const path=await realpath(resolve(root,sfoPath));if(!path.startsWith(root+sep))throw Error("outside library");const f=await open(path,constants.O_RDONLY|constants.O_NOFOLLOW);try{const st=await f.stat();if(!st.isFile()||st.size>1024*1024||st.size<20)throw Error("invalid SFO size");const buf=Buffer.alloc(st.size);if((await f.read(buf,0,buf.length,0)).bytesRead!==buf.length)throw Error("short SFO");metadata=parseSfo(buf);}finally{await f.close();}}
const out="/catalog";await mkdir(out,{recursive:true});
const staging=join(out,randomUUID()+".part");
try{
 await copyFile(input,staging,1);
 const data=await inspect(staging);
 const dest=join(out,data.sha256+".pkg");
 try{await link(staging,dest);}catch(e){if((e as NodeJS.ErrnoException).code!=="EEXIST")throw e;const existing=await inspect(dest);if(existing.sha256!==data.sha256)throw Error("existing package mismatch");}
 const {embeddedMetadata,...details}=data;const selected=embeddedMetadata??metadata;
 const manifest={...details,title:title.trim(),provenance:provenance.trim(),authorized:true,metadata:selected,metadataSource:embeddedMetadata?"embedded-plaintext":metadata?"operator-supplied-sidecar":undefined};
 const manifestTmp=join(out,randomUUID()+".json.part");
 try{await writeFile(manifestTmp,JSON.stringify(manifest),{flag:"wx",mode:0o644});await rename(manifestTmp,join(out,data.sha256+".json"));}finally{await rm(manifestTmp,{force:true});}
 console.log(JSON.stringify(manifest));
}finally{await rm(staging,{force:true});}
