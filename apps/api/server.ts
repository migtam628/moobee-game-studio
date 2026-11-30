import {createServer, type IncomingMessage, type ServerResponse} from "node:http";
import {randomUUID} from "node:crypto";
import {readFile,statfs} from "node:fs/promises";
import pg from "pg";
import {pipeline} from "node:stream/promises";
import {decodeArtwork} from "../../services/pkg-inspector/artwork.ts";
import {embeddedIcon} from "../../services/pkg-inspector/entries.ts";
import {validUuid,requestInstall,listInstalls,updateInstall} from "./installation.ts";
import {validAck} from "./ack.ts";
import {nativeText} from "./native-text.ts";
import {getProgress,recordChunk,listProgress,setPaused,acknowledge,seenCommand} from "./native-progress.ts";
import {startResponse,finishResponse,recentResponses} from "./transfer-history.ts";
import {byteRange} from "./range.ts";
import {manifest,openPackage,validHash} from "./catalog.ts";
const root=process.env.CATALOG_ROOT??"/catalog";
let activeTransfers=0;let finishedTransfers=0;let failedTransfers=0;
let pairingWindow=Date.now(),pairingAttempts=0;
import {digest,token,equal,validName} from "./security.ts";
const admin=process.env.ADMIN_TOKEN??"";
if(!/^[a-f0-9]{64}$/.test(admin)) throw Error("ADMIN_TOKEN must be 64 random hex characters");
const db=new pg.Pool({connectionString:process.env.DATABASE_URL});
await db.query(await readFile(new URL("../../infrastructure/migrations/001.sql",import.meta.url),"utf8"));
await db.query(await readFile(new URL("../../infrastructure/migrations/002.sql",import.meta.url),"utf8"));
await db.query(await readFile(new URL("../../infrastructure/migrations/003.sql",import.meta.url),"utf8"));
await db.query(await readFile(new URL("../../infrastructure/migrations/004.sql",import.meta.url),"utf8"));
await db.query(await readFile(new URL("../../infrastructure/migrations/005.sql",import.meta.url),"utf8"));
await db.query(await readFile(new URL("../../infrastructure/migrations/006.sql",import.meta.url),"utf8"));
await db.query(await readFile(new URL("../../infrastructure/migrations/007.sql",import.meta.url),"utf8"));
function send(res:ServerResponse,status:number,data:unknown){res.writeHead(status,{"content-type":"application/json","cache-control":"no-store","x-content-type-options":"nosniff"});res.end(JSON.stringify(data));}
async function body(req:IncomingMessage){let size=0;const parts:Buffer[]=[];for await(const b of req){size+=b.length;if(size>4096)throw Error("body too large");parts.push(b);}const data=JSON.parse(Buffer.concat(parts).toString());if(!data||typeof data!=="object"||Array.isArray(data))throw new SyntaxError("invalid object");return data;}
const server=createServer(async(req,res)=>{
try{
 const path=new URL(req.url??"/","http://localhost").pathname,method=req.method;
 const auth=req.headers.authorization??"",isAdmin=equal(auth,"Bearer "+admin);
 if(method==="GET"&&path==="/api/v1/health"){await db.query("SELECT 1");return send(res,200,{status:"ok"});}
 if(method==="POST"&&path==="/api/v1/devices/pair"){
  if(Date.now()-pairingWindow>=60000){pairingWindow=Date.now();pairingAttempts=0;}
  if(++pairingAttempts>60)return send(res,429,{error:"pairing rate limit"});
  const {code,name}=await body(req);
  if(typeof code!=="string"||!/^[a-f0-9]{64}$/.test(code)||!validName(name))return send(res,400,{error:"invalid pairing input"});
  const secret=token(),id=randomUUID();
  const q=await db.query("WITH consumed AS (DELETE FROM pairing_codes WHERE digest=$1 AND expires_at>now() RETURNING digest) INSERT INTO devices(id,name,token_hash) SELECT $2,$3,$4 FROM consumed RETURNING id",[digest(code),id,name.trim(),digest(secret)]);
  return q.rowCount?send(res,201,{id,token:secret}):send(res,403,{error:"invalid or expired code"});
 }
 const nativeControl=path.match(/^\/api\/v1\/native-transfer\/([a-f0-9-]{36})\/control$/);
 const nativeAck=path.match(/^\/api\/v1\/native-transfer\/([a-f0-9-]{36})\/ack$/);
 const nativeTransfer=path.match(/^\/api\/v1\/native-transfer\/([a-f0-9-]{36})\/(manifest|chunk\/([0-9]{1,16})\/([a-f0-9]{64}))$/);
 const artwork=path.match(/^\/api\/v1\/packages\/([a-f0-9-]{36})\/artwork(?:\/(rgba))?$/);
 const download=path.match(/^\/api\/v1\/packages\/([a-f0-9-]{36})\/download$/);
 if((method==="GET"&&(path==="/api/v1/catalog"||path==="/api/v1/catalog/native"||path==="/api/v1/catalog/native/v2"||path==="/api/v1/catalog/native/v3"||path==="/api/v1/catalog/native/v4"))||((method==="GET"||method==="HEAD")&&download)||(method==="GET"&&(artwork||nativeTransfer))||(method==="POST"&&nativeAck)||((method==="GET"||method==="POST")&&nativeControl)){
  const credential=auth.startsWith("Bearer ")?auth.slice(7):"";
  const device=isAdmin?null:(/^[a-f0-9]{64}$/.test(credential)?(await db.query("SELECT id FROM devices WHERE token_hash=$1 AND revoked_at IS NULL",[digest(credential)])).rows[0]:null);
  if(!isAdmin&&!device)return send(res,401,{error:"unauthorized"});
  if(nativeControl){
   if(!device||!validUuid(nativeControl[1]))return send(res,403,{error:"active device required"});
   const p=(await db.query("SELECT sha256 FROM packages WHERE id::text=$1 AND authorized_at IS NOT NULL",[nativeControl[1]])).rows[0];if(!p)return send(res,404,{error:"not found"});
   if(method==="POST"){const data=await body(req);if(!Number.isSafeInteger(data.revision)||data.revision<0)return send(res,400,{error:"invalid command revision"});return send(res,await seenCommand(db,device.id,nativeControl[1],data.revision)?200:409,{scope:"device observed command"});}
   const c=await getProgress(db,device.id,nativeControl[1],p.sha256);res.writeHead(200,{"content-type":"text/plain","cache-control":"no-store"});res.end("MOOC1\n"+c.command_revision+"\n"+(c.paused?"1":"0")+"\n");return;
  }
  if(nativeAck){
   if(!device||!validUuid(nativeAck[1]))return send(res,403,{error:"active device required"});
   const p=(await db.query("SELECT sha256,size_bytes FROM packages WHERE id::text=$1 AND authorized_at IS NOT NULL",[nativeAck[1]])).rows[0];if(!p)return send(res,404,{error:"not found"});
   const data=await body(req);if(!validAck(data,Number(p.size_bytes),p.sha256))return send(res,400,{error:"invalid acknowledgement"});
   return send(res,await acknowledge(db,device.id,nativeAck[1],p.sha256,data.bytes,data.verified)?200:409,{scope:"device reported local bytes"});
  }
  if(nativeTransfer){
   const p=(await db.query("SELECT sha256,size_bytes FROM packages WHERE id::text=$1 AND authorized_at IS NOT NULL",[nativeTransfer[1]])).rows[0];if(!p)return send(res,404,{error:"not found"});
   const size=Number(p.size_bytes);if(!Number.isSafeInteger(size)||size<=0)return send(res,422,{error:"invalid package size"});
   if(device){const progress=await getProgress(db,device.id,nativeTransfer[1],p.sha256);if(progress.paused&&nativeTransfer[2]!=="manifest")return send(res,423,{error:"transfer paused by administrator"});}
   if(nativeTransfer[2]==="manifest"){res.writeHead(200,{"content-type":"text/plain","cache-control":"no-store"});res.end("MOOBEE-DL1\n"+size+"\n"+p.sha256+"\n");return;}
   const offset=Number(nativeTransfer[3]);if(!Number.isSafeInteger(offset)||offset<0||offset>=size||nativeTransfer[4]!==p.sha256)return send(res,409,{error:"manifest changed or invalid offset"});
   const count=Math.min(256*1024,size-offset),bytes=Buffer.alloc(count),f=await openPackage(root,p.sha256,size);
   try{let n=0;while(n<count){const x=await f.read(bytes,n,count-n,offset+n);if(!x.bytesRead)throw Error("short package read");n+=x.bytesRead;}
    if(device)await recordChunk(db,device.id,nativeTransfer[1],p.sha256,offset+count,count);
    res.writeHead(200,{"content-type":"application/octet-stream","content-length":count,"cache-control":"private, no-store","x-content-type-options":"nosniff"});res.end(bytes);return;
   }finally{await f.close();}
  }
  if(artwork){const p=(await db.query("SELECT sha256,size_bytes FROM packages WHERE id::text=$1 AND authorized_at IS NOT NULL",[artwork[1]])).rows[0];if(!p)return send(res,404,{error:"not found"});const f=await openPackage(root,p.sha256,Number(p.size_bytes));try{let image;try{image=await embeddedIcon(f,Number(p.size_bytes));}catch{return send(res,422,{error:"invalid artwork"});}if(!image)return send(res,404,{error:"not found"});if(artwork[2]){try{image=decodeArtwork(image);}catch{return send(res,422,{error:"unsupported artwork"});}}res.writeHead(200,{"content-type":artwork[2]?"application/octet-stream":"image/png","content-length":image.length,"cache-control":"private, no-store","x-content-type-options":"nosniff","content-security-policy":"default-src 'none'"});res.end(image);return;}finally{await f.close();}}
  if(download){
   const p=(await db.query("SELECT sha256,size_bytes FROM packages WHERE id::text=$1 AND authorized_at IS NOT NULL",[download[1]])).rows[0];
   if(!p)return send(res,404,{error:"not found"});
   const size=Number(p.size_bytes),etag='"'+p.sha256+'"';
   const f=await openPackage(root,p.sha256,size);
   try{
    let range=null;try{range=byteRange(req.headers["if-range"]&&req.headers["if-range"]!==etag?undefined:req.headers.range,size);}catch{res.writeHead(416,{"content-range":"bytes */"+size,"accept-ranges":"bytes","etag":etag});res.end();return;}
    const start=range?.start??0,end=range?.end??size-1;
    const headers:Record<string,string|number>={"content-type":"application/octet-stream","content-length":end-start+1,"accept-ranges":"bytes","etag":etag,"cache-control":"private, no-store","x-content-type-options":"nosniff"};
    if(range)headers["content-range"]="bytes "+start+"-"+end+"/"+size;
    if(method==="HEAD"){res.writeHead(range?206:200,headers);res.end();return;}
    const event=await startResponse(db,download[1],device?.id??null,start,end);
    activeTransfers++;let outcome:"completed"|"failed"="failed";
    try{res.writeHead(range?206:200,headers);await pipeline(f.createReadStream({start,end,autoClose:false}),res);outcome="completed";finishedTransfers++;}catch(e){failedTransfers++;throw e;}finally{activeTransfers--;await finishResponse(db,event,outcome);}return;
   }finally{await f.close();}
  }
  if(path==="/api/v1/catalog/native/v4"){const rows=(await db.query("SELECT id,title,size_bytes,metadata FROM packages WHERE authorized_at IS NOT NULL ORDER BY created_at DESC,id LIMIT 500")).rows;const payload="MOOBEE4\n"+rows.map(x=>[x.id,nativeText(x.title,160)||"?",x.size_bytes,nativeText(x.metadata?.CATEGORY,24),nativeText(x.metadata?.APP_VER,24),nativeText(x.metadata?.TITLE_ID,24),nativeText(x.metadata?.SYSTEM_VER,24)].join("\t")+"\n").join("");res.writeHead(200,{"content-type":"text/plain; charset=utf-8","cache-control":"no-store","x-content-type-options":"nosniff"});res.end(payload);return;}
  if(path==="/api/v1/catalog/native/v3"){const rows=(await db.query("SELECT id,title,size_bytes,metadata FROM packages WHERE authorized_at IS NOT NULL ORDER BY created_at DESC,id LIMIT 500")).rows;const payload="MOOBEE3\n"+rows.map(x=>[x.id,nativeText(x.title,160)||"?",x.size_bytes,nativeText(x.metadata?.CATEGORY,24),nativeText(x.metadata?.APP_VER,24)].join("\t")+"\n").join("");res.writeHead(200,{"content-type":"text/plain; charset=utf-8","cache-control":"no-store","x-content-type-options":"nosniff"});res.end(payload);return;}
  if(path==="/api/v1/catalog/native/v2"){const rows=(await db.query("SELECT id,title,size_bytes,metadata FROM packages WHERE authorized_at IS NOT NULL ORDER BY created_at DESC,id LIMIT 500")).rows;const clean=(v:unknown,max:number)=>String(v??"").replace(/[^ -~]/g,"?").slice(0,max);const payload="MOOBEE2\n"+rows.map(x=>[x.id,clean(x.title,160),x.size_bytes,clean(x.metadata?.CATEGORY,24),clean(x.metadata?.APP_VER,24)].join("\t")+"\n").join("");res.writeHead(200,{"content-type":"text/plain; charset=us-ascii","cache-control":"no-store","x-content-type-options":"nosniff"});res.end(payload);return;}
  if(path==="/api/v1/catalog/native"){const rows=(await db.query("SELECT id,title FROM packages WHERE authorized_at IS NOT NULL ORDER BY created_at DESC,id LIMIT 500")).rows;const payload="MOOBEE1\n"+rows.map(x=>x.id+"\t"+String(x.title).replace(/[^ -~]/g,"?").slice(0,160)+"\n").join("");res.writeHead(200,{"content-type":"text/plain; charset=us-ascii","cache-control":"no-store","x-content-type-options":"nosniff"});res.end(payload);return;}
  return send(res,200,{packages:(await db.query("SELECT id,title,sha256,size_bytes,content_id,metadata,metadata_source FROM packages WHERE authorized_at IS NOT NULL ORDER BY created_at DESC LIMIT 500")).rows});
 }
 if(!isAdmin)return send(res,401,{error:"unauthorized"});
 if(method==="GET"&&path==="/api/v1/native-progress")return send(res,200,{transfers:await listProgress(db),scope:"prepared bytes and self-reported device acknowledgements, not independent proof"});
 if(method==="POST"&&path==="/api/v1/native-progress"){const {deviceId,packageId,paused}=await body(req);if(!validUuid(deviceId)||!validUuid(packageId)||typeof paused!=="boolean")return send(res,400,{error:"invalid progress control"});const ok=await setPaused(db,deviceId,packageId,paused);return send(res,ok?200:404,{updated:ok});}
 if(method==="GET"&&path==="/api/v1/storage"){const space=await statfs(root,{bigint:true});const totals=(await db.query("SELECT count(*)::text AS count,coalesce(sum(size_bytes),0)::text AS bytes FROM packages WHERE authorized_at IS NOT NULL")).rows[0];return send(res,200,{totalBytes:String(space.blocks*space.bsize),availableBytes:String(space.bavail*space.bsize),catalogBytes:totals.bytes,packageCount:totals.count});}
 if(method==="GET"&&path==="/api/v1/installation-requests")return send(res,200,{requests:await listInstalls(db),mode:"manual-only"});
 if(method==="POST"&&path==="/api/v1/installation-requests"){const {packageId,deviceId}=await body(req);if(!validUuid(packageId)||!validUuid(deviceId))return send(res,400,{error:"invalid identifier"});const request=await requestInstall(db,packageId,deviceId);return send(res,request?201:404,request??{error:"authorized package or active device not found"});}
 const install=path.match(/^\/api\/v1\/installation-requests\/([a-f0-9-]{36})\/(cancel|report)$/);
 if(method==="POST"&&install){if(!validUuid(install[1]))return send(res,400,{error:"invalid identifier"});let evidence:string|null=null;if(install[2]==="report"){const data=await body(req);if(typeof data.evidence!=="string"||!data.evidence.trim()||data.evidence.length>500)return send(res,400,{error:"operator evidence required"});evidence=data.evidence.trim();}const result=await updateInstall(db,install[1],install[2]==="cancel"?"cancelled":"operator_reported",evidence);return send(res,result?200:409,result??{error:"request not active"});}
 if(method==="GET"&&path==="/api/v1/transfers/history")return send(res,200,{responses:await recentResponses(db)});
 if(method==="GET"&&path==="/api/v1/transfers/status")return send(res,200,{active:activeTransfers,completedResponses:finishedTransfers,failedResponses:failedTransfers,scope:"server responses since start"});
 if(method==="POST"&&path==="/api/v1/packages/import"){
  const {sha256}=await body(req);if(!validHash(sha256))return send(res,400,{error:"invalid hash"});
  let m;try{m=await manifest(root,sha256);}catch{return send(res,400,{error:"invalid or missing authorized manifest"});}
  const q=await db.query("INSERT INTO packages(id,title,sha256,size_bytes,content_id,provenance,authorized_at,metadata,metadata_source) VALUES($1,$2,$3,$4,$5,$6,now(),$7,$8) ON CONFLICT(sha256) DO UPDATE SET title=excluded.title,content_id=excluded.content_id,provenance=excluded.provenance,authorized_at=now(),metadata=excluded.metadata,metadata_source=excluded.metadata_source RETURNING id",[randomUUID(),m.title,sha256,m.sizeBytes,m.contentId,m.provenance,JSON.stringify(m.metadata),m.metadataSource]);return send(res,201,{id:q.rows[0].id});
 }
 if(method==="POST"&&path==="/api/v1/pairing-codes"){
  const code=token();await db.query("DELETE FROM pairing_codes WHERE expires_at<=now()");
  await db.query("INSERT INTO pairing_codes VALUES($1,now()+interval '5 minutes')",[digest(code)]);
  return send(res,201,{code,expiresInSeconds:300});
 }
 if(method==="GET"&&path==="/api/v1/devices")return send(res,200,{devices:(await db.query("SELECT id,name,created_at,revoked_at FROM devices ORDER BY created_at DESC")).rows});
 const match=path.match(/^\/api\/v1\/devices\/([0-9a-f-]{36})\/revoke$/);
 if(method==="POST"&&match){const q=await db.query("UPDATE devices SET revoked_at=now() WHERE id::text=$1 RETURNING id",[match[1]]);return send(res,q.rowCount?200:404,{revoked:!!q.rowCount});}
 return send(res,404,{error:"not found"});
}catch(e){if(!res.headersSent)send(res,e instanceof SyntaxError||String(e).includes("body too large")?400:500,{error:"request failed"});}
});
server.requestTimeout=15000;server.headersTimeout=10000;server.listen(3000,"0.0.0.0");
