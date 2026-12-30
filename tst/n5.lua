do local r, T = 0, nil
for i, c in ipairs({"sv_actor_player","sv_actor_player_male1","sv_actor_player_male2","sv_actor_player_female"}) do local t=_G[c]; if t then
local m = t.on_update; t.on_update = function(self, dt) m(self, dt)
	local ps = coop_players()
	if ps[1] ~= self or not ps[2] then return end
	local now = engine.get_game_time(); T = T or now
	if r == 0 and now - T > 2500 then r = 1; COOP_UKLADAT = 5000; local a, b = ps[1]:get_pos(), ps[2]:get_pos(); coop_log("ROZESTUP " .. math.floor(math.sqrt(utils.vec3_dist_sqrt(a, b)))) ; coop_titulky("Dialog_14") end
	if r == 1 and now - T > 5000 then r = 2; local a = ps[2]:get_pos(); coop_nepritel("actor_zombie_melee", nil, a[1] + 170, a[2], a[3]); coop_log("VOJAK") end
	if r == 2 and ps[2].m_coop_zas and ps[2].m_coop_zas > T + 5000 then r = 3; coop_log("ZRANEN klient"); UKLID = now + 500 end
	if UKLID and now > UKLID then UKLID = nil; for q, e in pairs(engine.get_entities_by_name("$ai_controlled_actors")) do e:set_health(0) end end
	for i, p in pairs(ps) do if p:get_health() < 60 then p:set_health(100) end end
end end end end
