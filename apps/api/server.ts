import {createServer, type IncomingMessage, type ServerResponse} from "node:http";
import {randomUUID} from "node:crypto";
import {readFile} from "node:fs/promises";
import pg from "pg";
import {digest,token,equal,validName} from "./security.ts";
const admin=process.env.ADMIN_TOKEN??"";
if(!/^[a-f0-9]{64}$/.test(admin)) throw Error("ADMIN_TOKEN must be 64 random hex characters");
const db=new pg.Pool({connectionString:process.env.DATABASE_URL});
await db.query(await readFile(new URL("../../infrastructure/migrations/001.sql",import.meta.url),"utf8"));
function send(res:ServerResponse,status:number,data:unknown){res.writeHead(status,{"content-type":"application/json","cache-control":"no-store","x-content-type-options":"nosniff"});res.end(JSON.stringify(data));}
async function body(req:IncomingMessage){let size=0;const parts:Buffer[]=[];for await(const b of req){size+=b.length;if(size>4096)throw Error("body too large");parts.push(b);}return JSON.parse(Buffer.concat(parts).toString());}
const server=createServer(async(req,res)=>{
try{
 const path=new URL(req.url??"/","http://localhost").pathname,method=req.method;
 const auth=req.headers.authorization??"",isAdmin=equal(auth,"Bearer "+admin);
 if(method==="GET"&&path==="/api/v1/health"){await db.query("SELECT 1");return send(res,200,{status:"ok"});}
 if(method==="POST"&&path==="/api/v1/devices/pair"){
  const {code,name}=await body(req);
  if(typeof code!=="string"||!/^[a-f0-9]{64}$/.test(code)||!validName(name))return send(res,400,{error:"invalid pairing input"});
  const secret=token(),id=randomUUID();
  const q=await db.query("WITH consumed AS (DELETE FROM pairing_codes WHERE digest=$1 AND expires_at>now() RETURNING digest) INSERT INTO devices(id,name,token_hash) SELECT $2,$3,$4 FROM consumed RETURNING id",[digest(code),id,name.trim(),digest(secret)]);
  return q.rowCount?send(res,201,{id,token:secret}):send(res,403,{error:"invalid or expired code"});
 }
 if(method==="GET"&&path==="/api/v1/catalog"){
  const credential=auth.startsWith("Bearer ")?auth.slice(7):"";
  if(!isAdmin && (!/^[a-f0-9]{64}$/.test(credential)||!(await db.query("SELECT 1 FROM devices WHERE token_hash=$1 AND revoked_at IS NULL",[digest(credential)])).rowCount))return send(res,401,{error:"unauthorized"});
  return send(res,200,{packages:(await db.query("SELECT id,title,sha256,size_bytes FROM packages ORDER BY created_at DESC LIMIT 500")).rows});
 }
 if(!isAdmin)return send(res,401,{error:"unauthorized"});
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
