#![cfg_attr(all(windows, not(debug_assertions)), windows_subsystem = "windows")]
#[macro_use] mod lang;
mod data; mod expect; mod gui; mod ja; mod menu; mod preziti; mod poradi; mod ruce;
mod setup; mod shared; mod tunnel;
use anyhow::Result;
use iroh::SecretKey;
use shared::Shared;
use std::{fs, sync::Arc, time::Duration};

/// Kapitoly v poradi, jak jdou ve hre za sebou.
pub const MAPS: &[(&str, lang::T)] = &[
    ("tunnels", ("1. Tunnels (start of the game)", "1. Tunely (začátek hry)", "1. トンネル（最初から）")), ("elev_full", ("2. Elevator", "2. Výtah", "2. 縦坑")), ("elev_part2", ("2. Elevator, part 2", "2. Výtah, 2. část", "2. 縦坑 その2")), ("level_domnin_full", ("3. Domnin", "3. Domnin", "3. 地下")),
    ("kitchen_full", ("4. Kitchen", "4. Kuchyně", "4. 居住区")), ("gen_room_part_01", ("5. Generator Room", "5. Generátorovna", "5. 発電機室")), ("gen_room_part_02", ("5. Generator Room, part 2", "5. Generátorovna, 2. část", "5. 発電機室 その2")), ("out", ("6. Outside", "6. Venku", "6. 基地への道")),
    ("out_part2", ("6. Outside, part 2", "6. Venku, 2. část", "6. 基地への道 その2")), ("urban_full", ("7. City", "7. Město", "7. 北側入口")), ("urban_part2", ("7. City, part 2", "7. Město, 2. část", "7. 北側入口 その2")), ("level_domnin_female_full", ("8. Domnin (Strela)", "8. Domnin (Střela)", "8. 地下（アロー）")),
    ("vivarium_female_full", ("9. Vivarium (Strela)", "9. Vivárium (Střela)", "9. 飼育施設（アロー）")), ("lab_01_part_01", ("10. Laboratory 1", "10. Laboratoř 1", "10. 研究所1")), ("lab_01_part_02", ("10. Laboratory 1, part 2", "10. Laboratoř 1, 2. část", "10. 研究所1 その2")), ("lab_02_full", ("11. Laboratory 2", "11. Laboratoř 2", "11. 研究所2")),
    ("vivarium_full", ("12. Vivarium", "12. Vivárium", "12. 飼育施設2")), ("storage", ("13. Storage", "13. Sklad", "13. 倉庫")), ("dark_genroom_full", ("14. Dark Generator Room", "14. Temná generátorovna", "14. 暗い発電機室")), ("dark_kitchen_full", ("15. Dark Kitchen", "15. Temná kuchyně", "15. 暗い居住区")),
    ("final_part_01", ("16. Finale", "16. Finále", "16. ファイナル")), ("silo_full", ("17. Silo", "17. Silo", "17. ミサイルサイロ")), ("silo_full_part2", ("17. Silo, part 2", "17. Silo, 2. část", "17. ミサイルサイロ その2")),
    ("preziti_gen", ("SURVIVAL: enemy waves (Generator Room)", "PŘEŽITÍ: vlny nepřátel (Generátorovna)", "サバイバル：敵のウェーブ（発電機室）")),
];

fn key() -> Result<SecretKey> {
    let p = setup::data_dir().join("klic"); fs::create_dir_all(setup::data_dir())?;
    if let Ok(b) = fs::read(&p) { if let Ok(b) = <[u8; 32]>::try_from(b) { return Ok(SecretKey::from_bytes(&b)) } }
    let k = SecretKey::generate(); fs::write(&p, k.to_bytes())?;
    #[cfg(unix)] { use std::os::unix::fs::PermissionsExt; fs::set_permissions(&p, fs::Permissions::from_mode(0o600))?; }
    Ok(k)
}
fn port() -> u16 { std::env::var("INSTINCT_PORT").ok().and_then(|p| p.parse().ok()).unwrap_or(setup::GAME_PORT) }

/// Pripravi hru, zverejni kod a po `go` spusti hru. Skonci, az hostitel hru zavre.
pub async fn run_host(sh: Shared, map: String, go: Arc<tokio::sync::Notify>) -> Result<()> {
    let s2 = sh.clone(); let dir = tokio::task::spawn_blocking(move || setup::prepare(&s2)).await??;
    setup::write_cfg(&dir, &setup::player_name())?;
    let ep = tunnel::endpoint(key()?).await?;
    let _ = tokio::time::timeout(Duration::from_secs(15), ep.online()).await;
    sh.with(|s| { s.code = ep.id().to_string(); s.ready = false; });
    let id = ep.id(); sh.log(t!("Code for your friends: {id}", "Kód pro kamarády: {id}", "友達に送るコード：{id}"));
    let mut t = tokio::task::JoinSet::new(); let (l, fast) = tunnel::listen().await?; let (tx, rx) = tokio::sync::mpsc::channel(8); t.spawn(async move { tunnel::accept_pool(l, tx).await; Ok(()) });
    t.spawn(tunnel::host(ep.clone(), sh.clone(), port(), Arc::new(tokio::sync::Mutex::new(rx))));
    go.notified().await;
    sh.log(t!("Starting the game…", "Spouštím hru…", "ゲームを起動しています…"));
    let mut game = setup::launch(&dir, &["-startmap", &map], fast)?;
    loop {
        tokio::time::sleep(Duration::from_millis(500)).await;
        if !sh.with(|s| s.ready) && setup::level_running(&dir) { sh.with(|s| s.ready = true); sh.log(t!("The game is running, letting the other players in.", "Hra běží, pouštím ostatní hráče.", "ゲームが起動しました。他のプレイヤーを参加させます。")); }
        if game.try_wait()?.is_some() { break }
    }
    sh.log(t!("The game has ended.", "Hra skončila.", "ゲームが終了しました。")); t.abort_all(); ep.close().await; Ok(())
}
pub async fn run_join(sh: Shared, code: String, name: String) -> Result<()> {
    let s2 = sh.clone(); let dir = tokio::task::spawn_blocking(move || setup::prepare(&s2)).await??;
    setup::write_cfg(&dir, &name)?;
    let ep = tunnel::endpoint(SecretKey::generate()).await?;
    let (fl, fast) = tunnel::listen().await?; let child = std::sync::Mutex::new(None); let s3 = sh.clone();
    let go = |ip: std::net::Ipv4Addr| { s3.log(t!("Starting the game…", "Spouštím hru…", "ゲームを起動しています…")); *child.lock().unwrap() = Some(setup::launch(&dir, &["-exec_cmd", &format!("connect {ip}")], fast)?); Ok(()) };
    let ended = async { let mut told = false; loop { tokio::time::sleep(Duration::from_millis(500)).await; if !told && setup::log_has(&dir, b"FIX17 pripojeni se nepovedlo") { told = true; sh.log(t!("ERROR: The game could not connect to the host. Close it and press Join again.", "CHYBA: Hra se k hostiteli nepřipojila. Zavři ji a zkus Připojit znovu.", "エラー：ホストに接続できませんでした。ゲームを閉じて、もう一度「参加」を押してください。")); } if let Some(c) = child.lock().unwrap().as_mut() { if matches!(c.try_wait(), Ok(Some(_))) { return } } } };
    let r = tokio::select! { r = tunnel::join(ep.clone(), sh.clone(), &code, &name, port(), fl, go) => r, _ = ended => { sh.log(t!("The game has ended.", "Hra skončila.", "ゲームが終了しました。")); Ok(()) } };
    ep.close().await; sh.with(|s| s.peers.clear()); r
}

fn main() {
    lang::load();
    let a: Vec<String> = std::env::args().skip(1).collect();
    let rt = tokio::runtime::Runtime::new().expect("tokio");
    let sh = Shared::default();
    let r = match a.iter().map(String::as_str).collect::<Vec<_>>()[..] {
        ["prepare" | "priprav"] => { sh.with(|s| s.cli = true); setup::prepare(&sh).map(|d| { let d = d.display(); println!("{}", t!("Ready: {d}", "Připraveno: {d}", "準備完了：{d}")) }) }
        ["host" | "hostuj", map] => { sh.with(|s| s.cli = true); let go = Arc::new(tokio::sync::Notify::new()); go.notify_one(); rt.block_on(run_host(sh, map.into(), go)) }
        ["join" | "pripoj", code, name] => { sh.with(|s| s.cli = true); rt.block_on(run_join(sh, code.into(), name.into())) }
        [] => gui::run(rt, sh),
        _ => { println!("{}", t!("Usage: instinct-coop [prepare | host <map> | join <code> <name>]", "Použití: instinct-coop [prepare | host <mapa> | join <kód> <jméno>]", "使い方：instinct-coop [prepare | host <マップ> | join <コード> <名前>]")); Ok(()) }
    };
    if let Err(e) = r { eprintln!("{}", t!("ERROR: {e:#}", "CHYBA: {e:#}", "エラー：{e:#}")); std::process::exit(1) }
}
