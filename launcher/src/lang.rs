//! Jazyk launcheru a textu ve hre: vychozi anglictina, cestina nebo japonstina na prani (jazyk.txt = "cs" / "ja").
use std::sync::atomic::{AtomicU8, Ordering};
static L: AtomicU8 = AtomicU8::new(0);
/// Trojice (anglicky, cesky, japonsky).
pub type T = (&'static str, &'static str, &'static str);
pub const NAMES: [(&str, &str); 3] = [("en", "English"), ("cs", "Čeština"), ("ja", "日本語")];
/// 0 anglictina, 1 cestina, 2 japonstina; stejne cislo dostane mod v coop.cfg.
pub fn id() -> u8 { L.load(Ordering::Relaxed) }
pub fn cs() -> bool { id() == 1 }
pub fn ja() -> bool { id() == 2 }
pub fn load() { let s = std::env::var("INSTINCT_JAZYK").ok().or_else(|| std::fs::read_to_string(crate::setup::data_dir().join("jazyk.txt")).ok()).unwrap_or_default(); L.store(NAMES.iter().position(|n| n.0 == s.trim()).unwrap_or(0) as u8, Ordering::Relaxed); }
pub fn set(id: u8) { L.store(id, Ordering::Relaxed); let _ = std::fs::create_dir_all(crate::setup::data_dir()); let _ = std::fs::write(crate::setup::data_dir().join("jazyk.txt"), NAMES[id as usize % 3].0); }
pub fn tr(t: T) -> &'static str { match id() { 1 => t.1, 2 => t.2, _ => t.0 } }
/// Text ve vsech jazycich, uvnitr funguji {promenne} jako ve format!.
#[macro_export]
macro_rules! t { ($e:literal, $c:literal, $j:literal) => { match $crate::lang::id() { 1 => format!($c), 2 => format!($j), _ => format!($e) } }; }
