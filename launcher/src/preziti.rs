//! Mapa pro rezim Preziti: nova napln nad puvodni geometrii generatorovny, vyrobena z vlastnich souboru hrace (nic z hry se nerozesila).
use anyhow::Result;
use std::path::Path;

/// Co z mapy zustane; spousteci, nepratele, veci a pasti jdou pryc, protoze o ty se stara coop_preziti.lua.
const KEEP: &[&str] = &["LightStatic", "object_flare", "SoundSource", "occlusion_area", "AreaHide", "RigidBody", "Barrier", "WorldProps", "Door", "door", "Effect", "Ladder"];
/// Dvere a prekazky uvnitr areny: kdyby zustaly, nepratele by se k hracum nedostali.
const DROP: &[&str] = &["DOOR_folding", "DOOR_Tualet", "DOOR_big", "DOOR_Metro_01", "DOOR_Metor01b_01", "DOOR_Metor01b_02", "DOOR_Metor01b_03", "DOOR_Metor01b_04", "DOOR_Metor01b_05", "DOOR_Metor01b_06",
    "TV_BARRIER", "PFX_electro", "PFX_hit_electro", "BARRIER_electro", "Border_02"];

fn blocks(t: &str) -> Vec<&str> {
    let (mut out, mut i) = (vec![], 0);
    while let Some(a) = t[i..].find("  entities[\"") { let a = i + a; let Some(b) = t[a..].find("\n  };\n") else { break }; i = a + b + 6; out.push(&t[a..i]); }
    out
}
fn field<'a>(b: &'a str, k: &str) -> Option<&'a str> { let k = format!("\n    {k} = \""); let a = b.find(&k)? + k.len(); Some(&b[a..a + b[a..].find('"')?]) }
fn build(map: &str) -> Result<String> {
    let mut out = String::new();
    for b in blocks(map) { let (c, n) = (field(b, "classname").unwrap_or(""), field(b, "name").unwrap_or("")); if KEEP.contains(&c) && !DROP.iter().any(|d| n.starts_with(d)) { out.push_str(b); } }
if out.is_empty() { anyhow::bail!("gen_room_part_01") }
    Ok(out)
}
/// Texty map jsou v cp1251; kazdy bajt = jeden znak, takze se nic neztrati.
pub fn make(maps: &Path) -> Result<Vec<u8>> {
    let f = crate::ruce::from_pak(&maps.join("map04.pak"), &["gen_room_part_01.ds2edf".into()])?;
    let t: Vec<String> = f.iter().map(|d| d.iter().map(|b| *b as char).collect::<String>().replace("\r\n", "\n")).collect();
    Ok(build(&t[0])?.replace('\n', "\r\n").chars().map(|c| c as u8).collect())
}
#[cfg(test)]
mod tests {
    /// INSTINCT_MAPY = slozka gameres/maps hry, INSTINCT_ARENA = mapa vyrobena prototypem tst/gen_preziti.py
    #[test] fn stejna_jako_prototyp() {
        let (Some(m), Some(a)) = (std::env::var_os("INSTINCT_MAPY"), std::env::var_os("INSTINCT_ARENA")) else { return };
        assert!(super::make(m.as_ref()).unwrap() == std::fs::read(a).unwrap());
    }
}
