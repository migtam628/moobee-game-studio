export function validAck(data:unknown,size:number,hash:string):data is {sha256:string;bytes:number;verified:boolean}{
 if(!data||typeof data!=="object"||!Number.isSafeInteger(size)||size<=0)return false;
 const d=data as Record<string,unknown>;
 return d.sha256===hash&&Number.isSafeInteger(d.bytes)&&Number(d.bytes)>=0&&Number(d.bytes)<=size&&typeof d.verified==="boolean"&&(!d.verified||d.bytes===size);
}
