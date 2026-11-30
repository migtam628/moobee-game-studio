import {open,readFile} from "node:fs/promises";
import {constants} from "node:fs";
import {join} from "node:path";
export const validHash=(s:unknown):s is string=>typeof s==="string"&&/^[a-f0-9]{64}$/.test(s);
export async function manifest(root:string,hash:string){
 if(!validHash(hash))throw Error("invalid hash");
 const f=await open(join(root,hash+".json"),constants.O_RDONLY|constants.O_NOFOLLOW);
 let m;try{if((await f.stat()).size>8192)throw Error("manifest too large");m=JSON.parse(await f.readFile("utf8"));}finally{await f.close();}
 if(m.sha256!==hash||m.authorized!==true||!Number.isSafeInteger(m.sizeBytes)||m.sizeBytes<128||typeof m.title!=="string"||!m.title.trim()||m.title.length>160||typeof m.provenance!=="string"||!m.provenance.trim()||m.provenance.length>500||!(m.contentId===null||typeof m.contentId==="string"&&/^[A-Z0-9_-]{1,48}$/.test(m.contentId)))throw Error("invalid manifest");
 const metadata:Record<string,string|number>={};if(m.metadata!==undefined){if(!m.metadata||typeof m.metadata!=="object"||Array.isArray(m.metadata)||!["operator-supplied-sidecar","embedded-plaintext"].includes(m.metadataSource))throw Error("invalid metadata");for(const [k,v] of Object.entries(m.metadata)){if(!["TITLE","TITLE_ID","APP_VER","VERSION","CATEGORY","SYSTEM_VER"].includes(k)||!(typeof v==="string"&&v.length<=4096||typeof v==="number"&&Number.isSafeInteger(v)&&v>=0&&v<=0xffffffff))throw Error("invalid metadata field");metadata[k]=v;}}
 const p=await openPackage(root,hash,m.sizeBytes);await p.close();return {title:m.title as string,provenance:m.provenance as string,sizeBytes:m.sizeBytes as number,contentId:m.contentId as string|null,metadata,metadataSource:["operator-supplied-sidecar","embedded-plaintext"].includes(m.metadataSource)?String(m.metadataSource):null};
}
export async function openPackage(root:string,hash:string,size:number){
 if(!validHash(hash))throw Error("invalid hash");const f=await open(join(root,hash+".pkg"),constants.O_RDONLY|constants.O_NOFOLLOW);
 try{const s=await f.stat();if(!s.isFile()||s.size!==size)throw Error("package size mismatch");return f;}catch(e){await f.close();throw e;}
}
