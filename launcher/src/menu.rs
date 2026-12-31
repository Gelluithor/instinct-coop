//! Zaostrene menu: podklad (mapa, potrhana okna, zrnite pruhy) se zvetsi a doostri z textury ve hre hrace, navrch jde nase kresba (src/genmenu.py).
use anyhow::{bail, Context, Result};
use std::{io::Read, path::Path};

/// Nahodna cisla; vzdy stejna, aby menu vyslo pokazde stejne.
struct Rng(u64);
impl Rng {
    fn f(&mut self) -> f32 { self.0 = self.0.wrapping_add(0x9e3779b97f4a7c15); let mut z = self.0; z = (z ^ (z >> 30)).wrapping_mul(0xbf58476d1ce4e5b9); z = (z ^ (z >> 27)).wrapping_mul(0x94d049bb133111eb); ((z ^ (z >> 31)) >> 40) as f32 / (1u32 << 24) as f32 }
    fn n(&mut self) -> f32 { (-2. * (1. - self.f()).ln()).sqrt() * (std::f32::consts::TAU * self.f()).cos() }
}
#[derive(Clone)]
struct Im { w: usize, h: usize, d: Vec<f32> }
impl Im {
    fn new(w: usize, h: usize, v: f32) -> Im { Im { w, h, d: vec![v; w * h] } }
    fn by(w: usize, h: usize, mut f: impl FnMut(usize, usize) -> f32) -> Im { let mut d = Vec::with_capacity(w * h); for y in 0..h { for x in 0..w { d.push(f(x, y)) } } Im { w, h, d } }
    fn at(&self, x: usize, y: usize) -> f32 { self.d[y * self.w + x] }
    fn cut(&self, x: usize, y: usize, w: usize, h: usize) -> Im { Im::by(w, h, |i, j| self.at(x + i, y + j)) }
    fn map(mut self, f: impl Fn(f32) -> f32) -> Im { for v in &mut self.d { *v = f(*v) } self }
    fn zip(&self, o: &Im, f: impl Fn(f32, f32) -> f32) -> Im { Im { w: self.w, h: self.h, d: self.d.iter().zip(&o.d).map(|(a, b)| f(*a, *b)).collect() } }
    fn turn(&self) -> Im { let mut d = Vec::with_capacity(self.d.len()); for x in 0..self.w { for y in 0..self.h { d.push(self.at(x, y)) } } Im { w: self.h, h: self.w, d } }
    /// Kazdy radek pres seznam vah: cil = soucet vah od zacatku.
    fn rows(&self, k: &[(usize, Vec<f32>)]) -> Im { let mut d = Vec::with_capacity(k.len() * self.h); for r in self.d.chunks(self.w) { for (a, w) in k { d.push(w.iter().zip(&r[*a..]).map(|(w, v)| w * v).sum()) } } Im { w: k.len(), h: self.h, d } }
    fn resize(&self, w: usize, h: usize, cubic: bool) -> Im { self.rows(&scale(self.w, w, cubic)).turn().rows(&scale(self.h, h, cubic)).turn() }
    fn blur(&self, s: f32) -> Im {
        let r = (s * 3.).ceil() as i64; let g: Vec<f32> = (-r..=r).map(|i| (-0.5 * (i as f32 / s).powi(2)).exp()).collect();
        let k = |n: usize| -> Vec<(usize, Vec<f32>)> { (0..n as i64).map(|c| edge(c - r, &g, n)).collect() }; self.rows(&k(self.w)).turn().rows(&k(self.h)).turn()
    }
    fn box_blur(&self, s: usize) -> Im {
        let one = |m: &Im| { let mut o = Im::new(m.w, m.h, 0.); let k = 1. / (2 * s + 1) as f64; for (r, q) in m.d.chunks(m.w).zip(o.d.chunks_mut(m.w)) { let g = |i: i64| r[i.clamp(0, m.w as i64 - 1) as usize] as f64; let mut a: f64 = (-(s as i64)..=s as i64).map(g).sum(); for i in 0..m.w { q[i] = (a * k) as f32; a += g(i as i64 + s as i64 + 1) - g(i as i64 - s as i64); } } o };
        one(&one(self).turn()).turn()
    }
    /// Nejvetsi (nejmensi) hodnota v okoli 7x7.
    fn far(&self, big: bool) -> Im { Im::by(self.w, self.h, |x, y| { let mut v = self.at(x, y); for j in y.saturating_sub(3)..(y + 4).min(self.h) { for i in x.saturating_sub(3)..(x + 4).min(self.w) { v = if big { v.max(self.at(i, j)) } else { v.min(self.at(i, j)) } } } v }) }
}
/// Vahy od pozice `a` (i mimo obraz: okraj se opakuje), soucet 1.
fn edge(a: i64, g: &[f32], n: usize) -> (usize, Vec<f32>) {
    let l = a.clamp(0, n as i64 - 1); let h = (a + g.len() as i64 - 1).clamp(0, n as i64 - 1); let mut w = vec![0.; (h - l + 1) as usize];
    for (i, v) in g.iter().enumerate() { w[((a + i as i64).clamp(l, h) - l) as usize] += v; } let s: f32 = w.iter().sum(); for v in &mut w { *v /= s } (l as usize, w)
}
/// Zvetseni: Lanczos 3 na obrazy, bikubicke na sum.
fn scale(from: usize, to: usize, cubic: bool) -> Vec<(usize, Vec<f32>)> {
    let k = from as f32 / to as f32; let r = if cubic { 2. } else { 3. };
    let f = |x: f32| -> f32 { let x = x.abs(); if x >= r { 0. } else if cubic { if x < 1. { (1.5 * x - 2.5) * x * x + 1. } else { ((-0.5 * x + 2.5) * x - 4.) * x + 2. } } else if x < 1e-5 { 1. } else { let p = x * std::f32::consts::PI; 3. * p.sin() * (p / 3.).sin() / (p * p) } };
    (0..to).map(|i| { let c = (i as f32 + 0.5) * k; let a = ((c - r).ceil().max(0.)) as usize; let b = ((c + r).floor() as usize).min(from); let mut w: Vec<f32> = (a..b).map(|j| f(j as f32 + 0.5 - c)).collect(); let s: f32 = w.iter().sum(); for v in &mut w { *v /= s } (a, w) }).collect()
}
/// Vrstveny sum 0..1, `m` = nejvetsi zrno v bodech.
fn noise(r: &mut Rng, h: usize, w: usize, mut m: f32, oct: usize) -> Im {
    let mut s = Im::new(w, h, 0.); let (mut t, mut a) = (0., 1.);
    for _ in 0..oct {
        if m < 1. { break } let g = Im::by((w as f32 / m) as usize + 3, (h as f32 / m) as usize + 3, |_, _| r.f());
        let b = g.resize((g.w as f32 * m) as usize, (g.h as f32 * m) as usize, true); for y in 0..h { for x in 0..w { s.d[y * w + x] += a * b.at(x, y); } } t += a; a *= 0.6; m /= 2.6;
    }
    s.map(|v| v / t)
}
type Rgba = [Im; 4];
struct Menu { src: Rgba, out: Rgba, r: Rng }
impl Menu {
    fn put(&mut self, p: &Rgba, x: usize, y: usize) { for (o, p) in self.out.iter_mut().zip(p) { for j in 0..p.h.min(2048 - 2 * y) { for i in 0..p.w.min(2048 - 2 * x) { o.d[(2 * y + j) * 2048 + 2 * x + i] = p.at(i, j); } } } }
    fn map(&mut self) {
        let s = |i: usize| self.src[i].cut(0, 0, 292, 700); let (a, b, c) = (s(0), s(1), s(2)); let mut g = Im::by(292, 700, |x, y| (a.at(x, y) + b.at(x, y) + c.at(x, y)) / 3.);
        // stare popisky se zaceli cistym reliefem
        let bl = g.blur(2.); let zr = Im::by(88, 60, |x, y| g.at(112 + x, 228 + y) - bl.at(112 + x, 228 + y)); let tile = |x: usize, y: usize| { let (x, y) = (x % 176, y % 120); zr.at(if x < 88 { x } else { 175 - x }, if y < 60 { y } else { 119 - y }) };
        for (x, y, w, h) in [(30, 104, 232, 14), (84, 120, 42, 13), (40, 140, 80, 11), (232, 126, 36, 11), (18, 158, 42, 12), (93, 168, 58, 14), (120, 181, 42, 11), (14, 185, 38, 11), (63, 184, 54, 12), (80, 195, 50, 12), (190, 166, 43, 12), (150, 213, 46, 14), (77, 232, 28, 12), (57, 253, 60, 13), (208, 262, 48, 16), (230, 284, 43, 13), (204, 308, 54, 13), (14, 297, 176, 16)] {
            let c = g.cut(x - 4, y - 4, w + 8, h + 8); let k = c.far(true).far(false).blur(3.); let m = Im::by(w + 8, h + 8, |i, j| (i >= 3 && j >= 3 && i < w + 5 && j < h + 5) as u8 as f32).blur(1.5);
            for j in 0..h + 8 { for i in 0..w + 8 { let v = &mut g.d[(y - 4 + j) * 292 + x - 4 + i]; let q = m.at(i, j); *v = *v * (1. - q) + (k.at(i, j) - 0.02 + tile(x + i, y + j)) * q; } }
        }
        // misto pro nove logo
        let mean = |x: usize, y: usize| (y..y + 4).map(|j| g.at(28 + x, j)).sum::<f32>() / 4.; let v = Im::by(244, 70, |x, y| { let u = mean(x, 36); u + y as f32 / 69. * (mean(x, 113) - u) }).blur(3.);
        let m = Im::by(244, 70, |x, y| (x >= 4 && y >= 4 && x < 240 && y < 66) as u8 as f32).blur(2.);
        for y in 0..70 { for x in 0..244 { let o = &mut g.d[(42 + y) * 292 + 28 + x]; let q = m.at(x, y); *o = *o * (1. - q) + (v.at(x, y) + tile(x, y) * 0.5) * q; } }
        let g = g.resize(584, 1400, false); let (a, b) = (g.blur(1.4), g.blur(5.)); let g = Im::by(584, 1400, |x, y| { let v = g.at(x, y); v + 1.5 * (v - a.at(x, y)) + 0.7 * (v - b.at(x, y)) });
        let mask = g.blur(6.).map(|v| (v / 0.2).clamp(0., 1.)); let (n1, n2) = (noise(&mut self.r, 1400, 584, 2.2, 1), noise(&mut self.r, 1400, 584, 150., 5)); let r = &mut self.r;
        let g = Im::by(584, 1400, |x, y| g.at(x, y) * 1.12 + mask.at(x, y) * ((n1.at(x, y) - 0.5) * 0.045 + r.n() * 0.011 + (n2.at(x, y) - 0.5) * 0.075));
        // pod nastavenim a seznamy klidnejsi podklad
        let lo = g.blur(14.); let mut g = Im::by(584, 1400, |x, y| { let t = ((y as f32 - 650.) / 40.).clamp(0., 1.); let (v, l) = (g.at(x, y), lo.at(x, y)); v * (1. - t) + (l + (v - l) * 0.72) * 0.8 * t });
        for _ in 0..46 { // skrabance
            let (x, y, l, a, c) = (20. + r.f() * 540., 10. + r.f() * 1370., 15. + r.f() * 155., 1.5 + r.n() * 0.35, (20. + r.f() * 55.) / 255. * 0.16);
            let n = l as usize; for i in 0..n { let (px, py) = (x + i as f32 * a.cos(), y + i as f32 * a.sin()); if px >= 0. && py >= 0. && px < 584. && py < 1400. { let o = py as usize * 584 + px as usize; g.d[o] += mask.d[o] * c; } }
        }
        let g = g.map(|v| v.clamp(0., 1.)); let e = g.clone().map(|v| v * 0.985); self.put(&[e.clone(), g, e, Im::new(584, 1400, 1.)], 0, 0);
    }
    /// Okno s puvodnim potrhanym okrajem: `grain` zrno, `fill` tmava vypln uvnitr.
    fn window(&mut self, x: usize, y: usize, w: usize, h: usize, grain: f32, fill: f32, sharp: f32, light: f32) {
        let al = self.src[3].cut(x, y, w, h); let mut p: Vec<Im> = (0..4).map(|i| { let c = self.src[i].cut(x, y, w, h); let c = if i < 3 { c.zip(&al, |a, b| a * b) } else { c }; let c = c.resize(2 * w, 2 * h, false).map(|v| v.clamp(0., 1.)); c.zip(&c.blur(1.6), |a, b| (a + sharp * (a - b)).clamp(0., 1.)) }).collect();
        let n = noise(&mut self.r, 2 * h, 2 * w, 3., 2); let r = &mut self.r; let z: Vec<f32> = n.d.iter().map(|n| 1. + grain * (r.n() * 0.6 + (n - 0.5) * 2.)).collect();
        for c in &mut p { for (v, z) in c.d.iter_mut().zip(&z) { *v = (*v * z).clamp(0., 1.); } }
        for i in 0..4 * w * h {
            let mut a = p[3].d[i]; let (px, py) = (i % (2 * w), i / (2 * w)); let m = if px >= 18 && py >= 18 && px < 2 * w - 18 && py < 2 * h - 18 { fill * (1. - a) } else { 0. };
            let mut c = [0, 1, 2].map(|k| p[k].d[i].min(a) * light + m * 0.055); a += m; let q = if a > 0. { ((a - 0.5) * 1.5 + 0.5).clamp(0., 1.) / a.max(1e-4) } else { 0. };
            for k in 0..3 { c[k] *= q; p[k].d[i] = c[k]; } p[3].d[i] = a * q;
        }
        let p: Rgba = p.try_into().ok().unwrap(); self.put(&p, x, y);
    }
    /// Zrnity pruh pod vybranou polozkou.
    fn strip(&mut self, w: usize, h: usize, force: f32, x: usize, y: usize) {
        let (n, m, k) = (noise(&mut self.r, 2 * h, 2 * w, 2.4, 2), noise(&mut self.r, 2 * h, 2 * w, 70., 4), noise(&mut self.r, 2 * h, 2 * w, 14., 3));
        let k = Im::by(2 * w, 2 * h, |x, y| ((x.min(2 * w - 1 - x) as f32 / 16.).min(y.min(2 * h - 1 - y) as f32 / 5.) + (k.at(x, y) - 0.5) * 1.6).clamp(0., 1.));
        let v = Im::by(2 * w, 2 * h, |x, y| (k.at(x, y) * force * (0.17 + 0.2 * (m.at(x, y) - 0.35) + 0.36 * (n.at(x, y) - 0.5).clamp(0., 1.))).clamp(0., 1.));
        let al = Im::by(2 * w, 2 * h, |x, y| (v.at(x, y) + (k.at(x, y) * 0.2 * (1. - n.at(x, y))).clamp(0., 1.)).clamp(0., 1.)); let e = v.clone().map(|v| v * 0.93);
        self.put(&[e.clone(), e, v.map(|v| v * 0.9), al], x, y);
    }
}
fn tga(d: &[u8]) -> Result<Rgba> {
    let n = 1024 * 1024; if d.len() < 18 + 4 * n || d[2] != 2 || d[16] != 32 || d[12..16] != [0, 4, 0, 4] { bail!("ui_01.tga") }
    let o = 18 + d[0] as usize; let d = d.get(o..o + 4 * n).context("ui_01.tga")?; Ok([2, 1, 0, 3].map(|c| Im::by(1024, 1024, |x, y| d[4 * ((1023 - y) * 1024 + x) + c] as f32 / 255.)))
}
/// Menu 2048x2048 (RGBA) z puvodni textury (TGA) a nasi vrstvy.
fn paint(orig: &[u8], layer: &[u8]) -> Result<Vec<u8>> {
    let n = 2048 * 2048; if layer.len() != 4 * n { bail!("layer") }
    let mut m = Menu { src: tga(orig)?, out: [0; 4].map(|_| Im::new(2048, 2048, 0.)), r: Rng(7) };
    m.map(); m.window(296, 513, 262, 230, 0.1, 0.45, 1., 1.); m.window(842, 588, 182, 154, 0.1, 0., -0.55, 0.72); m.window(837, 753, 184, 270, 0.1, 0.86, 1., 1.); m.window(84, 852, 164, 140, 0.08, 0., 1., 1.);
    m.strip(285, 55, 0.55, 17, 750); m.strip(234, 28, 0.8, 19, 820); m.strip(45, 26, 0.55, 20, 876);
    for (h, z) in [((559, 57), (559, 762)), ((559, 144), (559, 806)), ((559, 232), (559, 850)), ((559, 320), (559, 894)), ((559, 586), (287, 850)), ((559, 498), (287, 806)), ((559, 674), (287, 894)), ((559, 408), (559, 938))] { m.strip(262, 40, 1., h.0 + 4, h.1 + 2); m.strip(262, 40, 0.5, z.0 + 4, z.1 + 2); }
    for (x, y) in [(896, 0), (896, 64), (896, 128), (896, 192), (896, 256), (896, 320), (896, 384), (896, 448), (896, 512), (361, 411), (296, 954), (426, 954)] { // tlacitka
        let (a, b) = (noise(&mut m.r, 104, 240, 40., 5), noise(&mut m.r, 104, 240, 2.4, 1)); let v = a.zip(&b, |a, b| a * 0.1 + (b - 0.5) * 0.1 + 0.07); m.put(&[v.clone(), v.clone(), v, Im::new(240, 104, 0.93)], x + 4, y + 6);
    }
    let mut p = m.out; for i in 0..n { let l = |c: usize| layer[c * n + i] as f32 / 255.; let k = 1. - l(3); for c in 0..4 { p[c].d[i] = (p[c].d[i] * k + l(c)).clamp(0., 1.); } }
    // barva pod pruhledne misto, aby okraje pri zmenseni netmavly
    let mut col = [p[0].clone(), p[1].clone(), p[2].clone()]; let mut w = p[3].clone();
    for s in [2, 8, 32] { let b = [0, 1, 2, 3].map(|c| p[c].box_blur(s)); for i in 0..n { if w.d[i] < 1. / 512. { for c in 0..3 { col[c].d[i] = b[c].d[i]; } w.d[i] = b[3].d[i]; } } }
    let mut o = Vec::with_capacity(4 * n); for i in 0..n { for c in &col { o.push(((c.d[i] / w.d[i].max(1e-6)).clamp(0., 1.) * 255. + 0.5) as u8); } o.push((p[3].d[i] * 255. + 0.5) as u8); } Ok(o)
}
/// Jeden ctverec 4x4 do DXT5: konce barev podle hlavni osy, pak jedno zpresneni nejmensimi ctverci.
fn block(p: &[[u8; 4]; 16], o: &mut Vec<u8>) {
    let (lo, hi) = p.iter().fold((255, 0), |a, c| (a.0.min(c[3]), a.1.max(c[3]))); o.extend([hi, lo]); let mut bits = 0u64;
    if hi > lo { for (i, c) in p.iter().enumerate() { let t = ((hi - c[3]) as u32 * 14 + (hi - lo) as u32) / (2 * (hi - lo) as u32); let k = match t { 0 => 0, 7 => 1, t => t as u64 + 1 }; bits |= k << (3 * i); } } o.extend(&bits.to_le_bytes()[..6]);
    let w: Vec<f32> = p.iter().map(|c| if c[3] == 0 { 0.02 } else { 1. }).collect(); let sw: f32 = w.iter().sum(); let f = |i: usize, k: usize| p[i][k] as f32;
    let m = [0, 1, 2].map(|k| (0..16).map(|i| w[i] * f(i, k)).sum::<f32>() / sw); let mut cov = [[0f32; 3]; 3]; for i in 0..16 { for a in 0..3 { for b in 0..3 { cov[a][b] += w[i] * (f(i, a) - m[a]) * (f(i, b) - m[b]); } } }
    let mut v = [1f32, 1., 1.]; for _ in 0..6 { let n = [0, 1, 2].map(|a| (0..3).map(|b| cov[a][b] * v[b]).sum::<f32>()); let l = n.iter().fold(0f32, |a, b| a.max(b.abs())); if l < 1e-6 { break } v = n.map(|x| x / l); }
    let l = v.iter().map(|x| x * x).sum::<f32>().sqrt().max(1e-6); let v = v.map(|x| x / l); let t: Vec<f32> = (0..16).map(|i| (0..3).map(|k| (f(i, k) - m[k]) * v[k]).sum()).collect(); let (a, b) = t.iter().fold((0f32, 0f32), |q, t| (q.0.min(*t), q.1.max(*t)));
    let pack = |c: [f32; 3]| -> u16 { let q = |v: f32, n: f32| (v.clamp(0., 255.) / 255. * n + 0.5) as u16; q(c[0], 31.) << 11 | q(c[1], 63.) << 5 | q(c[2], 31.) }; let open = |c: u16| [(c >> 11) as f32 * 255. / 31., (c >> 5 & 63) as f32 * 255. / 63., (c & 31) as f32 * 255. / 31.];
    let fit = |c0: u16, c1: u16| -> (f32, [usize; 16]) { let (a, b) = (open(c0), open(c1)); let pal = [0f32, 1., 1. / 3., 2. / 3.].map(|t| [0, 1, 2].map(|k| a[k] + (b[k] - a[k]) * t)); let mut s = 0.; let mut ix = [0; 16]; for i in 0..16 { let mut m = f32::MAX; for (j, c) in pal.iter().enumerate() { let d = (0..3).map(|k| (c[k] - f(i, k)).powi(2)).sum::<f32>(); if d < m { m = d; ix[i] = j; } } s += m * w[i]; } (s, ix) };
    let mut c = (pack([0, 1, 2].map(|k| m[k] + v[k] * b)), pack([0, 1, 2].map(|k| m[k] + v[k] * a))); let mut best = fit(c.0, c.1);
    { let (mut aa, mut ab, mut bb) = (0f32, 0f32, 0f32); let (mut x, mut y) = ([0f32; 3], [0f32; 3]); for i in 0..16 { let q = [0., 1., 1. / 3., 2. / 3.][best.1[i]]; let r = 1. - q; aa += w[i] * r * r; ab += w[i] * r * q; bb += w[i] * q * q; for k in 0..3 { x[k] += w[i] * r * f(i, k); y[k] += w[i] * q * f(i, k); } }
      let d = aa * bb - ab * ab; if d.abs() > 1e-4 { let n = (pack([0, 1, 2].map(|k| (x[k] * bb - y[k] * ab) / d)), pack([0, 1, 2].map(|k| (y[k] * aa - x[k] * ab) / d))); let q = fit(n.0, n.1); if q.0 < best.0 { best = q; c = n; } } }
    let mut ix = best.1; if c.0 < c.1 { c = (c.1, c.0); for i in &mut ix { *i = [1, 0, 3, 2][*i]; } } else if c.0 == c.1 { ix = [0; 16]; }
    o.extend(c.0.to_le_bytes()); o.extend(c.1.to_le_bytes()); o.extend(ix.iter().enumerate().fold(0u32, |a, (i, v)| a | (*v as u32) << (2 * i)).to_le_bytes());
}
pub fn dds(mut p: Vec<u8>, mut s: usize) -> Vec<u8> {
    let levels = s.ilog2() + 1; let mut o = b"DDS ".to_vec(); let mut h = [0u32; 31]; h[0] = 124; h[1] = 0xa1007; h[2] = s as u32; h[3] = s as u32; h[4] = (s * s) as u32; h[6] = levels; h[18] = 32; h[19] = 4; h[20] = u32::from_le_bytes(*b"DXT5"); h[26] = 0x401008; for v in h { o.extend(v.to_le_bytes()); }
    loop {
        let rows: Vec<usize> = (0..s.div_ceil(4)).collect(); let n = std::thread::available_parallelism().map_or(1, |n| n.get()).clamp(1, 4); let (p2, s2) = (&p, s);
        let part = std::thread::scope(|t| rows.chunks(rows.len().div_ceil(n)).map(|r| t.spawn(move || { let mut o = vec![]; for y in r { for x in 0..s2.div_ceil(4) { let mut b = [[0; 4]; 16]; for (i, c) in b.iter_mut().enumerate() { let (a, d) = ((4 * x + i % 4).min(s2 - 1), (4 * y + i / 4).min(s2 - 1)); let q = 4 * (d * s2 + a); c.copy_from_slice(&p2[q..q + 4]); } block(&b, &mut o); } } o })).collect::<Vec<_>>().into_iter().flat_map(|h| h.join().unwrap()).collect::<Vec<u8>>());
        o.extend(part); if s == 1 { return o }
        let h = s / 2; let mut q = Vec::with_capacity(4 * h * h); for y in 0..h { for x in 0..h { for c in 0..4 { let g = |a: usize, b: usize| p[4 * ((2 * y + b) * s + 2 * x + a) + c] as u32; q.push(((g(0, 0) + g(1, 0) + g(0, 1) + g(1, 1) + 2) / 4) as u8); } } } p = q; s = h;
    }
}
/// Hotova textura ui_01.dds z baliku textur hry.
pub fn make(pak: &Path, lang: u8) -> Result<Vec<u8>> { let t = crate::ruce::from_pak(pak, &["ui_01.tga".into()])?; Ok(dds(paint(&t[0], &layer(lang)?)?, 2048)) }
fn layer(lang: u8) -> Result<Vec<u8>> {
    let mut l = vec![]; flate2::read::GzDecoder::new(match lang { 0 => &include_bytes!("../assets/menu_vrstva_en.bin.gz")[..], 1 => &include_bytes!("../assets/menu_vrstva.bin.gz")[..], _ => &include_bytes!("../assets/menu_vrstva_ja.bin.gz")[..] }).read_to_end(&mut l)?;
    for c in l.chunks_mut(2048 * 2048) { for i in 2048..c.len() { c[i] = c[i].wrapping_add(c[i - 2048]); } } Ok(l)
}
#[cfg(test)]
mod tests {
    /// INSTINCT_DIR = hra, INSTINCT_VZOR = slozka, kam se ulozi vysledek k prohlednuti
    #[test] fn menu() {
        let (Some(g), Some(v)) = (std::env::var_os("INSTINCT_DIR"), std::env::var_os("INSTINCT_VZOR")) else { return };
        let t = std::time::Instant::now(); let d = super::make(&std::path::Path::new(&g).join("gameres/localization/textures/loc_textures.pak"), 1).unwrap(); println!("menu {:?}", t.elapsed()); assert_eq!(d.len(), 5592560); std::fs::write(std::path::Path::new(&v).join("ui_01.dds"), d).unwrap();
    }
}
