//! Japonstina ve hre. Texty jsou nas preklad (assets/ja.txt, bez puvodnich vet), pismo M PLUS 1p (SIL OFL); tabulky znaku se kresli az u hrace.
use ab_glyph::{point, Font, FontRef, PxScale};
use std::collections::{BTreeSet, HashMap};

pub const FONT: &[u8] = include_bytes!("../assets/MPLUS1p-Medium-subset.ttf");
const TEXT: &str = include_str!("../assets/ja.txt");
/// Strana obrazku s tabulkou znaku (stejne cislo ma mod v ja.c).
const S: usize = 2048;

pub struct Fonts { pub dds: Vec<u8>, pub size: Vec<u8>, pub codes: Vec<u8> }

/// Texty hry: znama hesla se nahradi prekladem v UTF-8, ostatni radky zustanou.
pub fn strings(b: &[u8]) -> Vec<u8> {
    let m: HashMap<&[u8], &str> = TEXT.lines().filter_map(|l| l.split_once('|')).map(|(k, v)| (k.as_bytes(), v)).collect(); let mut o = Vec::with_capacity(b.len() * 2);
    for l in b.split_inclusive(|c| *c == b'\n') {
        let new = || { let r = l.strip_prefix(b"STR_")?; let k = r.iter().position(|c| c.is_ascii_whitespace())?; let t = m.get(&r[..k])?; let a = l.iter().position(|c| *c == b'"')?; let e = a + 1 + l[a + 1..].iter().position(|c| *c == b'"')?; Some([&l[..=a], t.as_bytes(), &l[e..]].concat()) };
        match new() { Some(n) => o.extend(n), None => o.extend(l) }
    }
    o
}
/// Nakresli znaky do mrizky d x d; mira pisma (em), ucari a posun jsou v bodech, latin_x zuzi latinku (jinak se uriznou datumy). Vraci i sirky znaku.
fn draw(codes: &[u16], d: usize, em: f32, base: f32, left: f32, latin_x: f32, cell: impl Fn(usize) -> f32) -> (Vec<u8>, Vec<f32>) {
    let f = FontRef::try_from_slice(FONT).expect("font"); let upem = f.units_per_em().unwrap_or(1000.0); let h = em * f.height_unscaled() / upem;
    let mut a = vec![0u8; S * S];
    let w = codes.iter().enumerate().map(|(i, c)| {
        let id = f.glyph_id(char::from_u32(*c as u32).unwrap_or(' ')); let nx = if *c < 0x250 { latin_x } else { 1.0 }; let sc = PxScale { x: h * nx, y: h }; let (x0, y0) = (cell(i % d), cell(i / d)); let (x1, y1) = (cell(i % d + 1) as usize, cell(i / d + 1) as usize);
        if let Some(g) = f.outline_glyph(id.with_scale_and_position(sc, point(x0 + left, y0 + base))) {
            let b = g.px_bounds(); g.draw(|x, y, v| { let (x, y) = (b.min.x + x as f32, b.min.y + y as f32); if x >= x0 && y >= y0 && (x as usize) < x1.min(S) && (y as usize) < y1.min(S) { let p = &mut a[y as usize * S + x as usize]; *p = (*p).max((v.min(1.0) * 255.0 + 0.5) as u8); } });
        }
        f.h_advance_unscaled(id) / upem * em * nx
    }).collect(); (a, w)
}
fn side(n: usize) -> usize { (1..).find(|d| d * d >= n).unwrap() }
fn latin() -> impl Iterator<Item = char> { (' '..='~').chain("ÁÄÉËÍÓÖÚÜÝáäéëíóöúüýßČčĎďĚěŇňŘřŠšŤťŮůŽžĄąĆćĘęŁłŃńŚśŹźŻż«»©–—‘’“”„…□".chars()) }
/// Pismo nabidek a obrazku s dejem: jen znaky, ktere preklad pouziva, zato vetsi. Policko ma v rozhrani hry 16 bodu (j_pismo v ja.c).
pub fn game() -> Fonts {
    let set: BTreeSet<char> = latin().chain('ぁ'..='ん').chain('ァ'..='ー').chain(TEXT.chars().filter(|c| *c as u32 >= 32)).collect(); let codes: Vec<u16> = set.iter().map(|c| *c as u16).collect();
    let d = side(codes.len()).max(17); let c = S as f32 / d as f32; let u = c / 16.0; let (a, w) = draw(&codes, d, 13.8 * u, 12.6 * u, 0.3 * u, 0.84, |i| (i as f32 * c).round());
    // hra sirku orezava na cele body, proto rezerva za znakem
    let mut size = format!("[common]\r\nfont1 = MPLUS1p\r\nfont_h = 0.937500\r\ndimension = {d}\r\n[chars]\r\n"); for i in 0..d * d { size += &format!("{i} = {:.6}\r\n", w.get(i).map_or(0.4, |w| ((w + 0.6 * u) / c).min(0.99))); }
    let rgba = a.iter().flat_map(|v| [255, 255, 255, *v]).collect();
    Fonts { dds: crate::menu::dds(rgba, S), size: size.into_bytes(), codes: codes.iter().flat_map(|c| c.to_le_bytes()).collect() }
}
/// Pismo pro HUD, titulky a jmena hracu: vsechno, co je v nasem vyrezu pisma. Format cte jp_mam v ja.c.
pub fn hud() -> Vec<u8> {
    let f = FontRef::try_from_slice(FONT).expect("font"); let codes: Vec<u16> = f.codepoint_ids().map(|(_, c)| c as u32).filter(|c| (32..0xffff).contains(c)).map(|c| c as u16).collect::<BTreeSet<_>>().into_iter().collect();
    let d = side(codes.len()); let po = S / d; let em = (po as f32 * 0.9).floor(); let base = ((po as f32 - em) / 2.0 + em * 0.88).round(); let (a, w) = draw(&codes, d, em, base, 0.0, 1.0, |i| (i * po) as f32);
    let mut o = b"JAP1".to_vec(); for v in [codes.len(), d, em as usize, base as usize, po] { o.extend((v as u32).to_le_bytes()); }
    o.extend(codes.iter().flat_map(|c| c.to_le_bytes())); o.extend(w.iter().map(|w| w.round().min(255.0) as u8)); o.extend(a); o
}
#[cfg(test)]
mod tests {
    #[test] fn replaces_known_strings() {
        let r = super::strings(b"// x\r\nSTR_MAIN_MENU_EXIT\t\"EXIT\"\r\nSTR_NIC \"a\"\r\n"); assert_eq!(String::from_utf8(r).unwrap(), "// x\r\nSTR_MAIN_MENU_EXIT\t\"終了\"\r\nSTR_NIC \"a\"\r\n");
    }
    #[test] fn font_has_every_letter() {
        use ab_glyph::Font; let f = ab_glyph::FontRef::try_from_slice(super::FONT).unwrap(); let bad: Vec<char> = super::TEXT.chars().chain(super::latin()).filter(|c| *c as u32 > 32 && f.glyph_id(*c).0 == 0).collect(); assert!(bad.is_empty(), "{bad:?}");
        let g = super::game(); assert_eq!(g.dds.len(), 5592560); let h = super::hud(); let n = u32::from_le_bytes(h[4..8].try_into().unwrap()) as usize; assert_eq!(h.len(), 24 + 3 * n + 2048 * 2048);
        if let Ok(v) = std::env::var("VEN") { std::fs::write(format!("{v}/ja.dds"), g.dds).unwrap(); std::fs::write(format!("{v}/ja.size"), g.size).unwrap(); std::fs::write(format!("{v}/ja_hud.bin"), h).unwrap(); }
    }
}
