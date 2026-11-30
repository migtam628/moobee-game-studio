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

export function boundedPng(buf:Buffer){
 if(buf.length<45||buf.length>1024*1024||!buf.subarray(0,8).equals(Buffer.from([137,80,78,71,13,10,26,10]))||buf.readUInt32BE(8)!==13||buf.toString("ascii",12,16)!=="IHDR")throw Error("invalid PNG header");
 const w=buf.readUInt32BE(16),h=buf.readUInt32BE(20);if(!w||!h||w>1024||h>1024)throw Error("artwork dimensions");
 let p=8,seenData=false,ended=false;while(p+12<=buf.length){const n=buf.readUInt32BE(p),kind=buf.toString("ascii",p+4,p+8);if(n>buf.length-p-12||!/^[A-Za-z]{4}$/.test(kind))throw Error("invalid PNG chunk");if(kind==="IDAT")seenData=true;if(kind==="IEND"){if(n!==0||p+12!==buf.length||!seenData)throw Error("invalid PNG end");ended=true;break;}p+=12+n;}
 if(!ended)throw Error("missing PNG end");return buf;
}
export async function embeddedIcon(f:FileHandle,size:number){
 const header=await read(f,128,0);if(!header.subarray(0,4).equals(Buffer.from([127,67,78,84])))throw Error("invalid PKG magic");
 const count=header.readUInt32BE(0x10),offset=header.readUInt32BE(0x18);
 if(count>4096||count&&(offset<128||offset+count*32>size))throw Error("invalid entry table");
 const entries=entryTable(header,count?await read(f,count*32,offset):Buffer.alloc(0),size),icon=entries.find(x=>x.id===0x1200);
 if(!icon||icon.encrypted)return null;if(icon.size<45||icon.size>1024*1024)throw Error("invalid artwork size");
 return boundedPng(await read(f,icon.size,icon.offset));
}
