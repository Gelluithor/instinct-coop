------------------------------------------------------------------------
-- Instinct co-op: volitelne mody (sprint, skluz, dve zbrane, mireni, AI)
-- Nacita se az po vsech skriptech hry a jen obaluje jejich tridy.
-- Zapnuti ridi hostitel (coop.cfg z launcheru) pres coop_c_opt.
------------------------------------------------------------------------
function coop_opt(n) return coop_c_opt ~= nil and coop_c_opt(n) == 1 end
function coop_log(s) if coop_c_log then coop_c_log(s) end end
-- chyba v modu nesmi shodit hru: zapsat a pokracovat
coop_failed = {}
function coop_try(name, f, a, b, c)
	local ok, r = pcall(f, a, b, c)
	if ok then return r end
	coop_failed[name] = (coop_failed[name] or 0) + 1
	if coop_failed[name] <= 3 then coop_log("CHYBA " .. name .. ": " .. tostring(r)) end
	return nil
end

------------------------------------------------------------------------
-- hraci: sprint (SHIFT), skluz (sprint + drep), prepnuti dvou zbrani (Q)
------------------------------------------------------------------------
COOP_SPRINT_K = 2.1
COOP_TAKT_K = 2.6		-- takticky sprint (dvakrat rychle SHIFT): rychlejsi, zbran zvednuta hlavni nahoru, vic bere dech
COOP_SLIDE_TIME = 850
COOP_SLIDE_FROM = 2.5
COOP_SLIDE_TO = 0.7

function coop_move(self)
	local now = engine.get_game_time()
	local w = self.m_coop_weapon
	if w ~= self.m_coop_ohlas and coop_c_zbran then self.m_coop_ohlas = w; coop_c_zbran(self:get_id(), (w and w:get_id()) or 0) end
	local bhv = self:get_behavior_state()
	local air = (bhv == BHV_JUMP or bhv == BHV_FALL)
	local run = self:get_property_value(self.run_forward_speed_prop)
	-- dve zbrane
	if deceleration == 1 and self.m_coop_q ~= 1 then
		if w and w.coop_toggle_dual then w:coop_toggle_dual() elseif coop_opt("dual") and coop_c_leva then coop_c_leva(self:get_id(), 8, 0, 0) end
	end
	self.m_coop_q = deceleration
	-- sprint
	local zoomed = w and (w.m_is_zoomed or w.m_coop_want_zoom)
	local sprint = coop_opt("sprint") and acceleration == 1 and forward == 1 and backward ~= 1 and down ~= 1 and not zoomed and not self.m_coop_tired
	if acceleration == 1 and self.m_coop_acc ~= 1 then
		if now - (self.m_coop_acc_t or -10000) < 400 then self.m_coop_takt_chci = true end
		self.m_coop_acc_t = now
	elseif acceleration ~= 1 then self.m_coop_takt_chci = nil end
	-- dvojite tuknuti rozpoznane primo u hrace (po siti se muze slit v jedno)
	if coop_c_taktz and coop_c_taktz(self:get_id()) == 1 then self.m_coop_takt_z = now end
	if self.m_coop_takt_z and now - self.m_coop_takt_z > 700 then self.m_coop_takt_z = nil end
	if self.m_coop_takt_z and acceleration == 1 then self.m_coop_takt_chci = true end
	self.m_coop_acc = acceleration
	if self.m_coop_b1 or zoomed or (self.m_coop_dech or 100) < 30 or (w and w.reload_state and w:get_cur_fsm_state(w.main_fsm) == w.reload_state) then self.m_coop_takt_chci = nil; self.m_coop_takt_z = nil end
	self.m_coop_takt = sprint and self.m_coop_takt_chci and not self.m_coop_slide and not self.m_coop_skok
	if sprint then
		self:set_walk_speed(self.m_coop_takt and math.floor(run * COOP_TAKT_K) or run * COOP_SPRINT_K)
		self.m_acceleration = 1
	elseif acceleration == 1 and coop_opt("sprint") then
		self.m_acceleration = 1
	elseif zoomed and not (w.class_name == "weapon_vintorez") then
		self:set_walk_speed(run * 0.6)
	end
	-- skluz: drep behem behu
	local rise = (down == 1 and self.m_coop_down ~= 1)
	if rise and coop_opt("skluz") and self.m_coop_sprint_t and now - self.m_coop_sprint_t < 250 and not air
		and self:get_real_speed() > run * 0.8 and now - (self.m_coop_slide_end or -10000) > 400 then
		self.m_coop_slide = now
		if coop_c_let then coop_c_let(self:get_id(), 17) end
	end
	self.m_coop_down = down
	if self.m_coop_slide then
		local t = (now - self.m_coop_slide) / COOP_SLIDE_TIME
		if t >= 1 or t < 0 or (self.m_need_jump == 1 and t > 0.15) then
			self.m_coop_slide = nil
			self.m_coop_slide_end = now
			if coop_c_let then coop_c_let(self:get_id(), 0) end
		else
			local v = run * (COOP_SLIDE_FROM + (COOP_SLIDE_TO - COOP_SLIDE_FROM) * t)
			-- zlomek .4375 je znacka pro ogg.dll, aby rychlost platila i v drepu
			self:set_walk_speed(math.floor(v) + 0.4375)
			self:set_behavior_move(1, 0, 0, 0, 0, 1)
		end
	end
	self.m_coop_sprint = sprint and self:get_real_speed() > run * 0.5
	-- bez modu sprint staci ke skluzu obycejny beh
	if self.m_coop_sprint or (not coop_opt("sprint") and forward == 1 and down ~= 1) then self.m_coop_sprint_t = now end
end

------------------------------------------------------------------------
-- skok stranou (V): odraz ve smeru chuze, ve vzduchu se da volne mirit a strilet, dopad do drepu s doskluzem
------------------------------------------------------------------------
COOP_SKOK_K = 2.5
function coop_skok(self)
	if not coop_c_skok then return end
	local now, bhv = engine.get_game_time(), self:get_behavior_state()
	local air = (bhv == BHV_JUMP or bhv == BHV_FALL)
	local run = self:get_property_value(self.run_forward_speed_prop)
	local s = self.m_coop_skok
	if not s then
		if coop_c_skok(self:get_id()) ~= 1 or not coop_opt("skok") then return end
		if air or self.m_coop_lezi or self:get_health() <= 0 or now - (self.m_coop_skok_end or -10000) < 450 or (bhv ~= BHV_WALK and bhv ~= BHV_STAND and bhv ~= BHV_SIT and bhv ~= BHV_CREEP) then return end
		local d = self.m_coop_dir or { 1, 0, 0, 0 }
		if d[1] ~= 1 and d[2] ~= 1 and d[3] ~= 1 and d[4] ~= 1 then d = { 1, 0, 0, 0 } end
		s = { t = now, d = { d[1], d[2], d[3], d[4] }, f = 0 }
		self.m_coop_skok = s
		self.m_coop_slide = nil
		coop_c_zpomal(1)
		if coop_c_let then local b = 0; for i = 1, 4 do if d[i] == 1 then b = b + ({ 1, 2, 4, 8 })[i] end end; coop_c_let(self:get_id(), b) end
		if coop_c_leva then coop_c_leva(self:get_id(), 19, (d[3] == 1 and 1) or (d[4] == 1 and 2) or 0, 0) end
	end
	local d = s.d
	if s.f == 0 then
		-- odraz: fyzika si smer a rychlost vezme v okamziku vyskoku
		if air then s.f = 1; s.a = now
		elseif now - s.t > 500 then s.f = 3
		else
			self:set_walk_speed(math.floor(run * COOP_SKOK_K) + 0.3125)
			self:set_behavior_move(d[1], d[2], d[3], d[4], 1, 0)
			return
		end
	end
	if s.f == 1 then
		if not air and now - s.a > 60 then s.f = 2; s.l = now
			coop_c_zpomal(0)
			if coop_c_leva then coop_c_leva(self:get_id(), 19, 3, 0); if coop_c_let then coop_c_let(self:get_id(), 0) end end
		else self:set_behavior_move(d[1], d[2], d[3], d[4], 0, 0); return end
	end
	if s.f == 2 then
		local t = (now - s.l) / 420
		if t < 1 and not air then
			self:set_walk_speed(math.floor(run * (1.5 - t)) + 0.4375)
			self:set_behavior_move(d[1], d[2], d[3], d[4], 0, 1)
			return
		end
		s.f = 4
	end
	if s.f == 3 then coop_c_zpomal(0); if coop_c_leva then coop_c_leva(self:get_id(), 19, 3, 0); if coop_c_let then coop_c_let(self:get_id(), 0) end end end
	self.m_coop_skok = nil
	self.m_coop_skok_end = now
	self:set_walk_speed(run)
	self:set_behavior_move(0, 0, 0, 0, 0, 0)
end

-- dva dily kapitol nemaji v mape zacatek hrace: hra ceka polohu z konce predchoziho dilu. Pri primem spusteni z launcheru
-- by hrac zacal na 0,0 (v laboratori mimo mapu a propadl by se), proto se postavi tam, kudy se do dilu prichazi
COOP_ZACATEK = { lab_01_part_02 = { 3012, 1016, -91 }, gen_room_part_02 = { -102, -1772, -589 }, preziti_gen = { -1666, -640, -660 } }
function coop_zacatek(self)
	if self.m_coop_zac then return end
	self.m_coop_zac = 1
	local z = COOP_ZACATEK[engine.get_level_name()]
	if not z then return end
	local p = self:get_pos()
	if math.abs(p[1]) > 150 or math.abs(p[2]) > 150 then return end
	coop_log("zacatek dilu: " .. math.floor(p[1]) .. " " .. math.floor(p[2]) .. " -> " .. z[1] .. " " .. z[2])
	self:set_pos({ z[1] + p[1], z[2] + p[2], z[3] })
end

function coop_stamina(self, dt)
	if not coop_opt("sprint") then return end
	local s = self.m_coop_dech or 100
	if self.m_coop_sprint then
		s = s - dt / ((self.m_coop_takt and 45) or 70)
		if s <= 0 then s = 0; self.m_coop_tired = true end
	else
		s = s + dt / 45
		if s > 100 then s = 100 end
		if s > 30 then self.m_coop_tired = nil end
	end
	self.m_coop_dech = s
	local q = math.floor(s / 4) * 4
	local tk = (self.m_coop_takt and self.m_coop_sprint and 1) or 0
	if (q ~= self.m_coop_dech_q or tk ~= self.m_coop_takt_q) and coop_c_dech then self.m_coop_dech_q = q; self.m_coop_takt_q = tk; coop_c_dech(self:get_id(), q, tk) end
end

-- ve zpomalenem case se hrac hybe rychleji nez zbytek sveta (zlomky .4375 a .3125 jsou znacky skluzu a skoku, musi zustat).
-- set_walk_speed pridava engine az hotovemu objektu, proto se obaluje u kazdeho hrace zvlast
function coop_speed(self)
	local f = self.set_walk_speed
	self.m_coop_sws = f
	self.set_walk_speed = function(me, v)
		local k = coop_c_zkrok and coop_opt("zpomal") and coop_c_zkrok() or 1
		if k > 1 then
			local z = v - math.floor(v)
			if z == 0.4375 then v = math.floor(v * k) + z elseif z ~= 0.3125 then v = v * k end
		end
		f(me, v)
	end
end

for i, c in ipairs({ "actor_player", "actor_player_male1", "actor_player_male2", "actor_player_female", "actor_player_male2_zombie" }) do
	local t = _G["sv_" .. c]
	if t then
		local move, upd = t.action_move, t.on_update
		t.action_move = function(self, id, ip, op) if not self.m_coop_sws then coop_try("rychlost", coop_speed, self) end; move(self, id, ip, op); coop_try("tlacitka", coop_buttons, self)
			self.m_coop_dir = { forward, backward, left, right }
			if self.m_coop_skok then coop_try("skok", coop_skok, self) else coop_try("pohyb", coop_move, self) end
		end
		t.on_update = function(self, dt) upd(self, dt); coop_try("zacatek", coop_zacatek, self); coop_try("tlacitka", coop_buttons, self); coop_try("skok", coop_skok, self); coop_try("dech", coop_stamina, self, dt) end
	end
end

------------------------------------------------------------------------
-- zbrane: mireni pres miridla (prave tlacitko, drzet) a dve zbrane
------------------------------------------------------------------------
-- pos = posun, rot = otoceni (stupne: nahoru, doleva, naklon) zbrane pred kamerou pri mireni
COOP_ADS = {
	weapon_gun_beretta	= { fov = 66, pos = { -30.79, 9.43, 0.00 }, rot = { -1.02, -10.34, 0.00 }, liska = { pos = { -30.49, 9.43, 0.00 }, rot = { -1.02, -10.34, 0.00 } },
		female = { pos = { -30.79, 10.07, 0.00 }, rot = { -1.42, -11.23, 0.00 } },
		male2 = { pos = { -19.47, 5.45, 20.00 }, rot = { -0.46, -5.92, -22.00 } } },
	weapon_hk			= { fov = 58, pos = { -32.31, 9.34, 7.89 }, rot = { 0.83, -6.59, 0.00 },
		female = { pos = { -32.94, 9.44, 7.83 }, rot = { 0.77, -6.68, 0.00 } },
		male2 = { pos = { -20.39, 1.76, 8.00 }, rot = { -1.55, -2.26, -4.00 } } },
	weapon_ak47			= { fov = 58, pos = { -26.07, 12.27, 7.96 }, rot = { -0.77, -3.66, 0.00 },
		male2 = { pos = { -18.79, 6.27, 8.07 }, rot = { -2.27, -0.14, -8.00 } } },
	weapon_m16			= { fov = 55, pos = { -25.31, 5.90, -0.03 }, rot = { 1.32, -3.99, 0.00 },
		male2 = { pos = { -27.52, -4.23, 0.00 }, rot = { 0.02, -4.07, -5.00 } } },
}
COOP_DUAL_RELOAD = 1700
COOP_ZOOM_TIME = 170

-- citlivost mysi je vec pocitace, u ktereho hrac sedi; puvodne ji server menil hostiteli za vsechny
if engine.mouse_set_sensetivity_scale then engine.mouse_set_sensetivity_scale = function() end end
function coop_my_weapon(w)
	local me = engine.get_actor_player and engine.get_actor_player()
	return me ~= nil and me:get_current_holdable() == w
end
function coop_sens(w, v) if coop_c_sens and coop_my_weapon(w) then coop_c_sens(v) end end

-- matice T pro projekci: otoceni a posun podle miry k (0 = u boku, 1 = miridla)
function coop_view_matrix(a, k)
	local p, y, r = math.rad(a.rot[1] * k), math.rad(a.rot[2] * k), math.rad(a.rot[3] * k)
	local cp, sp, cy, sy, cr, sr = math.cos(p), math.sin(p), math.cos(y), math.sin(y), math.cos(r), math.sin(r)
	coop_c_pm(cy*cr + sy*sp*sr, -cy*sr + sy*sp*cr, sy*cp, a.pos[1] * k,
		cp*sr, cp*cr, -sp, a.pos[2] * k,
		-sy*cr + cy*sp*sr, sy*sr + cy*sp*cr, cy*cp, a.pos[3] * k)
end
function coop_first_person(w, model, k, left, fov)
	local r = w.fp_model_render_params
	local a = COOP_ADS[w.class_name]
	-- Liska drzi zbrane jinak nez ostatni a jako zombie zase jinak (male2 = zombie, liska = clovek)
	if a then
		local pn = w:get_cur_player_name() or ""
		if pn == "male2_zombie" then a = a.male2 elseif pn == "male2" and a.liska then a = a.liska elseif pn == "female" and a.female then a = a.female end
	end
	if a and k > 0 and coop_c_pm then coop_view_matrix(a, k) end
	-- zaporny uhel i pomer stran = zrcadlovy obraz (leva ruka)
	local s = left and -1 or 1
	w:set_model_first_person(model, (fov or w.m_model_fov) * s, r.depth_near, r.depth_far, r.aspect * s, r.z_near, r.z_far)
end

local function copy_states(t)
	local d = t.states_design
	if d == nil or d["idle_zoomed"] then return end
	-- pri mireni zbran jen lehce dycha, jinak miridla ujizdeji od mista zasahu
	d["idle_zoomed"] = { utils.clone(d["idle"][1]) }
	d["idle_zoomed"][1].anim_speed = 0.12
	d["fire_finish_zoomed"] = utils.clone(d["fire_finish"])
end

-- modely pro dve zbrane: ruce jen s pravou pazi (soubory coop1_* vyrabi launcher z puvodnich modelu);
-- leva zbran je zrcadlovy obraz. Kazda zbran ma modely vsech ctyr typu, vzdy ve stejnem poradi, at cisla sedi u vsech hracu
COOP_TYPES = { "weapon_gun_beretta", "weapon_hk", "weapon_ak47", "weapon_m16" }
COOP_CHARS = { "male1", "male2", "male2_zombie", "female" }
COOP_ANIMS = { "show", "hide", "idle", "fire_finish" }
local function wrap_common(t, name)
	copy_states(t)
	local init, anims = t.on_init, t.add_animations
	t.on_init = function(self)
		init(self)
		self.m_d_hands, self.m_d_fp, self.m_d_snd, self.m_d_anim = {}, {}, {}, {}
		local have = {}
		local function add(m)
			if have[m] == nil then have[m] = self:add_model(m, true) end
			return have[m]
		end
		for i, tn in ipairs(COOP_TYPES) do
			local d = _G[tn]
			self.m_d_hands[tn], self.m_d_fp[tn], self.m_d_snd[tn], self.m_d_anim[tn] = {}, {}, {}, {}
			for j, pn in ipairs(COOP_CHARS) do
				local v = d.m_models_names[pn]
				self.m_d_hands[tn][pn] = add("coop1_" .. v[1])
				if tn ~= name then self.m_d_fp[tn][pn] = add(v[2]) end
			end
			for j, st in ipairs({ "show", "hide", "reload", "fire_finish" }) do
				self.m_d_snd[tn][st] = {}
				for k, w in ipairs(d.states_design[st]) do
					if w.snd then table.insert(self.m_d_snd[tn][st], self:read_sound(w, true, 0, 1, 1, SND_MAX_DISTANCE)) end
				end
			end
		end
	end
	t.add_animations = function(self, pn)
		anims(self, pn)
		for i, tn in ipairs(COOP_TYPES) do
			for j, st in ipairs(COOP_ANIMS) do
				local w = _G[tn].states_design[st][1]
				local pb, sp, bi = w.anim_playback or ANIM_PB_ONCE, w.anim_speed or 1, w.anim_blend_in_time
				local a = { self:add_animation(self.m_d_hands[tn][pn], w.anim, pb, sp, "", bi, nil) }
				if tn ~= name then a[2] = self:add_animation(self.m_d_fp[tn][pn], w.anim, pb, sp, "", bi, nil) end
				self.m_d_anim[tn][st] = a
			end
		end
	end
end

local function d_play(self, tn, st)
	local a = self.m_d_anim and self.m_d_anim[tn] and self.m_d_anim[tn][st]
	if not a then return 0 end
	self:play_animation(a[1])
	if a[2] then self:play_animation(a[2]) end
	return self:get_animation_length_speed(a[1])
end
local function d_sound(self, tn, st)
	local s, o = self.m_d_snd[tn][st], self:get_owner()
	local n = table.getn(s)
	if n > 0 and o then self:play_sound(s[math.random(1, n)], o:get_id(), false, true) end
end
local function left_show(self, on)
	local pn, tn = self:get_cur_player_name(), self.m_l_type
	if pn and tn then self:hide_model(self.m_d_hands[tn][pn], not on); self:hide_model(self.m_d_fp[tn][pn], not on) end
end
-- pravou zbran drzi pri dvou zbranich jen prava ruka
local function right_one(self, on)
	local pn = self:get_cur_player_name()
	if not pn then return end
	self:hide_model(self.m_model_hands[pn], on)
	self:hide_model(self.m_d_hands[self.class_name][pn], not on)
end
-- takticky sprint: zbran nese jen prava ruka, leva pumpuje mimo obraz
local function takt_ruka(self, dt)
	if self.m_coop_dual then self.m_tk = nil; return end
	local o = self:get_owner()
	if o and o.m_coop_takt and o.m_coop_sprint and self:get_cur_fsm_state(self.main_fsm) == self.idle_state and not self.m_is_zoomed then
		self.m_tk = (self.m_tk or 0) + dt
		if self.m_tk >= 110 and not self.m_tk_on then self.m_tk_on = true; d_play(self, self.class_name, "idle"); right_one(self, true) end
	else
		self.m_tk = nil
		if self.m_tk_on then self.m_tk_on = nil; right_one(self, false) end
	end
end
local function left_hud(self, off)
	local o, w = self:get_owner(), self.m_l_weapon
	local typ, a, b = 0, 0, 0
	if not off and w then
		for i, tn in ipairs(COOP_TYPES) do if tn == self.m_l_type then typ = i end end
		a, b = w:get_property_value(w.m_loaded_ammo_prop), w:get_property_value(w.m_all_ammo_prop)
	end
	local key = typ * 1000000 + a * 1000 + b
	if o and coop_c_leva and key ~= self.m_l_hud then self.m_l_hud = key; coop_c_leva(o:get_id(), typ, a, b) end
end
local function left_off(self)
	left_show(self, false)
	left_hud(self, true)
	self.m_coop_dual = nil
	self.m_l_state = nil
	self.m_l_hold = nil
	self.m_l_weapon = nil
	self.m_l_type = nil
end
-- zbran v leve ruce musi hrac porad mit
local function left_ok(self)
	local w, o = self.m_l_weapon, self:get_owner()
	if not w or not o then return false end
	local ok, r = pcall(function() return w:get_owner() == o end)
	return ok and r
end
-- vsechny strelne zbrane, ktere hrac opravdu ma; prvni ta, kterou drzel naposledy
local function other_guns(self)
	local o, r = self:get_owner(), {}
	if not o then return r end
	for i, slot in pairs(g_weapon_slots) do
		local ws = o:get_all_from_inventory(slot)
		if type(ws) == "table" then
			for j, w in pairs(ws) do
				if w ~= self and COOP_ADS[w.class_name] and w.class_name ~= self.class_name then
					if w.class_name == o.m_coop_last then table.insert(r, 1, w) else table.insert(r, w) end
				end
			end
		end
	end
	return r
end
local function left_take(self, w)
	self.m_l_weapon, self.m_l_type = w, w.class_name
	w:calc_ammo_count()
	left_show(self, true)
	self.m_l_state = "show"
	self.m_l_anim_t = d_play(self, self.m_l_type, "show")
	d_sound(self, self.m_l_type, "show")
	self.m_l_wait = self.m_l_anim_t
end
local function left_reload(self)
	local w = self.m_l_weapon
	if not w or self.m_l_state == "hide" or self.m_l_state == "reload" or self.m_l_state == "show" or not w:can_reload() then return end
	self.m_l_state = "reload"
	self.m_l_hold = nil
	self.m_l_anim_t = d_play(self, self.m_l_type, "hide")
	self.m_l_wait = COOP_DUAL_RELOAD
	self.m_l_hidden = nil
	d_sound(self, self.m_l_type, "reload")
end
local function left_fire(self)
	local st = self:get_cur_fsm_state(self.main_fsm)
	local w, tn = self.m_l_weapon, self.m_l_type
	if st == self.hide_state or st == self.hidden_state or self.m_l_state == "reload" or self.m_l_state == "show" or self.m_l_state == "hide" then return end
	if not w:can_fire() then self.m_l_hold = nil; left_reload(self); return end
	local dmin, dmax = w.m_bullet_dist or w.m_bullet_min_dist, w.m_bullet_dist or w.m_bullet_max_dist
	for i = 1, w.m_bullets_in_shot do
		self:fire_trace(w.m_bullet_damage, g_damage_type.GUNSHOT, w.m_bullet_impulse, dmin, dmax, w.m_shot_disp * 1.3, w.m_shot_recoil * 0.8)
	end
	w:set_property_value(w.m_loaded_ammo_prop, w:get_property_value(w.m_loaded_ammo_prop) - w.m_ammo_for_shot)
	if coop_vystrel then coop_try("vystrel", coop_vystrel, self) end
	self.m_l_anim_t = d_play(self, tn, "fire_finish")
	d_sound(self, tn, "fire_finish")
	self.m_l_effect = self.m_l_effect or {}
	if self.m_l_effect[tn] == nil and w.m_shot_effect_name then
		self.m_l_effect[tn] = self:create_effect(self:add_effect_template(w.m_shot_effect_name), self.m_d_fp[tn][self:get_cur_player_name()], w.m_shot_point_name)
	end
	if self.m_l_effect[tn] and self.m_l_effect[tn] ~= -1 then self:reset_effect(self.m_l_effect[tn]) end
	self.m_l_state = "fire_finish"
	self.m_l_wait = w.m_shot_time or w.fire_finish_interruption_time or 185
end
local function left_update(self, dt)
	if self.m_coop_want_dual then
		if engine.get_game_time() - self.m_coop_want_dual > 1500 then self.m_coop_want_dual = nil
		elseif self:get_cur_fsm_state(self.main_fsm) == self.idle_state and not self.m_is_zoomed then self:coop_toggle_dual() end
	end
	if not self.m_coop_dual then return end
	if not left_ok(self) then left_off(self); right_one(self, false); return end
	self.m_l_wait = (self.m_l_wait or 0) - dt
	self.m_l_anim_t = (self.m_l_anim_t or 0) - dt
	left_hud(self)
	if self.m_l_state == "hide" then
		if self.m_l_anim_t <= 0 then
			local nxt = self.m_l_next
			self.m_l_next = nil
			left_show(self, false)
			if nxt then left_take(self, nxt); return end
			left_off(self)
			right_one(self, false)
			-- hrac uz drzi mireni
			if self.m_coop_want_zoom and self:get_cur_fsm_state(self.main_fsm) == self.idle_state then self:change_fsm_state(self.main_fsm, self.zoom_in_state, true) end
		end
		return
	end
	if self.m_l_state == "reload" then
		-- jedna ruka zasobnik nevymeni: zbran jde dolu z obrazu, dobije se a vrati se
		if self.m_l_anim_t <= 0 and not self.m_l_hidden then self.m_l_hidden = true; left_show(self, false) end
		if self.m_l_wait <= 0 then
			self.m_l_weapon:reload_ammo()
			left_show(self, true)
			self.m_l_state = "show"
			self.m_l_anim_t = d_play(self, self.m_l_type, "show")
			self.m_l_wait = self.m_l_anim_t
		end
		return
	end
	if self.m_l_hold and self.m_l_weapon.m_shot_time and self.m_l_wait <= 0 then left_fire(self) end
	if self.m_l_state ~= "idle" and self.m_l_anim_t <= 0 then d_play(self, self.m_l_type, "idle"); self.m_l_state = "idle" end
end

-- Q: vzit do leve ruky dalsi zbran, kterou hrac ma; po posledni ji schovat
local function toggle_dual(self)
	if not coop_opt("dual") or not self:get_cur_player_name() then return end
	if self.m_coop_dual then
		if self.m_l_state == "hide" or self.m_l_state == "reload" then return end
		local nxt, found = nil, nil
		for i, w in ipairs(other_guns(self)) do
			if found and not nxt then nxt = w end
			if w == self.m_l_weapon then found = true end
		end
		self.m_l_next = nxt
		self.m_l_state = "hide"
		self.m_l_hold = nil
		self.m_l_anim_t = d_play(self, self.m_l_type, "hide")
		return
	end
	if self:get_cur_fsm_state(self.main_fsm) ~= self.idle_state or self.m_is_zoomed then
		-- zbran ma jeste praci (strili, vraci se z mireni): zapamatovat a vzit druhou hned potom
		self.m_coop_want_dual = engine.get_game_time()
		return
	end
	self.m_coop_want_dual = nil
	local g = other_guns(self)
	if g[1] == nil then
		local o = self:get_owner()
		if o and coop_c_leva then coop_c_leva(o:get_id(), 9, 0, 0) end
		return
	end
	self.m_coop_dual = true
	self.m_l_hud = nil
	right_one(self, true)
	d_play(self, self.class_name, "idle")
	left_take(self, g[1])
end

-- stisky mysi primo z prikazu hrace (hra je pri dvou stisknutych tlacitkach ztraci)
function coop_buttons(self)
	if not coop_c_btn or not (coop_opt("mireni") or coop_opt("dual")) then return end
	local id, w = self:get_id(), self.m_coop_weapon
	for i = 1, 32 do
		local e = coop_c_btn(id)
		if e == 0 then return end
		if e == 1 then self.m_coop_b1 = true elseif e == 2 then self.m_coop_b1 = nil end
		if w and w.coop_own_buttons and w:get_cur_fsm_state(w.main_fsm) ~= w.hidden_state then
			if e == 1 then w:event_lever1_down() elseif e == 2 then w:event_lever1_up() elseif e == 3 then w:event_lever2_down() else w:event_lever2_up() end
		end
	end
end

local function wrap_sv(t, name)
	wrap_common(t, name)
	local a = COOP_ADS[name]
	t.m_zoomed_fov = a.fov
	t.m_shot_disp_zoomed = t.m_shot_disp * 0.35
	t.m_shot_recoil_zoomed = t.m_shot_recoil * 0.75
	t.coop_own_buttons = true

	local ev = t.on_event
	t.on_event = function(self, id, e)
		if coop_c_btn and (coop_opt("mireni") or coop_opt("dual")) and (id == EVENT_LEVER1_DOWN or id == EVENT_LEVER1_UP or id == EVENT_LEVER2_DOWN or id == EVENT_LEVER2_UP) then return end
		if id == EVENT_RELOAD and self.m_coop_dual then coop_try("leva zbran", left_reload, self) end
		ev(self, id, e)
	end
	-- strelba: stisk behem prechodu do mireni a zpet se provede hned po nem
	local down = t.event_lever1_down
	t.event_lever1_down = function(self)
		local st = self:get_cur_fsm_state(self.main_fsm)
		self.m_coop_fire = nil
		if st == self.zoom_in_state or st == self.zoom_out_state then self.m_coop_fire = engine.get_game_time(); return end
		if st == self.fire_finish_state and self:can_fire() and self.fire_finish_interruption_time and self:get_cur_fsm_state_time(self.main_fsm) < self.fire_finish_interruption_time then
			self.m_coop_fire = engine.get_game_time(); return
		end
		down(self)
	end
	local function late_fire(self)
		if not self.m_coop_fire then return end
		local st, o = self:get_cur_fsm_state(self.main_fsm), self:get_owner()
		if engine.get_game_time() - self.m_coop_fire > 600 then self.m_coop_fire = nil; return end
		if st == self.idle_state or (st == self.fire_finish_state and self.fire_finish_interruption_time and self:get_cur_fsm_state_time(self.main_fsm) >= self.fire_finish_interruption_time) then
			self.m_coop_fire = nil
			down(self)
			if not (o and o.m_coop_b1) then self:event_lever1_up() end
		end
	end
	t.event_lever2_down = function(self)
		if self.m_coop_dual then
			if self.m_l_state == "hide" and not self.m_l_next then self.m_coop_want_zoom = coop_opt("mireni") or nil end
			if self.m_l_state ~= "hide" and self.m_l_state ~= "show" and self.m_l_state ~= "reload" then
				self.m_l_hold = true
				if (self.m_l_wait or 0) <= 0 then coop_try("leva zbran", left_fire, self) end
			end
			return
		end
		if not coop_opt("mireni") then return end
		self.m_coop_want_zoom = true
		local st = self:get_cur_fsm_state(self.main_fsm)
		if not self.m_is_zoomed and (st == self.idle_state or st == self.fire_finish_state) then self:change_fsm_state(self.main_fsm, self.zoom_in_state, true) end
	end
	t.event_lever2_up = function(self)
		self.m_l_hold = nil
		self.m_coop_want_zoom = nil
		local st = self:get_cur_fsm_state(self.main_fsm)
		if self.m_is_zoomed and (st == self.idle_state or st == self.fire_finish_state) then self:change_fsm_state(self.main_fsm, self.zoom_out_state, true) end
	end
	-- drzena spoust: automat po prechodu strili dal
	local function zoom_start(self, fov)
		self:set_camera_fov(fov, COOP_ZOOM_TIME)
		self:set_fsm_update_time(self.main_fsm, COOP_ZOOM_TIME)
		local o = self:get_owner()
		if self.m_shot_time and o and o.m_coop_b1 then self.m_coop_fire = engine.get_game_time() end
		self.m_need_switch_to_idle = false
		self.m_need_to_stop_firing = false
	end
	t.on_enter_zoom_in = function(self) zoom_start(self, self.m_zoomed_fov) end
	t.on_enter_zoom_out = function(self) zoom_start(self, self.m_normal_fov) end
	-- po prebiti nebo strelbe srovnat skutecny stav s tim, zda hrac tlacitko drzi
	local enter_idle = t.on_enter_idle
	t.on_enter_idle = function(self)
		enter_idle(self)
		if self.m_coop_dual then return end
		if self.m_coop_want_zoom and not self.m_is_zoomed or self.m_is_zoomed and not self.m_coop_want_zoom then self:set_fsm_update_time(self.main_fsm, 1) end
	end
	local upd_idle = t.on_update_idle
	t.on_update_idle = function(self)
		if not self.m_coop_dual then
			if self.m_coop_want_zoom and not self.m_is_zoomed then self:change_fsm_state(self.main_fsm, self.zoom_in_state, true); return end
			if self.m_is_zoomed and not self.m_coop_want_zoom then self:change_fsm_state(self.main_fsm, self.zoom_out_state, true); return end
		end
		upd_idle(self)
	end
	local sel, desel = t.on_selected, t.on_deselected
	t.on_selected = function(self)
		sel(self)
		self.m_coop_want_zoom = nil
		local o = self:get_owner()
		if o then o.m_coop_weapon = self end
	end
	t.on_deselected = function(self)
		desel(self)
		self.m_coop_want_zoom = nil
		self.m_is_zoomed = false
		self.m_coop_want_dual = nil
		self.m_coop_fire = nil
		if self.m_coop_dual then coop_try("druha zbran", left_off, self); right_one(self, false) end
		if self.m_tk_on then self.m_tk_on = nil; right_one(self, false) end
		local pn = self:get_cur_player_name()
		if pn then self:hide_model(self.m_model_hands[pn], true) end
		local o = self:get_owner()
		if o then
			o.m_coop_last = self.class_name
			if o.m_coop_weapon == self then o.m_coop_weapon = nil end
		end
	end
	t.coop_toggle_dual = function(self) coop_try("druha zbran", toggle_dual, self) end
	local vis, upd, drop, shut = t.visualize_state, t.on_update, t.on_drop, t.on_shutdown
	t.visualize_state = function(self, fsm, info, st, idx)
		if not self.m_coop_dual then return vis(self, fsm, info, st, idx) end
		local s = st
		if st == "reload" then s = "hide"; d_sound(self, name, "reload") end
		if st == "hide" then self.m_l_hold = nil; self.m_l_state = "wait"; self.m_l_anim_t = d_play(self, self.m_l_type, st) end
		local i, len = vis(self, fsm, info, s, idx)
		d_play(self, name, s)
		if st == "reload" then self:set_fsm_update_time(fsm, COOP_DUAL_RELOAD); self.m_r_hide = len end
		return i, len
	end
	t.on_update_reload = function(self)
		self:reload_ammo()
		if self.m_coop_dual then self:change_fsm_state(self.main_fsm, self.show_state, true)
		else self:change_fsm_state(self.main_fsm, self.idle_state, true) end
	end
	local show = t.on_enter_show
	t.on_enter_show = function(self)
		show(self)
		self.m_r_hide = nil
		if self.m_coop_dual then right_one(self, true) end
	end
	-- prazdna prava zbran nesmi pri dvou zbranich prehodit na jinou
	local rel = t.event_reload
	t.event_reload = function(self)
		if self.m_coop_dual and self:is_empty() then return end
		rel(self)
	end
	t.on_update = function(self, dt)
		upd(self, dt)
		-- po nacteni hry se on_selected nevola
		local o = self:get_owner()
		if o and o.m_coop_weapon == nil and self:get_cur_fsm_state(self.main_fsm) == self.idle_state then o.m_coop_weapon = self end
		coop_try("strelba", late_fire, self)
		if self.m_r_hide then
			self.m_r_hide = self.m_r_hide - dt
			if self.m_r_hide <= 0 then
				self.m_r_hide = nil
				local pn = self:get_cur_player_name()
				if pn and self.m_coop_dual then self:hide_model(self.m_d_hands[name][pn], true); self:hide_model(self.m_model_fp[pn], true) end
			end
		end
		coop_try("druha zbran", left_update, self, dt)
		coop_try("takticky sprint", takt_ruka, self, dt)
	end
	t.on_drop = function(self) if self.m_coop_dual then coop_try("druha zbran", left_off, self); right_one(self, false) end; drop(self) end
	t.on_shutdown = function(self)
		for k, e in pairs(self.m_l_effect or {}) do if e ~= -1 then self:release_effect(e) end end
		self.m_l_effect = nil
		shut(self)
	end
end

-- nova zbran v ruce = nemiri se (stara mohla prestat bezet drive, nez dojela zpatky k boku)
function coop_ads_off(w) if coop_c_ads and coop_my_weapon(w) then coop_c_ads(0) end end
local function wrap_cl(t, name)
	wrap_common(t, name)
	local function apply(self, k)
		local pn = self:get_cur_player_name()
		if not pn then return end
		coop_first_person(self, self.m_model_hands[pn], k)
		coop_first_person(self, self.m_model_fp[pn], k)
	end
	local take, show, hide, upd, zin, zout = t.on_take, t.on_enter_show, t.on_enter_hide, t.on_update, t.on_enter_zoom_in, t.on_enter_zoom_out
	local function dual_fp(self, inst)
		local pn = self:get_cur_player_name()
		if not pn or not self.m_d_hands then return end
		for i, tn in ipairs(COOP_TYPES) do
			for j, m in ipairs({ self.m_d_hands[tn][pn], self.m_d_fp[tn][pn] }) do
				if inst then self:instantiate_model(m); self:hide_model(m, true) end
				coop_first_person(self, m, 0, tn ~= name, _G[tn].m_model_fov)
			end
		end
	end
	t.on_take = function(self) take(self); if self:get_property_value_by_name("marked_to_delete") ~= true then coop_try("leva zbran", dual_fp, self, true) end end
	t.on_enter_show = function(self) show(self); self.m_ads, self.m_ads_to = 0, 0; coop_ads_off(self); coop_try("leva zbran", dual_fp, self) end
	t.on_enter_zoom_in = function(self) if zin then zin(self) end; self.m_ads_to = 1; coop_sens(self, self.m_zoomed_fov_sens or 0.7)
		self.m_object_state_elements.weapon_basic["sight_"..self.class_name] = nil end
	t.on_enter_zoom_out = function(self) if zout then zout(self) end; self.m_ads_to = 0; coop_sens(self, 1)
		local e = {}; e.__val = 1; self.m_object_state_elements.weapon_basic["sight_"..self.class_name] = e end
	t.on_enter_hide = function(self) hide(self); if self.m_ads_to == 1 then coop_sens(self, 1) end; self.m_ads_to = 0 end
	t.on_update = function(self, dt)
		if upd then upd(self, dt) end
		local a, to = self.m_ads or 0, self.m_ads_to or 0
		if a == to and not coop_ads_tune then return end
		local d = dt / COOP_ZOOM_TIME
		if a < to then a = math.min(to, a + d) else a = math.max(to, a - d) end
		self.m_ads = a
		if coop_c_ads and coop_my_weapon(self) then coop_c_ads(a) end
		coop_try("mireni", apply, self, a * a * (3 - 2 * a))
	end
end

-- strelba: prvni rany presnejsi, rozptyl roste az s davkou. Nastaveni je znat az za behu hry (ne pri nacitani skriptu),
-- proto se meni az u konkretni zbrane, kdyz ji hrac vezme do ruky
COOP_GUN = {
	weapon_ak47 = { m_disp_time_correction_k_min = 0.25, m_disp_time_correction_k_max = 1.35 },
	weapon_m16 = { m_disp_time_correction_k_min = 0.25, m_disp_time_correction_k_max = 1.35 },
	weapon_hk = { m_disp_time_correction_k_min = 0.25, m_disp_time_correction_k_max = 1.35 },
	weapon_gun_beretta = { m_shot_disp = 1.8 },
}
for n, v in pairs(COOP_GUN) do
	local t, vals = _G["sv_" .. n], v
	if t then
		local sel = t.on_selected
		t.on_selected = function(self)
			if coop_opt("strelba") then for k, x in pairs(vals) do self[k] = x end end
			sel(self)
		end
	end
end

-- naboje vyrabi az zbran sama, kdyz ji postava bere (on_use); na zacatku kapitoly si je zapsat, at je coop_uklid
-- po zastupne postave najde (jinak lezely v podlaze vytahu)
local use_tr = {}
for n, t in pairs(_G) do
	if type(n) == "string" and string.find(n, "^sv_weapon_") and type(t) == "table" and type(t.on_use) == "function" then table.insert(use_tr, t) end
end
local use_new = {}
for i, t in ipairs(use_tr) do
	local use = t.on_use
	use_new[i] = function(self, a)
		if not COOP_VYBAVA or not COOP_VYBAVA[1] or not a then return use(self, a) end
		local sp = engine.spawn_entity
		engine.spawn_entity = function(n)
			local e = sp(n)
			if e then coop_sleduj(a, e) end
			return e
		end
		local ok, err = pcall(use, self, a)
		engine.spawn_entity = sp
		if not ok then engine.warning("COOP vybava: "..tostring(err)) end
	end
end
for i, t in ipairs(use_tr) do t.on_use = use_new[i] end

for i, name in ipairs(COOP_TYPES) do
	if _G["sv_" .. name] then wrap_sv(_G["sv_" .. name], name) end
	if _G["cl_" .. name] then wrap_cl(_G["cl_" .. name], name) end
end
-- odstrelovaci puska ma vlastni zamerovac, jen citlivost mysi patri strilejicimu hraci
if cl_weapon_vintorez then
	local t = cl_weapon_vintorez
	local zi, zo, hi = t.on_enter_zoom_in, t.on_enter_zoom_out, t.on_enter_hide
	t.on_enter_zoom_in = function(self) zi(self); self.m_ads_to = 1; coop_sens(self, self.m_zoomed_mouse_sens_scale or 0.3) end
	t.on_enter_zoom_out = function(self) zo(self); self.m_ads_to = 0; coop_sens(self, 1) end
	t.on_enter_hide = function(self) hi(self); if self.m_ads_to == 1 then coop_sens(self, 1) end; self.m_ads_to = 0 end
end
for i, n in ipairs({ "weapon_vintorez", "weapon_shotgun", "weapon_chaingun", "weapon_grenade", "weapon_poison", "weapon_knife", "weapon_crowbar", "weapon_arbalest" }) do
	local c = _G["cl_" .. n]
	if c and c.on_enter_show then
		local sh = c.on_enter_show
		c.on_enter_show = function(self) sh(self); coop_ads_off(self) end
	end
	local t = _G["sv_" .. n]
	if t and t.on_selected then
		local s = t.on_selected
		t.on_selected = function(self) s(self); local o = self:get_owner(); if o then o.m_coop_weapon = self end end
	end
end

------------------------------------------------------------------------
-- nepratele
------------------------------------------------------------------------
local M = 64 -- get_pos vraci herni jednotky (64 = 1 m), vzdalenosti v AI jsou v metrech
local function is_shooter(c)
	if c.m_coop_shooter == nil then
		c.m_coop_shooter = false
		for i, v in pairs(c.m_attack_infos or {}) do if v.type == ATTACK_DISTANT and v.damage_type == g_damage_type.GUNSHOT then c.m_coop_shooter = true end end
	end
	return c.m_coop_shooter
end

if sv_ai_controller_basic then
	local C = sv_ai_controller_basic
	local attach, alert, upd = C.on_attach_actor, C.update_alert_state, C.on_update

	local function prepare(self)
		if not coop_opt("ai") or not is_shooter(self) then return end
		local ps = self.m_actor.params
		for i, v in pairs(ps.attack_info) do
			if v.type == ATTACK_DISTANT and v.dispersion and not v.m_coop_disp then v.m_coop_disp = v.dispersion; v.dispersion = v.dispersion * 0.75 end
		end
		self.m_actor:set_property_value_by_name("view_fov", 120)
	end
	C.on_attach_actor = function(self) attach(self); coop_try("ai priprava", prepare, self) end

	-- kdo si hrace vsimne, da vedet ostatnim v okoli
	local function share(self)
		if not is_shooter(self) then return end
		local now = engine.get_game_time()
		if now - (self.m_coop_shout or -10000) < 4000 or not self:is_enemy_visible() then return end
		self.m_coop_shout = now
		coop_ai_n = coop_ai_n or {}; coop_ai_n.hlas = (coop_ai_n.hlas or 0) + 1
		local e = self:get_enemy()
		if e and self.m_actor then engine.broadcast_ai_sound_event(e, e, self.m_actor:get_pos(), 4, 22, AI_SOUND_DANGER) end
	end
	-- potlacovaci palba: po ztrate z dohledu jeste chvili strili na posledni misto
	local function suppress(self)
		if not is_shooter(self) then return end
		local now = engine.get_game_time()
		if self:is_enemy_visible() then self.m_coop_seen = now end
		local dt = now - (self.m_coop_seen or -100000)
		local on = dt > 0 and dt < 2200 and self:dist_to_enemy() < 25
		if self.io.m_current_anchor_activated == true then on = false end
		if on ~= (self.io.m_blind_attack_allowed == true) then
			self.io.m_blind_attack_allowed = on
			if self.io.m_current_anchor_activated ~= true then self:set_blind_trace_enemy_mode(on) end
		end
	end
	C.on_update = function(self, dt)
		upd(self, dt)
		if self.m_actor and coop_opt("ai") and self:is_enemy_present() and self.io.m_need_to_ignore_enemies == false then
			coop_try("ai hlaseni", share, self)
			coop_try("ai palba", suppress, self)
		elseif self.io.m_blind_attack_allowed == true then
			self.io.m_blind_attack_allowed = false
			self:set_blind_trace_enemy_mode(false)
		end
	end
end

if goal_attack then
	local act, proc = goal_attack.activate, goal_attack.process
	-- vlastni manevr; vraci true, kdyz ho zadal
	local function maneuver(goal)
		local o = goal.m_owner
		if not coop_opt("ai") or not is_shooter(o) or o.io.m_need_to_relocate == true or o.io.m_is_actor_movement_blocked == true or o.m_current_anchor then return false end
		local e = o:get_enemy()
		if e == nil then return false end
		local now, dist = engine.get_game_time(), o:dist_to_enemy()
		local ps = o.m_actor.params
		local hurt = o.m_actor:get_health() < o.m_actor:get_max_health() * 0.35
		local seen = o:is_enemy_shootable()
		-- pri prebijeni nebo zraneni pod palbou ustoupit
		if seen and (o.m_reloading == true or hurt) and dist < 22 and now - (o.m_coop_ret or -100000) > (hurt and 7000 or 3500) then
			o.m_coop_ret = now
			goal:set_status(ACTIVE); goal:remove_all_subgoals(); o:set_run_mode(true)
			o.m_attack_activate_time = now; o.io.m_need_to_relocate_after_attack = false
			local g = o.m_goal_retreat:clone(); g:init(dist + 8); goal:add_subgoal(g)
			goal.m_coop_end = now + 3000
			coop_ai_n = coop_ai_n or {}; coop_ai_n.ustup = (coop_ai_n.ustup or 0) + 1
			return true
		end
		-- neni na co strilet: obejit hrace ze strany misto nabehu primo do mireni
		if not seen and dist > 6 and dist < 45 and now - (o.m_coop_flank or -100000) > 6000 and math.random() < 0.65 then
			o.m_coop_flank = now
			local a, b = o.m_actor:get_pos(), e:get_pos()
			local dx, dy = b[1] - a[1], b[2] - a[2]
			local l = math.sqrt(dx*dx + dy*dy)
			if l < 1 then return false end
			if o.m_coop_side == nil then o.m_coop_side = math.random() < 0.5 and -1 or 1 end
			local s = (5 + 4 * math.random()) * M * o.m_coop_side
			o.m_coop_side = -o.m_coop_side
			goal:set_status(ACTIVE); goal:remove_all_subgoals(); o:set_run_mode(true)
			o.m_attack_activate_time = now; o.io.m_need_to_relocate_after_attack = false
			local g = o.m_goal_move_to_pos:clone()
			g:init({ b[1] - dy / l * s - dx / l * 2 * M, b[2] + dx / l * s - dy / l * 2 * M, b[3] }, 2, true)
			goal:add_subgoal(g)
			goal.m_coop_end = now + 4500
			goal.m_coop_flanking = true
			coop_ai_n = coop_ai_n or {}; coop_ai_n.obchvat = (coop_ai_n.obchvat or 0) + 1
			return true
		end
		-- jinak puvodni chovani, jen uhybani neni porad stejne
		if ps.dodge_time then
			ps.coop_dt, ps.coop_dd = ps.coop_dt or ps.dodge_time, ps.coop_dd or ps.dodge_dist
			ps.dodge_time = ps.coop_dt * (0.4 + 0.6 * math.random())
			ps.dodge_dist = ps.coop_dd * (0.8 + 0.8 * math.random())
		end
		return false
	end
	goal_attack.activate = function(self)
		self.m_coop_end, self.m_coop_flanking = nil, nil
		if coop_try("ai manevr", maneuver, self) ~= true then act(self) end
	end
	goal_attack.process = function(self, dt)
		-- manevr skonci casem, nebo jakmile se obchazejicimu hrac ukaze
		if self.m_coop_end and (engine.get_game_time() > self.m_coop_end or self.m_coop_flanking and self.m_owner:is_enemy_shootable()) then
			self.m_coop_end, self.m_coop_flanking = nil, nil
			self:remove_all_subgoals()
			self:set_status(INACTIVE)
		end
		return proc(self, dt)
	end
end
------------------------------------------------------------------------
-- znacka zasahu pro hrace, ktery trefil (17 = zasah, 18 = zabiti)
------------------------------------------------------------------------
do
	local function mark(self, who, kill)
		if not coop_opt("strelba") or not coop_c_leva or type(who) ~= "number" then return end
		local now = engine.get_game_time()
		if not kill and now - (self.m_coop_mark or -1000) < 40 then return end
		self.m_coop_mark = now
		for i, p in pairs(engine.get_entities_by_name("$human_controlled_actors") or {}) do
			if p ~= self and p:get_id() == who then coop_c_leva(who, kill and 18 or 17, 0, 0) end
		end
	end
	local n = 0
	for c, t in pairs(_G) do
		if type(c) == "string" and type(t) == "table" and string.find(c, "^sv_actor_") and not string.find(c, "player") and type(t.on_damage) == "function" and type(t.on_death) == "function" then
			local dmg, die = t.on_damage, t.on_death
			t.on_damage = function(self, a, b, who) if a and a > 0 and not self:is_dead() then coop_try("znacka", mark, self, who, false) end; dmg(self, a, b, who) end
			t.on_death = function(self, who) coop_try("znacka", mark, self, who, true); die(self, who) end
			n = n + 1
		end
	end
	COOP_MARK_N = n
end
coop_log("coop_mody.lua nacteno")

-- pocitac musi vedet, co hrac drzi (jine drzeni pri sprintu): 0 pistole, 1 dlouha (pri taktickem sprintu v jedne ruce),
-- 2 dlouha, ktera model s jednou rukou nema, 3 ostatni
COOP_DRZENI = { weapon_gun_beretta = 0, weapon_hk = 1, weapon_ak47 = 1, weapon_m16 = 1, weapon_shotgun = 2, weapon_vintorez = 2, weapon_chaingun = 2, weapon_arbalest = 2,
	weapon_grenade = 3, weapon_poison = 3, weapon_knife = 3, weapon_crowbar = 3 }
for n, k in pairs(COOP_DRZENI) do
	local t, val = _G["cl_" .. n], -1 - k
	if t then
		local upd = t.on_update
		t.on_update = function(self, dt)
			if upd then upd(self, dt) end
			self.m_coop_dl = (self.m_coop_dl or 0) - dt
			if self.m_coop_dl <= 0 then self.m_coop_dl = 150; if coop_c_ads and coop_my_weapon(self) then coop_c_ads(val) end end
		end
	end
end
