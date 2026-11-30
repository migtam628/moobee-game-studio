import type {FileHandle} from "node:fs/promises";import {parseSfo} from "./sfo.ts";
export type Entry={id:number;offset:number;size:number;encrypted:boolean};
export function entryTable(header:Buffer,table:Buffer,fileSize:number):Entry[]{
 if(header.length<128||!Number.isSafeInteger(fileSize)||fileSize<128)throw Error("invalid header");
 const count=header.readUInt32BE(0x10),start=header.readUInt32BE(0x18);
 if(count===0){if(table.length!==0)throw Error("unexpected table");return [];}
 if(count>4096||start<128||start+count*32>fileSize||table.length!==count*32)throw Error("invalid entry table");
 const result:Entry[]=[];const seen=new Set<number>();
 for(let i=0;i<count;i++){const o=i*32,id=table.readUInt32BE(o),flags=table.readUInt32BE(o+8),offset=table.readUInt32BE(o+16),size=table.readUInt32BE(o+20);if(size>fileSize-offset||offset>fileSize||(size>0&&offset<start+table.length&&offset+size>start))throw Error("invalid entry bounds");if(seen.has(id))throw Error("duplicate entry id");seen.add(id);result.push({id,offset,size,encrypted:(flags&0x80000000)!==0});}
 return result;
}
async function read(f:FileHandle,size:number,offset:number){const b=Buffer.alloc(size);let n=0;while(n<size){const r=await f.read(b,n,size-n,offset+n);if(!r.bytesRead)throw Error("short entry");n+=r.bytesRead;}return b;}
export async function embeddedSfo(f:FileHandle,header:Buffer,size:number){
 const count=header.readUInt32BE(0x10),offset=header.readUInt32BE(0x18);
 if(count>4096||count&&(offset<128||offset+count*32>size))throw Error("invalid entry table");
 const entries=entryTable(header,count?await read(f,count*32,offset):Buffer.alloc(0),size);
 const sfo=entries.find(x=>x.id===0x1000);
 if(!sfo||sfo.encrypted)return {metadata:undefined,entryCount:entries.length};
 if(sfo.size<20||sfo.size>1024*1024)throw Error("invalid embedded SFO size");
 return {metadata:parseSfo(await read(f,sfo.size,sfo.offset)),entryCount:entries.length};
}
