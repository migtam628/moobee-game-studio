import {mkdir,lstat,writeFile,readFile,rm} from "node:fs/promises";import {join} from "node:path";
export async function acquireQueue(root:string){
 await mkdir(root,{recursive:true,mode:0o700});const st=await lstat(root);if(!st.isDirectory()||st.isSymbolicLink()||(process.platform!=="win32"&&(st.mode&0o077)!==0))throw Error("private queue required");
 const dir=join(root,".writer");await mkdir(dir,{mode:0o700});try{await writeFile(join(dir,"owner"),String(process.pid),{flag:"wx",mode:0o600});}catch(e){await rm(dir,{recursive:true,force:true});throw e;}
 return {async stopped(){try{return (await readFile(join(dir,"stop"),"utf8"))===String(process.pid);}catch(e){if((e as NodeJS.ErrnoException).code==="ENOENT")return false;throw e;}},async release(){await rm(dir,{recursive:true,force:true});}};
}
export async function requestStop(root:string){const dir=join(root,".writer"),st=await lstat(dir);if(!st.isDirectory()||st.isSymbolicLink())throw Error("invalid writer");const owner=await readFile(join(dir,"owner"),"utf8");if(!/^[1-9][0-9]{0,10}$/.test(owner))throw Error("invalid owner");await writeFile(join(dir,"stop"),owner,{mode:0o600,flag:"wx"});}
