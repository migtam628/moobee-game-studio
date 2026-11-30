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
fn queue_summary() -> Result<Vec<Value>,String> {
 let root=std::env::var_os("MOOBEE_QUEUE").map(PathBuf::from).ok_or("MOOBEE_QUEUE not configured")?;if !root.is_absolute(){return Err("absolute queue path required".into());}let meta=std::fs::symlink_metadata(&root).map_err(|_|"queue unavailable")?;if !meta.is_dir()||meta.file_type().is_symlink(){return Err("invalid queue root".into());}
 #[cfg(unix)] {use std::os::unix::fs::PermissionsExt;if meta.permissions().mode()&0o077!=0{return Err("private queue required".into());}}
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
fn control_args(action:String,id:Option<String>)->Result<Vec<String>,String>{
 match action.as_str(){"recover-stale" if id.as_deref()==Some("--confirm")=>Ok(vec![action,id.unwrap()]),"run"|"pause" if id.is_none()=>Ok(vec![action]),"add"|"resume" if id.as_deref().map(valid_id)==Some(true)=>Ok(vec![action,id.unwrap()]),"clean-staging-confirmed" if id.as_deref().map(valid_id)==Some(true)=>Ok(vec!["clean-staging".into(),id.unwrap(),"--confirm".into()]),_=>Err("invalid operation".into())}
}
fn invoke_cli(node:PathBuf,cli:PathBuf,args:Vec<String>)->Result<(),String>{
 if !node.is_absolute()||!cli.is_absolute()||!node.is_file()||!cli.is_file(){return Err("invalid configured paths".into());}
 let result=std::process::Command::new(node).arg("--experimental-strip-types").arg(cli).args(args).stdin(std::process::Stdio::null()).stdout(std::process::Stdio::null()).stderr(if std::env::args().any(|x|x=="--live-test"){std::process::Stdio::inherit()}else{std::process::Stdio::null()}).status().map_err(|_|"CLI unavailable")?;
 if !result.success(){return Err("operation failed".into());}Ok(())
}
fn configured_paths()->Result<(PathBuf,PathBuf),String>{
 let node=PathBuf::from(std::env::var_os("MOOBEE_NODE").ok_or("node path not configured")?);
 let cli=PathBuf::from(std::env::var_os("MOOBEE_CLI").ok_or("CLI path not configured")?);
 if !node.is_absolute()||!cli.is_absolute()||!node.is_file()||!cli.is_file(){return Err("invalid configured paths".into());} Ok((node,cli))
}
fn queue_control(action:String,id:Option<String>)->Result<(),String>{let args=control_args(action,id)?;let (node,cli)=configured_paths()?;invoke_cli(node,cli,args)}
fn queue_writer_status()->Result<String,String>{
 let (node,cli)=configured_paths()?;
 let out=std::process::Command::new(node).arg("--experimental-strip-types").arg(cli).arg("writer-status").stdin(std::process::Stdio::null()).stderr(std::process::Stdio::null()).output().map_err(|_|"CLI unavailable")?;
 if !out.status.success()||out.stdout.len()>32{return Err("status unavailable".into());}
 let status=String::from_utf8(out.stdout).map_err(|_|"invalid status")?;let status=status.trim();if !["active","absent","stale","unknown"].contains(&status){return Err("invalid status".into());}Ok(status.to_string())
}
pub fn dispatch(method:&str,args:&Value)->Result<Value,String>{
 match method {
 "queue_summary" if args.is_null()=>Ok(json!(queue_summary()?)),
 "queue_writer_status" if args.is_null()=>Ok(json!(queue_writer_status()?)),
 "queue_control"=>{let obj=args.as_object().ok_or("invalid arguments")?;if obj.len()!=2||!obj.contains_key("action")||!obj.contains_key("id"){return Err("invalid arguments".into());}let action=args["action"].as_str().ok_or("invalid action")?.to_string();let id=if args["id"].is_null(){None}else{Some(args["id"].as_str().ok_or("invalid id")?.to_string())};queue_control(action,id)?;Ok(Value::Null)},
 _=>Err("invalid operation".into())
 }
}
#[cfg(test)]
mod tests {use super::*;#[test]fn excludes_secrets(){let v=json!([{"id":"00000000-0000-4000-8000-000000000001","status":"queued","job":{"size":128,"url":"https://private.example","token":"secret"}}]);let x=summarize(v).unwrap();assert!(x[0].get("token").is_none());assert!(x[0].get("job").is_none());}}

#[cfg(test)]
mod invocation_tests{
 use super::*;
 #[test]fn controls_are_allowlisted(){assert!(control_args("run".into(),None).is_ok());assert!(control_args("recover-stale".into(),None).is_err());assert!(control_args("add".into(),Some("../x".into())).is_err());assert!(control_args("sh".into(),None).is_err());assert!(control_args("clean-staging".into(),None).is_err());assert_eq!(control_args("clean-staging-confirmed".into(),Some("00000000-0000-4000-8000-000000000001".into())).unwrap()[2],"--confirm");}
 #[test]fn actual_node_invocation(){
  let node=PathBuf::from(std::env::var_os("MOOBEE_TEST_NODE").expect("CI Node path"));
  let dir=std::env::temp_dir().join(format!("moobee-invoke-{}-{}",std::process::id(),std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).unwrap().as_nanos()));
  std::fs::create_dir(&dir).unwrap();let cli=dir.join("fixture.mjs");
  std::fs::write(&cli,"process.exit(process.argv[2] === 'run' && process.argv.length === 3 ? 0 : 9);").unwrap();
  let ok=invoke_cli(node.clone(),cli.clone(),control_args("run".into(),None).unwrap());let bad=invoke_cli(node,cli,control_args("pause".into(),None).unwrap());std::fs::remove_dir_all(dir).unwrap();assert!(ok.is_ok());assert!(bad.is_err());
 }
}
