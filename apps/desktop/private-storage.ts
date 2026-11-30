import {lstat,mkdir,readdir,realpath} from "node:fs/promises";
import {dirname,join,resolve} from "node:path";
import {fileURLToPath} from "node:url";
import {execFile} from "node:child_process";
import {promisify} from "node:util";
const exec=promisify(execFile);
export function powershellPath(){const root=process.env.SystemRoot;if(!root||! /^[A-Za-z]:\\/.test(root))throw Error("Windows system directory unavailable");return join(root,"System32","WindowsPowerShell","v1.0","powershell.exe");}
// Use only the Windows PowerShell system module directory, not inherited PS7/user modules.
export function powershellEnv(){const env={...process.env};for(const k of Object.keys(env))if(k.toLowerCase()==="psmodulepath")delete env[k];env.PSModulePath=join(dirname(powershellPath()),"Modules");return env;}
// Trusted same-user checkout and local private storage only. No automatic ACL changes.
export async function validatePrivateQueue(root:string,create=false){
 root=resolve(root);
 if(create&&process.platform!=="win32")await mkdir(root,{recursive:true,mode:0o700});
 const canonical=await realpath(root);if(process.platform!=="win32"&&canonical!==root)throw Error("canonical queue path required");
 const st=await lstat(root);if(!st.isDirectory()||st.isSymbolicLink())throw Error("private queue required");
 if(process.platform==="win32"){
  const script=fileURLToPath(new URL("../../scripts/windows-queue-acl.ps1",import.meta.url));
  try{const {stdout}=await exec(powershellPath(),["-NoLogo","-NoProfile","-NonInteractive","-File",script,"-Root",root],{env:powershellEnv(),timeout:10000,maxBuffer:16384,windowsHide:true});if(!/^QUEUE_ACL_PRIVATE_CANDIDATE nodes=\d+\s*$/.test(stdout))throw Error("ACL unavailable");}catch{throw Error("private Windows queue ACL required");}
  return;
 }
 const owner=process.getuid?.();const pending=[root];let count=0;
 while(pending.length){const path=pending.pop()!;if(++count>4096)throw Error("queue inventory too large");const m=await lstat(path);if(m.isSymbolicLink()||(!m.isDirectory()&&!m.isFile())||(m.mode&0o077)!==0||(owner!==undefined&&m.uid!==owner))throw Error("private queue required");if(m.isDirectory()){for(const name of await readdir(path)){if(count+pending.length>=4096)throw Error("queue inventory too large");pending.push(join(path,name));}}}
}
