// Read-only parser for unencrypted PARAM.SFO supplied by the authorized operator.
const allowed=new Set(["TITLE","TITLE_ID","APP_VER","VERSION","CATEGORY","SYSTEM_VER"]);
export function parseSfo(buf:Buffer):Record<string,string|number>{
 if(buf.length<20||buf.length>1024*1024||buf.readUInt32LE(0)!==0x46535000)throw Error("invalid SFO");
 const keys=buf.readUInt32LE(8),data=buf.readUInt32LE(12),n=buf.readUInt32LE(16);
 if(n>256||20+n*16>keys||keys>data||data>buf.length)throw Error("invalid SFO table");
 const result:Record<string,string|number>=Object.create(null),seen=new Set<string>();
 for(let i=0;i<n;i++){
  const o=20+i*16,k=keys+buf.readUInt16LE(o),format=buf.readUInt16LE(o+2),len=buf.readUInt32LE(o+4),max=buf.readUInt32LE(o+8),start=data+buf.readUInt32LE(o+12);
  if(k>=data||len>max||start>buf.length||max>buf.length-start)throw Error("invalid SFO entry bounds");
  const end=buf.indexOf(0,k);if(end<0||end>=data||end-k>128)throw Error("invalid SFO key");
  const key=buf.toString("ascii",k,end);if(seen.has(key))throw Error("duplicate SFO key");seen.add(key);
  if(!allowed.has(key))continue;
  if(format===0x404&&len===4)result[key]=buf.readUInt32LE(start);
  else if(format===0x204&&len>0&&len<=4096&&buf[start+len-1]===0)result[key]=new TextDecoder("utf-8",{fatal:true}).decode(buf.subarray(start,start+len-1));
  else throw Error("invalid SFO field");
 }
 return result;
}
