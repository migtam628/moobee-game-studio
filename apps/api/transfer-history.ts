import type pg from "pg";
import {randomUUID} from "node:crypto";
export async function startResponse(db:pg.Pool,packageId:string,deviceId:string|null,start:number,end:number){const id=randomUUID();await db.query("INSERT INTO transfer_responses(id,package_id,device_id,start_byte,end_byte,status) VALUES($1,$2,$3,$4,$5,'active')",[id,packageId,deviceId,start,end]);return id;}
export async function finishResponse(db:pg.Pool,id:string,status:"completed"|"failed"){await db.query("UPDATE transfer_responses SET status=$2,ended_at=now() WHERE id=$1 AND status='active'",[id,status]);}
export async function recentResponses(db:pg.Pool){return (await db.query("SELECT r.id,r.package_id,p.title,r.device_id,r.start_byte,r.end_byte,r.status,r.started_at,r.ended_at FROM transfer_responses r JOIN packages p ON p.id=r.package_id ORDER BY r.started_at DESC,r.id LIMIT 100")).rows;}
