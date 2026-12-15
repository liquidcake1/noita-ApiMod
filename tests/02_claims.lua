i = 0
repeat
	do
		assert(ApiMod.get("01_export_nil") == nil)
		assert(ApiMod.get("01_export_int") == 1)
		assert(ApiMod.get("01_export_double") == 1.0e20)
		local fun = ApiMod.get("01_export_function") 
		local tab = ApiMod.get("01_export_table")
		assert(tab["anil"] == nil)
		assert(tab["anint"] == 1)
		assert(tab["adouble"] == 1.0e20)
		assert(tab["afunction"] == fun)
		assert(tab["atable"] == tab)
		if s ~= nil then
			-- assert(s ~= tostring(fun), s)
		else
			s = tostring(fun)
		end
		local expected = {"prepend", nil, 1, 1.0e20, fun, tab}
		local ret = {fun(nil, 1, 1.0e20, fun, tab)}
		for i, v in pairs(expected) do
			assert(expected[i] == ret[i], i .. " expected " .. tostring(expected[i]) .. " got " .. tostring(ret[i]))
		end
		if tab["export"] ~= nil then
			tab["export"]()
			tab["export"] = nil
		else
			local a = 1
			tab["export"] = function () a = a + 1 end
		end
	end
	assert(ApiMod.get("01_export_collectgarbage")())
	if i / 1000 % 2 == 0 then
		collectgarbage()
	end
	i = i + 1
until i > 10000
repeat
	ApiMod.get("01_export_function")
	ApiMod.get("01_export_table")
until i > 10000
