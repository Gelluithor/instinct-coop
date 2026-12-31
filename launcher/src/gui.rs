use crate::{lang::{self, tr}, setup, shared::Shared, MAPS};
use eframe::egui::{self, Color32, RichText};
use std::{fs, sync::{atomic::{AtomicBool, Ordering}, Arc}, time::Duration};

struct App { rt: tokio::runtime::Runtime, sh: Shared, map: usize, code: String, name: String, res: usize, rus: bool, mesa: bool, mods: Vec<bool>, dir: String, found: bool, go: Arc<tokio::sync::Notify>, task: Option<tokio::task::JoinHandle<()>>, hosting: bool, started: bool, running: Arc<AtomicBool>, tab: usize, prefs: setup::Prefs, auto: String, wait: Option<usize>, bad: String }

pub fn run(rt: tokio::runtime::Runtime, sh: Shared) -> anyhow::Result<()> {
    let name = setup::player_name();
    let app = App { rt, sh, map: 0, code: String::new(), name, res: setup::resolution().and_then(|r| setup::RES.iter().position(|x| *x == r)).unwrap_or(0), rus: setup::russian(), mesa: setup::mesa(), mods: setup::mods(), dir: String::new(), found: setup::find_game().is_some(), go: Arc::new(tokio::sync::Notify::new()), task: None, hosting: false, started: false, running: Arc::default(), tab: std::env::var("INSTINCT_KARTA").ok().and_then(|t| t.parse().ok()).unwrap_or(0), prefs: setup::prefs(), auto: setup::autorun_text(), wait: None, bad: String::new() };
    let o = eframe::NativeOptions { viewport: egui::ViewportBuilder::default().with_inner_size([820.0, 700.0]).with_title("Instinct Co-op"), ..Default::default() };
    eframe::run_native("instinct-coop", o, Box::new(|cc| { cc.egui_ctx.set_theme(egui::Theme::Dark); let mut f = egui::FontDefinitions::default(); f.font_data.insert("ja".into(), Arc::new(egui::FontData::from_static(crate::ja::FONT))); for l in f.families.values_mut() { l.push("ja".into()); } cc.egui_ctx.set_fonts(f); Ok(Box::new(app)) })).map_err(|e| anyhow::anyhow!("window: {e}"))
}
impl App {
    fn spawn(&mut self, f: impl std::future::Future<Output = anyhow::Result<()>> + Send + 'static) {
        let _ = fs::create_dir_all(setup::data_dir()); let _ = fs::write(setup::data_dir().join("jmeno.txt"), &self.name);
        let (sh, run) = (self.sh.clone(), self.running.clone()); run.store(true, Ordering::Relaxed);
        self.task = Some(self.rt.spawn(async move { if let Err(e) = f.await { sh.log(t!("ERROR: {e:#}", "CHYBA: {e:#}", "エラー：{e:#}")); } sh.with(|s| { s.busy.clear(); s.code.clear(); s.ready = false; }); run.store(false, Ordering::Relaxed); }));
    }
}
/// Zmacknuta klavesa nebo tlacitko mysi jako kod Windows.
fn pressed(i: &egui::InputState) -> Option<Result<u8, ()>> {
    let letter = |k: &egui::Key| { let n = k.name(); match n { "Space" => 0x20, "Tab" => 9, _ if n.len() == 1 && n.as_bytes()[0].is_ascii_alphanumeric() => n.as_bytes()[0], _ if n.starts_with('F') => n[1..].parse::<u8>().ok().filter(|n| (1..=12).contains(n)).map_or(0, |n| 0x6f + n), _ => 0 } };
    for e in &i.events { match e {
        egui::Event::Key { key, physical_key, pressed: true, .. } => { let v = match letter(key) { 0 => physical_key.as_ref().map(letter).filter(|v| v.is_ascii_digit()).unwrap_or(0), v => v }; return Some(if v == 0 { Err(()) } else { Ok(v) }) }
        egui::Event::PointerButton { button, pressed: true, .. } => match button { egui::PointerButton::Middle => return Some(Ok(4)), egui::PointerButton::Extra1 => return Some(Ok(5)), egui::PointerButton::Extra2 => return Some(Ok(6)), _ => {} },
        _ => {}
    } }
    let m = i.modifiers; if m.shift { Some(Ok(0x10)) } else if m.ctrl { Some(Ok(0x11)) } else if m.alt { Some(Ok(0x12)) } else { None }
}
impl App {
    fn settings(&mut self, ui: &mut egui::Ui) {
        let old = self.prefs.clone();
        egui::Grid::new("nast").num_columns(2).spacing([18.0, 12.0]).show(ui, |ui| {
            ui.label(tr(("Resolution:", "Rozlišení:", "解像度："))); let label = |r: (u32, u32)| if r.0 == 0 { t!("as set in the game", "podle nastavení hry", "ゲームの設定に従う") } else { format!("{} × {}", r.0, r.1) }; let o = self.res;
            egui::ComboBox::from_id_salt("res").selected_text(label(setup::RES[self.res])).show_ui(ui, |ui| for (i, r) in setup::RES.iter().enumerate() { ui.selectable_value(&mut self.res, i, label(*r)); });
            if o != self.res { let _ = fs::create_dir_all(setup::data_dir()); let p = setup::data_dir().join("rozliseni.txt"); let r = setup::RES[self.res]; let _ = if r.0 == 0 { fs::remove_file(p) } else { fs::write(p, format!("{}x{}", r.0, r.1)) }; }
            ui.end_row();
            ui.label(tr(("Field of view:", "Zorné pole:", "視野角："))); ui.vertical(|ui| { ui.add(egui::Slider::new(&mut self.prefs.fov, 90..=125).suffix("°")); ui.weak(tr(("90 = the original game. On a wide monitor (16:9) 106 looks natural. Zoom while aiming stays the same.", "90 = původní hra. Na širokém monitoru (16:9) je přirozených 106. Přiblížení při míření zůstává.", "90 = 元のゲーム。ワイド画面（16:9）では106が自然です。狙うときのズームは変わりません。"))); }); ui.end_row();
            ui.label(tr(("Aiming sensitivity:", "Citlivost při míření:", "狙うときの感度："))); ui.vertical(|ui| { ui.add(egui::Slider::new(&mut self.prefs.aim, 20..=200).suffix(" %")); ui.weak(tr(("Only while aiming down sights. Set the normal sensitivity in the game.", "Jen při míření přes mířidla. Běžnou citlivost nastavíš ve hře.", "照準器で狙うときだけ。通常の感度はゲーム内で設定します。"))); }); ui.end_row();
            ui.label(tr(("Mouse:", "Myš:", "マウス："))); ui.checkbox(&mut self.prefs.raw, tr(("Raw mouse input, no system acceleration", "Přímý pohyb myši, bez zrychlení ze systému", "マウスの直接入力（システムの加速なし）"))); ui.end_row();
            ui.label(tr(("Subtitles:", "Titulky:", "字幕："))); ui.horizontal(|ui| for (i, n) in [("off", "vypnuté", "オフ"), ("small", "malé", "小"), ("medium", "střední", "中"), ("large", "velké", "大")].iter().enumerate() { ui.radio_value(&mut self.prefs.subs, i as u32, tr(*n)); }); ui.end_row();
            ui.label(tr(("Dubbing:", "Dabing:", "音声："))); let o = self.rus; ui.horizontal(|ui| { ui.radio_value(&mut self.rus, false, tr(("Same as the game", "podle hry", "ゲームと同じ"))); ui.radio_value(&mut self.rus, true, tr(("Russian (original)", "ruský (původní)", "ロシア語（オリジナル）"))); });
            if o != self.rus { let _ = fs::create_dir_all(setup::data_dir()); let _ = fs::write(setup::data_dir().join("dabing.txt"), if self.rus { "rusky" } else { "cesky" }); }
            ui.end_row();
            if cfg!(windows) { ui.label(tr(("Graphics:", "Grafika:", "グラフィック："))); let o = self.mesa; ui.horizontal(|ui| { ui.radio_value(&mut self.mesa, true, tr(("Mesa (for AMD cards)", "Mesa (pro karty AMD)", "Mesa（AMDカード用）"))); ui.radio_value(&mut self.mesa, false, tr(("Windows driver", "ovladač Windows", "Windowsドライバー"))); });
                if o != self.mesa { let _ = fs::create_dir_all(setup::data_dir()); let _ = fs::write(setup::data_dir().join("grafika.txt"), if self.mesa { "mesa" } else { "ovladac" }); }
                ui.end_row(); }
        });
        ui.add_space(6.0); ui.weak(tr(("All of this affects only you.", "Tohle všechno platí jen u tebe.", "これらはすべて自分だけに適用されます。")));
        if old != self.prefs { setup::save_prefs(&self.prefs); }
    }
    fn keys(&mut self, ui: &mut egui::Ui) {
        if let Some(a) = self.wait {
            if ui.input(|i| i.key_pressed(egui::Key::Escape)) { self.wait = None; self.bad.clear(); }
            else if let Some(k) = ui.input(pressed) { match k {
                Ok(v) if setup::can_bind(a, v) => { for (i, o) in self.prefs.keys.iter_mut().enumerate() { if i != a && *o == v { *o = 0; } } self.prefs.keys[a] = v; setup::save_prefs(&self.prefs); self.wait = None; self.bad.clear(); }
                _ => self.bad = t!("This key cannot be used here, try another one.", "Tahle klávesa tu nejde použít, zkus jinou.", "このキーはここでは使えません。別のキーを試してください。") } }
        }
        let now = setup::keys(&self.auto, &self.prefs.keys);
        egui::Grid::new("klav").num_columns(4).spacing([18.0, 8.0]).show(ui, |ui| for (i, (_, n)) in setup::ACTIONS.iter().enumerate() {
            ui.label(tr(*n));
            let t = if self.wait == Some(i) { t!("press a key…", "zmáčkni klávesu…", "キーを押してください…") } else { match now[i] { 0 => t!("none", "žádná", "なし"), 1 if i == 6 => t!("bottom left (Z or Y)", "Y (vlevo dole)", "左下（Z または Y）"), 1 => "X".into(), v => setup::key_name(v).unwrap_or_default() } };
            if ui.add_sized([170.0, 24.0], egui::Button::new(t)).clicked() { self.wait = Some(i); self.bad.clear(); }
            if self.prefs.keys[i] != 0 { if ui.small_button(tr(("default", "výchozí", "初期設定"))).clicked() { self.prefs.keys[i] = 0; setup::save_prefs(&self.prefs); } } else { ui.label(""); }
            if let Some(g) = setup::game_uses(&self.auto, now[i]) { ui.colored_label(Color32::ORANGE, t!("also used for: {g}", "stejnou klávesu má i {g}", "他でも使用中：{g}")); } else { ui.label(""); }
            ui.end_row();
        });
        ui.add_space(6.0); if !self.bad.is_empty() { ui.colored_label(Color32::ORANGE, &self.bad); }
        ui.weak(tr(("Click a button and press a new key, Esc cancels. The mouse wheel button and side buttons work too.\nOther keys (walking, firing, reloading) are set in the game.", "Klikni na tlačítko a zmáčkni novou klávesu, Esc výběr zruší. Jde použít i kolečko a boční tlačítka myši.\nOstatní klávesy (chůze, střelba, přebíjení) se nastavují ve hře.", "ボタンをクリックして新しいキーを押します。Escで取り消し。マウスのホイールボタンやサイドボタンも使えます。\nその他のキー（移動、射撃、リロード）はゲーム内で設定します。")));
    }
}
impl eframe::App for App {
    fn update(&mut self, ctx: &egui::Context, _: &mut eframe::Frame) {
        ctx.request_repaint_after(Duration::from_millis(400));
        let on = self.running.load(Ordering::Relaxed);
        let (log, peers, code, busy) = self.sh.with(|s| (s.log.clone(), s.peers.clone(), s.code.clone(), s.busy.clone()));
        egui::CentralPanel::default().show(ctx, |ui| {
            ui.horizontal(|ui| { ui.heading("Instinct Co-op"); ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| { let o = lang::id(); let mut c = o; for (i, n) in lang::NAMES.iter().enumerate().rev() { ui.radio_value(&mut c, i as u8, n.1); } if c != o { let me = || tr(("Player", "Hráč", "プレイヤー")); let own = self.name != me(); lang::set(c); if !own { self.name = me().into(); } } }); }); ui.label(tr(("The campaign for up to 4 players over the internet.", "Kampaň až pro 4 hráče přes internet.", "最大4人でインターネット越しにキャンペーンをプレイ。"))); ui.add_space(8.0);
            if !on {
                ui.horizontal(|ui| for (i, n) in [("Play", "Hrát", "プレイ"), ("Settings", "Nastavení", "設定"), ("Keys", "Klávesy", "キー"), ("Mods", "Mody", "MOD")].iter().enumerate() { if ui.selectable_label(self.tab == i, RichText::new(tr(*n)).size(16.0)).clicked() { self.tab = i; self.wait = None; self.bad.clear(); if i == 2 { self.auto = setup::autorun_text(); } } });
                ui.separator(); ui.add_space(4.0);
                match self.tab {
                1 => self.settings(ui),
                2 => self.keys(ui),
                3 => {
                    let old = self.mods.clone();
                    egui::Grid::new("mody").num_columns(2).show(ui, |ui| for (i, (_, n, h)) in setup::MODS.iter().enumerate() { ui.checkbox(&mut self.mods[i], tr(*n)).on_hover_text(tr(*h)); ui.weak(tr(*h)); ui.end_row(); });
                    ui.weak(tr(("Mods that affect only you say so. The host decides about all the others.", "Co platí jen u tebe, je u modu napsané. O všem ostatním rozhoduje hostitel.", "自分だけに適用されるMODにはその旨の記載があります。それ以外はホストが決めます。")));
                    if old != self.mods { setup::save_mods(&self.mods); }
                }
                _ => {
                ui.horizontal(|ui| { ui.label(tr(("Your name:", "Tvoje jméno:", "あなたの名前："))); ui.text_edit_singleline(&mut self.name); }); ui.add_space(8.0);
                ui.group(|ui| { ui.set_width(ui.available_width());
                    ui.label(RichText::new(tr(("Host a game", "Hostovat hru", "ゲームをホストする"))).strong());
                    egui::ComboBox::from_label(tr(("chapter", "kapitola", "章"))).width(300.0).selected_text(tr(MAPS[self.map].1)).show_ui(ui, |ui| for (i, m) in MAPS.iter().enumerate() { ui.selectable_value(&mut self.map, i, tr(m.1)); });
                    let old = self.prefs.level;
                    ui.horizontal(|ui| { ui.label(tr(("Difficulty:", "Obtížnost:", "難易度："))); for (i, n) in [("easy", "lehká", "イージー"), ("normal", "normální", "ノーマル"), ("hard", "těžká", "ハード")].iter().enumerate() { ui.radio_value(&mut self.prefs.level, i as u32 + 1, tr(*n)); } ui.weak(tr(("applies to everyone, including Survival waves", "platí pro všechny, i pro vlny v Přežití", "全員に適用（サバイバルのウェーブも含む）"))); });
                    if old != self.prefs.level { setup::save_prefs(&self.prefs); }
                    if ui.button(tr(("Host", "Hostovat", "ホスト"))).clicked() { self.hosting = true; self.started = false; self.go = Arc::new(tokio::sync::Notify::new()); let f = crate::run_host(self.sh.clone(), MAPS[self.map].0.into(), self.go.clone()); self.spawn(f); }
                });
                ui.add_space(8.0);
                ui.group(|ui| { ui.set_width(ui.available_width());
                    ui.label(RichText::new(tr(("Join a friend", "Připojit se ke kamarádovi", "友達のゲームに参加する"))).strong());
                    ui.add(egui::TextEdit::singleline(&mut self.code).hint_text(tr(("paste the code from the host here", "sem vlož kód od hostitele", "ホストのコードをここに貼り付け"))).desired_width(f32::INFINITY));
                    if ui.add_enabled(!self.code.trim().is_empty(), egui::Button::new(tr(("Join", "Připojit", "参加")))).clicked() { self.hosting = false; let f = crate::run_join(self.sh.clone(), self.code.clone(), self.name.clone()); self.spawn(f); }
                });
                } }
                if !self.found {
                    ui.colored_label(Color32::ORANGE, tr(("Instinct was not found. Enter the folder that contains instinct.exe:", "Hru Instinct jsem nenašel. Vlož cestu ke složce, kde je instinct.exe:", "Instinctが見つかりません。instinct.exe のあるフォルダーを入力してください：")));
                    if ui.text_edit_singleline(&mut self.dir).changed() && std::path::Path::new(self.dir.trim()).join("instinct.exe").is_file() { let _ = fs::create_dir_all(setup::data_dir()); let _ = fs::write(setup::data_dir().join("game.txt"), self.dir.trim()); self.found = true; }
                }
            } else {
                if !busy.is_empty() { ui.horizontal(|ui| { ui.spinner(); ui.label(&busy); }); }
                if self.hosting && !code.is_empty() {
                    ui.label(tr(("Send this code to your friends:", "Pošli kamarádům tenhle kód:", "このコードを友達に送ってください：")));
                    ui.horizontal(|ui| { ui.monospace(format!("{}…", &code[..code.len().min(24)])); if ui.button(tr(("Copy code", "Zkopírovat kód", "コードをコピー"))).clicked() { ctx.copy_text(code.clone()); } });
                    let n = peers.len() + 1; ui.label(t!("Players: {n} of 4", "Připojeno hráčů: {n} ze 4", "プレイヤー：{n}／4"));
                    if !self.started && ui.button(RichText::new(tr(("Start the game", "Spustit hru", "ゲームを始める"))).strong()).clicked() { self.started = true; self.go.notify_one(); }
                    if !self.started { ui.weak(tr(("Wait until everyone has joined, then start the game.", "Počkej, až se připojí všichni, a pak spusť hru.", "全員が参加してからゲームを始めてください。"))); }
                }
                for p in &peers { ui.label(format!("• {} – {} ms, {}", p.name, p.rtt, if p.direct { tr(("direct", "přímo", "直接")) } else { tr(("through a relay server", "přes přeposílací server", "中継サーバー経由")) })); }
                ui.weak(tr(("Cutscenes: Space = next page, Enter = skip all.", "Cutscény: mezerník = další stránka, Enter = přeskočit celou.", "カットシーン：スペース = 次のページ、Enter = すべて飛ばす。")));
                if ui.button(tr(("Disconnect", "Odpojit", "切断"))).clicked() { if let Some(t) = self.task.take() { t.abort(); } self.sh.with(|s| { s.busy.clear(); s.code.clear(); s.peers.clear(); s.ready = false; }); self.running.store(false, Ordering::Relaxed); }
            }
            ui.separator();
            egui::ScrollArea::vertical().stick_to_bottom(true).auto_shrink([false, false]).show(ui, |ui| for l in &log { ui.label(if l.starts_with("CHYBA") || l.starts_with("ERROR") || l.starts_with("エラー") { RichText::new(l).color(Color32::LIGHT_RED) } else { RichText::new(l) }); });
        });
    }
}
