dofile("data/scripts/lib/mod_settings.lua")

local mod_id = 'ApiMod-pollnet'

mod_settings_version = 1
-- * Mod doesn't see updated version of settings, only first value it ever took.
-- * Input seems to cap at the length of the default, or 25?
-- * Description gets cut off.
-- For now, we hardcode
mod_settings = {
--  {
--    id = "connection_whitelist",
--    ui_name = "Connection Whitelist",
--    ui_description = "Space separated hostname[:port], wildcards allowed (*.hostname includes hostname itself); LISTEN:host:port for listen addresses",
--    value_default = "*.onlywands.com localhost",
--  },
}

function ModSettingsUpdate( init_scope )
	local old_version = mod_settings_get_version( mod_id )
	mod_settings_update( mod_id, mod_settings, init_scope )
end

function ModSettingsGuiCount()
	return mod_settings_gui_count( mod_id, mod_settings )
end

function ModSettingsGui( gui, in_main_menu )
	mod_settings_gui( mod_id, mod_settings, gui, in_main_menu )
end
