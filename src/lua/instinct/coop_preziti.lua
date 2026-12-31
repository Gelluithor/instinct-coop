------------------------------------------------------------------------
-- Instinct co-op: PREZITI - vlny nepratel na jedne mape pro 1-4 hrace
-- Mapu preziti_gen vyrabi launcher z puvodni generatorovny (stejna mistnost, jina napln).
------------------------------------------------------------------------
COOP_PREZITI = {
	preziti_gen = {
		start = { -1666, -640, -671 },
		zdroje = { { -2200, 506 }, { -2157, -1717 }, { -735, 414 }, { -1084, -2084 }, { -1523, -1165 }, { -2435, 57 }, { -151, -1891 }, { -2260, -1693 }, { -2204, -160 }, { -2126, -1101 }, { -1762, -2068 }, { -1401, 364 } },
		z = -680,
		-- zasoby: dve mista, aby se o ne hraci neprali
		sklad = { { -1700, -760 }, { -1590, -520 } },
	},
}
local function mapa() return COOP_PREZITI[engine.get_level_name()] end
function coop_preziti_aktivni() return mapa() ~= nil end

-- zacatek jako v jinych mapach hry: kdo je hrac a co ma u sebe
for m in pairs(COOP_PREZITI) do
	COOP_PREZITI[m].vybava = { health = 100, armor = 50, inventory = { { name = "weapon_knife", count = 1 }, { name = "weapon_gun_beretta", count = 1 }, { name = "ammo_beretta", count = 4 } } }
end

-- druhy nepratel: trida, model, od ktere vlny, cena bodu, vaha
local DRUHY = {
	{ "actor_zombie_melee", nil, 1, 100, 5 },
	{ "actor_zombie", nil, 2, 100, 3 },
	{ "actor_soldier", nil, 3, 150, 3 },
	{ "actor_trener", nil, 5, 200, 1 },
	{ "actor_sf_soldier", "special_force_01", 6, 250, 1 },
	{ "actor_sf_soldier", "special_force_03", 7, 250, 1 },
}
local MODELY = { item_medikit = "item_medkit", item_armor_light = "Item_armor", ammo_ak47 = "Ammo_ak47", ammo_hk = "Ammo_HK", ammo_m16 = "Ammo_m16", ammo_shotgun = "Ammo_shotgun", ammo_beretta = "Ammo_beretta", ammo_vintorez = "Ammo_762", weapon_grenade = "grenade",
	weapon_shotgun = "Weapon_Shotgun", weapon_hk = "Weapon_M16", weapon_ak47 = "Weapon_AK", weapon_m16 = "Weapon_M16", weapon_vintorez = "Weapon_Vintorez" }
-- nove zbrane: po ktere vlne, jmeno na obrazovku
local ZBRANE = { [1] = { "weapon_shotgun", "{SHOTGUN|BROKOVNICE|ショットガン}" }, [3] = { "weapon_hk", "HK G36" }, [5] = { "weapon_ak47", "AK-47" }, [7] = { "weapon_m16", "M4A1" }, [9] = { "weapon_vintorez", "VINTOREZ" } }
local NABOJE = { { 1, "ammo_beretta" }, { 1, "ammo_shotgun" }, { 3, "ammo_hk" }, { 5, "ammo_ak47" }, { 7, "ammo_m16" }, { 9, "ammo_vintorez" } }
local PAUZA, PRVNI = 22000, 12000

local S = nil
local function vypis(druh, cas, t) coop_c_atext(0, druh, cas, t) end
local function ticho() vypis(1, 0, " ") end

local function vec(class, x, y, z)
	local e = engine.spawn_entity(class)
	if MODELY[class] then e:set_property_value_by_name("model_name", MODELY[class]) end
	if class == "weapon_grenade" then e:set_property_value_by_name("all_ammo", 2)
	elseif e.m_clip_size then e:set_property_value_by_name("loaded_ammo", e.m_clip_size) end
	engine.add_entity_to_world(e)
	e:set_pos({ x, y, z })
	return e
end
-- zasoby na zem do krouzku kolem obou mist
local function zasoby(m, n, hracu)
	local t = {}
	for i = 1, hracu do table.insert(t, "item_medikit") end
	if n > 0 then table.insert(t, "item_medikit") end
	if n - math.floor(n / 2) * 2 == 0 then for i = 1, hracu do table.insert(t, "item_armor_light") end end
	for i, a in ipairs(NABOJE) do
		if n >= a[1] then for k = 1, hracu do table.insert(t, a[2]); if a[2] ~= "ammo_vintorez" then table.insert(t, a[2]) end end end
	end
	if n >= 2 then for i = 1, hracu do table.insert(t, "weapon_grenade") end end
	local z = ZBRANE[n]
	if z then for i = 1, hracu do table.insert(t, 1, z[1]) end end
	local kde = {}
	for i, c in ipairs(t) do
		local s = m.sklad[i - math.floor((i - 1) / 2) * 2]
		kde[s] = (kde[s] or 0) + 1
		local k = kde[s] - 1
		local u, r = k * 1.047, 34 + math.floor(k / 6) * 26
		coop_try("zasoby", function() table.insert(S.veci, { e = vec(c, s[1] + math.cos(u) * r, s[2] + math.sin(u) * r, m.z + 14), n = n, c = c }) end)
	end
	-- ze zeme nesmi byt smetiste: naboje a lekarnicky, ktere nikdo nesebral tri vlny, zmizi (zbrane ne)
	local zustane, pryc = {}, 0
	for i, v in ipairs(S.veci) do
		if v.e.io == nil or v.e.m_coop_vzato or string.find(v.c, "^weapon") then
		elseif n - v.n >= 3 then pryc = pryc + 1; coop_try("vec pryc", function() engine.destroy_entity(v.e) end)
		else table.insert(zustane, v) end
	end
	S.veci = zustane
	coop_log("preziti: na zemi " .. table.getn(zustane) .. " veci, uklizeno " .. pryc)
	for i, s in ipairs(m.sklad) do coop_c_aznacka(i - 1, 6, 0, s[1], s[2], m.z + 30) end
	return z and z[2]
end

local function vyber(n)
	local soucet = 0
	for i, d in ipairs(DRUHY) do if n >= d[3] then soucet = soucet + d[5] end end
	local r = math.random() * soucet
	for i, d in ipairs(DRUHY) do if n >= d[3] then r = r - d[5]; if r <= 0 then return d end end end
	return DRUHY[1]
end
-- kde se objevit: daleko od hracu a mimo jejich dohled
local function misto(m, ps)
	local nej, kdo = -1, nil
	for i, s in ipairs(m.zdroje) do
		local d = 100000
		for j, p in ipairs(ps) do
			local q = p:get_pos()
			local x, y = q[1] - s[1], q[2] - s[2]
			local v = math.sqrt(x * x + y * y)
			if v < 1500 and v > 1 then
				-- pred ocima hrace jen kdyz je to hodne daleko
				local sm = p:get_view_dir()
				if (-x * sm[1] - y * sm[2]) / v > 0.5 then v = v * 0.45 end
			end
			if v < d then d = v end
		end
		if d > 420 then d = 600 + math.random(0, 700) + math.min(d, 1200) * 0.3 end
		if S.posl == i then d = d * 0.5 end
		if d > nej then nej = d; kdo = i end
	end
	S.posl = kdo
	return m.zdroje[kdo]
end
local function pridej(m, ps, boss)
	local d = boss and { "actor_sergeant", nil, 0, 1500 } or vyber(S.vlna)
	local s = misto(m, ps)
	local e = coop_nepritel(d[1], d[2], s[1] + math.random(-20, 20), s[2] + math.random(-20, 20), m.z)
	if boss then e:set_property_value_by_name("walk_forward_speed", 90); e:set_property_value_by_name("run_forward_speed", 220); e:set_health(500 + 60 * S.vlna) end
	if S.vlna > 6 and not boss then e:set_health(e:get_health() * (1 + math.min(1, (S.vlna - 6) * 0.08))) end
	e.m_coop_body = d[4]
	table.insert(S.zivi, { e = e, t = engine.get_game_time(), p = e:get_pos() })
end
local function mrtvy(e) return e.io == nil or e.io.m_we_dead == true or e:is_dead() end

function coop_preziti_zabil(e, p)
	if not S or not mapa() then return end
	S.skore = S.skore + (e.m_coop_body or 100) + (e.m_coop_hlava and 50 or 0)
end
local function rekord() return coop_c_rekord and coop_c_rekord(S.skore) or S.skore end

local function zacni(self, m)
	S = { vlna = 0, faze = "pauza", do_ = engine.get_game_time() + PRVNI, zivi = {}, tela = {}, veci = {}, fronta = 0, skore = 0 }
	if coop_c_stattab then coop_c_stattab(engine.get_level_name(), -2, "") end
	-- nacteni ulozene hry uprostred vlny: vlna se hraje znovu
	if self.io.m_coop_vlna then
		S.vlna = self.io.m_coop_vlna - 1; S.skore = self.io.m_coop_skore or 0
		for i, e in pairs(engine.get_entities_by_name("$ai_controlled_actors") or {}) do if e.is_dead and e ~= self and not mrtvy(e) then engine.destroy_entity(e) end end
	else zasoby(m, 0, table.getn(coop_players())) end
	vypis(0, 60, "{SURVIVAL|PŘEŽITÍ|サバイバル}\n{Grab supplies, the first wave is coming|Seber zásoby, první vlna je za chvíli|物資を集めろ。まもなく最初の波が来る}")
	coop_log("preziti: start, vlna " .. S.vlna)
end

local function krok(self)
	local m = mapa()
	if not m or not coop_c_atext then return end
	local now = engine.get_game_time()
	if not S or S.lv ~= g_world_props then
		if self:get_health() <= 0 then return end
		zacni(self, m); S.lv = g_world_props
	end
	if S.konec or now < (S.dalsi or 0) and S.dalsi - now < 1000 then return end
	S.dalsi = now + 250
	local ps, stoji = coop_players(), {}
	for i, p in ipairs(ps) do if p:get_health() > 0 and not p.m_coop_lezi then table.insert(stoji, p) end end
	local n = table.getn(ps)
	if table.getn(stoji) == 0 then return end
	if S.faze == "pauza" then
		local zb = math.ceil((S.do_ - now) / 1000)
		if zb ~= S.zb then S.zb = zb; if zb > 0 then vypis(1, 15, "{NEXT WAVE IN|DALŠÍ VLNA ZA|次の波まで} " .. zb .. "     {SCORE|SKÓRE|スコア} " .. S.skore) end end
		if now >= S.do_ then
			S.vlna = S.vlna + 1; S.faze = "boj"
			for i, p in ipairs(ps) do p.io.m_coop_vlna = S.vlna; p.io.m_coop_skore = S.skore end
			S.boss = S.vlna - math.floor(S.vlna / 10) * 10 == 0
			S.fronta = math.floor((4 + 2 * S.vlna) * (0.65 + 0.35 * n) * (coop_stupen and ({ 1, 1.15, 1.35 })[coop_stupen()] or 1))
			S.max = math.min(5 + math.floor(S.vlna / 2) + n, 11)
			S.pristi = now + 1200; S.ukaz = nil
			vypis(0, 35, "{WAVE|VLNA|ウェーブ} " .. S.vlna .. (S.boss and "\n{This one is not just anybody|Tohle nebude jen tak někdo|今度の相手は手強いぞ}" or ""))
			coop_log("preziti: vlna " .. S.vlna .. " nepratel " .. S.fronta)
			if S.boss then coop_try("boss", pridej, m, stoji, true) end
		end
		return
	end
	-- boj: kdo zije, kdo se zasekl
	local z = {}
	for i, r in ipairs(S.zivi) do
		if mrtvy(r.e) then table.insert(S.tela, { e = r.e, t = now })
		else
			table.insert(z, r)
			if now - r.t > 14000 then
				local q = r.e:get_pos()
				local blizko = false
				for j, p in ipairs(stoji) do if utils.vec3_dist_sqrt(q, p:get_pos()) < 700 * 700 then blizko = true end end
				if not blizko and utils.vec3_dist_sqrt(q, r.p) < 150 * 150 then local s = misto(m, stoji); r.e:set_pos({ s[1], s[2], m.z + 20 }); q = { s[1], s[2], m.z }; coop_log("preziti: zaseknuty presunut") end
				r.t = now; r.p = q
			end
		end
	end
	S.zivi = z
	-- tela jen poslednich par, at se nehromadi
	while table.getn(S.tela) > 9 or (S.tela[1] and now - S.tela[1].t > 45000) do
		local t = table.remove(S.tela, 1)
		coop_try("telo pryc", function() engine.destroy_entity(t.e) end)
	end
	local zivych = table.getn(z)
	if S.fronta > 0 and zivych < S.max and now >= S.pristi then
		S.fronta = S.fronta - 1; S.pristi = now + math.max(500, 1700 - 90 * S.vlna)
		coop_try("nepritel", pridej, m, stoji); zivych = table.getn(S.zivi)
	end
	-- nepratele o hracich vedi: jdou po nich, i kdyz je nevidi
	if now >= (S.volej or 0) then
		S.volej = now + 2500
		for i, r in ipairs(S.zivi) do
			local nej, kdo = 1000000000, nil
			for j, p in ipairs(stoji) do local d = utils.vec3_dist_sqrt(r.e:get_pos(), p:get_pos()); if d < nej then nej = d; kdo = p end end
			if kdo then S.kdo = kdo end
		end
		for j, p in ipairs(stoji) do coop_try("volani", function() engine.broadcast_ai_sound_event(p, p, p:get_pos(), 4, 60, AI_SOUND_DANGER) end) end
	end
	local zb = zivych + S.fronta
	if zb == 0 then
		S.skore = S.skore + 250 * S.vlna
		local r = rekord()
		S.faze = "pauza"; S.do_ = now + PAUZA; S.zb = nil
		local nova = zasoby(m, S.vlna, n)
		vypis(0, 45, "{WAVE|VLNA|ウェーブ} " .. S.vlna .. " {SURVIVED|PŘEŽITA|突破}\n" .. (nova and ("{New weapon|Nová zbraň|新しい武器}: " .. nova) or "{Supplies are at the markers|Zásoby jsou na značkách|物資はマーカーの場所にある}"))
		if coop_c_stattab then coop_c_stattab(engine.get_level_name(), 0, "{SURVIVAL|PŘEŽITÍ|サバイバル}") end
		for i, p in ipairs(ps) do p.io.m_coop_skore = S.skore end
		coop_log("preziti: vlna " .. S.vlna .. " hotova, skore " .. S.skore)
		return
	end
	local u = "{WAVE|VLNA|ウェーブ} " .. S.vlna .. "     {LEFT|ZBÝVÁ|残り} " .. zb .. "     {SCORE|SKÓRE|スコア} " .. S.skore
	if u ~= S.ukaz or now > (S.ukaz_t or 0) then S.ukaz = u; S.ukaz_t = now + 3000; vypis(1, 60, u) end
end

function coop_preziti_zbyva() if mapa() and S and S.faze == "boj" then return S.fronta else return 0 end end
for c, t in pairs(_G) do
	if type(c) == "string" and type(t) == "table" and (string.find(c, "^sv_ammo_") or string.find(c, "^sv_item_")) and type(t.on_take) == "function" then
		local vzit = t.on_take
		t.on_take = function(self, kdo) self.m_coop_vzato = true; vzit(self, kdo) end
	end
end
-- jen pro zkousky: zkrati cekani
function coop_preziti_test(ms, v) if S and v and S.vlna < v then S.vlna = v end; if S and S.faze == "pauza" and S.do_ - engine.get_game_time() > ms then S.do_ = engine.get_game_time() + ms end; if S then S.pristi = math.min(S.pristi or 0, engine.get_game_time() + 100) end end

for i, c in ipairs({ "sv_actor_player", "sv_actor_player_male1", "sv_actor_player_female", "sv_actor_player_male2", "sv_actor_player_male2_zombie" }) do
	local t = _G[c]
	if t then
		local u, d, vyb = t.on_update, t.on_death, t.init_inventory
		if vyb then t.init_inventory = function(self) local m = mapa(); if m then self.spawn_props = m.vybava end; vyb(self) end end
		t.on_update = function(self, dt) u(self, dt); if mapa() and coop_players()[1] == self then coop_try("preziti", krok, self) end end
		t.on_death = function(self)
			d(self)
			if S and not S.konec and mapa() and self:get_health() <= 0 and not self.m_coop_lezi then
				S.konec = true
				coop_try("preziti konec", function()
					local r = rekord()
					ticho()
					vypis(0, 120, "{GAME OVER|KONEC|ゲームオーバー}\n{Wave|Vlna|ウェーブ} " .. S.vlna .. "   {Score|Skóre|スコア} " .. S.skore .. "   {Best|Rekord|最高記録} " .. r)
					if coop_c_stattab then coop_c_stattab(engine.get_level_name(), 160, "{SURVIVAL|PŘEŽITÍ|サバイバル}") end
					coop_log("preziti: konec, vlna " .. S.vlna .. " skore " .. S.skore .. " rekord " .. r)
				end)
			end
		end
	end
end
coop_log("coop_preziti.lua nacteno")
