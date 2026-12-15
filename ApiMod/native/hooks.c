#include <lua.h>
#include <lauxlib.h>
#include <MinHook.h>
#include <windows.h>
#include "api_mod.h"
#include "util.h"

static void handle_charstar_error(lua_State *L, const char *where, const char *error) {
	if (error != NULL) {
		lua_pushfstring(L, "ApiMod: Error in %s: %s", where, error);
		lua_error(L);
	}
}

static int attempted = 0;

static const char *pin_ourself() {
	HMODULE self; // Not actually used, but GetModuleHandleExA needs one.
	DWORD flags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS // second parameter is an address of something here, not a name.
		| GET_MODULE_HANDLE_EX_FLAG_PIN; // Never unload, even if FreeLibrary is called.
	LPCSTR something_local = (LPCSTR)pin_ourself;
	if (!GetModuleHandleExA(flags, something_local, &self)) {
		return "Could not pin this module.";
	}
	return NULL;
}

static int unsafe_allowed = 1;

static lua_State* (*orig_lua_newstate)(lua_Alloc,void*) = NULL;
// Rather than override setfield, we nil the things we don't like in luaopen_base
//static void (*orig_lua_setfield)(lua_State*, int, const char*) = NULL;
static void (*orig_luaL_openlib) (lua_State *L, const char *libname, const luaL_Reg *l, int nup) = NULL;
static int (*orig_luaopen_base)(lua_State*) = NULL;
static int (*orig_luaopen_io)(lua_State*) = NULL;
static int (*orig_luaopen_os)(lua_State*) = NULL;
static int (*orig_luaopen_debug)(lua_State*) = NULL;
static int (*orig_luaopen_string)(lua_State*) = NULL;
static lua_State *our_lua_newstate(lua_Alloc f, void *ud) {
	lua_State *L = orig_lua_newstate(f, ud);
	DBG(HOOKS, INFO, "lua_newstate called -> %p!\n", L);
	set_main_thread(L);
	luaL_register(L, "ApiMod", ApiMod_funcs);
	return L;
}
static void our_luaL_openlib(lua_State *L, const char *libname, const luaL_Reg *l, int nup) {
	DBG(HOOKS, TRACE, "luaL_openlib %s called!\n", libname);
	int allowed = 0;
	if (libname == NULL) {
		allowed = 1;
		for(const luaL_Reg* x = l; x->name != NULL; x++) {
			if (!strcmp(x->name, "module") || !strcmp(x->name, "require")) {
				allowed = unsafe_allowed;
			}
		}
	} else if (!strcmp(libname, "package")) {
		allowed = unsafe_allowed;
	} else {
		allowed = 1;
	}
	if (allowed) {
		return orig_luaL_openlib(L, libname, l, nup);
	}
}
static int our_luaopen_base(lua_State *L) {
	DBG(HOOKS, TRACE, "luaopen_base called!\n");
	int ret = orig_luaopen_base(L);
	if (!unsafe_allowed) {
		// Honestly this is probably somewhat safe, but Noita strips it
		// for safe mods.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "collectgarbage");

		// dofile is replaced by Noita even in unsafe mods; we're just
		// being paranoid.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "dofile");

		// Honestly this is probably somewhat safe, but Noita strips it
		// for safe mods.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "gcinfo");

		// Not actually directly harmful, but without hardened Lua can
		// load unchecked bytecode.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "load");

		// loadfile is replaced by Noita even in unsafe mods; we're
		// just being paranoid.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "loadfile");

		// Not actually directly harmful, but without hardened Lua can
		// load unchecked bytecode.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "loadstring");

		// Probably not harmful, but it's undocumented. In Lua 5.2 the
		// __gc metamethod is available to tables; in 5.1 this is the
		// only way to have something trigger on finalisation in safe
		// code. It's possible something does actually use it, so it
		// may be that we need to remove this.
		lua_pushnil(L);
		lua_setfield(L, LUA_GLOBALSINDEX, "newproxy");
	}
	return ret;
}
static int our_luaopen_io(lua_State *L) {
	if (unsafe_allowed) {
		DBG(HOOKS, TRACE, "luaopen_io called!\n");
		return orig_luaopen_io(L);
	} else {
		DBG(HOOKS, INFO, "luaopen_io suppressed!\n");
		return 0;
	}
}
static int our_luaopen_os(lua_State *L) {
	if (unsafe_allowed) {
		DBG(HOOKS, TRACE, "luaopen_os called!\n");
		return orig_luaopen_os(L);
	} else {
		DBG(HOOKS, INFO, "luaopen_os suppressed!\n");
		return 0;
	}
}
static int our_luaopen_debug(lua_State *L) {
	if (unsafe_allowed) {
		DBG(HOOKS, TRACE, "luaopen_debug called!\n");
		return orig_luaopen_debug(L);
	} else {
		DBG(HOOKS, INFO, "luaopen_debug suppressed!\n");
		return 0;
	}
}
static int our_luaopen_string(lua_State *L) {
	DBG(HOOKS, TRACE, "luaopen_string called!\n");
	int ret = orig_luaopen_string(L);
	if (!unsafe_allowed) {
		// string.dump allows access to bytecode. Since a mod has no
		// reason to do this, except possibly to attempt to corrupt it
		// and load it directly, just remove it entirely.
		lua_getfield(L, LUA_GLOBALSINDEX, "string");
		lua_pushnil(L);
		lua_setfield(L, -2, "dump");
		lua_pop(L, 1);
	}
	return ret;
}

static const char *add_hook() {
	MH_STATUS status;
	HMODULE lua = GetModuleHandleA("lua51.dll");
	if (lua == NULL) {
		return "Lua module didn't exist";
	}
	// The symbols _we_ have are local to our module. I'm not sure quite
	// how dynamic linking works, but it looks like the local symbol probably
	// binds to a stub which calls onto the dynamically loaded symbol,
	// which we need here.
	void *module_lua_newstate = GetProcAddress(lua, "lua_newstate");
	void *module_luaL_openlib = GetProcAddress(lua, "luaL_openlib");
	void *module_luaopen_base = GetProcAddress(lua, "luaopen_base");
	void *module_luaopen_io = GetProcAddress(lua, "luaopen_io");
	void *module_luaopen_os = GetProcAddress(lua, "luaopen_os");
	void *module_luaopen_debug = GetProcAddress(lua, "luaopen_debug");
	void *module_luaopen_string = GetProcAddress(lua, "luaopen_string");
	if ((module_lua_newstate == NULL) || (module_luaL_openlib == NULL) || (module_luaopen_base == NULL) || (module_luaopen_io == NULL) || (module_luaopen_os == NULL) || (module_luaopen_debug == NULL) || (module_luaopen_string == NULL)) {
		DBG(HOOKS, ERROR, "Missing function to hook\n");
		return "Couldn't find C function to hook";
	}
	if ((status = (
		MH_Initialize() ||
		MH_CreateHook(module_lua_newstate, our_lua_newstate, (LPVOID*)&orig_lua_newstate) ||
		MH_CreateHook(module_luaL_openlib, our_luaL_openlib, (LPVOID*)&orig_luaL_openlib) ||
		MH_CreateHook(module_luaopen_base, our_luaopen_base, (LPVOID*)&orig_luaopen_base) ||
		MH_CreateHook(module_luaopen_io, our_luaopen_io, (LPVOID*)&orig_luaopen_io) ||
		MH_CreateHook(module_luaopen_os, our_luaopen_os, (LPVOID*)&orig_luaopen_os) ||
		MH_CreateHook(module_luaopen_debug, our_luaopen_debug, (LPVOID*)&orig_luaopen_debug) ||
		MH_CreateHook(module_luaopen_string, our_luaopen_string, (LPVOID*)&orig_luaopen_string) ||
		MH_EnableHook(MH_ALL_HOOKS)
	))) {
		DBG(HOOKS, ERROR, "Hook failed: %s\n", MH_StatusToString(status));
		return MH_StatusToString(status);
	}
	DBG(HOOKS, INFO, "Hook succeeded!\n");
	return NULL;
}

static int cleanup(lua_State *L) {
	if (!unsafe_allowed) {
		unsafe_allowed = 1;
		DBG(HOOKS, INFO, "UNSAFE MODS ENABLED\n");
	}
	if (ApiMod_registry_state != NULL) {
		DBG(HOOKS, TRACE, "cleanup in %p for %p\n", L, ApiMod_registry_state);
		lua_close(ApiMod_registry_state);
		ApiMod_registry_state = NULL;
		DBG(HOOKS, TRACE, "cleanup done in %p for %p\n", L, ApiMod_registry_state);
		return 0;
	} else {
		DBG(HOOKS, TRACE, "skip cleanup in %p\n", L);
		return 0;
	}
}

static void make_finaliser(lua_State *L) {
	// Make a blank userdata that will be destroyed when the thread is destroyed.
	// (We store it referencing itself in the registry.)
	lua_newuserdata(L, 1);
	lua_newtable(L);
	lua_pushstring(L, "__gc");
	lua_pushcfunction(L, cleanup);
	lua_rawset(L, -3);
	lua_setmetatable(L, -2);
	lua_pushvalue(L, -1);
	lua_rawset(L, LUA_REGISTRYINDEX); // Keep our userdata alive forever.
}

/**
 * Add our hooks to the running process, to allow new states to use them.
 */
//static int INITIALISED_KEY; // Never observed; just used as a key in the initialising state's registry.
//static lua_State *main_state = NULL;
static int initialise(lua_State *L) {
	create_registry(L);
	make_finaliser(L);
	if (attempted) {
		return 0;
	}
	attempted = 1;
	handle_charstar_error(L, "pin_ourself", pin_ourself());
	handle_charstar_error(L, "add_hook", add_hook());
	return 0;
}

static int disable_unsafe(lua_State *L) {
	unsafe_allowed = 0;
	DBG(HOOKS, INFO, "UNSAFE MODS DISABLED\n");
	return 0;
}

static const luaL_Reg funcs[] = { {"initialise", initialise}, {"disable_unsafe", disable_unsafe}, {NULL, NULL} };

__declspec(dllexport) int luaopen_api_mod(lua_State *L) {
	DBG(HOOKS, INFO, "luaopen_api_mod\n");
	luaL_register(L, "ApiMod", ApiMod_funcs);
	lua_pop(L, 1);
	lua_newtable(L);
	luaL_register(L, NULL, funcs);
	return 1;
}
