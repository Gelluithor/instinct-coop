do local T, k, dal, kon = nil, 0, 0, false
for i, c in ipairs({"sv_actor_player","sv_actor_player_male1","sv_actor_player_male2","sv_actor_player_female","sv_actor_player_male2_zombie"}) do local t=_G[c]; if t then
local m = t.on_update; t.on_update = function(self, dt) m(self, dt)
	if coop_players()[1] ~= self or kon then return end
	self:set_health(100)
	local now = engine.get_game_time(); T = T or now
	if now - T < 1500 or now < dal then return end
	dal = now + 160; k = k + 1

	self.m_coop_ce = now + 5000; self.m_coop_ce_t = 0
	local p = self:get_pos()
	local n = COOP_TEST_CESTA
	if n then
		if n[1] < 7 and n[7] == 8 then for i, c in ipairs(COOP_TEST_DV) do local o = COOP_CILE[engine.get_level_name()][3][c]; for j, u in ipairs(o or {}) do if u[1] == n[8] then for q, d in pairs(engine.get_entities_by_name(c)) do d:signal("unlock") end COOP_NEJ = 99999; coop_log("ODEMYKAM " .. c) end end end end
		if n[1] < 7 and n[7] == 7 then
			if n[8] then for i, c in ipairs(COOP_TEST_DV) do for q, d in pairs(engine.get_entities_by_name(c)) do d:signal("unlock") end end COOP_NEJ = 99999; coop_log("TRIGGER " .. n[8]) else kon = true; coop_log("KONEC DOSAZEN krok " .. k); return end end
		local x, y = n[4], n[5]
		COOP_NEJ = COOP_NEJ or 99999
		if n[1] < COOP_NEJ - 1 then COOP_NEJ = n[1]; COOP_BN = 0 else COOP_BN = (COOP_BN or 0) + 1 end
		if COOP_BN >= 6 then
			if COOP_BN == 6 then coop_log("ZASEK " .. math.floor(n[1]) .. " bod " .. math.floor(x) .. " " .. math.floor(y) .. " " .. math.floor(n[6]) .. " ja " .. math.floor(p[1]) .. " " .. math.floor(p[2]) .. " " .. math.floor(p[3])) end
			-- hrac by otevrel dvere; test pokracuje kus za bodem
			local dx, dy = x - p[1], y - p[2]; local l = math.sqrt(dx * dx + dy * dy) + 0.01; local u = COOP_BN * 0.7
			if l > 25 and COOP_BN < 12 then dx = dx / l; dy = dy / l else dx = math.cos(u); dy = math.sin(u) end
			local r = 40 + 6 * COOP_BN; x = x + dx * r; y = y + dy * r
			if COOP_BN > 34 then COOP_BN = 0; COOP_NEJ = 99999 end
		end
		self:set_pos({ x, y, n[6] - 30 })
	end
	if k > 170 then kon = true; coop_log("KONEC NEDOSAZEN zbyva " .. tostring(n and math.floor(n[1]))) end
end end end end
