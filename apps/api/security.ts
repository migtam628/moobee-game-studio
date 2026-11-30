import {createHash, randomBytes, timingSafeEqual} from "node:crypto";
export const digest = (s:string) => createHash("sha256").update(s).digest("hex");
export const token = () => randomBytes(32).toString("hex");
export function equal(a:string,b:string){return timingSafeEqual(Buffer.from(digest(a),"hex"),Buffer.from(digest(b),"hex"));}
export function validName(s:unknown): s is string {return typeof s==="string" && s.trim().length>0 && s.length<=80 && !/[\x00-\x1f]/.test(s);}
