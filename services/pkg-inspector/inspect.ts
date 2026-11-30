import {open} from "node:fs/promises";import {createHash} from "node:crypto";
import {embeddedSfo} from "./entries.ts";
export async function inspect(path:string){
 const f=await open(path,"r");try{
 const stat=await f.stat();if(!stat.isFile()||stat.size<128)throw Error("invalid package size");
 const head=Buffer.alloc(128);const read=await f.read(head,0,128,0);if(read.bytesRead!==128||!head.subarray(0,4).equals(Buffer.from([0x7f,0x43,0x4e,0x54])))throw Error("invalid package magic");
 const raw=head.subarray(0x40,0x70).toString("ascii").split("\0")[0];const contentId=/^[A-Z0-9_-]{1,48}$/.test(raw)?raw:null;
 const embedded=await embeddedSfo(f,head,stat.size);
 const hash=createHash("sha256");let count=0;for await(const chunk of f.createReadStream({start:0,autoClose:false})){hash.update(chunk);count+=chunk.length;}
 if(count!==stat.size||(await f.stat()).mtimeMs!==stat.mtimeMs)throw Error("file changed during inspection");
 return {format:"PS4 CNT candidate",sizeBytes:count,contentId,embeddedMetadata:embedded.metadata,entryCount:embedded.entryCount,sha256:hash.digest("hex"),verification:"header-and-hash-only"};
 }finally{await f.close();}
}
