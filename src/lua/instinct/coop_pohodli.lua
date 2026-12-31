------------------------------------------------------------------------
-- Instinct co-op: start vedle sebe, cesta k cili, automaticke ukladani, smer zasahu, titulky, obtiznost
------------------------------------------------------------------------
include("coop_cile.lua");
include("coop_titulky.lua");
local function hraci() return engine.get_entities_by_name("$human_controlled_actors") or {} end
local function zivi() return coop_players() or {} end

------------------------------------------------------------------------
-- obtiznost: 1 lehka, 2 normalni, 3 tezka (hra: 1 EASY, 0 NORMAL, 2 HARD)
------------------------------------------------------------------------
local stupen_hra = { 1, 0, 2 }
function coop_stupen() return coop_c_optn and coop_c_optn("stupen", 1) or 1 end
local function obtiznost()
	local n = stupen_hra[coop_stupen()] or 1
	if engine.get_var("g_diff_level") ~= n then engine.set_var("g_diff_level", n); coop_log("obtiznost hry " .. tostring(engine.get_var("g_diff_level"))) end
end

------------------------------------------------------------------------
-- start vedle sebe: nikdo nesmi stat v druhem hraci
------------------------------------------------------------------------
function coop_vedle(kdo, u, n, zem)
	local x, y = coop_c_misto(u:get_id(), n)
	local tm = u:get_tm()
	if x then
		local p = u:get_pos()
		if coop_c_num then coop_log("start: hrac vedle spoluhrace o " .. math.floor(x - p[1]) .. " " .. math.floor(y - p[2])) end
		tm[4] = x; tm[8] = y
	end
	if zem then tm[12] = zem end
	u:send_event(kdo, EVENT_SET_POS, tm)
	return x ~= nil
end
function coop_rozestav(t)
	local prvni = t[1]
	if not prvni or not coop_c_misto then return end
	-- kapitola bez vlastniho startu (pokracovani predchozi) da hrace do bodu 0,0,0, treba deset metru nad podlahu
	local o, zem = prvni:get_pos(), nil
	if math.abs(o[1]) + math.abs(o[2]) + math.abs(o[3]) < 5 then
		local x, y, z = coop_c_misto(prvni:get_id(), -1)
		if z and o[3] - z > 60 then zem = z + 4; local tm = prvni:get_tm(); tm[12] = zem; prvni:send_event(prvni, EVENT_SET_POS, tm); coop_log("start: spusten na podlahu " .. math.floor(z)) end
	end
	for i, p in ipairs(t) do
		if i > 1 then
			local a = p:get_pos()
			local blizko, daleko = false, utils.vec3_dist_sqrt(a, prvni:get_pos()) > 100 * 100
			for j = 1, i - 1 do if utils.vec3_dist_sqrt(a, t[j]:get_pos()) < 50 * 50 then blizko = true end end
			if blizko or daleko then coop_vedle(p, prvni, i - 1, zem) end
		end
	end
end

------------------------------------------------------------------------
-- kam jit: zadost klavesou, chvili se obnovuje, aby znacka sla pred hracem
------------------------------------------------------------------------
local function zamcene(m)
	coop_c_dvere(0)
	local t = {}
	for i, n in ipairs(m[4]) do
		for j, d in pairs(engine.get_entities_by_name(n) or {}) do
			if d.get_property_value_by_name and d:get_property_value_by_name("is_locked") == true and table.getn(t) < 96 then
				local p = d:get_pos()
				table.insert(t, n)
				coop_c_dvere(table.getn(t), p[1], p[2], p[3])
			end
		end
	end
	return t
end
local function cesta(self, now)
	local lv, id = engine.get_level_name(), self:get_id()
	local m = COOP_CILE[lv]
	if not m then
		self.m_coop_ce = nil
		coop_c_atext(id, 0, 22, coop_preziti_aktivni and coop_preziti_aktivni() and " \n{Just survive here|Tady jen přežij|ここでは生き残るだけだ}" or " \n{I do not know the way here|Tady cestu neznám|ここでは道がわからない}")
		return
	end
	local dv = zamcene(m)
	local nej
	for i, c in ipairs(m[2]) do
		local me, ce, kt, x, y, z = coop_c_cesta(m[1], id, c[1], c[2], c[3])
		if me >= 0 and (not nej or ce < nej[2]) then nej = { me, ce, kt, x, y, z, 7 } end
	end
	if not nej then self.m_coop_ce = nil; coop_c_atext(id, 0, 22, " \n{I do not know the way from here|Cestu odsud neznám|ここからの道がわからない}"); return end
	-- v ceste jsou zamcene dvere: nejdriv k tomu, co je otevira
	local byl = {}
	for k = 1, 4 do
		local d = nej[3] > 0 and dv[nej[3]]
		local o = d and m[3][d]
		if not o then break end
		local dal
		for i, u in ipairs(o) do
			if not byl[u[1]] then
				local e = engine.get_entities_by_name(u[1])
				local tl = type(e) == "table" and next(e) ~= nil
				if tl then
					local me, ce, kt, x, y, z = coop_c_cesta(m[1], id, u[2], u[3], u[4])
					if me >= 0 and dv[kt] ~= d and (not dal or ce < dal[2]) then dal = { me, ce, kt, x, y, z, string.find(string.lower(u[1]), "trigger") and 7 or 8, u[1] } end
				end
			end
		end
		if not dal then break end
		byl[dal[8]] = true
		nej = dal
	end
	if coop_c_num then COOP_TEST_CESTA = nej; COOP_TEST_DV = dv end
	coop_c_cznacka(id, nej[7], nej[1], nej[4], nej[5], nej[6])
	if coop_c_num then coop_log("cesta " .. lv .. ": " .. math.floor(nej[1]) .. " m, typ " .. nej[7] .. ", zamcenych " .. table.getn(dv) .. ", bod " .. math.floor(nej[4]) .. " " .. math.floor(nej[5]) .. " " .. math.floor(nej[6])) end
end
function coop_cesta(self)
	if not coop_opt("cesta") or not coop_c_cesta then return end
	self.m_coop_ce = engine.get_game_time() + 12000; self.m_coop_ce_t = 0
end
local function cesta_krok(self, now)
	if not self.m_coop_ce or now < self.m_coop_ce_t then return end
	if now > self.m_coop_ce or self:get_health() <= 0 or self.m_coop_lezi then self.m_coop_ce = nil; return end
	self.m_coop_ce_t = now + 1000
	coop_try("cesta", cesta, self, now)
end

------------------------------------------------------------------------
-- automaticke ukladani, jen kdyz je klid
------------------------------------------------------------------------
COOP_UKLADAT = 240000
local ul_dalsi, ul_mapa, ul_po
local function klid(now)
	for i, p in ipairs(zivi()) do
		if p:get_health() <= 0 or p.m_coop_lezi or p.m_coop_skok or now - (p.m_coop_zas or -100000) < 10000 then return false end
		local b = p:get_behavior_state()
		if b == BHV_JUMP or b == BHV_FALL then return false end
		if p.m_coop_vs ~= p.m_coop_ul_vs then p.m_coop_ul_vs = p.m_coop_vs; return false end
		local q = p:get_pos()
		for j, e in pairs(engine.get_entities_by_name("$ai_controlled_actors") or {}) do
			if e.is_dead and not e:is_dead() and e:get_health() > 0 and true then
				-- spici nepratele za zdi nevadi, jen ti na dohled nebo ti, co se poblizku hybou
				local ep = e:get_pos()
				local v = utils.vec3_dist_sqrt(q, ep)
				if v < 2200 * 2200 and p:is_object_visible(e, 360) then return false end
				if v < 700 * 700 then
					local o = e.m_coop_ulp
					e.m_coop_ulp = ep
					if not o or utils.vec3_dist_sqrt(o, ep) > 12 * 12 then return false end
				end
			end
		end
	end
	return zivi()[1] ~= nil
end
local function ukladani(now)
	local lv = engine.get_level_name()
	if ul_po and now >= ul_po then
		ul_po = nil
		local s = coop_c_ulozeno(1)
		if s >= 0 then coop_log("ulozeni: automaticka pozice " .. s) else coop_log("ulozeni: hra nic neulozila") end
	end
	if ul_mapa ~= lv or not ul_dalsi or ul_dalsi - now > COOP_UKLADAT + 1000 then ul_mapa = lv; ul_dalsi = now + COOP_UKLADAT * 0.5; return end
	if now < ul_dalsi then return end
	if not COOP_CILE[lv] or not coop_opt("ukladat") or not klid(now) then ul_dalsi = now + 4000; return end
	ul_dalsi = now + COOP_UKLADAT
	coop_c_ulozeno(0)
	ul_po = now + 4000
	g_world_props:signal("autosave")
end

------------------------------------------------------------------------
-- titulky: vola je rozhovor (coroutines_prototypes.lua) ve chvili, kdy pusti zvuk
------------------------------------------------------------------------
local ti
function coop_titulky(zvuk)
	local t = COOP_TITULKY[zvuk]
	if not t or not coop_c_titulek then return end
	ti = { t = t, od = engine.get_game_time(), i = 1 }
	coop_log("titulky " .. zvuk)
end
local function titulky(now)
	if not ti then return end
	local r = ti.t[ti.i]
	if not r or now < ti.od - 100 or now > ti.od + 300000 then ti = nil; return end
	if now >= ti.od + r[3] then coop_c_titulek(r[1], r[2], r[4]); ti.i = ti.i + 1 end
end

------------------------------------------------------------------------
-- spolecny krok a smer zasahu
------------------------------------------------------------------------
local krok_t, vter_t = -1, 0
-- kdo se objevi v druhem hraci (start mapy, pozdejsi pripojeni), postavi se vedle nej
local function pristani(self, now)
	self.m_coop_pr = self.m_coop_pr or now
	if now - self.m_coop_pr < 400 then return end
	self.m_coop_pr_hot = true
	if self:get_health() <= 0 or self.m_coop_lezi then return end
	local a = self:get_pos()
	for i, p in ipairs(zivi()) do
		if p == self then return end
		if utils.vec3_dist_sqrt(a, p:get_pos()) < 40 * 40 then coop_vedle(self, p, i); return end
	end
end
local function krok(self)
	local now = engine.get_game_time()
	cesta_krok(self, now)
	if not self.m_coop_pr_hot then coop_try("start", pristani, self, now) end
	if now == krok_t then return end
	krok_t = now
	coop_try("titulky", titulky, now)
	if now < vter_t and vter_t - now < 2000 then return end
	vter_t = now + 1000
	coop_try("obtiznost", obtiznost)
	coop_try("ukladani", ukladani, now)
end
local function odkud(self, a, typ, who)
	self.m_coop_zas = engine.get_game_time()
	if not a or a <= 0 or type(who) ~= "number" or who == self:get_id() or not coop_c_odkud then return end
	local e = engine.get_entity_by_id and engine.get_entity_by_id(who)
	if not e or not e.get_pos then
		for i, x in pairs(engine.get_entities_by_name("$ai_controlled_actors") or {}) do if x:get_id() == who then e = x end end
		for i, x in pairs(hraci()) do if x:get_id() == who then e = x end end
	end
	if not e or not e.get_pos then return end
	local p = e:get_pos()
	coop_c_odkud(self:get_id(), p[1], p[2], p[3], a)
	if coop_c_num then coop_log("odkud " .. tostring(a) .. " typ " .. tostring(typ)) end
end
for i, c in ipairs({ "sv_actor_player", "sv_actor_player_male1", "sv_actor_player_female", "sv_actor_player_male2", "sv_actor_player_male2_zombie" }) do
	local t = _G[c]
	if t then
		local u, d = t.on_update, t.on_damage
		t.on_update = function(self, dt) u(self, dt); coop_try("pohodli", krok, self) end
		t.on_damage = function(self, a, b, who) coop_try("odkud", function() odkud(self, a, b, who) end); if d then d(self, a, b, who) end end
	end
end
coop_log("coop_pohodli.lua nacteno")
