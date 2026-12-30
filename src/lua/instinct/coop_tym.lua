------------------------------------------------------------------------
-- Instinct co-op: tym - zvedani padlych spoluhracu a navrat do nactene hry
------------------------------------------------------------------------
COOP_LEZI_MAX = 45000		-- pak se hrac zvedne sam, jen s malo zivoty
COOP_ZVEDA = 3000		-- jak dlouho se drzi E
local function stoji(p) return p:get_health() > 0 and not p.m_coop_lezi end
local function vstan(self, hp)
	self.m_coop_lezi, self.m_coop_zv = nil, nil
	coop_c_lezi(self:get_id(), 0)
	coop_c_lezi(self:get_id(), 3)
	self:set_health(hp)
	self:instant_properties_synchronize()
	-- hlaska prepsala naboje leve zbrane, poslat je znovu
	if self.m_coop_weapon then self.m_coop_weapon.m_l_hud = nil end
end
local function k_nemu(self, mate)
	if coop_vedle and coop_c_misto then coop_vedle(self, mate, 1) else mate:send_event(self, EVENT_SET_POS, mate:get_tm()) end
	self.m_coop_hop = 300
end
-- true = lezi a ceka, false = konec mise, nil = mod vypnuty
function coop_padl(me)
	if not coop_opt("ozivit") or not coop_c_lezi then return nil end
	if me.m_coop_lezi then me:set_health(1); return true end
	local all, up = coop_players(), 0
	for i, p in pairs(all) do if p ~= me and stoji(p) then up = up + 1 end end
	if up == 0 then
		for i, p in pairs(all) do p.m_coop_lezi = nil; coop_c_lezi(p:get_id(), 0) end
		return false
	end
	me.m_coop_lezi = engine.get_game_time()
	me.m_coop_zv = 0
	me:set_health(1)
	coop_c_lezi(me:get_id(), 1)
	coop_log("tym: hrac padl")
	return true
end
local function tym(self, dt)
	if not coop_c_lezi then return end
	local now, id = engine.get_game_time(), self:get_id()
	local st = coop_c_hraje(id)
	-- postava z ulozene hry, ke ktere se nikdo nevratil
	if st ~= 1 then
		self.m_coop_ceka = true
		if st == 0 then
			self.m_coop_nikdo = (self.m_coop_nikdo or 0) + dt
			if self.m_coop_nikdo > 5000 and not self.m_coop_pryc then self.m_coop_pryc = true; coop_log("tym: opustena postava pryc"); engine.destroy_entity(self) end
		end
		return
	end
	self.m_coop_nikdo = nil
	-- hrac se vratil do nactene hry: jeho pocitac nevi, co kdo ma u sebe a v ruce -> poslat znovu
	if self.m_coop_ceka then self.m_coop_ceka = nil; self.m_coop_vyt = 0 end
	if self.m_coop_vyt then
		local v = self.m_coop_vyt + dt
		if self.m_coop_vyt < 300 and v >= 300 then coop_c_inv() end
		self.m_coop_vyt = v
		if v > 800 then
			-- modely zbrani jsou po poslani znovu bez animace (nejsou videt), vsem zbran znovu vytahnout
			self.m_coop_vyt = nil
			for i, p in pairs(coop_players()) do
				local w = p.m_coop_weapon
				if w and w:get_cur_fsm_state(w.main_fsm) == w.idle_state then w:change_fsm_state(w.main_fsm, w.show_state, true); coop_log("tym: zbran znovu vytazena") end
			end
		end
	end
	local t0 = self.m_coop_lezi
	if not t0 then return end
	if coop_c_lezi(id, 2) ~= 1 or now < t0 then vstan(self, 50); return end
	self:set_health(1)
	local pos, mate, helper = self:get_pos(), nil, nil
	for i, p in pairs(coop_players()) do
		if p ~= self and stoji(p) then
			mate = p
			if utils.vec3_dist_sqrt(pos, p:get_pos()) < 130 * 130 then
				if coop_c_pouzit(p:get_id()) == 1 then helper = p end
				if now > (p.m_coop_msg or 0) or p == helper and now > (p.m_coop_msg or 0) - 300 then
					p.m_coop_msg = now + 400
					coop_c_leva(p:get_id(), 14, math.floor(self.m_coop_zv * 100), 0)
				end
			end
		end
	end
	if helper then self.m_coop_zv = self.m_coop_zv + dt / COOP_ZVEDA else self.m_coop_zv = math.max(0, self.m_coop_zv - dt / 1000) end
	if self.m_coop_zv >= 1 then
		vstan(self, 50)
		if coop_stat then coop_stat(helper:get_id(), 4) end
		if helper.m_coop_weapon then helper.m_coop_weapon.m_l_hud = nil end
		coop_log("tym: hrac zvednut")
		return
	end
	if now - t0 > COOP_LEZI_MAX then
		if mate then k_nemu(self, mate) end
		vstan(self, 25)
		coop_log("tym: hrac vstal sam")
		return
	end
	if now > (self.m_coop_msg or 0) then self.m_coop_msg = now + (helper and 100 or 400); coop_c_leva(id, 13, math.floor(self.m_coop_zv * 100), 0) end
end
for i, c in ipairs({"sv_actor_player", "sv_actor_player_male1", "sv_actor_player_female", "sv_actor_player_male2", "sv_actor_player_male2_zombie"}) do
	local t = _G[c]
	if t then local u = t.on_update; t.on_update = function(self, dt) u(self, dt); coop_try("tym", tym, self, dt) end end
end
coop_log("coop_tym.lua nacteno")
