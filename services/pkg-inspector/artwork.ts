import {inflateSync} from "node:zlib";
import {boundedPng} from "./entries.ts";
function crc32(b:Buffer){let c=0xffffffff;for(const v of b){c^=v;for(let k=0;k<8;k++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (c^0xffffffff)>>>0;}
function paeth(a:number,b:number,c:number){const p=a+b-c,pa=Math.abs(p-a),pb=Math.abs(p-b),pc=Math.abs(p-c);return pa<=pb&&pa<=pc?a:pb<=pc?b:c;}
// Deliberately narrow PNG profile: 8-bit RGB/RGBA, noninterlaced, no ancillary interpretation.
export function decodeArtwork(input:Buffer):Buffer{
 const b=boundedPng(input),w=b.readUInt32BE(16),h=b.readUInt32BE(20),depth=b[24],color=b[25];
 if(w>256||h>256||depth!==8||![2,6].includes(color)||b[26]||b[27]||b[28])throw Error("unsupported artwork profile");
 const channels=color===6?4:3,row=w*channels,expected=(row+1)*h;let pos=8,header=false,ended=false,idat=false,afterData=false;const chunks:Buffer[]=[];
 while(pos+12<=b.length){const n=b.readUInt32BE(pos),kind=b.toString("ascii",pos+4,pos+8),end=pos+8+n;if(crc32(b.subarray(pos+4,end))!==b.readUInt32BE(end))throw Error("PNG CRC");
 if(kind==="IHDR"){if(header||pos!==8)throw Error("duplicate header");header=true;}
 else if(kind==="IDAT"){if(afterData)throw Error("noncontiguous IDAT");idat=true;chunks.push(b.subarray(pos+8,end));}
 else if(kind==="IEND"){ended=true;break;}
 else {if(kind[0]===kind[0].toUpperCase())throw Error("unsupported critical chunk");if(idat)afterData=true;}
 pos=end+4;
 }
 if(!header||!ended||!idat)throw Error("invalid PNG");
 const scan=inflateSync(Buffer.concat(chunks),{maxOutputLength:expected});if(scan.length!==expected)throw Error("PNG scan length");
 const pixels=Buffer.alloc(row*h),out=Buffer.alloc(8+w*h*4);out.writeUInt32BE(w,0);out.writeUInt32BE(h,4);
 for(let y=0;y<h;y++){const filter=scan[y*(row+1)];if(filter>4)throw Error("invalid PNG filter");for(let x=0;x<row;x++){const at=y*row+x,a=x>=channels?pixels[at-channels]:0,up=y?pixels[at-row]:0,c=y&&x>=channels?pixels[at-row-channels]:0;const delta=filter===0?0:filter===1?a:filter===2?up:filter===3?Math.floor((a+up)/2):paeth(a,up,c);pixels[at]=(scan[y*(row+1)+1+x]+delta)&255;}}
 for(let i=0;i<w*h;i++){pixels.copy(out,8+i*4,i*channels,i*channels+3);out[8+i*4+3]=channels===4?pixels[i*channels+3]:255;}return out;
}
