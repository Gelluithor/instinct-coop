//! Tunel UDP pres iroh: prime sifrovane spojeni mezi pocitaci, bez uctu a bez nastavovani routeru.
use crate::shared::{Peer, Shared};
use anyhow::{anyhow, Result};
use iroh::{endpoint::{presets, Connection}, Endpoint, EndpointId, SecretKey};
use std::{net::{Ipv4Addr, SocketAddr}, sync::{atomic::{AtomicU64, Ordering}, Arc, Mutex}, time::Duration};
use tokio::{io::{AsyncReadExt, AsyncWriteExt}, net::{TcpListener, TcpStream, UdpSocket}};

const ALPN: &[u8] = b"instinct-coop/15";
pub const MAX_PLAYERS: usize = 4;

/// Adresa sitove karty tohoto pocitace. DirectPlay na 127.0.0.1 neposloucha a sam si ji prepise na tuhle.
pub fn local_ip() -> Ipv4Addr {
    // connect u UDP nic neposila, jen zjisti, ktera karta vede do internetu
    std::net::UdpSocket::bind((Ipv4Addr::UNSPECIFIED, 0)).and_then(|s| { s.connect(("192.0.2.1", 9))?; s.local_addr() })
        .ok().and_then(|a| match a.ip() { std::net::IpAddr::V4(i) if !i.is_unspecified() => Some(i), _ => None }).unwrap_or(Ipv4Addr::LOCALHOST)
}
/// Je to adresa tohoto pocitace? (na cizi nejde otevrit socket) Hra muze posilat i pres jinou kartu, treba VPN.
fn is_own(ip: std::net::IpAddr) -> bool { std::net::UdpSocket::bind((ip, 0)).is_ok() }
pub async fn endpoint(key: SecretKey) -> Result<Endpoint> {
    let mut b = Endpoint::builder(presets::N0).secret_key(key).alpns(vec![ALPN.to_vec()]);
    if std::env::var_os("INSTINCT_RELAY").is_some() { b = b.clear_ip_transports(); } // zkouska: jen pres preposilaci server
    b.bind().await.map_err(|e| anyhow!("{}", t!("network: {e}", "síť: {e}", "ネットワーク：{e}")))
}

/// Zkusebni zhorseni site: INSTINCT_LAG = zpozdeni jednim smerem v ms, INSTINCT_LOSS = ztrata v promile.
fn env(n: &str) -> u64 { std::env::var(n).ok().and_then(|v| v.parse().ok()).unwrap_or(0) }

/// Prenasi pakety mezi hernim UDP socketem a spojenim. `fixed` = kam posilat (hostitel), jinak posledni odesilatel (hrac).
/// Vsechno jde jednim spolehlivym proudem {u16 delka, data}: DirectPlay bere kazdy ztraceny nebo predbehnuty paket jako
/// pretizeni a zpomali az na par zprav za vterinu, proto se k nemu nesmi zadny dostat.
async fn pump(conn: Connection, sock: Arc<UdpSocket>, fixed: Option<SocketAddr>, bytes: Arc<AtomicU64>) {
    let peer = Arc::new(Mutex::new(fixed)); let (lag, loss) = (env("INSTINCT_LAG"), env("INSTINCT_LOSS"));
    let up = async {
        let mut buf = vec![0u8; 65536]; let mut own = Vec::new(); let mut out = Vec::new();
        let Ok(mut tx) = conn.open_uni().await else { return };
        loop {
            // chyby prijmu (Windows hlasi 10054, kdyz hra jeste neposloucha) nesmi tunel ukoncit
            let (n, from) = match sock.recv_from(&mut buf).await { Ok(x) => x, Err(_) => { tokio::time::sleep(Duration::from_millis(5)).await; continue } };
            // jen hra na tomhle pocitaci, nic zvenci
            if fixed.is_some_and(|f| from.port() != f.port()) || !own.contains(&from.ip()) && !{ let mine = is_own(from.ip()); if mine { own.push(from.ip()); } mine } { continue }
            if fixed.is_none() { *peer.lock().unwrap() = Some(from); }
            bytes.fetch_add(n as u64, Ordering::Relaxed);
            out.clear(); out.extend_from_slice(&(n as u16).to_le_bytes()); out.extend_from_slice(&buf[..n]);
            if tx.write_all(&out).await.is_err() { break }
        }
    };
    let down = async {
        let Ok(mut rx) = conn.accept_uni().await else { return };
        let (q, mut qr) = tokio::sync::mpsc::unbounded_channel::<(tokio::time::Instant, Vec<u8>)>();
        let read = async move {
            let mut len = [0u8; 2]; let mut due = tokio::time::Instant::now(); let mut c = 0u64;
            while rx.read_exact(&mut len).await.is_ok() {
                let mut d = vec![0u8; u16::from_le_bytes(len) as usize]; if rx.read_exact(&mut d).await.is_err() { break }
                c += 1; let bad = c.wrapping_mul(2654435761) % 1000 < loss;
                due = due.max(tokio::time::Instant::now() + Duration::from_millis(if bad { lag * 3 } else { lag }));
                if q.send((due, d)).is_err() { break }
            }
        };
        let give = async { while let Some((due, d)) = qr.recv().await {
            if lag > 0 { tokio::time::sleep_until(due).await; }
            bytes.fetch_add(d.len() as u64, Ordering::Relaxed);
            let to = *peer.lock().unwrap(); if let Some(to) = to { let _ = sock.send_to(&d, to).await; }
        } };
        tokio::join!(read, give);
    };
    tokio::select! { _ = up => {}, _ = down => {}, _ = conn.closed() => {} }
}

/// Rychla cesta: hra si herni data predava mistnim TCP a tudy jdou spolehlivym proudem k druhemu hraci (DirectPlay je na to moc pomaly).
async fn bridge(tcp: TcpStream, mut tx: iroh::endpoint::SendStream, mut rx: iroh::endpoint::RecvStream, bytes: Arc<AtomicU64>) {
    let _ = tcp.set_nodelay(true); let (mut r, mut w) = tcp.into_split(); let (lag, loss) = (env("INSTINCT_LAG"), env("INSTINCT_LOSS")); let b2 = bytes.clone();
    let out = async move { let mut b = vec![0u8; 65536]; while let Ok(n) = r.read(&mut b).await { if n == 0 { break } bytes.fetch_add(n as u64, Ordering::Relaxed); if tx.write_all(&b[..n]).await.is_err() { break } } let _ = tx.finish(); };
    let inn = async move {
        if lag == 0 { let mut b = vec![0u8; 65536]; while let Ok(Some(n)) = rx.read(&mut b).await { b2.fetch_add(n as u64, Ordering::Relaxed); if w.write_all(&b[..n]).await.is_err() { break } } return }
        let (q, mut qr) = tokio::sync::mpsc::unbounded_channel::<(tokio::time::Instant, Vec<u8>)>();
        let read = async move { let mut b = vec![0u8; 1200]; let mut due = tokio::time::Instant::now(); let mut c = 0u64;
            while let Ok(Some(n)) = rx.read(&mut b).await { c += 1; let bad = c.wrapping_mul(2654435761) % 1000 < loss; due = due.max(tokio::time::Instant::now() + Duration::from_millis(if bad { lag * 3 } else { lag })); if q.send((due, b[..n].to_vec())).is_err() { break } } };
        let give = async { while let Some((due, d)) = qr.recv().await { tokio::time::sleep_until(due).await; if w.write_all(&d).await.is_err() { break } } };
        tokio::join!(read, give);
    };
    tokio::select! { _ = out => {}, _ = inn => {} }
}
/// Mistni spojeni od hry hostitele, pripravena pro dalsi hrace.
pub type Pool = Arc<tokio::sync::Mutex<tokio::sync::mpsc::Receiver<TcpStream>>>;
pub async fn listen() -> Result<(TcpListener, u16)> { let l = TcpListener::bind((Ipv4Addr::LOCALHOST, 0)).await?; let p = l.local_addr()?.port(); Ok((l, p)) }
pub async fn accept_pool(l: TcpListener, tx: tokio::sync::mpsc::Sender<TcpStream>) { loop { match l.accept().await { Ok((s, _)) => if tx.send(s).await.is_err() { return }, Err(_) => tokio::time::sleep(Duration::from_millis(100)).await } } }
async fn fast_host(conn: Connection, pool: Pool, bytes: Arc<AtomicU64>) {
    let mut run = tokio::task::JoinSet::new();
    while let Ok((tx, rx)) = conn.accept_bi().await {
        let tcp = loop { let Some(s) = pool.lock().await.recv().await else { return }; if !matches!(s.try_read(&mut [0u8; 1]), Ok(0)) { break s } };
        run.spawn(bridge(tcp, tx, rx, bytes.clone()));
    }
    std::future::pending::<()>().await
}
async fn fast_join(conn: Connection, l: TcpListener, bytes: Arc<AtomicU64>) {
    let mut run = tokio::task::JoinSet::new();
    loop { let Ok((tcp, _)) = l.accept().await else { tokio::time::sleep(Duration::from_millis(100)).await; continue }; if let Ok((tx, rx)) = conn.open_bi().await { run.spawn(bridge(tcp, tx, rx, bytes.clone())); } }
}

fn describe(conn: &Connection) -> (bool, u32) {
    let mut direct = false; let mut rtt = 0;
    for p in conn.paths().iter() { if p.is_selected() { direct = p.is_ip(); rtt = p.rtt().as_millis() as u32; } }
    (direct, rtt)
}

async fn stats(conn: Connection, sh: Shared, id: usize, bytes: Arc<AtomicU64>) {
    let mut last = None;
    loop {
        let (direct, rtt) = describe(&conn);
        if rtt > 0 && last != Some(direct) { last = Some(direct); sh.log(if direct { t!("Direct connection, ping {rtt} ms", "Přímé spojení, odezva {rtt} ms", "直接接続、応答 {rtt} ms") } else { t!("Connected through a relay server, ping {rtt} ms", "Spojení přes přeposílací server, odezva {rtt} ms", "中継サーバー経由で接続、応答 {rtt} ms") }); }
        sh.with(|s| if let Some(p) = s.peers.iter_mut().find(|p| p.id == id) { p.direct = direct; p.rtt = rtt; p.bytes = bytes.load(Ordering::Relaxed); });
        tokio::time::sleep(Duration::from_secs(1)).await;
    }
}

/// Hostitel: prijima hrace; hru jim pusti, az kdyz hostiteluv level bezi (`sh.ready`).
pub async fn host(ep: Endpoint, sh: Shared, game_port: u16, pool: Pool) -> Result<()> {
    let mut next = 1usize;
    let mut tasks = tokio::task::JoinSet::new(); // pri ukonceni hostovani skonci i vsechna spojeni
    while let Some(inc) = ep.accept().await {
        let id = next; next += 1;
        let sh = sh.clone(); let pool = pool.clone();
        while tasks.try_join_next().is_some() {}
        tasks.spawn(async move {
            // nedokoncena spojeni jsou bezne (overovani dostupnosti ze serveru iroh), uzivatele nezajimaji
            let Ok(conn) = inc.await else { return };
            let r: Result<()> = async {
                let (mut tx, mut rx) = tokio::time::timeout(Duration::from_secs(15), conn.accept_bi()).await??;
                let mut len = [0u8; 1]; rx.read_exact(&mut len).await?;
                let mut nm = vec![0u8; len[0] as usize]; rx.read_exact(&mut nm).await?;
                let name: String = String::from_utf8_lossy(&nm).chars().filter(|c| !c.is_control()).take(24).collect();
                // kontrola a zapis najednou, jinak by se pri soucasnem pripojeni vesel i paty hrac
                let full = sh.with(|s| { let f = s.peers.len() + 1 >= MAX_PLAYERS; if !f { s.peers.push(Peer { id, name: name.clone(), direct: false, rtt: 0, bytes: 0 }); } f });
                if full { tx.write_all(b"F").await?; tx.finish()?; conn.closed().await; return Ok(()) }
                sh.log(t!("{name} joined", "Připojil se {name}", "{name} が参加しました"));
                while !sh.with(|s| s.ready) { tx.write_all(b"W").await?; tokio::time::sleep(Duration::from_millis(500)).await; }
                tx.write_all(b"R").await?;
                let ip = local_ip();
                let sock = Arc::new(UdpSocket::bind((ip, 0)).await?);
                let bytes = Arc::new(AtomicU64::new(0));
                tokio::select! { _ = stats(conn.clone(), sh.clone(), id, bytes.clone()) => {}, _ = pump(conn.clone(), sock, Some((ip, game_port).into()), bytes.clone()) => {}, _ = fast_host(conn.clone(), pool, bytes) => {} }
                Ok(())
            }.await;
            if let Err(e) = r { sh.log(t!("Connection closed: {e}", "Spojení skončilo: {e}", "接続が終了しました：{e}")); }
            sh.with(|s| if let Some(i) = s.peers.iter().position(|p| p.id == id) { let p = s.peers.remove(i); { let n = &p.name; s.log.push(t!("{n} left", "Odpojil se {n}", "{n} が退出しました")) }; });
        });
    }
    Ok(())
}

/// Hrac: pripoji se k hostiteli, pocka na spusteni levelu, zavola `start` a prenasi data.
pub async fn join(ep: Endpoint, sh: Shared, code: &str, name: &str, port: u16, fast: TcpListener, start: impl FnOnce(Ipv4Addr) -> Result<()>) -> Result<()> {
    let id: EndpointId = code.trim().parse().map_err(|_| anyhow!("{}", t!("The code is not valid. Copy the whole code from the host.", "Kód není platný. Zkopíruj ho od hostitele celý.", "コードが正しくありません。ホストのコードを全部コピーしてください。")))?;
    sh.log(t!("Looking for the host…", "Hledám hostitele…", "ホストを探しています…"));
    let conn = tokio::time::timeout(Duration::from_secs(40), ep.connect(id, ALPN)).await
        .map_err(|_| anyhow!("{}", t!("The host does not answer. Are they hosting right now?", "Hostitel neodpovídá. Má spuštěné hostování?", "ホストが応答しません。相手は今ホスト中ですか？")))?.map_err(|e| anyhow!("{}", t!("Cannot connect to the host. Does one of you have an older version of the launcher? ({e})", "Nejde se připojit k hostiteli. Nemá někdo z vás starší verzi launcheru? ({e})", "ホストに接続できません。どちらかのランチャーが古いバージョンではありませんか？（{e}）")))?;
    let (mut tx, mut rx) = conn.open_bi().await?;
    let nm: Vec<u8> = name.chars().take(24).collect::<String>().into_bytes();
    tx.write_all(&[nm.len() as u8]).await?; tx.write_all(&nm).await?;
    sh.log(t!("Connected. Waiting for the host to start the game…", "Spojeno. Čekám, až hostitel spustí hru…", "接続しました。ホストがゲームを始めるのを待っています…"));
    let mut b = [0u8; 1];
    loop {
        rx.read_exact(&mut b).await.map_err(|_| anyhow!("{}", t!("The host closed the connection.", "Hostitel ukončil spojení.", "ホストが接続を終了しました。")))?;
        match b[0] { b'R' => break, b'F' => { conn.close(0u32.into(), b""); return Err(anyhow!("{}", t!("The game is full ({MAX_PLAYERS} players at most).", "Hra je plná (nejvýš {MAX_PLAYERS} hráči).", "満員です（最大{MAX_PLAYERS}人）。"))) } _ => {} }
    }
    let ip = local_ip();
    let sock = Arc::new(UdpSocket::bind((ip, port)).await.map_err(|e| anyhow!("{}", t!("Port {port} is in use. Is the game already running? ({e})", "Port {port} je obsazený, neběží už hra? ({e})", "ポート{port}は使用中です。ゲームがすでに起動していませんか？（{e}）")))?);
    start(ip)?;
    sh.with(|s| s.peers.push(Peer { id: 0, name: "hostitel".into(), direct: false, rtt: 0, bytes: 0 }));
    let bytes = Arc::new(AtomicU64::new(0));
    tokio::select! { _ = stats(conn.clone(), sh.clone(), 0, bytes.clone()) => {}, _ = pump(conn.clone(), sock, None, bytes.clone()) => {}, _ = fast_join(conn.clone(), fast, bytes) => {} }
    sh.with(|s| s.peers.clear());
    Err(anyhow!("{}", t!("The connection to the host has ended.", "Spojení s hostitelem skončilo.", "ホストとの接続が終了しました。")))
}

#[cfg(test)]
mod tests {
    use super::*;
    /// Kolik dat a s jakym zpozdenim projde pres skutecny preposilaci server. RYCHLOST = B/s, KUS = B v jedne zprave.
    #[test] #[ignore]
    fn rychlost() {
        tokio::runtime::Runtime::new().unwrap().block_on(async {
            std::env::set_var("INSTINCT_RELAY", "1");
            let (a, b) = (endpoint(SecretKey::generate()).await.unwrap(), endpoint(SecretKey::generate()).await.unwrap());
            a.online().await; b.online().await; let id = a.id(); let t0 = std::time::Instant::now();
            println!("server {:?}", a.addr());
            let srv = tokio::spawn(async move { let c = a.accept().await.unwrap().await.unwrap(); let mut rx = c.accept_uni().await.unwrap(); let mut h = [0u8; 12]; let mut v = vec![]; let (mut last, mut sum, mut mx, mut n, mut by) = (0u64, 0u64, 0u64, 0u64, 0usize);
                while rx.read_exact(&mut h).await.is_ok() { let l = u32::from_le_bytes(h[..4].try_into().unwrap()) as usize; v.resize(l, 0); rx.read_exact(&mut v).await.unwrap(); let now = t0.elapsed().as_millis() as u64; let d = now - u64::from_le_bytes(h[4..].try_into().unwrap());
                    sum += d; n += 1; by += l; mx = mx.max(d); if now - last > 2000 { println!("  {:>5} ms: prislo {:>4} kB/s, zpozdeni prumer {} max {} ms", now, by as u64 / (now - last), sum / n, mx); last = now; sum = 0; n = 0; mx = 0; by = 0; } } });
            let c = b.connect(id, ALPN).await.unwrap(); let mut tx = c.open_uni().await.unwrap(); let (rate, kus) = (env("RYCHLOST").max(1000), env("KUS").max(100)); let mut iv = tokio::time::interval(Duration::from_micros(kus * 1_000_000 / rate));
            let end = std::time::Instant::now() + Duration::from_secs(12); let mut last = std::time::Instant::now();
            while std::time::Instant::now() < end { iv.tick().await; let mut m = (kus as u32).to_le_bytes().to_vec(); m.extend((t0.elapsed().as_millis() as u64).to_le_bytes()); m.resize(12 + kus as usize, 7); if tx.write_all(&m).await.is_err() { break }
                if last.elapsed().as_secs() >= 3 { last = std::time::Instant::now(); println!("  odesilatel {:?}", c.paths().iter().map(|p| p.stats()).collect::<Vec<_>>()); } }
            srv.abort();
        });
    }
}
