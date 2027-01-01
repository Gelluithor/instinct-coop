//! Hra hleda soubory jen podle jmena a z vice verzi bere tu s novejsim casem (u baliku cas celeho baliku). Steam casy podle dat vydani
//! nezachovava, takze by o verzi rozhodovalo poradi stahovani. Spravne poradi: balik, balik "_patch_", volny soubor, preklad, nas soubor.
use crate::ruce::Pak;
use anyhow::{bail, Context, Result};
use std::{collections::{HashMap, HashSet}, fs, path::{Path, PathBuf}, time::{Duration, SystemTime, UNIX_EPOCH}};

/// Slozky, ve kterych hra hleda stejny druh souboru (ds2base.cfg); preklad je prvni.
const ROOTS: &[&[&str]] = &[
    &["localization/scripts/instinct", "scripts/instinct", "scripts/engine"], &["localization/textures", "textures"], &["localization/sounds", "sounds"],
    &["maps"], &["models"], &["materials"], &["cinematics"],
];
fn walk(d: &Path, out: &mut Vec<PathBuf>) { for e in fs::read_dir(d).into_iter().flatten().flatten() { let p = e.path(); if p.is_dir() { walk(&p, out) } else { out.push(p) } } }
fn base(p: &str) -> String { p.rsplit(['/', '\\']).next().unwrap_or(p).to_lowercase() }
fn name(p: &Path) -> String { base(&p.file_name().unwrap_or_default().to_string_lossy()) }
fn is_pak(p: &Path) -> bool { name(p).ends_with(".pak") }
fn is_patch(p: &Path) -> bool { is_pak(p) && name(p).contains("_patch_") }

/// Obsah slozky hry tak, jak ho ma videt hra: volne soubory maji prednost pred baliky, hlubsi slozka pred melci.
pub struct Files { loose: HashMap<String, PathBuf>, pub paks: Vec<Pak> }
impl Files {
    pub fn open(dir: &Path) -> Result<Files> {
        let mut l = vec![]; walk(dir, &mut l); l.sort_by_key(|p| (is_patch(p), p.components().count(), p.clone())); let mut f = Files { loose: HashMap::new(), paks: vec![] };
        for p in l { if is_pak(&p) { f.paks.push(Pak::open(&p).with_context(|| p.display().to_string())?) } else { f.loose.insert(name(&p), p); } }
        if f.paks.is_empty() && f.loose.is_empty() { bail!("{}", dir.display()) } Ok(f)
    }
    /// Volne soubory se jmenem od-do.
    pub fn loose(&self, a: &str, z: &str) -> Vec<(&String, &PathBuf)> { let mut v: Vec<_> = self.loose.iter().filter(|(n, _)| n.starts_with(a) && n.ends_with(z)).collect(); v.sort(); v }
    pub fn read(&mut self, n: &str) -> Result<Vec<u8>> {
        if let Some(p) = self.loose.get(&base(n)) { return fs::read(p).with_context(|| p.display().to_string()) }
        self.paks.iter_mut().rev().find(|p| p.has(n)).with_context(|| n.to_string())?.read(n)
    }
}

fn secs(p: &Path) -> Option<u64> { fs::metadata(p).ok()?.modified().ok()?.duration_since(UNIX_EPOCH).ok().map(|d| d.as_secs()) }
/// Nastavi cas; soubor muze byt pevny odkaz na original, proto se nejdriv nahradi vlastni kopii.
fn stamp(p: &Path, t: u64) -> Result<()> {
    if secs(p) == Some(t) { return Ok(()) }
    let n = p.with_extension("new"); fs::write(&n, fs::read(p)?)?; fs::File::options().write(true).open(&n)?.set_modified(SystemTime::UNIX_EPOCH + Duration::from_secs(t))?;
    fs::remove_file(p)?; fs::rename(&n, p)?; Ok(())
}
/// Srovna casy v co-op slozce (original se nemeni). Saha jen na soubory, ktere jsou ve hre vickrat.
/// pak_sounds: rusky dabing je jen v baliku, prelozene nahravky vedle nej proto maji ustoupit.
pub fn fix(game: &Path, dir: &Path, pak_sounds: bool) -> Result<()> {
    let (game, dir) = (game.join("gameres"), dir.join("gameres"));
    for subs in ROOTS {
        let mut all: Vec<(usize, PathBuf)> = vec![]; for (i, s) in subs.iter().enumerate() { let mut l = vec![]; walk(&dir.join(s), &mut l); all.extend(l.into_iter().map(|p| (i, p))); }
        let (paks, loose): (Vec<_>, Vec<_>) = all.into_iter().partition(|p| is_pak(&p.1)); let (patch, big): (Vec<_>, Vec<_>) = paks.into_iter().partition(|p| is_patch(&p.1));
        let Some(top) = big.iter().filter_map(|p| secs(&p.1)).max().map(|t| t / 2 * 2) else { continue };
        let low = big.iter().filter_map(|p| secs(&p.1)).min().unwrap_or(top) / 2 * 2 - 100; let yield_ = pak_sounds && subs[0] == "localization/sounds";
        for (_, p) in &patch { stamp(p, top + 10)?; }
        let mut inside = HashSet::new(); for (_, p) in patch.iter().chain(&big) { inside.extend(Pak::open(p).with_context(|| p.display().to_string())?.names("").iter().map(|n| base(n))); }
        let mut count: HashMap<String, usize> = HashMap::new(); for (_, p) in &loose { *count.entry(name(p)).or_default() += 1; }
        for (i, p) in &loose {
            let n = name(p); if !inside.contains(&n) && count[&n] < 2 { continue }
            let rel = p.strip_prefix(&dir)?; let old = game.join(rel); let same = fs::metadata(&old).is_ok_and(|m| fs::metadata(p).is_ok_and(|c| c.len() == m.len())) && fs::read(&old)? == fs::read(p)?;
            let local = subs.len() > 1 && *i == 0; let deep = rel.components().count().min(15) as u64;
            if yield_ && *i == 0 { stamp(p, low)?; continue }
            stamp(p, top + if !same { 100 } else if local { 60 } else { 20 + 2 * deep })?;
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    fn zip(files: &[(&str, &[u8])]) -> Vec<u8> {
        let (mut o, mut c) = (vec![], vec![]);
        for (n, d) in files {
            let at = o.len() as u32; let z = d.len() as u32; let k = n.len() as u16;
            o.extend(b"PK\x03\x04"); o.extend([0; 14]); o.extend(z.to_le_bytes()); o.extend(z.to_le_bytes()); o.extend(k.to_le_bytes()); o.extend([0; 2]); o.extend(n.as_bytes()); o.extend(*d);
            c.extend(b"PK\x01\x02"); c.extend([0; 16]); c.extend(z.to_le_bytes()); c.extend(z.to_le_bytes()); c.extend(k.to_le_bytes()); c.extend([0; 12]); c.extend(at.to_le_bytes()); c.extend(n.as_bytes());
        }
        let (at, n) = (o.len() as u32, files.len() as u16); let s = c.len() as u32; o.extend(c); o.extend(b"PK\x05\x06\0\0\0\0"); o.extend(n.to_le_bytes()); o.extend(n.to_le_bytes()); o.extend(s.to_le_bytes()); o.extend(at.to_le_bytes()); o.extend([0; 2]); o
    }
    #[test] fn newest_version_wins_and_original_stays() {
        let t = std::env::temp_dir().join(format!("instinct-verze-{}", std::process::id())); let (g, d) = (t.join("hra"), t.join("coop"));
        let put = |r: &Path, f: &str, b: &[u8], s: u64| { let p = r.join("gameres").join(f); fs::create_dir_all(p.parent().unwrap()).unwrap(); fs::write(&p, b).unwrap(); fs::File::options().write(true).open(&p).unwrap().set_modified(UNIX_EPOCH + Duration::from_secs(s)).unwrap(); };
        // nejstarsi verze ma schvalne nejnovejsi cas
        for (f, b, s) in [("maps/map1.pak", zip(&[("a.edf", b"1"), ("b.edf", b"1"), ("c.edf", b"1")]), 9000u64), ("maps/maps_patch_0.pak", zip(&[("x/A.edf", b"2"), ("b.edf", b"2")]), 8000), ("maps/B.EDF", b"3".to_vec(), 7000), ("maps/b/b.edf", b"4".to_vec(), 6000), ("maps/sam.edf", b"5".to_vec(), 10),
            ("scripts/engine/e.pak", zip(&[("p/w.lua", b"1")]), 9000), ("scripts/engine/p/w.lua", b"2".to_vec(), 1), ("localization/scripts/instinct/w.lua", b"3".to_vec(), 1)] { put(&g, f, &b, s); let (a, c) = (g.join("gameres").join(f), d.join("gameres").join(f)); fs::create_dir_all(c.parent().unwrap()).unwrap(); fs::hard_link(a, c).unwrap(); }
        let mut f = Files::open(&g.join("gameres/maps")).unwrap(); assert_eq!((f.read("a.edf").unwrap(), f.read("b.edf").unwrap(), f.read("c.edf").unwrap()), (b"2".to_vec(), b"4".to_vec(), b"1".to_vec()));
        for _ in 0..2 { fix(&g, &d, false).unwrap(); } let s = |r: &Path, f: &str| secs(&r.join("gameres").join(f)).unwrap();
        let o = [s(&d, "maps/map1.pak"), s(&d, "maps/maps_patch_0.pak"), s(&d, "maps/B.EDF"), s(&d, "maps/b/b.edf")]; assert!(o.windows(2).all(|w| w[0] < w[1]), "{o:?}");
        assert!(s(&d, "scripts/engine/e.pak") < s(&d, "scripts/engine/p/w.lua") && s(&d, "scripts/engine/p/w.lua") < s(&d, "localization/scripts/instinct/w.lua")); assert_eq!(s(&d, "maps/sam.edf"), 10);
        assert_eq!([s(&g, "maps/map1.pak"), s(&g, "maps/maps_patch_0.pak"), s(&g, "maps/B.EDF"), s(&g, "maps/b/b.edf")], [9000, 8000, 7000, 6000]);
        // nas upraveny soubor ma prednost pred vsim, i kdyz Steam balik stahne znovu
        fs::remove_file(d.join("gameres/scripts/engine/p/w.lua")).unwrap(); put(&d, "scripts/engine/p/w.lua", b"nas", 5); fix(&g, &d, false).unwrap(); assert!(s(&d, "scripts/engine/p/w.lua") > s(&d, "localization/scripts/instinct/w.lua")); 
        for (f, b) in [("localization/sounds/loc.pak", zip(&[("d/r.ogg", b"ru")])), ("localization/sounds/d/r.ogg", b"cs".to_vec())] { put(&g, f, &b, 9000); put(&d, f, &b, 9000); }
        for (ru, w) in [(false, false), (true, true), (false, false)] { fix(&g, &d, ru).unwrap(); assert_eq!(s(&d, "localization/sounds/loc.pak") > s(&d, "localization/sounds/d/r.ogg"), w); } fs::remove_dir_all(&t).unwrap();
    }
}
