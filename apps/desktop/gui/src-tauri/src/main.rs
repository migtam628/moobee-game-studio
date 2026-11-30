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
  if id.len()!=36 || !id.bytes().all(|c| c.is_ascii_hexdigit()||c==b'-') || !["queued","running","paused","done","failed"].contains(&status) {return Err("invalid entry".into());}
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
 summarize(serde_json::from_slice(&data).map_err(|_|"invalid queue JSON")?)
}
fn main(){tauri::Builder::default().invoke_handler(tauri::generate_handler![queue_summary]).run(tauri::generate_context!()).expect("desktop runtime failed");}
#[cfg(test)]
mod tests {use super::*;#[test]fn excludes_secrets(){let v=json!([{"id":"00000000-0000-4000-8000-000000000001","status":"queued","job":{"size":128,"url":"https://private.example","token":"secret"}}]);let x=summarize(v).unwrap();assert!(x[0].get("token").is_none());assert!(x[0].get("job").is_none());}}
