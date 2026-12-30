//! Jazyk launcheru a textu modu ve hre: vychozi anglictina, cestina na prani (jazyk.txt = "cs").
use std::sync::atomic::{AtomicBool, Ordering};
static CS: AtomicBool = AtomicBool::new(false);
/// Dvojice (anglicky, cesky).
pub type T = (&'static str, &'static str);
pub fn cs() -> bool { CS.load(Ordering::Relaxed) }
pub fn load() { let s = std::env::var("INSTINCT_JAZYK").ok().or_else(|| std::fs::read_to_string(crate::setup::data_dir().join("jazyk.txt")).ok()); CS.store(s.is_some_and(|s| s.trim() == "cs"), Ordering::Relaxed); }
pub fn set(cs: bool) { CS.store(cs, Ordering::Relaxed); let _ = std::fs::create_dir_all(crate::setup::data_dir()); let _ = std::fs::write(crate::setup::data_dir().join("jazyk.txt"), if cs { "cs" } else { "en" }); }
pub fn tr(t: T) -> &'static str { if cs() { t.1 } else { t.0 } }
/// Text v obou jazycich, uvnitr funguji {promenne} jako ve format!.
#[macro_export]
macro_rules! t { ($e:literal, $c:literal) => { if $crate::lang::cs() { format!($c) } else { format!($e) } }; }
