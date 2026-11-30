use serde_json::{Value,json};
use std::{fs::File,io::Read,path::PathBuf};
fn summarize(v: Value) -> Result<Vec<Value>, String> {
 let entries=v.as_array().ok_or("invalid queue")?;
 if entries.len()>1000 {return Err("queue too large".into());}
 let mut out=Vec::new();
 for e in entries {
  let id=e["id"].as_str().ok_or("invalid id")?;
  let status=e["status"].as_str().ok_or("invalid status")?;
  let size=e["job"]["size"].as_u64().ok_or("invalid size")?;
  if !valid_id(id) || !["queued","running","paused","done","failed"].contains(&status) {return Err("invalid entry".into());}
  out.push(json!({"id":id,"status":status,"size":size}));
 }
 Ok(out)
}
#[tauri::command]
fn queue_summary() -> Result<Vec<Value>,String> {
 let root=std::env::var_os("MOOBEE_QUEUE").map(PathBuf::from).ok_or("MOOBEE_QUEUE not configured")?;
 let p=root.join("queue.json");
 let metadata=std::fs::symlink_metadata(&p).map_err(|_|"queue unavailable")?;
 if !metadata.is_file()||metadata.file_type().is_symlink()||metadata.len()>1_048_576 {return Err("invalid queue file".into());}
 let file=File::open(&p).map_err(|_|"queue unavailable")?;
 let mut data=Vec::new();
 file.take(1_048_577).read_to_end(&mut data).map_err(|_|"read failed")?;
 if data.len()>1_048_576 {return Err("queue too large".into());}
 let mut rows=summarize(serde_json::from_slice(&data).map_err(|_|"invalid queue JSON")?)?;
 for row in &mut rows {let id=row["id"].as_str().ok_or("invalid id")?;let size=row["size"].as_u64().ok_or("invalid size")?;let complete=row["status"]=="done";let file=root.join(format!("{}.pkg{}",id,if complete{""}else{".part"}));let bytes=std::fs::symlink_metadata(file).ok().filter(|m|m.is_file()&&!m.file_type().is_symlink()).map(|m|m.len().min(size)).unwrap_or(0);row["local_bytes"]=json!(bytes);}
 Ok(rows)
}
fn valid_id(s:&str)->bool{s.len()==36&&s.bytes().enumerate().all(|(i,c)|if [8,13,18,23].contains(&i){c==b'-'}else{c.is_ascii_digit()||(b'a'..=b'f').contains(&c)})}
#[tauri::command]
async fn queue_control(action:String,id:Option<String>)->Result<(),String>{
 let args=match action.as_str(){"recover-stale" if id.as_deref()==Some("--confirm")=>vec![action,id.unwrap()],"run"|"pause" if id.is_none()=>vec![action],"add"|"resume" if id.as_deref().map(valid_id)==Some(true)=>vec![action,id.unwrap()],_=>return Err("invalid operation".into())};
 tauri::async_runtime::spawn_blocking(move||{let node=std::env::var_os("MOOBEE_NODE").map(PathBuf::from).ok_or("node path not configured")?;let cli=std::env::var_os("MOOBEE_CLI").map(PathBuf::from).ok_or("CLI path not configured")?;if !node.is_absolute()||!cli.is_absolute()||!node.is_file()||!cli.is_file(){return Err("invalid configured paths".into());}let result=std::process::Command::new(node).arg("--experimental-strip-types").arg(cli).args(args).stdin(std::process::Stdio::null()).stdout(std::process::Stdio::null()).stderr(std::process::Stdio::null()).status().map_err(|_|"CLI unavailable")?;if !result.success(){return Err("operation failed".into());}Ok(())}).await.map_err(|_|"worker failed")?
}
#[tauri::command]
async fn queue_writer_status()->Result<String,String>{
 tauri::async_runtime::spawn_blocking(move||{
 let node=std::env::var_os("MOOBEE_NODE").map(PathBuf::from).ok_or("node path not configured")?;
 let cli=std::env::var_os("MOOBEE_CLI").map(PathBuf::from).ok_or("CLI path not configured")?;
 if !node.is_absolute()||!cli.is_absolute()||!node.is_file()||!cli.is_file(){return Err("invalid configured paths".into());}
 let out=std::process::Command::new(node).arg("--experimental-strip-types").arg(cli).arg("writer-status").stdin(std::process::Stdio::null()).stderr(std::process::Stdio::null()).output().map_err(|_|"CLI unavailable")?;
 if !out.status.success()||out.stdout.len()>32{return Err("status unavailable".into());}let status=String::from_utf8(out.stdout).map_err(|_|"invalid status")?;let status=status.trim();if !["active","absent","stale","unknown"].contains(&status){return Err("invalid status".into());}Ok(status.to_string())
 }).await.map_err(|_|"worker failed")?
}
fn main(){tauri::Builder::default().invoke_handler(tauri::generate_handler![queue_summary,queue_control,queue_writer_status]).run(tauri::generate_context!()).expect("desktop runtime failed");}
#[cfg(test)]
mod tests {use super::*;#[test]fn excludes_secrets(){let v=json!([{"id":"00000000-0000-4000-8000-000000000001","status":"queued","job":{"size":128,"url":"https://private.example","token":"secret"}}]);let x=summarize(v).unwrap();assert!(x[0].get("token").is_none());assert!(x[0].get("job").is_none());}}
