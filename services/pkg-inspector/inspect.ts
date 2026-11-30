import {open} from "node:fs/promises";import {createHash} from "node:crypto";
export async function inspect(path:string){
 const f=await open(path,"r");try{
 const stat=await f.stat();if(!stat.isFile()||stat.size<128)throw Error("invalid package size");
 const head=Buffer.alloc(4);await f.read(head,0,4,0);if(!head.equals(Buffer.from([0x7f,0x43,0x4e,0x54])))throw Error("invalid package magic");
 const hash=createHash("sha256");let count=0;for await(const chunk of f.createReadStream({start:0,autoClose:false})){hash.update(chunk);count+=chunk.length;}
 if(count!==stat.size||(await f.stat()).mtimeMs!==stat.mtimeMs)throw Error("file changed during inspection");
 return {format:"PS4 CNT candidate",sizeBytes:count,sha256:hash.digest("hex"),verification:"header-and-hash-only"};
 }finally{await f.close();}
}
