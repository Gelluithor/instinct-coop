//! Co mod potrebuje z vlastnich souboru hry: upravene skripty, sit cest, lampy a titulky. Vse vznika az u hrace z jeho kopie, nic z hry se nesiri.
use crate::poradi::Files;
use anyhow::{bail, Context, Result};
use sha2::{Digest, Sha256};
use std::{cmp::Ordering, collections::{BTreeSet, HashMap, VecDeque}, path::Path};

// ---- upravene skripty ----
/// Zaplata (src/genzaplaty.py): "@radek smazat" a "+nas radek"; na prvnim radku soucet puvodniho souboru.
pub fn patch(orig: &[u8], p: &[u8]) -> Result<Vec<u8>> {
    let old: Vec<&[u8]> = orig.split(|c| *c == b'\n').collect(); let (mut out, mut i): (Vec<&[u8]>, usize) = (vec![], 0);
    for l in p.split(|c| *c == b'\n') { match l.first() {
        Some(b'#') => { let h: String = Sha256::digest(orig).iter().map(|b| format!("{b:02x}")).collect(); if std::str::from_utf8(&l[1..])?.trim() != h { bail!("sha256") } }
        Some(b'@') => { let mut w = std::str::from_utf8(&l[1..])?.split_whitespace(); let mut n = || w.next().and_then(|x| x.parse::<usize>().ok()).context("patch"); let (a, d) = (n()?, n()?); out.extend(old.get(i..a).context("patch")?); i = a + d; }
        Some(b'+') => out.push(&l[1..]), _ => {}
    } }
    out.extend(old.get(i..).context("patch")?); Ok(out.join(&b'\n'))
}
/// Okna menu vcelku: puvodni skladani z deviti dilu nechava mezi dily mezery.
pub fn whole_windows(lua: &[u8]) -> Vec<u8> {
    let s: String = lua.iter().map(|b| *b as char).collect(); // kazdy bajt jeden znak, nic se neztrati
    s.split('\n').map(|l| match l.find("bordered") { Some(a) if l[a + 8..].trim_start().starts_with("= true") => format!("{}{}", &l[..a], l[a..].replacen("= true", "= false", 1)), _ => l.to_string() }).collect::<Vec<_>>().join("\n").chars().map(|c| c as u8).collect()
}

// ---- udalosti mapy ----
struct Ent { name: String, class: String, pos: [f64; 3], ev: Vec<(String, String)>, locked: bool }
fn quoted<'a>(t: &'a str, k: &str) -> Option<&'a str> { let a = t.find(k)? + k.len(); Some(&t[a..a + t[a..].find('"')?]) }
fn entities(t: &str) -> Vec<Ent> {
    let t = format!("\n{t}"); let mut out: Vec<Ent> = vec![]; let mut at = HashMap::new();
    for b in t.split("\n  entities[\"").skip(1) {
        let name = quoted(b, "\n    name = \"").unwrap_or("").to_string();
        let v: Vec<f64> = b.find("tm = {").and_then(|a| b[a + 6..].split('}').next()).unwrap_or("").split(',').filter_map(|x| x.trim().parse().ok()).collect();
        let i = match v.len() { n if n >= 16 => 12, 12 => 9, n => n.saturating_sub(3) }; let g = |k: usize| v.get(i + k).copied().unwrap_or(0.);
        let mut ev = vec![];
        if let Some(a) = b.find("events = {") { let l: Vec<&str> = b[a..].lines().map(str::trim).collect(); for w in l.windows(3) { if let (Some(t), Some(c), true) = (quoted(w[0], "target = \""), quoted(w[1], "command = \""), w[2].starts_with("delay = ")) { ev.push((t.to_string(), c.to_string())); } } }
        let e = Ent { class: quoted(b, "classname = \"").unwrap_or("").into(), pos: [g(0), g(1), g(2)], ev, locked: b.contains("is_locked = true"), name: name.clone() };
        match at.get(&name) { Some(i) => out[*i] = e, None => { at.insert(name, out.len()); out.push(e) } }
    }
    out
}

// ---- sit cest ----
type P3 = [i32; 3];
/// Spoje v poradi, jak vznikly.
#[derive(Clone, Default)]
struct Edges { v: Vec<((usize, usize), f64)>, at: HashMap<(usize, usize), usize> }
impl Edges {
    fn set(&mut self, k: (usize, usize), w: f64) { match self.at.get(&k) { Some(i) => self.v[*i].1 = w, None => { self.at.insert(k, self.v.len()); self.v.push((k, w)) } } }
    fn get(&self, k: (usize, usize)) -> f64 { self.at.get(&k).map_or(1e9, |i| self.v[*i].1) }
}
struct Uf(Vec<usize>);
impl Uf {
    fn new(n: usize, e: &Edges) -> Uf { let mut u = Uf((0..n).collect()); for ((a, b), _) in &e.v { let r = u.f(*b); let l = u.f(*a); u.0[l] = r; } u }
    fn f(&mut self, mut x: usize) -> usize { while self.0[x] != x { self.0[x] = self.0[self.0[x]]; x = self.0[x]; } x }
}
fn hyp(a: P3, b: P3) -> f64 { ((a[0] - b[0]) as f64).hypot((a[1] - b[1]) as f64) }
fn less(a: (f64, usize, usize), b: (f64, usize, usize)) -> Ordering { a.0.total_cmp(&b.0).then(a.1.cmp(&b.1)).then(a.2.cmp(&b.2)) }

fn coarse(d: &[u8]) -> Result<(Vec<P3>, Edges)> {
    let i32at = |o: usize| -> i32 { i32::from_le_bytes(d[o..o + 4].try_into().unwrap()) };
    if d.len() < 12 { bail!("ds2aim") } let n = i32at(8) as usize; if n > 1_000_000 || d.len() < 12 + 49 * n { bail!("ds2aim") }
    let p: Vec<P3> = (0..n).map(|i| [0, 4, 8].map(|k| i32at(12 + 49 * i + k))).collect();
    if p.iter().flatten().any(|v| v.abs() > 1_000_000) { bail!("ds2aim") }
    let mut adj = vec![vec![]; n];
    for u in 0..n { for k in 0..8 { let v = i32at(12 + 49 * u + 13 + 4 * k); if v >= 0 && (v as usize) < n && v as usize != u { let v = v as usize;
        if (p[v][0] - p[u][0]).abs() <= 32 && (p[v][1] - p[u][1]).abs() <= 32 && (p[v][2] - p[u][2]).abs() <= 96 { adj[u].push(v); adj[v].push(u); } } } }
    let mut own = vec![usize::MAX; n]; let mut c = vec![];
    for s in 0..n {
        if own[s] != usize::MAX { continue }
        let id = c.len(); let mut q = VecDeque::from([(s, 0)]); own[s] = id; let mut mem = vec![s];
        while let Some((u, dd)) = q.pop_front() { if dd == 3 { continue } for &v in &adj[u] { if own[v] == usize::MAX && (p[v][2] - p[s][2]).abs() < 100 { own[v] = id; mem.push(v); q.push_back((v, dd + 1)); } } }
        let m = [0, 1, 2].map(|k| mem.iter().map(|i| p[*i][k] as i64).sum::<i64>() as f64 / mem.len() as f64);
        let far = |i: usize| { let d = [0, 1, 2].map(|k| p[i][k] as f64 - m[k]); d[0] * d[0] + d[1] * d[1] + d[2] * d[2] };
        let mut b = mem[0]; for &i in &mem { if far(i) < far(b) { b = i } } c.push(p[b]);
    }
    let mut e = Edges::default();
    for u in 0..n { for &v in &adj[u] { let (a, b) = (own[u], own[v]); if a < b { let q = [0, 1, 2].map(|k| (c[a][k] - c[b][k]) as f64); e.set((a, b), (q[0] * q[0] + q[1] * q[1] + q[2] * q[2]).sqrt()); } } }
    Ok((c, e))
}
/// Premosti oddelene kusy: dvere, zebriky, seskoky; svisle a daleko = draze.
fn bridges(c: &[P3], e: Edges, ladders: &[[f64; 3]]) -> Edges {
    let n = c.len(); let mut g: HashMap<(i32, i32), Vec<usize>> = HashMap::new(); let cell = |p: P3| (p[0].div_euclid(256), p[1].div_euclid(256));
    for (i, p) in c.iter().enumerate() { g.entry(cell(*p)).or_default().push(i); }
    let mut u = Uf::new(n, &e); let mut s: Vec<(f64, usize, usize)> = vec![];
    for i in 0..n {
        let (cx, cy) = cell(c[i]); let mut best: Vec<(usize, f64, usize)> = vec![];
        for dx in -1..=1 { for dy in -1..=1 { for &j in g.get(&(cx + dx, cy + dy)).map_or(&[][..], |v| v) {
            if j <= i || u.f(j) == u.f(i) { continue }
            let h = hyp(c[j], c[i]); let z = (c[j][2] - c[i][2]).abs() as f64; if h > 256. || z > 700. { continue }
            let k = 4. * h + 200. + if z > 40. { 30. * (z - 40.) } else { 0. }; let fj = u.f(j);
            match best.iter_mut().find(|b| b.0 == fj) { Some(b) => if k < b.1 { *b = (fj, k, j) }, None => best.push((fj, k, j)) }
        } } }
        s.extend(best.iter().map(|b| (b.1, i, b.2)));
    }
    for z in ladders {
        let near: Vec<usize> = (0..n).filter(|i| (c[*i][0] as f64 - z[0]).hypot(c[*i][1] as f64 - z[1]) < 220. && (c[*i][2] as f64 - z[2]).abs() < 900.).collect();
        for &i in &near { for &j in &near { let dz = (c[i][2] - c[j][2]).abs() as f64; if i < j && dz > 90. { s.push((300. + dz * 1.5 + hyp(c[i], c[j]), i, j)); } } }
    }
    s.sort_by(|a, b| less(*a, *b));
    let mut best: Vec<Vec<(f64, usize, usize)>> = vec![]; let mut at = HashMap::new();
    for (k, i, j) in s { let (a, b) = (u.f(i), u.f(j)); let d = (a.min(b), a.max(b)); let x = *at.entry(d).or_insert_with(|| { best.push(vec![]); best.len() - 1 }); if best[x].len() < 6 || k < 1200. { best[x].push((k, i, j)); } }
    let mut q = e; for (k, i, j) in best.into_iter().flatten() { let w = k.min(q.get((i, j))); q.set((i, j), w); }
    // co porad visi samo, pripojit nejblizsim bodem
    let mut u = Uf::new(n, &q); let mut h: Vec<Vec<usize>> = vec![]; let mut at = HashMap::new();
    for i in 0..n { let r = u.f(i); let x = *at.entry(r).or_insert_with(|| { h.push(vec![]); h.len() - 1 }); h[x].push(i); }
    let mut big = 0; for i in 0..h.len() { if h[i].len() > h[big].len() { big = i } }
    let mut hl: BTreeSet<usize> = h.get(big).into_iter().flatten().copied().collect(); let mut ord: Vec<usize> = (0..h.len()).filter(|i| *i != big && h[*i].len() >= 3).collect(); ord.sort_by_key(|i| std::cmp::Reverse(h[*i].len()));
    for x in ord {
        let o: Vec<usize> = hl.iter().copied().step_by((hl.len() / 1500).max(1)).collect(); let mut m: Option<(f64, usize, usize)> = None;
        for &i in h[x].iter().step_by((h[x].len() / 25).max(1)) { for &j in &o { let t = (hyp(c[i], c[j]) * 6. + 30. * (c[i][2] - c[j][2]).abs() as f64 + 500., i, j); if m.is_none_or(|m| less(t, m).is_lt()) { m = Some(t) } } }
        if let Some((k, i, j)) = m { q.set((i.min(j), i.max(j)), k); } hl.extend(&h[x]);
    }
    q
}
/// Kapitola a jeji navigacni sit.
const MAPS: &[(&str, &str)] = &[("dark_genroom_full", "dark_genroom"), ("dark_kitchen_full", "dark_kitchen"), ("elev_full", "elev"), ("elev_part2", "elev"), ("gen_room_part_01", "gen_room"), ("gen_room_part_02", "gen_room"), ("kitchen_full", "kitchen"), ("lab_01_part_01", "lab_01"), ("lab_01_part_02", "lab_01"), ("lab_02_full", "lab_02"), ("level_domnin_female_full", "level_domnin"), ("level_domnin_full", "level_domnin"), ("out", "out"), ("out_part2", "out"), ("silo_full", "silo"), ("silo_full_part2", "silo"), ("storage", "storage"), ("tunnels", "tunnels"), ("urban_full", "urban"), ("urban_part2", "urban"), ("vivarium_female_full", "vivarium_female"), ("vivarium_full", "vivarium")];
/// (coop_cesty.bin, coop_cile.lua): sit pro mod a k ni vychody kapitol, cim se odemykaji dvere a ktere byvaji zamcene.
fn paths(m: &mut Files) -> Result<(Vec<u8>, Vec<u8>)> {
    let mut e = HashMap::new(); for (n, _) in MAPS { let t: String = m.read(&format!("{n}.ds2edf"))?.iter().map(|b| *b as char).filter(|c| *c != '\r').collect(); e.insert(*n, entities(&t)); }
    let nets: BTreeSet<&str> = MAPS.iter().map(|m| m.1).collect(); let mut aim = vec![];
    for b in nets { let l: Vec<[f64; 3]> = MAPS.iter().filter(|x| x.1 == b).flat_map(|x| &e[x.0]).filter(|e| e.class == "Ladder").map(|e| e.pos).collect(); aim.push((b, m.read(&format!("{b}.ds2aim"))?, l)); }
    let r: Vec<Result<Vec<u8>>> = std::thread::scope(|s| { let h: Vec<_> = aim.iter().map(|(b, d, l)| s.spawn(move || -> Result<Vec<u8>> {
        let (c, q) = coarse(d).with_context(|| b.to_string())?; let q = bridges(&c, q, l); if c.len() > 65535 { bail!("{b}") }
        let mut o = b.as_bytes().to_vec(); o.resize(20, 0); o.extend((c.len() as i32).to_le_bytes()); o.extend((q.v.len() as i32).to_le_bytes());
        for v in c.iter().flatten() { o.extend(((*v as f64 / 4.).round_ties_even().clamp(-32768., 32767.) as i16).to_le_bytes()); }
        for ((i, j), k) in &q.v { for v in [*i as u16, *j as u16, (k / 4.).round_ties_even().clamp(1., 65535.) as u16] { o.extend(v.to_le_bytes()); } }
        Ok(o)
    })).collect(); h.into_iter().map(|h| h.join().unwrap_or_else(|_| Err(anyhow::anyhow!("ds2aim")))).collect() });
    let mut bin = b"CES1".to_vec(); for x in r { bin.extend(x?); }
    let mut l = String::from("-- made by the launcher from the player's own maps: net, exits, what unlocks each door, doors that can be locked\r\nCOOP_CILE = {\r\n");
    let at = |p: [f64; 3]| format!("{}, {}, {}", p[0] as i64, p[1] as i64, p[2] as i64);
    for (n, b) in MAPS {
        let e = &e[n]; let to = |d: &Ent, w: &[&str]| -> Vec<&Ent> { e.iter().filter(|x| x.ev.iter().any(|v| v.0 == d.name && w.contains(&v.1.as_str()))).collect() };
        let ex: Vec<String> = e.iter().filter(|x| if *n == "silo_full_part2" { x.name == "TRIGGER_The_end" } else { x.ev.iter().any(|v| v.1 == "next_level") && !x.name.contains("VREMENNO") && x.class != "AnimationScene" }).map(|x| format!("{{{}}}", at(x.pos))).collect();
        if ex.is_empty() { bail!("{n}") }
        let mut un = vec![]; let mut lo = vec![];
        for d in e {
            let c = d.class.to_lowercase(); if !c.contains("door") { continue }
            let mut k = to(d, &["unlock", "open", "destroy", "break"]); k.retain(|x| ["Button", "button", "Trigger", "button_no_model", "Button_no_model"].contains(&x.class.as_str()));
            k.sort_by_key(|x| (!x.class.to_lowercase().contains("button"), &x.name));
            if !k.is_empty() { un.push(format!("[\"{}\"] = {{{}}}", d.name, k.iter().take(4).map(|x| format!("{{\"{}\", {}}}", x.name, at(x.pos))).collect::<Vec<_>>().join(", "))); }
            if c == "door" && (d.locked || !to(d, &["lock"]).is_empty()) { lo.push(format!("\"{}\"", d.name)); }
        }
        lo.truncate(96); l += &format!("\t[\"{n}\"] = {{\"{b}\", {{{}}}, {{{}}}, {{{}}}}},\r\n", ex.join(", "), un.join(", "), lo.join(", "));
    }
    l += "}\r\n"; Ok((bin, l.into_bytes()))
}

// ---- lampy ----
/// Lampy z map pro odlesky a kourove paprsky (coop_lampy.bin): "LAM1", pocty, mapy (jmeno 28, prvni, pocet), lampy po 24 bajtech.
fn lamps(m: &mut Files) -> Result<Vec<u8>> {
    let mut maps = std::collections::BTreeMap::new();
    for p in &mut m.paks { for n in p.names(".ds2") {
        let d = p.read(&n)?; let k = b"DS2Chunk_begin\x06\0lights"; let Some(i) = find(&d, k) else { continue }; let i = i + k.len();
        let g = |o: usize| -> Option<[u8; 4]> { d.get(o..o + 4)?.try_into().ok() }; let c = u32::from_le_bytes(g(i).context("lights")?) as usize; let mut v: Vec<(u32, [f64; 16])> = vec![];
        for q in 0..c.min(20000) {
            let o = i + 4 + 72 * q; let Some(t) = g(o) else { break }; let t = u32::from_le_bytes(t); let mut f = [0f64; 16]; for (x, f) in f.iter_mut().enumerate() { *f = f32::from_le_bytes(g(o + 4 + 4 * x).context("lights")?) as f64; }
            if (t != 1 && t != 3) || !(f[9] >= 100.) || !(f[14] >= 0.25) { continue }
            if v.iter().any(|w| (0..3).map(|k| (f[k] - w.1[k]).powi(2)).sum::<f64>().sqrt() < 60.) { continue }
            v.push((t, f));
        }
        maps.insert(n.rsplit('/').next().unwrap_or("").trim_end_matches(".ds2").to_string(), v);
    } }
    if maps.is_empty() { bail!("lights") }
    let (mut a, mut b, mut n) = (vec![], vec![], 0u32); let r = |x: f64| x.round_ties_even();
    for (m, v) in &maps {
        let mut k = m.as_bytes().to_vec(); k.truncate(27); k.resize(28, 0); a.extend(k); a.extend((n as i16).to_le_bytes()); a.extend((v.len() as i16).to_le_bytes()); n += v.len() as u32;
        for (t, f) in v {
            for x in &f[..3] { b.extend((r(*x) as i32).to_le_bytes()); } b.extend((r(f[9]).min(2000.) as i16).to_le_bytes());
            for x in &f[6..9] { b.push(r(255. * x * f[14].min(1.)).clamp(0., 255.) as u8); }
            let (d, tg) = if *t == 3 { ([r(100. * f[3]), r(100. * f[4]), r(100. * f[5])], r(100. * f[13].min(50.).to_radians().tan()).min(120.)) } else { ([0., 0., -100.], 0.) };
            for x in d { b.push(x as i8 as u8); } b.push(tg as u8); b.extend([0; 3]);
        }
    }
    if n > 30000 { bail!("lights") }
    let mut o = b"LAM1".to_vec(); o.extend((maps.len() as u32).to_le_bytes()); o.extend(n.to_le_bytes()); o.extend(a); o.extend(b); Ok(o)
}
fn find(d: &[u8], k: &[u8]) -> Option<usize> { let mut o = 0; while let Some(i) = d[o..].iter().position(|c| *c == k[0]) { if d[o + i..].starts_with(k) { return Some(o + i) } o += i + 1; } None }

// ---- titulky ----
/// Nase casy (assets/titulky.txt) + poradi mluvcich a klice textu ze skriptu hry.
fn subtitles(gameres: &Path, en: bool) -> Result<Vec<u8>> {
    let f: Vec<String> = { let mut p = Files::open(&gameres.join("scripts/instinct"))?; ["ui_dialogs.lua", "coroutines_definitions.lua"].iter().map(|n| Ok(String::from_utf8_lossy(&p.read(n)?).replace('\r', ""))).collect::<Result<_>>()? };
    let times = if en { include_str!("../assets/titulky_en.txt") } else { include_str!("../assets/titulky.txt") };
    let mut dia: HashMap<&str, Vec<(&str, &str)>> = HashMap::new(); let (mut now, mut who) = ("", "");
    for l in f[0].lines().map(str::trim) {
        if let Some(n) = l.split('=').next().map(str::trim).filter(|n| n.starts_with("dialog_") && l.contains('=')) { now = n; who = ""; }
        else if let Some(s) = l.find("string").and_then(|a| quoted(&l[a..], "\"")).filter(|s| s.starts_with("STR_DIALOG_")) { if s.as_bytes().get(11).is_some_and(|c| c.is_ascii_digit()) { dia.entry(now).or_default().push((who, s)); } else { who = s; } }
    }
    let mut o = String::from("-- made by the launcher from the player's own scripts: recording -> { speaker, text, start ms, length ms }\r\nCOOP_TITULKY = {\r\n"); let mut n = 0;
    for l in f[1].lines().filter(|l| l.starts_with("COROUTINE_DIALOG(")) {
        let q: Vec<&str> = l.split('"').collect(); if q.len() < 4 { continue }
        let Some(t) = times.lines().find_map(|x| x.split_once(' ').filter(|x| x.0 == q[1])) else { continue };
        let t: Vec<&str> = t.1.split(' ').collect(); let Some(d) = dia.get(q[3]).filter(|d| d.len() == t.len()) else { continue };
        o += &format!("\t[\"{}\"] = {{{}}},\r\n", q[1], d.iter().zip(t).map(|((w, s), t)| format!("{{\"{w}\", \"{s}\", {}}}", t.replace(':', ", "))).collect::<Vec<_>>().join(", ")); n += 1;
    }
    if let Ok(p) = Files::open(&gameres.join("localization/scripts/instinct/subtitles")) { for (name, p) in p.loose("sub_", ".lua") { let l = scene(&String::from_utf8_lossy(&std::fs::read(p)?)); if !l.is_empty() { o += &format!("\t[\"{name}\"] = {{{l}}},\r\n"); } } }
    if n == 0 { bail!("ui_dialogs.lua") } o += "}\r\n"; Ok(o.into_bytes())
}

/// Titulky filmove sceny (subtitles/sub_*.lua): u kazdeho okna zacatek a konec, mluvci a text.
fn scene(t: &str) -> String {
    let (mut a, mut z, mut who, mut o) = (0, 0, "", vec![]);
    for l in t.lines().map(str::trim) {
        let ms = || l.rsplit('+').next().filter(|_| l.contains('+')).and_then(|x| x.trim_matches([' ', ',', '\t']).parse::<i32>().ok()).unwrap_or(0);
        if l.starts_with("display_start_time") { (a, z) = (ms(), 0) } else if l.starts_with("display_end_time") { z = ms() }
        else if let Some(s) = l.find("string").and_then(|i| quoted(&l[i..], "\"")).filter(|s| s.starts_with("STR_") && z > a) { if s.bytes().any(|c| c.is_ascii_digit()) { o.push(format!("{{\"{who}\", \"{s}\", {a}, {}}}", z - a)); } else { who = s; } }
    }
    o.join(", ")
}

pub struct Made { pub paths: Result<(Vec<u8>, Vec<u8>)>, pub lamps: Result<Vec<u8>>, pub subs: Result<Vec<u8>> }
pub const NO_PATHS: &[u8] = b"COOP_CILE = {}\r\n"; pub const NO_SUBS: &[u8] = b"COOP_TITULKY = {}\r\n";
pub fn make(gameres: &Path, en: bool) -> Made {
    let m = || Files::open(&gameres.join("maps"));
    Made { paths: m().and_then(|mut m| paths(&mut m)), lamps: m().and_then(|mut m| lamps(&mut m)), subs: subtitles(gameres, en) }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test] fn scene_subtitles() {
        let t = "display_start_time = comics_start_time,\r\ndisplay_end_time = comics_start_time + 3668,\r\n{string = \"STR_DIALOG_EIGHT\", },\r\n{string = \"STR_DIALOG_22_0__1\",},\r\ndisplay_start_time = comics_start_time + 4093,\r\ndisplay_end_time = comics_start_time + 6665,\r\n{string = \"STR_DIALOG_WHITE\", },\r\n{string = \"STR_DIALOG_22_0__2\",},\r\ndisplay_start_time = comics_start_time + 7000,\r\n";
        assert_eq!(scene(t), "{\"STR_DIALOG_EIGHT\", \"STR_DIALOG_22_0__1\", 0, 3668}, {\"STR_DIALOG_WHITE\", \"STR_DIALOG_22_0__2\", 4093, 2572}");
    }
    #[test] fn patches_and_windows() {
        let h: String = Sha256::digest(b"a\nb\nc").iter().map(|b| format!("{b:02x}")).collect();
        assert_eq!(patch(b"a\nb\nc", format!("# {h}\n@1 1\n+X\n+Y\n@3 0\n+Z\n").as_bytes()).unwrap(), b"a\nX\nY\nc\nZ"); assert!(patch(b"jine", format!("# {h}\n").as_bytes()).is_err());
        assert_eq!(whole_windows(b"\tbordered\t= true,\r\n\xe9 = true"), b"\tbordered\t= false,\r\n\xe9 = true");
    }
    /// INSTINCT_DIR = hra, INSTINCT_VZOR = slozka s vysledky prototypu v Pythonu
    #[test] fn stejne_jako_prototyp() {
        let (Some(g), Some(v)) = (std::env::var_os("INSTINCT_DIR"), std::env::var_os("INSTINCT_VZOR")) else { return };
        let v = Path::new(&v); let m = make(&Path::new(&g).join("gameres"), false); let (b, l) = m.paths.unwrap(); std::fs::write(v.join("nase.lua"), &l).unwrap(); std::fs::write(v.join("nase.bin"), &b).unwrap(); std::fs::write(v.join("nase-t.lua"), m.subs.as_ref().unwrap()).unwrap();
        let skip = |d: Vec<u8>| { let i = d.iter().position(|c| *c == b'\n').unwrap(); d[i..].to_vec() }; let r = |n: &str| std::fs::read(v.join(n)).unwrap();
        assert!(b == r("coop_cesty.bin")); assert!(skip(l) == skip(r("coop_cile.lua"))); assert!(skip(m.subs.unwrap()) == skip(r("coop_titulky.lua"))); assert!(m.lamps.unwrap() == r("coop_lampy.bin"));
    }
}
