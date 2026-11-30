mod backend;
use serde_json::{Value,json};
use std::sync::{Arc,atomic::{AtomicUsize,Ordering}};
use tao::{event::{Event,WindowEvent},event_loop::{ControlFlow,EventLoopBuilder},window::WindowBuilder};
use wry::{WebViewBuilder,http::{Request,Response}};
const CSP:&str="default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'none'; object-src 'none'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'; frame-src 'none'";
const HOME:&str=if cfg!(target_os="windows"){"http://moobee.localhost/"}else{"moobee://localhost/"};
fn allowed_page(s:&str)->bool{s==HOME}
fn asset(req:Request<Vec<u8>>)->Response<Vec<u8>>{
 let u=req.uri();let origin_ok=if cfg!(target_os="windows"){u.scheme_str()==Some("http")&&u.authority().map(|x|x.as_str())==Some("moobee.localhost")}else{u.scheme_str()==Some("moobee")&&u.authority().map(|x|x.as_str())==Some("localhost")};
 let found=if origin_ok&&req.method()==wry::http::Method::GET&&u.query().is_none(){match u.path(){"/"=>Some(("text/html; charset=utf-8",include_bytes!("../frontend/index.html").as_slice())),"/app.js"=>Some(("text/javascript; charset=utf-8",include_bytes!("../frontend/app.js").as_slice())),"/style.css"=>Some(("text/css; charset=utf-8",include_bytes!("../frontend/style.css").as_slice())),_=>None}}else{None};
 let (status,kind,body)=match found{Some((kind,data))=>(200,kind,data.to_vec()),None=>(404,"text/plain",b"Not found".to_vec())};
 Response::builder().status(status).header("Content-Type",kind).header("Content-Security-Policy",CSP).header("X-Content-Type-Options","nosniff").header("Cache-Control","no-store").body(body).unwrap()
}
fn parse(body:&str)->Option<(u64,String,Value)>{if body.len()>1024{return None;}let v:Value=serde_json::from_str(body).ok()?;let obj=v.as_object()?;if obj.len()!=3||!obj.contains_key("args"){return None;}let id=v["id"].as_u64()?;if id>9007199254740991{return None;}let method=v["method"].as_str()?;if !["queue_summary","queue_writer_status","queue_control"].contains(&method){return None;}Some((id,method.to_string(),v["args"].clone()))}
enum Message {Reply(u64,Result<Value,String>), Smoke(bool)}
fn main()->wry::Result<()>{
 let events=EventLoopBuilder::<Message>::with_user_event().build();let proxy=events.create_proxy();let window=WindowBuilder::new().with_title("MooBee Game Studio").with_inner_size(tao::dpi::LogicalSize::new(960.,680.)).build(&events).expect("window");
 let smoke=std::env::args().any(|x|x=="--smoke-test");let active=Arc::new(AtomicUsize::new(0));
 let builder=WebViewBuilder::new().with_custom_protocol("moobee".into(),|_,req|asset(req).map(Into::into)).with_url("moobee://localhost/").with_navigation_handler(|url|allowed_page(&url)).with_new_window_req_handler(|_,_|wry::NewWindowResponse::Deny).with_devtools(false).with_ipc_handler(move|req:Request<String>|{
  if !allowed_page(&req.uri().to_string()){return;}if smoke&&req.body()=="MOO_SMOKE_OK"{let _=proxy.send_event(Message::Smoke(true));return;}if smoke&&req.body()=="MOO_SMOKE_FAIL"{let _=proxy.send_event(Message::Smoke(false));return;}let Some((id,method,args))=parse(req.body())else{return;};
  if active.fetch_update(Ordering::AcqRel,Ordering::Acquire,|n|if n<4{Some(n+1)}else{None}).is_err(){let _=proxy.send_event(Message::Reply(id,Err("busy".into())));return;}
  let p=proxy.clone();let a=active.clone();std::thread::spawn(move||{let result=backend::dispatch(&method,&args);a.fetch_sub(1,Ordering::AcqRel);let _=p.send_event(Message::Reply(id,result));});
 });
 let builder=if smoke{builder.with_initialization_script("window.addEventListener('DOMContentLoaded',async()=>{try{const rows=await invoke('queue_summary');const writer=await invoke('queue_writer_status');if(rows.length!==1||rows[0].local_bytes!==3||writer!=='absent')throw Error('fixture');await invoke('queue_control',{action:'pause',id:null});window.ipc.postMessage('MOO_SMOKE_OK');}catch{window.ipc.postMessage('MOO_SMOKE_FAIL');}});")}else{builder};
 #[cfg(any(target_os="windows",target_os="macos"))] let webview=builder.build(&window)?;
 #[cfg(target_os="linux")] let webview={use tao::platform::unix::WindowExtUnix;use wry::WebViewBuilderExtUnix;builder.build_gtk(window.default_vbox().expect("GTK container"))?};
 events.run(move|event,_,control|{let _keep=&window;*control=ControlFlow::Wait;match event{Event::WindowEvent{event:WindowEvent::CloseRequested,..}=>*control=ControlFlow::Exit,Event::UserEvent(Message::Smoke(ok))=>{if smoke{println!("DIRECT_WEBVIEW_SMOKE={}",if ok{"PASS"}else{"FAIL"});std::process::exit(if ok{0}else{1});}},Event::UserEvent(Message::Reply(id,result))=>{let value=match result{Ok(v)=>json!([id,true,v]),Err(_)=>json!([id,false,"operation failed"])};let data=serde_json::to_string(&value).unwrap().replace('\u{2028}',"\\u2028").replace('\u{2029}',"\\u2029");let _=webview.evaluate_script(&format!("window.mooReply(...{});",data));},_=>{}}});
}
#[cfg(test)] mod tests{use super::*;
 #[test]fn fixed_assets_only(){let req=|url:&str|Request::builder().uri(url).body(vec![]).unwrap();assert_eq!(asset(req(HOME)).status(),200);assert_eq!(asset(req(&format!("{}../secret",HOME))).status(),404);assert_eq!(asset(req("https://evil.example/")).status(),404);assert!(asset(req(HOME)).headers().get("Content-Security-Policy").is_some());assert!(!allowed_page("https://evil.example/"));}
 #[test]fn restricted_envelope(){assert!(parse(r#"{"id":1,"method":"queue_summary","args":null}"#).is_some());assert!(parse(r#"{"id":1,"method":"shell","args":null}"#).is_none());assert!(parse(r#"{"id":1,"method":"queue_summary","args":null,"extra":1}"#).is_none());assert!(parse(&"x".repeat(1025)).is_none());}
}
