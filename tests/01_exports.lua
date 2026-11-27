do
	ApiMod.register("01_export_nil", nil)
	ApiMod.register("01_export_int", 1)
	ApiMod.register("01_export_double", 1.0e20)
	local function fun (...) return "prepend", ... end
	ApiMod.register("01_export_function", fun) 
	local tab = {anil = nil, anint = 1, adouble = 1.0e20, afunction = fun}
	tab.atable = tab
	ApiMod.register("01_export_table", tab)
	ApiMod.register("01_export_collectgarbage", collectgarbage)
end
collectgarbage()
