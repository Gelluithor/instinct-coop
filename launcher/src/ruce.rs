//! Modely rukou pro dve zbrane: z modelu hry (obe paze) udela verzi jen s pravou pazi. Nic ze hry se nesiri, vse vznika z hracovy kopie.
use anyhow::{bail, Context, Result};
use std::{collections::{BTreeSet, HashMap}, fs::File, io::{Read, Seek, SeekFrom}, path::Path};

const NAMES: [&str; 15] = ["ak47_female", "ak47_male1", "ak47_male2", "ak47_male2_zombie", "beretta_female", "beretta_male1", "beretta_male2", "beretta_male2_zombie",
    "hk_female", "hk_male1", "hk_male2", "hk_male2_zombie", "m16_female", "m16_male2", "m16_male2_zombie"];
type Bones = BTreeSet<u16>;

struct R<'a> { d: &'a [u8], o: usize }
impl<'a> R<'a> {
    fn take(&mut self, n: usize) -> Result<&'a [u8]> { let e = self.o.checked_add(n).context("model")?; let s = self.d.get(self.o..e).context("model")?; self.o = e; Ok(s) }
    fn u8(&mut self) -> Result<usize> { Ok(self.take(1)?[0] as usize) }
    fn u16(&mut self) -> Result<usize> { Ok(u16::from_le_bytes(self.take(2)?.try_into()?) as usize) }
    fn u32(&mut self) -> Result<usize> { Ok(u32::from_le_bytes(self.take(4)?.try_into()?) as usize) }
    fn text(&mut self) -> Result<()> { let n = self.u16()?; self.take(n).map(|_| ()) }
}
/// Cast modelu: kde lezi indexy, indexy a souvisle kusy (vrcholy, kosti).
struct Part { at: usize, idx: Vec<usize>, comps: Vec<(Vec<usize>, Bones)>, n: usize }

fn root(p: &mut [usize], mut x: usize) -> usize { while p[x] != x { p[x] = p[p[x]]; x = p[x] } x }
fn parts(d: &[u8]) -> Result<Vec<Part>> {
    let mut r = R { d, o: 0 }; let mut out = vec![];
    for _ in 0..3 { r.text()? }
    for _ in 0..r.u8()? {
        for _ in 0..6 { r.text()? }
        r.take(24 + 8 + 1)?;
        let ni = r.u32()?; let at = r.o; let idx: Vec<usize> = r.take(ni.checked_mul(2).context("model")?)?.chunks(2).map(|b| u16::from_le_bytes([b[0], b[1]]) as usize).collect();
        let n = r.u16()?; let pos = r.take(12 * n)?; r.take(20 * n)?; r.u8()?;
        let mut bones = vec![];
        for _ in 0..n { let k = r.u8()?; let mut b = vec![]; for _ in 0..k { b.push(r.u16()? as u16); r.take(4)?; } bones.push(b); }
        if idx.iter().any(|i| *i >= n) || ni % 3 != 0 { bail!("bad model") }
        // vrcholy na stejnem miste patri k sobe
        let mut first = HashMap::new(); let mut p: Vec<usize> = (0..n).map(|i| *first.entry(&pos[12 * i..12 * i + 12]).or_insert(i)).collect();
        for t in idx.chunks(3) { let (a, b, c) = (root(&mut p, t[0]), root(&mut p, t[1]), root(&mut p, t[2])); p[a] = b; let b = root(&mut p, b); p[b] = root(&mut p, c); }
        let mut comps: Vec<(Vec<usize>, Bones)> = vec![]; let mut which = HashMap::new();
        for i in 0..n { let q = root(&mut p, i); let c = *which.entry(q).or_insert_with(|| { comps.push(Default::default()); comps.len() - 1 }); comps[c].0.push(i); comps[c].1.extend(&bones[i]); }
        out.push(Part { at, idx, comps, n });
    }
    Ok(out)
}
fn right_arm(d: &[u8], male1: bool) -> Result<Vec<u8>> {
    let ps = parts(d)?;
    let mut big: Vec<_> = ps.first().context("empty model")?.comps.iter().collect(); big.sort_by_key(|c| std::cmp::Reverse(c.0.len()));
    if big.len() < 2 { bail!("model without two arms") }
    let mut arm = [big[0].1.clone(), big[1].1.clone()]; arm.sort_by_key(|a| a.first().copied());
    let near = |arm: &[Bones; 2], b: &Bones| { let s = [b.intersection(&arm[0]).count(), b.intersection(&arm[1]).count()]; (s[0] != s[1], (s[1] > s[0]) as usize) };
    for _ in 0..4 { for p in &ps { for (_, b) in &p.comps { let (sure, k) = near(&arm, b); if sure { let add: Vec<u16> = b.difference(&arm[1 - k]).copied().collect(); arm[k].extend(add) } } } }
    let keep = male1 as usize; let mut out = d.to_vec();
    for p in &ps {
        let mut side = vec![0; p.n]; for (v, b) in &p.comps { let k = near(&arm, b).1; for i in v { side[*i] = k } }
        for (t, tri) in p.idx.chunks(3).enumerate() { if side[tri[0]] != keep { out[p.at + 6 * t..p.at + 6 * t + 6].fill(0) } }
    }
    Ok(out)
}
/// Balik hry (zip bez komprese). Hleda se podle konce cesty, takze staci jmeno souboru.
pub struct Pak { f: File, len: u64, dir: Vec<(String, usize, usize, usize)> }
impl Pak {
    pub fn open(p: &Path) -> Result<Pak> {
        let mut f = File::open(p)?; let len = f.metadata()?.len(); let tail = len.min(66000); f.seek(SeekFrom::Start(len - tail))?;
        let mut e = vec![]; f.read_to_end(&mut e)?; let bad = "bad .pak";
        let i = e.windows(4).rposition(|w| w == b"PK\x05\x06").context(bad)?; let mut r = R { d: &e, o: i + 10 };
        let (n, size, at) = (r.u16()?, r.u32()?, r.u32()?); if size as u64 > len { bail!(bad) }
        let mut d = vec![0; size]; f.seek(SeekFrom::Start(at as u64))?; f.read_exact(&mut d)?; let mut r = R { d: &d, o: 0 }; let mut dir = vec![];
        for _ in 0..n {
            r.take(10)?; let method = r.u16()?; r.take(8)?; let packed = r.u32()?; r.u32()?; let (a, b, c) = (r.u16()?, r.u16()?, r.u16()?); r.take(8)?; let off = r.u32()?;
            let name = String::from_utf8_lossy(r.take(a)?).to_lowercase().replace('\\', "/"); r.take(b + c)?; dir.push((name, method, packed, off));
        }
        Ok(Pak { f, len, dir })
    }
    fn at(&self, w: &str) -> Option<&(String, usize, usize, usize)> { self.dir.iter().rev().find(|e| e.0.strip_suffix(w).is_some_and(|h| h.is_empty() || h.ends_with('/'))) }
    pub fn has(&self, w: &str) -> bool { self.at(w).is_some() }
    pub fn names(&self, ext: &str) -> Vec<String> { self.dir.iter().filter(|e| e.0.ends_with(ext)).map(|e| e.0.clone()).collect() }
    pub fn read(&mut self, w: &str) -> Result<Vec<u8>> {
        let (method, size, off) = self.at(w).map(|e| (e.1, e.2, e.3)).with_context(|| w.to_string())?; if method != 0 || size as u64 > self.len { bail!("{w}: compressed") }
        let f = &mut self.f; let mut h = [0; 30]; f.seek(SeekFrom::Start(off as u64))?; f.read_exact(&mut h)?;
        f.seek(SeekFrom::Current((u16::from_le_bytes([h[26], h[27]]) as i64) + u16::from_le_bytes([h[28], h[29]]) as i64))?;
        let mut d = vec![0; size]; f.read_exact(&mut d)?; Ok(d)
    }
}
pub fn from_pak(pak: &Path, want: &[String]) -> Result<Vec<Vec<u8>>> { let mut p = Pak::open(pak).with_context(|| pak.display().to_string())?; want.iter().map(|w| p.read(w)).collect() }
/// (jmeno souboru, obsah) vsech modelu s jednou rukou.
pub fn make(pak: &Path) -> Result<Vec<(String, Vec<u8>)>> {
    let want: Vec<String> = NAMES.iter().map(|n| format!("wpn_{n}_hands.ds2md")).collect();
    from_pak(pak, &want)?.iter().zip(NAMES).zip(want).map(|((d, n), w)| Ok((format!("coop1_{w}"), right_arm(d, n.ends_with("male1")).with_context(|| w.clone())?))).collect()
}
#[cfg(test)]
mod tests {
    /// INSTINCT_PAK = models.pak, INSTINCT_RUCE = slozka s overenymi modely
    #[test] fn stejne_jako_overene() {
        let (Some(pak), Some(dir)) = (std::env::var_os("INSTINCT_PAK"), std::env::var_os("INSTINCT_RUCE")) else { return };
        let m = super::make(pak.as_ref()).unwrap(); assert_eq!(m.len(), 15);
        for (n, d) in m { assert!(std::fs::read(std::path::Path::new(&dir).join(&n)).unwrap() == d, "{n}") }
    }
}
