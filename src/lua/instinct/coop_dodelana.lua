------------------------------------------------------------------------
-- Instinct co-op: "dodelana hra" - obsah, ktery vyvojari udelali, ale do hry
-- uz nedali: nepratele, naboje do kuse, granaty, hudba a zaverecny souboj.
-- Vse pridava server pri vstupu do kapitoly, mapy hry se nemeni.
------------------------------------------------------------------------
local function trener(x, y, z) return {"actor_trener", nil, x, y, z} end
local function vojak(n, x, y, z) return {"actor_sf_soldier", "special_force_0" .. n, x, y, z} end
local KUSE, GRANAT = "ammo_arbalest", "weapon_grenade"
COOP_MAPY = {
	kitchen_full = { e = { trener(2179, -1860, -474), trener(2285, -1041, -630) }, i = { {GRANAT, 3573, 591, 94} } },
	level_domnin_full = { e = { trener(-2416, -3714, -50), trener(-1485, -2761, 459) } },
	urban_full = { e = { vojak(1, 877, 464, 1), vojak(3, -8, -3444, -319) }, i = { {GRANAT, 336, 1313, -597} } },
	urban_part2 = { e = { trener(414, 6926, -3236), trener(266, 4479, -2094) } },
	gen_room_part_01 = { i = { {GRANAT, -979, -1712, -603} } },
	gen_room_part_02 = { e = { trener(-454, -1406, -694) } },
	elev_full = { e = { trener(413, 5261, -2729) } },
	lab_01_part_01 = { e = { trener(3004, -169, -153) } },
	lab_01_part_02 = { i = { {GRANAT, 1725, 3312, -162} } },
	lab_02_full = { e = { trener(-652, -1601, 491) } },
	level_domnin_female_full = { h = {"amb_1", -0.6} },
	storage = { e = { vojak(1, 3131, 1147, -418), vojak(3, -1470, 443, 299) }, i = { {KUSE, -321, 1839, 802}, {GRANAT, -1151, 968, 897} } },
	tunnels = { e = { vojak(1, -10958, -262, 8), vojak(3, -14532, 380, 10), vojak(1, -46112, -6391, 883) }, i = { {GRANAT, -39453, -5068, 213} } },
	vivarium_female_full = { e = { vojak(1, 1822, 5935, 11), vojak(3, 1327, 7452, 11) } },
	out = { e = { vojak(3, -12129, 3722, -1772), vojak(1, -8393, -2092, -1046), vojak(3, -7928, -2640, -997) }, i = { {GRANAT, -3037, -3347, -57} } },
	out_part2 = { e = { vojak(1, -3209, 1085, -965), vojak(3, -2269, -642, -1002) }, h = {"music_move_07_loop", -0.6} },
	dark_genroom_full = { e = { vojak(1, -1493, -1646, -684) }, i = { {KUSE, -2223, 1273, -668}, {GRANAT, -2566, -1277, -671} } },
	dark_kitchen_full = { e = { vojak(3, 2972, -1010, -609), trener(524, -875, -544) }, i = { {KUSE, -436, 254, -44}, {GRANAT, 2486, -152, 177} }, h = {"amb_7", -0.6} },
	silo_full = { e = { trener(3830, -13146, 4088) }, h = {"amb_6", -0.6} },
	final_part_01 = { e = { vojak(1, -4523, 9121, -5833), vojak(3, -5169, 9665, -5833) }, i = { {KUSE, -6532, 8449, -6073}, {GRANAT, -4002, 10936, -5948} } },
	silo_full_part2 = { i = { {GRANAT, 561, -11275, 3738} } },
}
-- hra si drzi odkaz na texty z Lua, nesmi je uklidit
local drz = {}
local ACT = { {"inventory_items", " "}, {"enemies_classes", " "}, {"enemies_objects", "$human_controlled_actors"}, {"enemies_skip_objects", "$ai_controlled_actors"},
	{"custom_idle", "?"}, {"custom_transition_to_alert", "?"}, {"visual_config", "?"}, {"allowed_attacks", " "}, {"disallowed_attacks", " "}, {"bloodmark_effect", "-unknown-"}, {"seek_dist", 15} }

function coop_nepritel(class, model, x, y, z, hp)
	local e = engine.spawn_entity(class)
	for i, v in ipairs(ACT) do e:set_property_value_by_name(v[1], v[2]) end
	if model then
		local rd = model .. "_rd"
		table.insert(drz, rd)
		e:set_property_value_by_name("model_name", model)
		e:set_property_value_by_name("rag_doll_model", rd)
	end
	if hp then e:set_property_value_by_name("health", hp) end
	engine.add_entity_to_world(e)
	e:set_pos({x, y, z + 20})
	-- AI dostavaji postavy jen pri nacteni mapy, pridanym se o ni musi rict
	e:post_load_init()
	return e
end
-- modely jako v mapach hry; vychozi ve skriptech casto neexistuji
local MODEL = { item_medikit = "item_medkit", item_armor_light = "Item_armor", ammo_ak47 = "Ammo_ak47", ammo_hk = "Ammo_HK", ammo_shotgun = "Ammo_shotgun", ammo_arbalest = "item_arrow", weapon_grenade = "grenade" }
local function vec(class, x, y, z)
	local e = engine.spawn_entity(class)
	e:set_property_value_by_name("model_name", MODEL[class])
	if class == "weapon_grenade" then e:set_property_value_by_name("all_ammo", 2) end
	engine.add_entity_to_world(e)
	e:set_pos({x, y, z + 12})
	return e
end
local function hudba(file, vol)
	local e = engine.spawn_entity("SoundSource")
	e:set_property_value_by_name("filename0", file)
	e:set_property_value_by_name("head_mode", true)
	e:set_property_value_by_name("looping", true)
	e:set_property_value_by_name("volume", vol)
	engine.add_entity_to_world(e)
	e:signal("play", nil, {fade_time = 3000})
	return e
end
local function hraci() return engine.get_entities_by_name("$human_controlled_actors") or {} end
local function zprava(n) if coop_c_leva then for i, p in pairs(hraci()) do coop_c_leva(p:get_id(), n, 0, 0) end end end

------------------------------------------------------------------------
-- zaverecny souboj: Subjekt N (nepouzita postava serzanta) v hale pod zebrikem
------------------------------------------------------------------------
local BOSS_HP = 2000			
local function konec(on)
	for i, t in pairs(engine.get_entities_by_name("TRIGGER_The_end") or {}) do t:signal(on and "enable" or "disable", g_world_props) end
end
function coop_boss_start()
	local n = 0
	for i, p in pairs(hraci()) do n = n + 1 end
	konec(false)
	local e = coop_nepritel("actor_sergeant", nil, 0, -9680, 4150)
	e:set_property_value_by_name("walk_forward_speed", 90)
	e:set_property_value_by_name("walk_strafe_speed", 90)
	e.io.m_coop_max = BOSS_HP	-- vic hracu resi mod "obtiznost"
	e:set_health(e.io.m_coop_max)
	e.io.m_coop_faze = 0
	vec("item_medikit", 160, -10250, 4150); vec("item_medikit", -160, -10250, 4150)
	vec("ammo_ak47", 60, -10350, 4150); vec("ammo_hk", -60, -10350, 4150); vec("ammo_shotgun", 0, -10300, 4150); vec("ammo_shotgun", 0, -10380, 4150)
	coop_log("boss: zivoty " .. tostring(e:get_health()))
end
if sv_actor_sergeant then
	local S = sv_actor_sergeant
	S.params.model_variants = {"sergeant_03"}
	-- puvodni utok je na bosse slaby
	for i, a in pairs(S.params.attack_info) do a.damage = 6; a.dispersion = 12; a.dist = 25; a.pause_between_attacks = i == 1 and 1800 or nil end
	local upd, dmg, dead = S.on_update, S.on_damage, S.on_death
	local function boss(self, dt)
		local io, hp, now = self.io, self:get_health(), engine.get_game_time()
		if not io.m_coop_max or hp <= 0 then return end
		if not io.m_coop_vidi then
			local p = self:get_pos()
			for i, h in pairs(hraci()) do local q = h:get_pos()
				if q[2] > -10150 and math.abs(q[3] - p[3]) < 400 then io.m_coop_vidi = true end end
			if io.m_coop_vidi then zprava(10) end
		end
		if io.m_coop_vidi and not io.m_coop_hudba then io.m_coop_hudba = hudba("music_action2_11_loop", -0.3):get_id() end
		-- dve vlny posil, kdyz ztrati tretinu a dve tretiny zivotu
		local f = hp < io.m_coop_max * 0.34 and 2 or hp < io.m_coop_max * 0.67 and 1 or 0
		if f > io.m_coop_faze then
			io.m_coop_faze = io.m_coop_faze + 1
			coop_nepritel("actor_zombie_melee", nil, -237, -9728, 4150); coop_nepritel("actor_zombie_melee", nil, 179, -9725, 4150)
			self:set_property_value_by_name("run_forward_speed", 200 + 50 * io.m_coop_faze)
			zprava(12)
		end
		-- "jeho tkan okamzite regeneruje": kdyz ho chvili nikdo netrefi, leci se, ale jen do hranice posledni vlny
		local cap = io.m_coop_max * (1 - 0.33 * io.m_coop_faze)
		if now - (self.m_coop_hit or 0) > 4000 and hp < cap and now - (self.m_coop_reg or 0) > 500 then
			self.m_coop_reg = now
			self:set_health(math.min(cap, hp + io.m_coop_max * 0.01))
		end
	end
	S.on_update = function(self, dt) upd(self, dt); coop_try("boss", boss, self, dt) end
	S.on_damage = function(self, a, b, c) self.m_coop_hit = engine.get_game_time(); dmg(self, a, b, c) end
	S.on_death = function(self, who)
		if self.io.m_coop_max and not self.io.m_we_dead then coop_try("boss konec", function()
			konec(true); zprava(11)
			local h = self.io.m_coop_hudba and engine.get_entity_by_id(self.io.m_coop_hudba)
			if h then h:signal("stop", nil, {fade_time = 3000}) end
			coop_log("boss: mrtvy")
		end) end
		dead(self, who)
	end
end

------------------------------------------------------------------------
-- rozmisteni: jednou za kapitolu, znacka je u hrace a uklada se s nim
------------------------------------------------------------------------
function coop_dodelana(self)
	local now = engine.get_game_time()
	if now < (self.m_coop_dt or 0) then return end
	self.m_coop_dt = now + 500
	if not coop_opt("dodelana") then return end
	local lv = engine.get_level_name()
	local m = COOP_MAPY[lv]
	if not m then return end
	local ps = hraci()
	for i, p in pairs(ps) do if p.io.m_coop_mapa == lv then self.io.m_coop_mapa = lv end; if p.io.m_coop_boss == lv then self.io.m_coop_boss = lv end end
	if self.io.m_coop_mapa ~= lv then
		self.io.m_coop_mapa = lv
		local n = 0
		for i, e in ipairs(m.e or {}) do coop_try("nepritel " .. lv, function() coop_nepritel(e[1], e[2], e[3], e[4], e[5]); n = n + 1 end) end
		for i, e in ipairs(m.i or {}) do coop_try("vec " .. lv, function() vec(e[1], e[2] + 18, e[3], e[4]); vec(e[1], e[2] - 18, e[3], e[4]); n = n + 1 end) end
		if m.h then coop_try("hudba " .. lv, function() hudba(m.h[1], m.h[2]) end) end
		coop_log("dodelana " .. lv .. ": " .. n)
	end
	if lv == "silo_full_part2" and self.io.m_coop_boss ~= lv then
		local p = self:get_pos()
		if p[2] > -11700 and p[3] > 3950 and p[1] > -700 and p[1] < 700 then self.io.m_coop_boss = lv; coop_try("boss start", coop_boss_start) end
	end
end
for i, c in ipairs({"sv_actor_player_male1", "sv_actor_player_female", "sv_actor_player_male2", "sv_actor_player_male2_zombie"}) do
	local t = _G[c]
	if t then local m = t.action_move; t.action_move = function(self, a, b, d) m(self, a, b, d); coop_try("dodelana", coop_dodelana, self) end end
end
coop_log("coop_dodelana.lua nacteno")
