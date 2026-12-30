use std::sync::{Arc, Mutex};
#[derive(Clone, Debug)]
pub struct Peer { pub id: usize, pub name: String, pub direct: bool, pub rtt: u32, pub bytes: u64 }
#[derive(Default)]
pub struct State { pub log: Vec<String>, pub peers: Vec<Peer>, pub ready: bool, pub code: String, pub busy: String, pub cli: bool, pub printed: usize }
#[derive(Clone, Default)]
pub struct Shared(Arc<Mutex<State>>);
impl Shared {
    pub fn with<R>(&self, f: impl FnOnce(&mut State) -> R) -> R {
        let mut g = self.0.lock().unwrap(); let r = f(&mut g);
        if g.cli { while g.printed < g.log.len() { println!("{}", g.log[g.printed]); g.printed += 1; } }
        r
    }
    pub fn log(&self, m: impl Into<String>) { let m = m.into(); self.with(|s| s.log.push(m)); }
}
