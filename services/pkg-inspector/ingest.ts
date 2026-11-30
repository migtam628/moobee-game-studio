import {inspect} from "./inspect.ts";
import {realpath,copyFile,rename,rm,writeFile,mkdir,link} from "node:fs/promises";
import {resolve,sep,join} from "node:path";
import {randomUUID} from "node:crypto";
const [flag,source,title,provenance]=process.argv.slice(2);
if(flag!=="--authorized"||!source||!title?.trim()||title.length>160||!provenance?.trim()||provenance.length>500)throw Error("usage: --authorized relative.pkg title provenance");
const root=await realpath("/library"), input=await realpath(resolve(root,source));
if(!input.startsWith(root+sep))throw Error("outside library");
const out="/catalog";await mkdir(out,{recursive:true});
const staging=join(out,randomUUID()+".part");
try{
 await copyFile(input,staging,1);
 const data=await inspect(staging);
 const dest=join(out,data.sha256+".pkg");
 try{await link(staging,dest);}catch(e){if((e as NodeJS.ErrnoException).code!=="EEXIST")throw e;const existing=await inspect(dest);if(existing.sha256!==data.sha256)throw Error("existing package mismatch");}
 const manifest={...data,title:title.trim(),provenance:provenance.trim(),authorized:true};
 const manifestTmp=join(out,randomUUID()+".json.part");
 try{await writeFile(manifestTmp,JSON.stringify(manifest),{flag:"wx",mode:0o644});await rename(manifestTmp,join(out,data.sha256+".json"));}finally{await rm(manifestTmp,{force:true});}
 console.log(JSON.stringify(manifest));
}finally{await rm(staging,{force:true});}
