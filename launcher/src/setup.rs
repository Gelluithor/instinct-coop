//! Priprava hry: samostatna kopie vedle originalu (original se nemeni), mod, videa a systemove soucasti.
use crate::{data, expect::EXPECT, lang::{self, cs, ja, tr, T}, shared::Shared};
use anyhow::{anyhow, bail, Context, Result};
use sha2::{Digest, Sha256};
use std::{fs, io::Read, path::{Path, PathBuf}, process::{Child, Command, Stdio}};

const OGG: &[u8] = include_bytes!("../assets/ogg.dll");
/// Upravene skripty hry a nase zaplaty. Na jeden skript jich muze byt vic, pouzije se ta, ktera sedi na verzi v hracove kopii.
const PATCHES: &[(&str, &[&[u8]])] = &[
    ("prototypes/actors/actor_player.lua", &[include_bytes!("../assets/zaplaty/actor_player.txt")]),
    ("prototypes/weapons/weapon_basic.lua", &[include_bytes!("../assets/zaplaty/weapon_basic.txt")]),
    ("prototypes/coroutines/coroutines_common.lua", &[include_bytes!("../assets/zaplaty/coroutines_common.txt")]),
    ("prototypes/coroutines/coroutines_prototypes.lua", &[include_bytes!("../assets/zaplaty/coroutines_prototypes.txt"), include_bytes!("../assets/zaplaty/coroutines_prototypes_pak.txt")]),
];
const LUA: &[(&str, &[u8])] = &[
    ("scripts_for_concrete_game", include_bytes!("../../src/lua/instinct/scripts_for_concrete_game.lua")),
    ("coop_mody", include_bytes!("../../src/lua/instinct/coop_mody.lua")),
    ("coop_dodelana", include_bytes!("../../src/lua/instinct/coop_dodelana.lua")),
    ("coop_tym", include_bytes!("../../src/lua/instinct/coop_tym.lua")),
    ("coop_akce", include_bytes!("../../src/lua/instinct/coop_akce.lua")),
    ("coop_preziti", include_bytes!("../../src/lua/instinct/coop_preziti.lua")),
    ("coop_pohodli", include_bytes!("../../src/lua/instinct/coop_pohodli.lua")),
];
/// Zmenit, kdyz se zmeni zpusob vyroby dat ze souboru hry (data.rs, menu.rs).
const MADE: &str = "2";
/// Zaostrene menu a pismo; jen kdyz ma hra cesky obrazek menu, protoze texty tlacitek jsou soucasti obrazku.
const MENU_CZ: &str = "94c5e5741c982960aa6ce7b12e78ff77f1c28a6a5328873977b1c0b943268faa";
const MENU_EN: &str = "51e41780121f34e42399428fd585ba20b73fc1b4721fa3a9eea4915a0e6e6822";
const MENU_TEX: &str = "ui/ui_01.dds";
const FONTS: &[(&str, &[u8])] = &[
    ("font/pmuzok.dds", include_bytes!("../assets/pmuzok.dds.gz")), ("font/arial.dds", include_bytes!("../assets/pmuzok.dds.gz")), ("font/pmuzok_big.dds", include_bytes!("../assets/pmuzok_big.dds.gz")),
    ("font/pMuzok.size", include_bytes!("../assets/pmuzok.size")), ("font/Arial.size", include_bytes!("../assets/pmuzok.size")), ("font/pMuzok_big.size", include_bytes!("../assets/pmuzok_big.size")),
];
/// Volitelne mody: klic v coop.cfg, nazev, vysvetleni. Prvni si voli kazdy sam, o ostatnich rozhoduje hostitel.
pub const MODS: &[(&str, T, T)] = &[
    ("jmenovky", ("Names above players", "Jména nad hráči", "プレイヤー名の表示"), ("Affects only you.", "Platí jen u tebe.", "自分だけに適用。")),
    ("obraz", ("Better graphics", "Hezčí obraz", "グラフィック強化"), ("Soft shadows, light shafts, reflections, nicer smoke and fire, colours. Affects only you, F11 toggles it in the game.", "Měkké stíny, paprsky lamp, odlesky, hezčí kouř a oheň, barvy. Platí jen u tebe, F11 ve hře přepíná.", "柔らかい影、光の筋、反射、煙と炎、色調。自分だけに適用。ゲーム中はF11で切り替え。")),
    ("hud", ("Modern HUD", "Moderní HUD", "モダンなHUD"), ("Small indicators in the corners and a sharper menu. Affects only you.", "Malé ukazatele v rozích a zaostřené menu. Platí jen u tebe.", "画面隅の小さな表示と鮮明なメニュー。自分だけに適用。")),
    ("strelba", ("Better gunplay", "Lepší střelba", "射撃の改良"), ("Smooth recoil, weapons with weight, a hit marker.", "Plynulý zpětný ráz, zbraň s váhou, značka zásahu.", "滑らかな反動、武器の重み、ヒットマーカー。")),
    ("zpomal", ("Slow motion", "Zpomalení času", "スローモーション"), ("Slows the whole world down for everyone. The energy is shared and recharges.", "Zpomalí celý svět, všem najednou. Energie je společná a dobíjí se.", "全員の時間が遅くなります。エネルギーは共有で、自然に回復します。")),
    ("skok", ("Dive", "Skok stranou", "飛び込み"), ("Launches you the way you are moving and slows time down. You can shoot in the air.", "Odrazí tě ve směru chůze a zpomalí čas, ve vzduchu se dá střílet.", "移動方向へ跳び、時間が遅くなります。空中でも撃てます。")),
    ("sprint", ("Sprint", "Sprint", "ダッシュ"), ("Hold the key while running forward. Double tap = tactical sprint with the weapon raised.", "Drž klávesu při běhu dopředu. Dvakrát rychle = taktický sprint se zvednutou zbraní.", "前進中にキーを長押し。素早く2回押すと武器を上げて全力疾走。")),
    ("skluz", ("Slide", "Skluz", "スライディング"), ("Press crouch (C) while running.", "Při běhu zmáčkni dřep (C).", "ダッシュ中にしゃがみ（C）を押す。")),
    ("dual", ("Dual wield", "Dvě zbraně", "二丁持ち"), ("Takes another weapon you own into the left hand (pistol, HK, AK-47, M4). The right mouse button fires it.", "Vezme do levé ruky další zbraň, kterou máš (pistole, HK, AK-47, M4), pravé tlačítko z ní střílí.", "持っている別の武器を左手に構えます（ピストル、HK、AK-47、M4）。右クリックで発射。")),
    ("uder", ("Quick melee", "Rychlý úder", "素早い打撃"), ("Hits with the weapon, even while reloading. It stops the enemy for a moment.", "Udeří pažbou, i při přebíjení. Nepřítele to zarazí.", "武器で殴ります。リロード中も可能。敵が一瞬ひるみます。")),
    ("vyklon", ("Leaning", "Vyklánění", "リーン"), ("Look around a corner without stepping out.", "Vykoukneš zpoza rohu, aniž bys z něj vyšel.", "体を出さずに角の先をのぞきます。")),
    ("znacky", ("Pings", "Značky pro kamaráda", "マーカー"), ("Shows everyone the place, enemy or item you are aiming at.", "Ukáže všem místo, nepřítele nebo věc, na kterou míříš.", "狙っている場所、敵、アイテムを全員に知らせます。")),
    ("zasahy", ("Better impacts", "Lepší zásahy", "着弾の強化"), ("Sparks and debris from walls, stronger enemy reactions and a short slowdown after the last one.", "Jiskry a úlomky ze zdí, silnější reakce nepřátel a krátké zpomalení po posledním z nich.", "壁の火花と破片、敵の大きな反応、最後の敵を倒した瞬間の短いスロー。")),
    ("statistiky", ("Statistics", "Statistiky", "統計"), ("A table while you hold the key. It also appears after every chapter.", "Tabulka při držení klávesy. Po kapitole se tabulka ukáže sama.", "キーを押している間、表を表示。各章の終わりにも表示されます。")),
    ("cesta", ("Where to go", "Kam mám jít", "道案内"), ("A key shows the way to the chapter goal, or to the switch that opens a locked door.", "Klávesa ukáže směr k cíli kapitoly, nebo ke spínači, který otevírá zamčené dveře.", "キーを押すと章の目標、または閉じたドアを開けるスイッチへの方向を表示。")),
    ("smer", ("Hit direction", "Směr zásahu", "被弾方向"), ("A red arc shows where you were hit from. Affects only you.", "Červený oblouk ukáže, odkud tě někdo trefil. Platí jen u tebe.", "撃たれた方向を赤い弧で表示。自分だけに適用。")),
    ("ukladat", ("Autosave", "Automatické ukládání", "オートセーブ"), ("Saves about every 4 minutes when it is calm and keeps the last 8 positions.", "V klidu se hra uloží zhruba každé 4 minuty, drží se posledních 8 pozic.", "戦闘がないとき約4分ごとに保存し、最新の8件を残します。")),
    ("mireni", ("Aim down sights", "Míření přes mířidla", "照準器で狙う"), ("Hold the right mouse button. Pistol, HK, AK-47 and M4.", "Drž pravé tlačítko. Pistole, HK, AK-47 a M4.", "右クリックを長押し。ピストル、HK、AK-47、M4。")),
    ("ai", ("Smarter enemies", "Chytřejší nepřátelé", "賢い敵"), ("Soldiers call out your position, flank you and fall back to reload.", "Vojáci si hlásí, kde jsi, obcházejí tě a při přebíjení ustupují.", "兵士が位置を伝え合い、回り込み、リロード時に後退します。")),
    ("dodelana", ("Finished game", "Dodělaná hra", "ゲームの完成版"), ("Cut enemies, crossbow bolts, grenades, music and the final fight.", "Vystřižení nepřátelé, šípy do kuše, granáty, hudba a závěrečný souboj.", "未収録だった敵、クロスボウの矢、手榴弾、音楽、最終決戦。")),
    ("nezranit", ("No friendly fire", "Střelba kamaráda nezraní", "味方への誤射なし"), ("Turn it off if you want players to be able to hurt each other.", "Vypni, když chceš, aby se hráči mohli trefit navzájem.", "オフにするとプレイヤー同士でダメージを与えられます。")),
    ("ozivit", ("Reviving", "Zvedání kamaráda", "仲間の救助"), ("A downed player stays on the ground. Hold E to help them up. Off = they come back on their own.", "Kdo padne, zůstane na zemi. Zvedneš ho podržením E. Vypnuté = ožije hned sám.", "倒れた仲間はEの長押しで助け起こします。オフにすると自動で復活します。")),
    ("obtiznost", ("Difficulty by player count", "Obtížnost podle počtu hráčů", "人数に応じた難易度"), ("Enemies take 1.5x more with two players, 2x with three, 2.5x with four.", "Ve dvou nepřátelé vydrží 1,5x víc, ve třech 2x, ve čtyřech 2,5x.", "敵の耐久力が2人で1.5倍、3人で2倍、4人で2.5倍になります。")),
];
/// Stav modu z `mody.txt` (radky klic=0/1); co tam neni, je zapnute.
pub fn mods() -> Vec<bool> {
    let s = std::env::var("INSTINCT_MODY").ok().map(|s| s.replace(',', "\n")).or_else(|| fs::read_to_string(data_dir().join("mody.txt")).ok()).unwrap_or_default();
    MODS.iter().map(|m| !s.lines().any(|l| l.trim().split_once('=') == Some((m.0, "0")))).collect()
}
fn mods_text(on: &[bool]) -> String { MODS.iter().zip(on).map(|(m, on)| format!("{}={}\n", m.0, *on as u8)).collect() }
pub fn save_mods(on: &[bool]) { let _ = fs::create_dir_all(data_dir()); let _ = fs::write(data_dir().join("mody.txt"), mods_text(on)); }
pub fn player_name() -> String { fs::read_to_string(data_dir().join("jmeno.txt")).ok().map(|s| clean(&s)).filter(|s| !s.is_empty()).unwrap_or_else(|| tr(("Player", "Hráč", "プレイヤー")).into()) }
fn clean(s: &str) -> String { s.chars().filter(|c| !c.is_control()).take(24).collect::<String>().trim().to_string() }
/// Osobni nastaveni z `nastaveni.txt` (klic=cislo). Zorne pole je vodorovny uhel, 90 = puvodni.
#[derive(Clone, PartialEq, Debug)]
pub struct Prefs { pub fov: u32, pub aim: u32, pub raw: bool, pub subs: u32, pub level: u32, pub keys: [u8; ACTIONS.len()] }
/// Akce s klavesou: klic v nastaveni, nazev. Prvni dve si vaze sama hra, ostatni cte mod. Kod 0 = vybrat samo.
pub const ACTIONS: [(&str, T); 10] = [("k_sprint", ("Sprint", "Sprint", "ダッシュ")), ("k_dual", ("Left-hand weapon", "Zbraň do levé ruky", "左手の武器")), ("k_zpomal", ("Slow motion", "Zpomalení času", "スローモーション")), ("k_skok", ("Dive", "Skok stranou", "飛び込み")), ("k_uder", ("Quick melee", "Rychlý úder", "素早い打撃")), ("k_znacka", ("Ping", "Značka pro kamaráda", "マーカー")),
    ("k_vlevo", ("Lean left", "Vyklonit vlevo", "左へリーン")), ("k_vpravo", ("Lean right", "Vyklonit vpravo", "右へリーン")), ("k_tabulka", ("Statistics", "Statistiky", "統計")), ("k_cesta", ("Where to go", "Kam mám jít", "道案内"))];
const BOUND: [&str; 2] = ["*move_accelerate", "*move_decelerate"];
pub fn prefs() -> Prefs {
    let s = std::env::var("INSTINCT_NASTAVENI").ok().map(|s| s.replace(',', "\n")).or_else(|| fs::read_to_string(data_dir().join("nastaveni.txt")).ok()).unwrap_or_default();
    let g = |k: &str| s.lines().filter_map(|l| l.trim().split_once('=')).find(|x| x.0 == k).and_then(|x| x.1.parse::<u32>().ok());
    let wide = resolution().is_none_or(|(w, h)| w * 2 >= h * 3); // na sirokouhle obrazovce hra orezava obraz nahore a dole, 106 to vraci
    Prefs { fov: g("fov").unwrap_or(if wide { 106 } else { 90 }).clamp(90, 125), aim: g("mireni_citl").unwrap_or(100).clamp(20, 200), raw: g("mys") != Some(0), subs: g("titulky").unwrap_or(2).min(3), level: g("stupen").unwrap_or(1).clamp(1, 3),
        keys: ACTIONS.map(|a| g(a.0).and_then(|v| u8::try_from(v).ok()).filter(|v| key_name(*v).is_some()).unwrap_or(0)) }
}
fn prefs_text(p: &Prefs) -> String { format!("fov={}\nmireni_citl={}\nmys={}\ntitulky={}\nstupen={}\n", p.fov, p.aim, p.raw as u8, p.subs, p.level) }
pub fn save_prefs(p: &Prefs) {
    let k: String = ACTIONS.iter().zip(p.keys).map(|(a, k)| format!("{}={k}\n", a.0)).collect();
    let _ = fs::create_dir_all(data_dir()); let _ = fs::write(data_dir().join("nastaveni.txt"), prefs_text(p) + &k);
}
/// Nazev klavesy, jak ho zna hra v prikazu bind, a pro cloveka.
const NAMED: [(u8, &str, T); 9] = [(0x10, "SHIFT", ("Shift", "Shift", "Shift")), (0x11, "CONTROL", ("Ctrl", "Ctrl", "Ctrl")), (0x12, "ALT", ("Alt", "Alt", "Alt")), (0x20, "SPACE", ("Space", "Mezerník", "スペース")), (0x09, "TAB", ("Tab", "Tab", "Tab")), (0x14, "CAPSLOCK", ("Caps Lock", "Caps Lock", "Caps Lock")), (4, "MMIDDLE", ("Middle mouse button", "Kolečko myši (stisk)", "マウス中央ボタン")), (5, "", ("Mouse 4", "Myš 4", "マウス4")), (6, "", ("Mouse 5", "Myš 5", "マウス5"))];
pub fn key_name(v: u8) -> Option<String> {
    match v { b'0'..=b'9' | b'A'..=b'Z' => Some((v as char).to_string()), 0x70..=0x7b => Some(format!("F{}", v - 0x6f)), _ => NAMED.iter().find(|n| n.0 == v).map(|n| tr(n.2).into()) }
}
fn bind_name(v: u8) -> Option<String> { match v { b'0'..=b'9' | b'A'..=b'Z' => key_name(v), _ => NAMED.iter().find(|n| n.0 == v && v < 0x80 && v > 6).map(|n| n.1.into()) } }
/// Sprint a leva zbran se vazou primo ve hre, ta zna jen nektere klavesy.
pub fn can_bind(action: usize, v: u8) -> bool { if action < BOUND.len() { bind_name(v).is_some_and(|n| n.len() == 1 || ["SHIFT", "CONTROL", "ALT", "SPACE", "TAB"].contains(&n.as_str())) } else { key_name(v).is_some() } }
/// Radky "bind…" z nastaveni hry: (klavesa, prikaz).
fn binds(autorun: &str) -> Vec<(String, String)> {
    autorun.lines().filter_map(|l| { let w: Vec<&str> = l.split_whitespace().collect(); let i = match w.first()? { &"bind_layout+" | &"bind_layout" => 2, f if f.starts_with("bind") => 1, _ => return None }; Some((w.get(i)?.to_ascii_uppercase(), w.get(i + 1..)?.join(" "))) }).collect()
}
fn vk_of(name: &str) -> u8 {
    match name { "LSHIFT" | "RSHIFT" => 0x10, "LCONTROL" | "RCONTROL" => 0x11, "LALT" | "RALT" => 0x12, n if n.len() == 1 => n.as_bytes()[0],
        n if n.len() > 1 && n.starts_with('F') => n[1..].parse::<u8>().map_or(0, |x| if (1..=12).contains(&x) { 0x6f + x } else { 0 }), n => NAMED.iter().find(|x| !x.1.is_empty() && x.1 == n).map_or(0, |x| x.0) }
}
/// Prikaz hry, ktery uz klavesu pouziva (sprint a leva zbran jsou nase).
pub fn game_uses(autorun: &str, v: u8) -> Option<&'static str> {
    let c = binds(autorun).into_iter().find(|(k, c)| v > 1 && vk_of(k) == v && !BOUND.contains(&c.as_str()))?.1;
    Some(tr(match c.as_str() { "*move_jump" => ("jump", "skok", "ジャンプ"), "*use" => ("use", "použít", "使う"), "*reload" => ("reload", "přebít", "リロード"), "*move_down" => ("crouch", "dřep", "しゃがむ"), "*journal_toggle" => ("journal", "deník", "日誌"), "*attack1" | "*attack2" => ("fire", "střelba", "射撃"), "game_pause" => ("pause", "pauza", "ポーズ"), "app_quicksave" => ("quick save", "uložit", "クイックセーブ"), "app_quickload" => ("quick load", "nahrát", "クイックロード"),
        "*move_forward" | "*move_backward" | "*move_stepleft" | "*move_stepright" => ("walking", "chůze", "移動"), c if c.starts_with("select") => ("weapon selection", "výběr zbraně", "武器の選択"), _ => ("something in the game", "něco ve hře", "ゲーム内の別の操作") }))
}
/// Skutecne klavesy vsech akci: co si hrac nevybral, dostane prvni volnou. 1 = klavesa vlevo dole podle polohy (na ceske klavesnici Y, na anglicke Z).
pub fn keys(autorun: &str, own: &[u8; ACTIONS.len()]) -> [u8; ACTIONS.len()] {
    let mut out = *own; let b = binds(autorun);
    let mut taken: Vec<u8> = b.iter().filter(|(_, c)| !BOUND.contains(&c.as_str())).map(|(k, _)| vk_of(k)).chain(own.iter().copied()).filter(|k| *k > 1).collect();
    let wish: [&[u8]; ACTIONS.len()] = [&[0x10, 0x12], b"QX", b"\x11TGBN", b"VFGBHN", b"FGBHN", b"\x04GBHN", &[1], &[1], b"\x09LO", b"HGBNKU"];
    for i in 0..BOUND.len() { if out[i] == 0 { if let Some(k) = b.iter().find(|(_, c)| c == BOUND[i]).map(|x| vk_of(&x.0)).filter(|k| *k > 1 && !own.contains(k)) { out[i] = k; taken.push(k); } } }
    for i in 0..out.len() { if out[i] == 0 {
        if wish[i] == [1] { let z = b"YZX".iter().any(|k| taken.contains(k)); out[i] = if z { 0 } else { 1 }; continue }
        if let Some(k) = wish[i].iter().find(|k| !taken.contains(k)) { out[i] = *k; taken.push(*k); }
    } }
    out
}
/// Nastaveni klaves z co-op kopie hry, pripadne z originalu.
pub fn autorun_text() -> String {
    let Some(g) = find_game() else { return String::new() }; let f = "user_data/config_user/startup_autorun.cmd";
    fs::read(coop_dir(&g).join(f)).or_else(|_| fs::read(g.join(f))).map(|b| String::from_utf8_lossy(&b).into_owned()).unwrap_or_default()
}
/// Nastaveni pro mod ve hre.
pub fn write_cfg(dir: &Path, name: &str) -> Result<()> {
    let n = clean(name);
    let auto = fs::read(dir.join("user_data/config_user/startup_autorun.cmd")).unwrap_or_default(); let auto = String::from_utf8_lossy(&auto);
    let p = prefs(); let k = keys(&auto, &p.keys);
    let a: String = k[4..].iter().enumerate().map(|(i, k)| format!("{i}_klavesa={k}\n")).collect();
    replace(&dir.join("coop.cfg"), format!("jmeno={}\njazyk={}\n{}{}{a}zpomal_klavesa={}\nskok_klavesa={}\nsprint_klavesa={}\n", if n.is_empty() { tr(("Player", "Hráč", "プレイヤー")) } else { &n }, lang::id(), mods_text(&mods()), prefs_text(&p), k[2], k[3], k[0]).as_bytes())
}
pub const GAME_PORT: u16 = 6500;
#[cfg(windows)] const FFMPEG: (&str, &str) = ("ffmpeg-win32-x64.gz", "8883a3dffbd0a16cf4ef95206ea05283f78908dbfb118f73c83f4951dcc06d77");
#[cfg(not(windows))] const FFMPEG: (&str, &str) = ("ffmpeg-linux-x64.gz", "bfe8a8fc511530457b528c48d77b5737527b504a3797a9bc4866aeca69c2dffa");

pub fn data_dir() -> PathBuf {
    let base = if cfg!(windows) { std::env::var_os("LOCALAPPDATA").map(PathBuf::from) }
        else { std::env::var_os("XDG_DATA_HOME").map(PathBuf::from).or_else(|| std::env::var_os("HOME").map(|h| Path::new(&h).join(".local/share"))) };
    base.unwrap_or_else(std::env::temp_dir).join("instinct-coop")
}
fn cmd(p: impl AsRef<std::ffi::OsStr>) -> Command {
    #[allow(unused_mut)] let mut c = Command::new(p);
    #[cfg(windows)] { use std::os::windows::process::CommandExt; c.creation_flags(0x0800_0000); } // bez cerneho okna
    c
}
fn sha(p: &Path) -> Result<String> { Ok(Sha256::digest(fs::read(p)?).iter().map(|b| format!("{b:02x}")).collect()) }

fn steam_roots() -> Vec<PathBuf> {
    let mut v = vec![];
    #[cfg(windows)] {
        for k in ["HKCU\\Software\\Valve\\Steam", "HKLM\\SOFTWARE\\WOW6432Node\\Valve\\Steam"] { for n in ["SteamPath", "InstallPath"] {
            if let Ok(o) = cmd("reg").args(["query", k, "/v", n]).output() {
                if let Some(p) = String::from_utf8_lossy(&o.stdout).split("REG_SZ").nth(1) { v.push(PathBuf::from(p.trim())); }
            }
        } }
        v.push("C:\\Program Files (x86)\\Steam".into());
    }
    #[cfg(not(windows))] if let Some(h) = std::env::var_os("HOME") {
        for s in [".local/share/Steam", ".steam/steam", ".steam/root", ".var/app/com.valvesoftware.Steam/.local/share/Steam", "snap/steam/common/.local/share/Steam"] { v.push(Path::new(&h).join(s)); }
    }
    v.retain(|p| p.is_dir()); v
}
pub fn libraries() -> Vec<PathBuf> {
    let mut out: Vec<PathBuf> = vec![];
    for r in steam_roots() {
        let mut l = vec![r.clone()];
        if let Ok(t) = fs::read_to_string(r.join("steamapps/libraryfolders.vdf")) {
            for line in t.lines() { let q: Vec<&str> = line.split('"').collect(); if q.len() >= 5 && q[1] == "path" { l.push(PathBuf::from(q[3].replace("\\\\", "\\"))); } }
        }
        for p in l { let c = fs::canonicalize(&p).unwrap_or(p); if c.is_dir() && !out.contains(&c) { out.push(c); } }
    }
    out
}
pub fn find_game() -> Option<PathBuf> {
    if let Some(p) = std::env::var_os("INSTINCT_DIR").map(PathBuf::from).or_else(|| fs::read_to_string(data_dir().join("game.txt")).ok().map(|s| PathBuf::from(s.trim()))) {
        if p.join("instinct.exe").is_file() { return Some(p); }
    }
    libraries().into_iter().map(|l| l.join("steamapps").join("common").join("Instinct")).find(|p| p.join("instinct.exe").is_file())
}
pub fn coop_dir(game: &Path) -> PathBuf {
    std::env::var_os("INSTINCT_COOP_DIR").map(PathBuf::from).unwrap_or_else(|| game.with_file_name("Instinct Coop"))
}

/// Jen velka herni data, ktera hra pouze cte. Vse ostatni se kopiruje, aby se original nikdy nezmenil.
fn fixed_data(r: &Path) -> bool {
    r.starts_with("gameres") && !r.starts_with("gameres/rpl") && r.extension().is_some_and(|x| ["pak", "avi", "ogg", "wav", "dds", "tga"].iter().any(|e| x.eq_ignore_ascii_case(e)))
}
fn link_tree(from: &Path, to: &Path, rel: &Path, sh: &Shared) -> Result<()> {
    fs::create_dir_all(to.join(rel))?;
    for e in fs::read_dir(from.join(rel))? {
        let e = e?; let r = rel.join(e.file_name()); let t = to.join(&r);
        if e.file_type()?.is_dir() { link_tree(from, to, &r, sh)?; continue }
        if t.exists() || r == Path::new("ogg.dll") { continue }
        // tyhle soubory hra prepisuje, proto vzdy skutecna kopie; velka data jen odkaz (nezabira misto)
        if !fixed_data(&r) || fs::hard_link(e.path(), &t).is_err() { fs::copy(e.path(), &t).with_context(|| { let r = r.display(); t!("copying {r}", "kopírování {r}", "コピー中：{r}") })?; if let Ok(m) = e.metadata().and_then(|m| m.modified()) { set_time(&t, m); } }
    }
    Ok(())
}
fn set_time(p: &Path, t: std::time::SystemTime) { let _ = fs::File::options().write(true).open(p).and_then(|f| f.set_modified(t)); }
/// Kdyz je stejny shader ve vic balicich, hra vezme ten z novejsiho souboru. Opravne programs1 a programs2 proto musi byt novejsi
/// nez zakladni programs, jinak pada Laborator 1. V co-op slozce jsou to vzdy kopie, original se nezmeni.
fn shader_order(dir: &Path) {
    let p = ["programs", "programs1", "programs2"].map(|n| dir.join(format!("gameres/programs/{n}.ds2rf"))); let t: Vec<_> = p.iter().filter_map(|p| fs::metadata(p).and_then(|m| m.modified()).ok()).collect();
    if t.len() == 3 && !(t[0] < t[1] && t[1] < t[2]) { for (i, p) in p.iter().enumerate() { set_time(p, std::time::UNIX_EPOCH + std::time::Duration::from_secs(1_180_000_000 + i as u64 * 86_400)); } }
}
/// Zapise novy soubor a prejmenuje ho na misto, aby se pres pevny odkaz nezmenil original.
fn replace(p: &Path, data: &[u8]) -> Result<()> {
    if fs::read(p).map(|d| d == data).unwrap_or(false) { return Ok(()) }
    fs::create_dir_all(p.parent().unwrap())?;
    let t = p.with_extension("new"); fs::write(&t, data)?; if p.exists() { fs::remove_file(p)?; } fs::rename(&t, p)?; Ok(())
}
/// Hra smi puvodne pouzit jen 2 GB adres; s ovladacem AMD na Windows ji dojdou uz pri nacitani mise. Priznak v hlavicce povoli 4 GB.
fn four_gb(mut exe: Vec<u8>) -> Result<Vec<u8>> {
    let pe = u32::from_le_bytes(exe.get(60..64).context("bad instinct.exe")?.try_into()?) as usize;
    if exe.get(pe..pe + 4) != Some(b"PE\0\0") || exe.len() < pe + 24 { bail!("bad instinct.exe") }
    exe[pe + 22] |= 0x20; Ok(exe)
}
fn autorun(dir: &Path) -> Result<()> {
    let p = dir.join("user_data/config_user/startup_autorun.cmd");
    let old = String::from_utf8_lossy(&fs::read(&p).unwrap_or_default()).into_owned();
    let port = std::env::var("INSTINCT_PORT").ok().and_then(|p| p.parse().ok()).unwrap_or(GAME_PORT);
    // DirectPlay pocita do limitu i server; skutecny strop 4 hracu hlida tunel
    // ph_players_no_collision je ve skutecnosti pruchod zdmi, musi zustat vypnuty
    let want = [("g_app_unactive_game_pause", "0.0".to_string()), ("sv_max_clients", "16".into()), ("sv_port_id", port.to_string()), ("ph_players_no_collision", "0".into())];
    let mut s: String = old.lines().filter(|l| { let mut w = l.split_whitespace(); w.next(); let k = w.next().unwrap_or(""); !want.iter().any(|(n, _)| *n == k) }).map(|l| format!("{l}\r\n")).collect();
    for (k, v) in want { s += &format!("set {k} {v}\r\n"); }
    // klavesy modu: co si hrac nevybral v launcheru, zustava, jak ma ve hre, a nikdy pres klavesu pouzitou na neco jineho
    let own = prefs().keys; let k = keys(&s, &own);
    for (i, act) in BOUND.iter().enumerate() {
        let has = binds(&s).iter().any(|(_, c)| c == act);
        if has && own[i] == 0 && binds(&s).iter().any(|(b, c)| c == act && vk_of(b) == k[i]) { continue }
        let Some(n) = bind_name(k[i]) else { continue };
        s = s.lines().filter(|l| !(l.trim_start().starts_with("bind") && l.split_whitespace().any(|w| w == *act))).map(|l| format!("{l}\r\n")).collect();
        s += &format!("bind_layout+ game {n}      {act}\r\n");
    }
    replace(&p, s.as_bytes())
}

pub const RES: &[(u32, u32)] = &[(0, 0), (800, 600), (1024, 768), (1280, 720), (1280, 1024), (1366, 768), (1600, 900), (1680, 1050), (1920, 1080), (1920, 1200), (2560, 1440), (3840, 2160)];
/// Rozliseni z `rozliseni.txt` ("1920x1080"); bez nej zustane, co je nastavene ve hre.
pub fn resolution() -> Option<(u32, u32)> {
    let s = std::env::var("INSTINCT_RES").ok().or_else(|| fs::read_to_string(data_dir().join("rozliseni.txt")).ok())?;
    let (w, h) = s.trim().split_once('x')?; Some((w.parse().ok()?, h.parse().ok()?)).filter(|r: &(u32, u32)| r.0 >= 640 && r.1 >= 480)
}
/// Anglicka verze hry (Steam ma pro kazdy jazyk jiny balicek); podle ni se vybira casovani titulku.
fn english(game: &Path) -> bool { fs::read(game.join("gameres/localization/scripts/instinct/ui_strings.lang")).is_ok_and(|b| b.windows(10).any(|w| w == b"\"NEW GAME\"")) }
/// Zaostrene menu mame jen pro ceskou (false) a anglickou (true) verzi hry.
fn menu_lang(game: &Path) -> Option<bool> {
    if !mods().iter().zip(MODS).any(|(on, m)| *on && m.0 == "hud") { return None }
    match sha(&game.join("gameres/localization/textures").join(MENU_TEX)).ok()?.as_str() { MENU_CZ => Some(false), MENU_EN => Some(true), _ => None }
}
/// Rusky dabing je v loc_sounds.pak, cesky ve volnych souborech vedle; hra dava prednost baliku.
pub fn russian() -> bool { std::env::var("INSTINCT_DABING").ok().or_else(|| fs::read_to_string(data_dir().join("dabing.txt")).ok()).is_some_and(|s| s.trim() == "rusky") }
/// Tri casy v uvodnich titulcich nesedi s vybuchem ve 4:23. Meni se jen presne tyhle hodnoty, v ruske verzi se nenajdou.
fn times(game: &Path, dir: &Path) -> Result<()> {
    let f = "gameres/localization/scripts/instinct/ui_strings.lang"; let Ok(mut b) = fs::read(game.join(f)) else { return Ok(()) };
    if mods().iter().zip(MODS).any(|(on, m)| *on && m.0 == "dodelana") { fix_times(&mut b); }
    // anglicka verze ma u jednoho tlacitka "OK" azbukou, nase pismo ji nema
    if menu_lang(game) == Some(true) { if let Some(i) = b.windows(4).position(|w| w == b"\"\xce\xca\"") { b[i + 1..i + 3].copy_from_slice(b"OK"); } }
    b.extend_from_slice(if cs() { b"\r\nSTR_MAP_NAME_PREZITI_GEN\t\t\"P\xf8e\x9eit\xed\"\r\n" } else { b"\r\nSTR_MAP_NAME_PREZITI_GEN\t\t\"Survival\"\r\n" }); // cp1250
    if ja() { b = crate::ja::strings(&b); }
    replace(&dir.join(f), &b)
}
/// Pri vypnutem HUDu (nebo jine jazykove verzi) se vrati puvodni soubory. Obrazek menu se vyrobi z textury hry a schova pro priste.
fn menu(game: &Path, dir: &Path, sh: &Shared) -> Result<()> {
    let tex = Path::new("gameres/localization/textures"); let lua = "gameres/scripts/instinct/ui/ui_material_presets.lua"; let pak = game.join(tex).join("loc_textures.pak");
    let known = menu_lang(game); let mut on = known.is_some(); let lang = if ja() { 2 } else { (known == Some(false)) as u8 };
    let store = data_dir().join(format!("menu-{MADE}{}.dds", ["-en", "", "-ja"][lang as usize]));
    if on && !store.is_file() {
        sh.with(|s| s.busy = t!("Sharpening the menu from your copy of the game…", "Zaostřuji menu z tvojí kopie hry…", "お持ちのゲームのメニュー画像を鮮明にしています…"));
        match crate::menu::make(&pak, lang) { Ok(d) => replace(&store, &d)?, Err(e) => { on = false; sh.log(t!("The menu stays original: {e:#}", "Menu zůstává původní: {e:#}", "メニューは元のままです：{e:#}")); } }
    }
    let part = |f: &str, d: Vec<u8>| replace(&dir.join(tex).join(f), &d);
    if on {
        part(MENU_TEX, fs::read(&store)?)?;
        for (f, d) in FONTS { if f.ends_with(".dds") { let mut v = vec![]; flate2::read::GzDecoder::new(*d).read_to_end(&mut v)?; part(f, v)?; } else { part(f, d.to_vec())?; } }
        let l = crate::ruce::from_pak(&game.join("gameres/scripts/instinct/scripts_instinct.pak"), &["ui/ui_material_presets.lua".into()])?; replace(&dir.join(lua), &data::whole_windows(&l[0]))?;
    } else {
        for f in FONTS.iter().map(|f| f.0).chain([MENU_TEX]) { if let Ok(o) = fs::read(game.join(tex).join(f)) { part(f, o)?; } }
        let lua = dir.join(lua); if lua.exists() { fs::remove_file(lua)?; }
    }
    fonts(game, dir, &tex.join("font"), sh)
}
/// Japonske pismo: do rozhrani hry jen pri japonstine, do HUDu vzdy (kvuli jmenum spoluhracu). Hotove se schova pro priste.
fn fonts(game: &Path, dir: &Path, tex: &Path, sh: &Shared) -> Result<()> {
    let store = data_dir().join("pismo-ja"); let id = { let mut h = Sha256::new(); h.update(crate::ja::FONT); h.update(include_bytes!("../assets/ja.txt")); h.update(include_bytes!("ja.rs")); h.finalize().iter().map(|b| format!("{b:02x}")).collect::<String>() };
    if fs::read_to_string(store.join("id")).ok().as_deref() != Some(&id) {
        sh.with(|s| s.busy = t!("Preparing the Japanese font…", "Připravuji japonské písmo…", "日本語フォントを準備しています…")); fs::create_dir_all(&store)?; let g = crate::ja::game();
        for (n, d) in [("hra.dds", g.dds), ("hra.size", g.size), ("znaky.bin", g.codes), ("hud.bin", crate::ja::hud()), ("id", id.into_bytes())] { replace(&store.join(n), &d)?; }
    }
    replace(&dir.join("gameres/coop_pismo.bin"), &fs::read(store.join("hud.bin"))?)?; let codes = dir.join("gameres/coop_znaky.bin");
    if ja() {
        let (d, s) = (fs::read(store.join("hra.dds"))?, fs::read(store.join("hra.size"))?); replace(&codes, &fs::read(store.join("znaky.bin"))?)?;
        for (t, z) in [("pmuzok.dds", "pMuzok.size"), ("arial.dds", "Arial.size"), ("pmuzok_big.dds", "pMuzok_big.size"), ("courier.dds", "Courier.size")] { replace(&dir.join(tex).join(t), &d)?; replace(&dir.join(tex).join(z), &s)?; }
    } else {
        for f in ["courier.dds", "Courier.size"] { if let Ok(o) = fs::read(game.join(tex).join(f)) { replace(&dir.join(tex).join(f), &o)?; } }
        if codes.exists() { fs::remove_file(codes)?; }
    }
    Ok(())
}
/// Skripty, cesty, lampy a titulky z hracovy kopie hry. Hotove se znovu nedela, dokud se nezmeni hra nebo launcher.
fn made(game: &Path, dir: &Path, sh: &Shared) -> Result<()> {
    let eng = "gameres/scripts/engine"; let ins = "gameres/scripts/instinct";
    let mut src = crate::poradi::Files::open(&game.join(eng))?;
    for (f, ps) in PATCHES {
        let err = || t!("Cannot patch the game script {f}. Try Verify integrity of game files in Steam.", "Skript hry {f} nejde upravit. Zkus ve Steamu Ověřit integritu souborů.", "ゲームのスクリプト {f} を変更できません。Steamで「ゲームファイルの整合性を確認」を試してください。");
        let o = src.read(f).with_context(err)?; let n = ps.iter().find_map(|p| data::patch(&o, p).ok()).with_context(err)?; replace(&dir.join(eng).join(f), &n)?;
    }
    for (f, d) in LUA { replace(&dir.join(ins).join(f).with_extension("lua"), d)?; }
    let mut id = format!("{MADE}\n"); let mut l: Vec<PathBuf> = fs::read_dir(game.join("gameres/maps"))?.flatten().map(|e| e.path()).filter(|p| p.extension().is_some_and(|x| x.eq_ignore_ascii_case("pak"))).collect(); l.push(game.join(ins).join("scripts_instinct.pak")); l.push(game.join(ins).join("ui/ui_dialogs.lua")); l.push(game.join(ins).join("coroutines/coroutines_definitions.lua")); l.retain(|p| p.is_file()); l.sort();
    for p in l { let m = fs::metadata(&p)?; id += &format!("{} {} {}\n", p.file_name().unwrap_or_default().to_string_lossy(), m.len(), m.modified().ok().and_then(|t| t.duration_since(std::time::UNIX_EPOCH).ok()).map_or(0, |t| t.as_secs())); }
    let en = english(game); if en { id += "en\n"; } let mark = dir.join("coop_data.txt"); let files = [format!("{ins}/coop_cile.lua"), format!("{ins}/coop_titulky.lua"), "gameres/coop_cesty.bin".into(), "gameres/coop_lampy.bin".into()];
    if fs::read_to_string(&mark).is_ok_and(|s| s == id) && files.iter().all(|f| dir.join(f).is_file()) { return Ok(()) }
    sh.with(|s| s.busy = t!("Reading maps from your copy of the game…", "Čtu mapy z tvojí kopie hry…", "お持ちのゲームからマップを読み込んでいます…"));
    let m = data::make(&game.join("gameres"), en); let mut all = true;
    let mut bad = |what: String, e: anyhow::Error| { all = false; sh.log(t!("{what} will not work: {e:#}", "{what} nebude fungovat: {e:#}", "{what}は使えません：{e:#}")); };
    let (net, goals) = m.paths.unwrap_or_else(|e| { bad(t!("The way to the goal", "Cesta k cíli", "目標への道案内"), e); (vec![], data::NO_PATHS.to_vec()) });
    let lamps = m.lamps.unwrap_or_else(|e| { bad(t!("Lamp light on smoke", "Světlo lamp v kouři", "煙に当たるランプの光"), e); vec![] });
    let subs = m.subs.unwrap_or_else(|e| { bad(t!("Subtitles", "Titulky", "字幕"), e); data::NO_SUBS.to_vec() });
    for (f, d) in files.iter().zip([goals, subs, net, lamps]) { replace(&dir.join(f), &d)?; }
    if all { replace(&mark, id.as_bytes())?; } Ok(())
}
fn fix_times(b: &mut [u8]) -> usize {
    let mut n = 0;
    for (k, a, c) in [("STR_INTRO_MSG_OUT_2", "12 hodin a 20 minut", "12 hodin a 53 minut"), ("STR_INTRO_MSG_LAB_02", "2004, 19:11", "2004, 18:24"), ("STR_INTRO_MSG_FINAL", "2004, 00:51", "2004, 02:51")] {
        let Some(i) = (0..b.len()).find(|&i| b[i..].starts_with(k.as_bytes()) && b.get(i + k.len()).is_some_and(|c| c.is_ascii_whitespace())) else { continue };
        let end = b[i..].iter().position(|c| *c == b'\n').map_or(b.len(), |e| i + e);
        if let Some(j) = (i..end).find(|&j| b[j..end].starts_with(a.as_bytes())) { b[j..j + c.len()].copy_from_slice(c.as_bytes()); n += 1; }
    }
    n
}
fn dubbing(dir: &Path, sh: &Shared) -> Result<()> {
    let s = dir.join("gameres/localization/sounds"); let pak = s.join("loc_sounds.pak");
    if russian() || !pak.exists() { return Ok(()) }
    let n = ["dialogs", "comicses"].iter().filter_map(|d| fs::read_dir(s.join(d)).ok()).map(|r| r.count()).sum::<usize>();
    if n < 84 { sh.log(t!("This installation has no dubbing in your language, keeping the original.", "Dabing v jazyce hry v téhle instalaci není, zůstává původní.", "このゲームにはその言語の吹き替えがないため、元の音声のままにします。")); return Ok(()) }
    fs::remove_file(pak)?; Ok(()) // jen v co-op slozce; pro rusky dabing se pri dalsi priprave zase vrati
}
/// Ovladac AMD pro Windows (atioglxx.dll) na teto hre pada; Mesa kresli pres Vulkan a obejde ho. Lezi jen v co-op slozce.
const MESA: (&str, &str) = ("https://github.com/pal1000/mesa-dist-win/releases/download/26.3.3/mesa3d-26.3.3-release-msvc.7z", "13e1eac06eae95235d9fc539479e76249aae620073db2a9f3724c25a4d92f48c");
const MESA_DLL: [&str; 2] = ["opengl32.dll", "libgallium_wgl.dll"];
pub fn mesa() -> bool {
    if !cfg!(windows) { return false }
    if let Some(s) = std::env::var("INSTINCT_GRAFIKA").ok().or_else(|| fs::read_to_string(data_dir().join("grafika.txt")).ok()) { return s.trim() == "mesa" }
    cmd("reg").args(["query", "HKLM\\SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}", "/s", "/v", "DriverDesc"]).output()
        .is_ok_and(|o| { let t = String::from_utf8_lossy(&o.stdout).to_uppercase(); t.contains("AMD") || t.contains("RADEON") })
}
fn graphics(dir: &Path, sh: &Shared) -> Result<()> {
    if !mesa() { for f in MESA_DLL { let p = dir.join(f); if p.exists() { fs::remove_file(p)?; } } return Ok(()) }
    let store = data_dir().join("mesa-26.3.3"); let have = || MESA_DLL.iter().all(|f| store.join(f).is_file());
    if !have() {
        sh.with(|s| s.busy = t!("Downloading a replacement graphics driver (64 MB)…", "Stahuji náhradu grafického ovladače (64 MB)…", "代わりのグラフィックドライバーをダウンロードしています（64 MB）…"));
        let z = data_dir().join("mesa.7z"); curl(MESA.0, &z)?;
        if sha(&z)? != MESA.1 { let _ = fs::remove_file(&z); bail!("{}", t!("The downloaded graphics library has a different checksum, I will not use it.", "Stažená grafická knihovna má jiný kontrolní součet, nepoužiju ji.", "ダウンロードしたグラフィックライブラリのチェックサムが違うため、使用しません。")) }
        sh.with(|s| s.busy = t!("Unpacking the replacement graphics driver…", "Rozbaluji náhradu grafického ovladače…", "代わりのグラフィックドライバーを展開しています…"));
        fs::create_dir_all(&store)?;
        let mut left = MESA_DLL.len();
        sevenz_rust2::ArchiveReader::open(&z, sevenz_rust2::Password::empty()).and_then(|mut a| a.for_each_entries(|e, r| {
            let n = e.name().replace('\\', "/");
            if let Some(f) = MESA_DLL.iter().find(|f| n == format!("x86/{f}")) {
                let t = store.join(f).with_extension("part"); std::io::copy(r, &mut fs::File::create(&t)?)?; fs::rename(&t, store.join(f))?; left -= 1;
            } else { std::io::copy(r, &mut std::io::sink())?; }
            Ok(left > 0)
        })).map_err(|e| anyhow!("{}", t!("unpacking the graphics library: {e}", "rozbalení grafické knihovny: {e}", "グラフィックライブラリの展開：{e}")))?;
        let _ = fs::remove_file(&z);
        if !have() { bail!("{}", t!("The graphics library is missing from the archive.", "V balíku chybí grafická knihovna.", "アーカイブにグラフィックライブラリがありません。")) }
    }
    for f in MESA_DLL { let t = dir.join(f); if fs::metadata(&t).map(|m| m.len()).ok() != fs::metadata(store.join(f)).map(|m| m.len()).ok() { fs::copy(store.join(f), &t)?; } }
    sh.log(t!("Graphics: Mesa (bypasses the AMD driver).", "Grafika: Mesa (obchází ovladač AMD).", "グラフィック：Mesa（AMDドライバーを使いません）。")); Ok(())
}
fn engine_cfg(dir: &Path) -> Result<()> {
    let Some((w, h)) = resolution() else { return Ok(()) };
    let p = dir.join("user_data/config_engine/ds2engine.cfg");
    let old = String::from_utf8_lossy(&fs::read(&p)?).into_owned();
    let s: String = old.lines().map(|l| match l.split_whitespace().next() { Some("screen_w") => format!("screen_w                      {w}\r\n"), Some("screen_h") => format!("screen_h                      {h}\r\n"), _ => format!("{l}\r\n") }).collect();
    replace(&p, s.as_bytes())
}

fn curl(url: &str, to: &Path) -> Result<()> {
    let st = cmd("curl").args(["-sSfL", "--retry", "3", "-o"]).arg(to).arg(url).status().with_context(|| t!("The program curl is missing", "Chybí program curl", "curl が見つかりません"))?;
    if !st.success() { bail!("{}", t!("Download failed: {url}", "Stahování se nepovedlo: {url}", "ダウンロードに失敗しました：{url}")) } Ok(())
}
fn ffmpeg(sh: &Shared) -> Result<PathBuf> {
    if !cfg!(windows) && cmd("ffmpeg").arg("-version").stdout(Stdio::null()).stderr(Stdio::null()).status().map(|s| s.success()).unwrap_or(false) { return Ok("ffmpeg".into()) }
    let p = data_dir().join(if cfg!(windows) { "ffmpeg.exe" } else { "ffmpeg" });
    if p.is_file() { return Ok(p) }
    sh.log(t!("Downloading a video converter (30 MB)…", "Stahuji převodník videí (30 MB)…", "動画変換ツールをダウンロードしています（30 MB）…"));
    let gz = data_dir().join(FFMPEG.0);
    curl(&format!("https://github.com/eugeneware/ffmpeg-static/releases/download/b6.1.1/{}", FFMPEG.0), &gz)?;
    if sha(&gz)? != FFMPEG.1 { let _ = fs::remove_file(&gz); bail!("{}", t!("The downloaded converter has a different checksum, I will not use it.", "Stažený převodník má jiný kontrolní součet, nepoužiju ho.", "ダウンロードした変換ツールのチェックサムが違うため、使用しません。")) }
    let mut d = vec![]; flate2::read::GzDecoder::new(fs::File::open(&gz)?).read_to_end(&mut d)?;
    let t = p.with_extension("part"); fs::write(&t, d)?;
    #[cfg(unix)] { use std::os::unix::fs::PermissionsExt; fs::set_permissions(&t, fs::Permissions::from_mode(0o755))?; }
    fs::rename(&t, &p)?; let _ = fs::remove_file(gz); Ok(p)
}
fn avis(d: &Path, out: &mut Vec<PathBuf>) { if let Ok(r) = fs::read_dir(d) { for e in r.flatten() { let p = e.path(); if p.is_dir() { avis(&p, out) } else if p.extension().is_some_and(|x| x.eq_ignore_ascii_case("avi")) { out.push(p) } } } }
fn is_indeo(p: &Path) -> bool { let mut b = [0u8; 512]; fs::File::open(p).and_then(|mut f| f.read(&mut b)).is_ok() && b.windows(4).any(|w| w.eq_ignore_ascii_case(b"IV50")) }
fn videos(dir: &Path, sh: &Shared) -> Result<()> {
    let mut v = vec![]; avis(&dir.join("gameres"), &mut v); v.retain(|p| is_indeo(p));
    if v.is_empty() { return Ok(()) }
    let ff = ffmpeg(sh)?; let total = v.len();
    let q = std::sync::Mutex::new(v); let done = std::sync::atomic::AtomicUsize::new(0); let err = std::sync::Mutex::new(None);
    let threads = std::thread::available_parallelism().map(|n| n.get() / 2).unwrap_or(1).clamp(1, 4);
    std::thread::scope(|s| for _ in 0..threads { s.spawn(|| loop {
        let Some(p) = q.lock().unwrap().pop() else { break };
        let t = p.with_extension("part");
        let r = cmd(&ff).args(["-nostdin", "-y", "-v", "error", "-threads", "1", "-i"]).arg(&p).args(["-an", "-c:v", "mjpeg", "-q:v", "7", "-pix_fmt", "yuvj420p", "-f", "avi"]).arg(&t).status();
        if !matches!(r, Ok(s) if s.success()) || fs::remove_file(&p).and_then(|_| fs::rename(&t, &p)).is_err() { let _ = fs::remove_file(&t); *err.lock().unwrap() = Some(p.display().to_string()); }
        let n = done.fetch_add(1, std::sync::atomic::Ordering::Relaxed) + 1;
        sh.with(|s| s.busy = t!("Converting cutscenes {n}/{total}", "Převádím cutscény {n}/{total}", "カットシーンを変換しています {n}/{total}"));
    }); });
    if let Some(e) = err.into_inner().unwrap() { bail!("{}", t!("Video conversion failed: {e}", "Převod videa se nepovedl: {e}", "動画の変換に失敗しました：{e}")) } Ok(())
}

pub fn prepare(sh: &Shared) -> Result<PathBuf> {
    fs::create_dir_all(data_dir())?;
    let game = find_game().ok_or_else(|| anyhow!("{}", t!("Instinct was not found. Install it in Steam or enter its folder by hand.", "Hru Instinct jsem nenašel. Nainstaluj ji ve Steamu, nebo zadej složku ručně.", "Instinctが見つかりません。Steamでインストールするか、フォルダーを手動で入力してください。")))?;
    { let g = game.display(); sh.log(t!("Game: {g}", "Hra: {g}", "ゲーム：{g}")); }
    for (f, h) in EXPECT { if sha(&game.join(f)).with_context(|| t!("missing {f}", "chybí {f}", "{f} がありません"))? != *h { bail!("{}", t!("This version of the game differs from the one the mod was made for (file {f}). Try Verify integrity of game files in Steam.", "Tahle verze hry je jiná, než na jakou je mod udělaný (soubor {f}). Zkus ve Steamu Ověřit integritu souborů.", "このゲームのバージョンはMODの対象と異なります（ファイル {f}）。Steamで「ゲームファイルの整合性を確認」を試してください。")) } }
    let dir = coop_dir(&game);
    sh.with(|s| s.busy = t!("Preparing a copy of the game…", "Připravuji kopii hry…", "ゲームのコピーを準備しています…"));
    link_tree(&game, &dir, Path::new(""), sh)?; shader_order(&dir);
    let orig = fs::read(game.join("ogg.dll"))?;
    replace(&dir.join("ogg_orig.dll"), &orig)?;
    replace(&dir.join("ogg.dll"), OGG)?;
    made(&game, &dir, sh)?;
    for (n, d) in crate::ruce::make(&game.join("gameres/models/models.pak")).with_context(|| t!("Cannot prepare the weapon models. Try Verify integrity of game files in Steam.", "Modely zbraní nejdou připravit. Zkus ve Steamu Ověřit integritu souborů.", "武器モデルを準備できません。Steamで「ゲームファイルの整合性を確認」を試してください。"))? { replace(&dir.join("gameres/models/weapons/coop").join(n), &d)?; }
    replace(&dir.join("gameres/maps/preziti_gen.ds2edf"), &crate::preziti::make(&game.join("gameres/maps")).with_context(|| t!("Cannot prepare the Survival map. Try Verify integrity of game files in Steam.", "Mapu pro Přežití nejde připravit. Zkus ve Steamu Ověřit integritu souborů.", "サバイバルのマップを準備できません。Steamで「ゲームファイルの整合性を確認」を試してください。"))?)?;
    replace(&dir.join("instinct.exe"), &four_gb(fs::read(game.join("instinct.exe"))?)?)?;
    #[cfg(unix)] { use std::os::unix::fs::PermissionsExt; fs::set_permissions(dir.join("instinct.exe"), fs::Permissions::from_mode(0o755))?; }
    autorun(&dir)?;
    engine_cfg(&dir)?;
    dubbing(&dir, sh)?;
    times(&game, &dir)?;
    menu(&game, &dir, sh)?;
    graphics(&dir, sh)?;
    videos(&dir, sh)?;
    crate::poradi::fix(&game, &dir, russian()).with_context(|| t!("Cannot sort out the versions of the game files.", "Nejde srovnat verze souborů hry.", "ゲームファイルのバージョンを整理できません。"))?;
    system(sh, &dir)?;
    sh.with(|s| s.busy.clear());
    Ok(dir)
}

#[cfg(windows)]
fn system(sh: &Shared, dir: &Path) -> Result<()> {
    let win = PathBuf::from(std::env::var_os("SystemRoot").unwrap_or("C:\\Windows".into()));
    let sys = [win.join("SysWOW64"), win.join("System32")].into_iter().find(|p| p.is_dir()).unwrap();
    let mark = data_dir().join("directplay.ok");
    if !mark.exists() {
        sh.log(t!("Turning on the Windows feature “DirectPlay” (the game needs it). Please confirm the Windows prompt.", "Zapínám součást Windows „DirectPlay“ (hra ji potřebuje). Potvrď prosím okno Windows.", "ゲームに必要なWindowsの機能「DirectPlay」を有効にします。Windowsの確認画面で許可してください。"));
        let st = cmd("powershell").args(["-NoProfile", "-Command", "$p = Start-Process dism.exe -ArgumentList '/online','/enable-feature','/featurename:DirectPlay','/all','/norestart','/quiet' -Verb RunAs -WindowStyle Hidden -PassThru -Wait; exit $p.ExitCode"]).status()?;
        match st.code() { Some(0) | Some(3010) => fs::write(&mark, "ok")?, c => bail!("{}", t!("DirectPlay could not be turned on (code {c:?}). Turn it on by hand: Turn Windows features on or off → Legacy Components → DirectPlay.", "DirectPlay se nepodařilo zapnout (kód {c:?}). Zapni ho ručně: Zapnout nebo vypnout funkce systému Windows → Součásti starší verze → DirectPlay.", "DirectPlayを有効にできませんでした（コード {c:?}）。手動で有効にしてください：Windowsの機能の有効化または無効化 → レガシ コンポーネント → DirectPlay")) }
    }
    let have = || sys.join("OpenAL32.dll").exists() || dir.join("OpenAL32.dll").exists();
    if !have() {
        sh.log(t!("Installing OpenAL (game sound). Please confirm the Windows prompt.", "Instaluji OpenAL (zvuk hry). Potvrď prosím okno Windows.", "OpenAL（ゲームの音声）をインストールします。Windowsの確認画面で許可してください。"));
        let r = (|| -> Result<()> {
            let z = data_dir().join("oalinst.zip"); curl("https://www.openal.org/downloads/oalinst.zip", &z)?;
            if sha(&z)? != "d165bcb7628fd950d14847585468cc11943b2a1da92a59a839d397c68f9d4b06" { bail!("checksum") }
            cmd("tar").arg("-xf").arg(&z).arg("-C").arg(data_dir()).status()?;
            let exe = data_dir().join("oalinst.exe").display().to_string().replace('\'', "\'\'");
            cmd("powershell").args(["-NoProfile", "-Command", &format!("Start-Process '{exe}' -ArgumentList '/s' -Verb RunAs -Wait")]).status()?; Ok(())
        })();
        if !have() { let e = r.err().map(|e| format!(" ({e})")).unwrap_or_default(); bail!("{}", t!("Sound (OpenAL) could not be installed{e}. Install it from https://openal.org/downloads/ (oalinst.zip) and try again.", "Zvuk (OpenAL) se nepodařilo nainstalovat{e}. Nainstaluj ho z https://openal.org/downloads/ (oalinst.zip) a zkus to znovu.", "音声（OpenAL）をインストールできませんでした{e}。https://openal.org/downloads/ （oalinst.zip）からインストールして、もう一度お試しください。")) }
    }
    Ok(())
}
#[cfg(windows)]
pub fn launch(dir: &Path, args: &[&str], fast: u16) -> Result<Child> {
    let _ = fs::remove_file(dir.join("coop.log"));
    let run = |layer: &str| { let mut c = Command::new(dir.join("instinct.exe")); if dir.join("libgallium_wgl.dll").exists() { c.env("GALLIUM_DRIVER", "zink"); } c.current_dir(dir).env("INSTINCT_RYCHLE", fast.to_string()).env("SteamAppId", "3061920").env("SteamGameId", "3061920").env("__COMPAT_LAYER", layer).args(args).spawn() };
    // 740 = Windows by kvuli rezimu kompatibility chtel spravce; staci spustit bez nej
    match run("RunAsInvoker WINXPSP2") { Err(e) if e.raw_os_error() == Some(740) => Ok(run("RunAsInvoker")?), r => Ok(r?) }
}

#[cfg(not(windows))]
fn prefix() -> PathBuf { std::env::var_os("INSTINCT_PREFIX").map(PathBuf::from).unwrap_or_else(|| data_dir().join("proton")) }
#[cfg(not(windows))]
fn proton() -> Result<PathBuf> {
    if let Some(p) = std::env::var_os("INSTINCT_PROTON") { return Ok(p.into()) }
    let mut best: Option<(u32, PathBuf)> = None;
    for l in libraries() { if let Ok(r) = fs::read_dir(l.join("steamapps/common")) { for e in r.flatten() {
        let n = e.file_name().to_string_lossy().into_owned(); let p = e.path();
        if !p.join("proton").is_file() || !p.join("files/bin/wine").exists() { continue }
        // nejradsi cislovana verze (na 11.0 je mod vyzkouseny), Experimental az kdyz nic jineho neni
        let v = n.strip_prefix("Proton ").and_then(|v| v.split('.').next()).and_then(|v| v.trim().parse::<u32>().ok()).unwrap_or(1);
        if best.as_ref().is_none_or(|b| v > b.0) { best = Some((v, p)); }
    } } }
    best.map(|b| b.1).ok_or_else(|| anyhow!("{}", t!("Proton was not found. Install Proton 11.0 in Steam (Library → Tools).", "Nenašel jsem Proton. Nainstaluj ve Steamu (Knihovna → Nástroje) Proton 11.0.", "Protonが見つかりません。Steamで Proton 11.0 をインストールしてください（ライブラリ → ツール）。")))
}
#[cfg(not(windows))]
fn proton_cmd() -> Result<Command> {
    let steam = steam_roots().into_iter().next().unwrap_or_default();
    let mut c = Command::new(proton()?.join("proton"));
    fs::create_dir_all(prefix())?;
    c.env("STEAM_COMPAT_DATA_PATH", prefix()).env("STEAM_COMPAT_CLIENT_INSTALL_PATH", steam).env("SteamAppId", "3061920").env("SteamGameId", "3061920");
    Ok(c)
}
#[cfg(not(windows))]
fn system(sh: &Shared, _dir: &Path) -> Result<()> {
    let w = prefix().join("pfx/drive_c/windows/syswow64");
    let ok = |f: &str, min: u64| fs::metadata(w.join(f)).map(|m| m.len() > min).unwrap_or(false);
    if ok("dpnet.dll", 700_000) && ok("OpenAL32.dll", 100_000) { return Ok(()) }
    if !w.is_dir() {
        sh.with(|s| s.busy = t!("Creating the Proton environment…", "Zakládám prostředí Proton…", "Proton環境を作成しています…"));
        proton_cmd()?.args(["run", "cmd", "/c", "exit"]).stdout(Stdio::null()).stderr(Stdio::null()).status()?;
    }
    sh.with(|s| s.busy = t!("Installing DirectPlay and OpenAL (about 110 MB to download)…", "Instaluji DirectPlay a OpenAL (stahuje asi 110 MB)…", "DirectPlayとOpenALをインストールしています（ダウンロード約110 MB）…"));
    let has = |p: &str| cmd("sh").args(["-c", &format!("command -v {p}")]).stdout(Stdio::null()).status().map(|s| s.success()).unwrap_or(false);
    if !has("cabextract") { bail!("{}", t!("The program cabextract is missing. Install it with your package manager and try again.", "Chybí program cabextract. Nainstaluj ho ze správce balíčků a zkus to znovu.", "cabextract が見つかりません。パッケージマネージャーでインストールして、もう一度お試しください。")) }
    let wt: PathBuf = if has("winetricks") { "winetricks".into() } else {
        let p = data_dir().join("winetricks"); curl("https://raw.githubusercontent.com/Winetricks/winetricks/20250102/src/winetricks", &p)?;
        use std::os::unix::fs::PermissionsExt; fs::set_permissions(&p, fs::Permissions::from_mode(0o755))?; p
    };
    let bin = proton()?.join("files/bin");
    let out = Command::new(wt).args(["-q", "openal", "directplay"]).env("WINEPREFIX", prefix().join("pfx")).env("WINE", bin.join("wine")).env("WINESERVER", bin.join("wineserver")).env("WINEDEBUG", "-all").output()?;
    fs::write(data_dir().join("winetricks.log"), [out.stdout, out.stderr].concat())?;
    if !(ok("dpnet.dll", 700_000) && ok("OpenAL32.dll", 100_000)) { let p = data_dir().join("winetricks.log"); let p = p.display(); bail!("{}", t!("Installing DirectPlay/OpenAL failed, details: {p}", "Instalace DirectPlay/OpenAL se nepovedla, podrobnosti: {p}", "DirectPlay/OpenALのインストールに失敗しました。詳細：{p}")) }
    Ok(())
}
#[cfg(not(windows))]
pub fn launch(dir: &Path, args: &[&str], fast: u16) -> Result<Child> {
    let _ = fs::remove_file(dir.join("coop.log"));
    let log = fs::File::create(data_dir().join("proton.log"))?;
    Ok(proton_cmd()?.current_dir(dir).env("INSTINCT_RYCHLE", fast.to_string()).arg("run").arg("./instinct.exe").args(args).stdout(log.try_clone()?).stderr(log).spawn()?)
}

/// Hostiteluv level bezi (mod to zapisuje do coop.log).
pub fn level_running(dir: &Path) -> bool { log_has(dir, b"Game Started") }
pub fn log_has(dir: &Path, what: &[u8]) -> bool { fs::read(dir.join("coop.log")).map(|d| d.windows(what.len()).any(|w| w == what)).unwrap_or(false) }

#[cfg(test)]
mod tests {
    #[test] fn newer_shader_packs_win() {
        let d = std::env::temp_dir().join(format!("instinct-poradi-{}", std::process::id())); let g = d.join("gameres/programs"); std::fs::create_dir_all(&g).unwrap();
        for n in ["programs1", "programs2", "programs"] { std::fs::write(g.join(format!("{n}.ds2rf")), n).unwrap(); super::set_time(&g.join(format!("{n}.ds2rf")), std::time::SystemTime::now()); }
        super::shader_order(&d); let t = |n: &str| std::fs::metadata(g.join(format!("{n}.ds2rf"))).unwrap().modified().unwrap(); let (a, b, c) = (t("programs"), t("programs1"), t("programs2")); std::fs::remove_dir_all(&d).unwrap(); assert!(a < b && b < c);
    }
    #[test]
    fn casy() {
        let mut b = b"STR_INTRO_MSG_OUT_2\t\"12 hodin a 20 minut p\"\r\nSTR_INTRO_MSG_TUNNELS_3\t\"12 hodin a 20 minut p\"\r\nSTR_INTRO_MSG_LAB_02\t\"8. 2004, 19:11\"\r\nSTR_INTRO_MSG_FINAL\t\"9. 2004, 00:51\"\r\nSTR_INTRO_MSG_STORAGE\t\"9. 2004, 00:51\"\r\n".to_vec();
        assert_eq!(super::fix_times(&mut b), 3);
        let s = String::from_utf8(b).unwrap();
        assert!(s.contains("OUT_2\t\"12 hodin a 53") && s.contains("TUNNELS_3\t\"12 hodin a 20") && s.contains("LAB_02\t\"8. 2004, 18:24") && s.contains("FINAL\t\"9. 2004, 02:51") && s.contains("STORAGE\t\"9. 2004, 00:51"));
    }
}

#[cfg(test)]
mod tests_klavesy {
    use super::*;
    const A: &str = "bind_layout+ game SPACE *move_jump\r\nbind_layout+ game C *move_down\r\nbind_layout+ game SHIFT *move_accelerate\r\nbind_layout+ game Q *move_decelerate\r\nbind_layout+ game 1 select slot0\r\n";
    #[test] fn default_keys() { assert_eq!(keys(A, &[0; 10]), [0x10, b'Q', 0x11, b'V', b'F', 4, 1, 1, 9, b'H']); }
    #[test] fn own_keys_win() {
        let mut o = [0; 10]; o[9] = b'V'; o[0] = 0x12; o[4] = b'Q'; let k = keys(A, &o);
        assert_eq!((k[9], k[0], k[4]), (b'V', 0x12, b'Q')); assert_ne!(k[3], b'V'); assert_eq!(k[1], b'X');
        let mut s = k.to_vec(); s.retain(|x| *x > 1); let n = s.len(); s.sort(); s.dedup(); assert_eq!(s.len(), n);
    }
    #[test] fn conflicts() { assert_eq!(game_uses(A, b'C'), Some("crouch")); assert_eq!(game_uses(A, b'Q'), None); assert_eq!(game_uses(A, b'1'), Some("weapon selection")); }
    #[test] fn lean_gives_way() { let b = format!("{A}bind_layout+ game Z game_x\r\n"); assert_eq!(keys(&b, &[0; 10])[6], 0); }
}
