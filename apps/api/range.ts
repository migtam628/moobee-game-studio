export function byteRange(value:string|undefined,size:number):{start:number;end:number}|null{
 if(!Number.isSafeInteger(size)||size<=0)throw new RangeError("invalid size");
 if(value===undefined)return null;
 const m=/^bytes=(\d*)-(\d*)$/.exec(value);
 if(!m||(!m[1]&&!m[2]))throw new RangeError("unsupported range");
 const a=m[1]?Number(m[1]):null,b=m[2]?Number(m[2]):null;
 if((a!==null&&!Number.isSafeInteger(a))||(b!==null&&!Number.isSafeInteger(b)))throw new RangeError("range overflow");
 if(a===null){if(b===null||b===0)throw new RangeError("invalid suffix");return {start:Math.max(0,size-b),end:size-1};}
 if(a>=size||(b!==null&&b<a))throw new RangeError("unsatisfiable");
 return {start:a,end:Math.min(b??size-1,size-1)};
}
