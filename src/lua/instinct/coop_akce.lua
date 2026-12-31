------------------------------------------------------------------------
-- Instinct co-op: uder zbrani, znacky pro spoluhrace, vyklaneni a statistiky
------------------------------------------------------------------------
local function hraci() return engine.get_entities_by_name("$human_controlled_actors") or {} end
local function poradi(self) for i, p in ipairs(coop_players()) do if p == self then return i - 1 end end; return 0 end

-- nejblizsi vec nebo nepritel u paprsku pohledu
local function u_paprsku(self, t, od, sm, dal, uhel)
	local nej, kdo = uhel, nil
	for i, e in pairs(t) do
		if e ~= self and e.get_pos and not (e.is_dead and e:is_dead()) then
			local p = e:get_pos()
			local x, y, z = p[1] - od[1], p[2] - od[2], p[3] + (e.is_dead and 45 or 0) - od[3]
			local l = x * sm[1] + y * sm[2] + z * sm[3]
			if l > 20 and l < dal + 30 then
				local dx, dy, dz = x - sm[1] * l, y - sm[2] * l, z - sm[3] * l
				local o = math.sqrt(dx * dx + dy * dy + dz * dz)
				local mez = o / (l + 200)
				if o < 45 + l * uhel and mez < nej and (not e.is_dead or self:is_object_visible(e, 90)) then nej = mez; kdo = e end
			end
		end
	end
	return kdo
end

COOP_ZN_VECI = { { "item_medikit", 4 }, { "item_armor", 3 }, { "item_armor_light", 3 }, { "item_armor_heavy", 3 }, { "ammo_ak47", 3 }, { "ammo_hk", 3 }, { "ammo_m16", 3 }, { "ammo_shotgun", 3 }, { "ammo_beretta", 3 }, { "ammo_vintorez", 3 }, { "ammo_arbalest", 3 }, { "ammo_chaingun", 3 }, { "weapon_grenade", 3 } }
local function znacka(self)
	local d, x, y, z = coop_c_bod(self:get_id())
	if d < 0 then return end
	local od, sm = self:get_view_pos(), self:get_view_dir()
	local n = poradi(self)
	local e = u_paprsku(self, engine.get_entities_by_name("$ai_controlled_actors") or {}, od, sm, d, 0.09)
	if e then coop_c_aznacka(n, 2, e:get_id(), x, y, z); return end
	for i, v in ipairs(COOP_ZN_VECI) do
		local t = engine.get_entities_by_classname and engine.get_entities_by_classname(v[1]) or {}
		local w = u_paprsku(self, t, od, sm, d, 0.07)
		if w then local p = w:get_pos(); coop_c_aznacka(n, v[2], 0, p[1], p[2], p[3] + 14); return end
	end
	coop_c_aznacka(n, 1, 0, x, y, z)
end

------------------------------------------------------------------------
-- uder pazbou: jde kdykoli, i pri prebijeni; zasah prijde az s rozmachem
------------------------------------------------------------------------
-- dosah pro hru je v metrech, hledani cile v jednotkach (64 = metr)
COOP_UDER = { sila = 60, impuls = 1.5, dosah = 2.1, hledat = 135, cas = 130, znovu = 600 }
local function uder(self, now)
	local w = self.m_coop_weapon
	if not w or self.m_coop_lezi or self:get_health() <= 0 or now - (self.m_coop_ud or -10000) < COOP_UDER.znovu then return end
	self.m_coop_ud = now; self.m_coop_ud_c = now + COOP_UDER.cas
	coop_c_uder(self:get_id())
	self.m_coop_ud_s = self.m_coop_ud_s or self:read_sound({ snd = "wpn_knife_attack1_start" }, true, 0, 1, 1, SND_MAX_DISTANCE)
	if self.m_coop_ud_s then self:play_sound(self.m_coop_ud_s, self:get_id(), false, true) end
end
local function uder_zasah(self)
	self.m_coop_ud_c = nil
	local w = self.m_coop_weapon
	if not w or self:get_health() <= 0 then return end
	local od, sm, nej, x, y, z = self:get_view_pos(), self:get_view_dir(), 0.55, nil, nil, nil
	for i, e in pairs(engine.get_entities_by_name("$ai_controlled_actors") or {}) do
		if e.is_dead and not e:is_dead() then
			local p = e:get_pos()
			local dx, dy = p[1] - od[1], p[2] - od[2]
			local v = math.sqrt(dx * dx + dy * dy)
			local vys = e.get_view_pos and e:get_view_pos()[3] - 14 or p[3] + 45
			if v < COOP_UDER.hledat and v > 1 and math.abs(vys - od[3]) < 110 then
				local h = math.sqrt(sm[1] * sm[1] + sm[2] * sm[2]) + 0.001
				local k = (dx * sm[1] + dy * sm[2]) / v / h
				if k > nej then nej = k; local dz = vys - od[3]; local l = math.sqrt(v * v + dz * dz); x, y, z = dx / l, dy / l, dz / l end
			end
		end
	end
	if x and coop_c_smer then coop_c_smer(self:get_id(), x, y, z, 1) end
	local ok, r = pcall(w.fire_trace, w, COOP_UDER.sila, g_damage_type.KNOCK, COOP_UDER.impuls, COOP_UDER.dosah, COOP_UDER.dosah, 3, 0)
	if coop_c_smer then coop_c_smer(self:get_id(), 0, 0, 0, 0) end
	if not ok then coop_log("CHYBA uder: " .. tostring(r)) end
end

------------------------------------------------------------------------
-- statistiky: pocty drzi ogg.dll, aby prezily zmenu kapitoly
-- 0 zabiti, 1 vystrely, 2 zasahy, 3 hlava, 4 oziveni, 5 pady, 6 uderem
------------------------------------------------------------------------
function coop_stat(id, co, n) if coop_c_stat and type(id) == "number" then coop_c_stat(id, co, n or 1) end end
local function hrac_id(who) for i, p in pairs(hraci()) do if p:get_id() == who then return p end end end

local function akce(self, dt)
	if not coop_c_akce then return end
	local id, now = self:get_id(), engine.get_game_time()
	self.is_player_akce = true
	coop_try("tabulka", coop_tabulka)
	local v = coop_c_akce(id)
	local ce = math.floor(v / 16); v = v - ce * 16; if ce == 1 and coop_cesta then coop_try("cesta", coop_cesta, self) end
	local na = math.floor(v / 4); v = v - na * 4
	if v >= 2 then v = v - 2; if coop_opt("znacky") and not self.m_coop_lezi then coop_try("znacky", znacka, self) end end
	if v == 1 and coop_opt("uder") then coop_try("uder", uder, self, now) end
	if self.m_coop_ud_c and now >= self.m_coop_ud_c then coop_try("uder zasah", uder_zasah, self) end
	-- vyklaneni: jen vestoje nebo v drepu na zemi, ne pri sprintu
	local bhv = self:get_behavior_state()
	if na ~= 0 and (not coop_opt("vyklon") or self.m_coop_sprint or self.m_coop_slide or self.m_coop_skok or self.m_coop_lezi or bhv == BHV_JUMP or bhv == BHV_FALL or self:get_health() <= 0) then na = 0 end
	if na ~= 0 or self.m_coop_na then
		local x = coop_c_naklon(id, na)
		self.m_coop_na = na ~= 0 or nil
		if na == 0 then self.m_coop_na_k = 20 end
	elseif self.m_coop_na_k then
		self.m_coop_na_k = self.m_coop_na_k > 1 and self.m_coop_na_k - 1 or nil
		coop_c_naklon(id, 0)
	end
end
for i, c in ipairs({ "sv_actor_player", "sv_actor_player_male1", "sv_actor_player_female", "sv_actor_player_male2", "sv_actor_player_male2_zombie" }) do
	local t = _G[c]
	if t then local u = t.on_update; t.on_update = function(self, dt) u(self, dt); coop_try("akce", akce, self, dt) end end
end

-- vystrely: jeden vystrel brokovnice ma vic broku, proto se zasah pocita jednou za vystrel
local function vystrel(w) local o = w:get_owner(); if o and o.m_coop_vs == nil then o.m_coop_vs = 0 end; if o and o.is_player_akce then o.m_coop_vs = o.m_coop_vs + 1; coop_stat(o:get_id(), 1) end end
coop_vystrel = vystrel
if sv_weapon_firearm then
	local stare = sv_weapon_firearm.on_enter_fire_finish
	local nove = function(self) stare(self); coop_try("vystrel", vystrel, self) end
	for n, t in pairs(_G) do
		if type(n) == "string" and type(t) == "table" and string.find(n, "^sv_weapon_") and t.on_enter_fire_finish == stare then t.on_enter_fire_finish = nove end
	end
end

------------------------------------------------------------------------
-- zasahy: kdo trefil a kam, silnejsi reakce, zpomaleni po poslednim nepriteli
------------------------------------------------------------------------
-- hlava: strela (primka pohledu strelce) prosla kolem oci cile
local function do_hlavy(p, cil)
	if not cil.get_view_pos then return false end
	local od, sm, h = p:get_view_pos(), p:get_view_dir(), cil:get_view_pos()
	local x, y, z = h[1] - od[1], h[2] - od[2], h[3] - od[3]
	local l = x * sm[1] + y * sm[2] + z * sm[3]
	if l < 0 then return false end
	local dx, dy, dz = x - sm[1] * l, y - sm[2] * l, z - sm[3] * l
	return dx * dx + dy * dy + dz * dz < 13 * 13
end
local function posledni(self, p)
	local pos, zbyva = p:get_pos(), coop_preziti_zbyva and coop_preziti_zbyva() or 0
	for i, e in pairs(engine.get_entities_by_name("$ai_controlled_actors") or {}) do
		if e ~= self and e.is_dead and not e:is_dead() and e:get_health() > 0 and utils.vec3_dist_sqrt(pos, e:get_pos()) < 1500 * 1500 then zbyva = zbyva + 1 end
	end
	return zbyva == 0
end
local function zasah(self, a, typ, who, smrt)
	local p = hrac_id(who)
	if not p or p == self then return end
	local now, knock = engine.get_game_time(), typ == g_damage_type.KNOCK
	if smrt then
		if self.m_coop_mrtvy then return end
		self.m_coop_mrtvy = true
		coop_stat(who, 0)
		if self.m_coop_hlava then coop_stat(who, 3) end
		if coop_preziti_zabil then coop_preziti_zabil(self, p) end
		p.m_coop_zab = (p.m_coop_zab and now - p.m_coop_zab_t < 20000 and p.m_coop_zab or 0) + 1; p.m_coop_zab_t = now
		if coop_opt("zasahy") and p.m_coop_zab >= 2 and coop_c_finale and posledni(self, p) then p.m_coop_zab = 0; coop_c_finale(650); coop_log("zasahy: posledni nepritel") end
		return
	end
	if not self.m_coop_typ then self.m_coop_typ = true; coop_log("ZASAH a " .. tostring(a) .. " typ " .. tostring(typ) .. " strela " .. tostring(g_damage_type.GUNSHOT) .. " vs " .. tostring(p.m_coop_vs)) end
	if not knock and typ == g_damage_type.GUNSHOT then
		if p.m_coop_vs_z ~= p.m_coop_vs then p.m_coop_vs_z = p.m_coop_vs; coop_stat(who, 2) end
		self.m_coop_hlava = do_hlavy(p, self)
	else self.m_coop_hlava = nil end
end
-- velka rana (uder, hlava, brokovnice zblizka) nepritele zarazi i uprostred utoku
local function reakce(self, a, typ, who)
	if not coop_opt("zasahy") or self:is_dead() or self:get_health() <= 0 or not self.pain_state or not hrac_id(who) then return end
	local v = self.state_visual_info and self.state_visual_info["pain"]
	if v == nil or v.without_anims == true then return end
	local now = engine.get_game_time()
	self.m_coop_rana = (now - (self.m_coop_rana_t or -1000) < 120 and self.m_coop_rana or 0) + a; self.m_coop_rana_t = now
	if now - (self.m_coop_zar or -10000) < 1400 then return end
	if typ == g_damage_type.KNOCK or self.m_coop_hlava or self.m_coop_rana >= 40 then
		local b = self:get_behavior_state()
		if b == BHV_WALK or b == BHV_STAND then self.m_coop_zar = now; self.m_ai_sound_activator = who; self:change_fsm_state(self.body_fsm, self.pain_state, true) end
	end
end
for c, t in pairs(_G) do
	if type(c) == "string" and type(t) == "table" and string.find(c, "^sv_actor_") and not string.find(c, "player") and type(t.on_damage) == "function" and type(t.on_death) == "function" then
		local velky = string.find(c, "sergeant") or string.find(c, "turret") or string.find(c, "rat")
		local dmg, die = t.on_damage, t.on_death
		t.on_damage = function(self, a, b, who)
			if a and a > 0 and not self:is_dead() then coop_try("zasah", function() zasah(self, a, b, who) end) end
			dmg(self, a, b, who)
			if a and a > 0 and not velky then coop_try("reakce", function() reakce(self, a, b, who) end) end
		end
		t.on_death = function(self, who) coop_try("smrt", function() zasah(self, 0, nil, who, true) end); die(self, who) end
	end
end

------------------------------------------------------------------------
-- tabulka: po zmene kapitoly sama, jinak pri drzeni Tab
------------------------------------------------------------------------
local tab_t, tab_ukaz = 0, nil
local function tabulka()
	if not coop_c_stattab or not coop_opt("statistiky") then return end
	local now, lv = engine.get_game_time(), engine.get_level_name()
	if now < tab_t and tab_t - now < 10000 then return end
	tab_t = now + 1000
	if coop_preziti_aktivni and coop_preziti_aktivni() then coop_c_stattab(lv, 0, "{SURVIVAL|PŘEŽITÍ|サバイバル}"); return end
	local r = coop_c_stattab(lv, 0, "{STATISTICS|STATISTIKY|統計}")
	if r == 1 then
		-- nejdriv ukazat minulou kapitolu, pak zacit od nuly
		tab_ukaz = (tab_ukaz or 0) + 1
		if tab_ukaz >= 3 then coop_c_stattab(lv, 9, "{PREVIOUS CHAPTER|MINULÁ KAPITOLA|前の章}"); coop_c_stattab(lv, -1, ""); tab_ukaz = nil; tab_t = now + 9500 end
	elseif r == 2 then coop_c_stattab(lv, -1, "") end
end
coop_tabulka = tabulka
coop_log("coop_akce.lua nacteno")
