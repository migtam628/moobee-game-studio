import {open} from "node:fs/promises";
// Windows Node cannot portably fsync directory handles. File data is flushed
// before publication; metadata power-loss durability remains unverified there.
export async function syncDirectory(path:string){if(process.platform==="win32")return;const f=await open(path,"r");try{await f.sync();}finally{await f.close();}}
