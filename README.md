ApiMod
======

Tooling to make mods able to talk to each other. There are two intended use-cases:

* Make unsafe mods which just export functionality to other mods, which then don't need to be unsafe. This means (if you have `ApiMod` and `ApiMod-pollnet`), you could use a Streamer Wands which is distributed on the Steam Workshop. See [below](https://github.com/liquidcake1/noita-ApiMod#export-unsafe-functionality).
* Make functionality in your mod which can be used by other mods, without them having to patch/copy your code. See [below](https://github.com/liquidcake1/noita-ApiMod#export-your-mods-features).

Security Notes
--------------

=== Unsafe mods

This setup does _NOT_ make it safe to load mods you do not properly trust. However, it might make enabling unsafe mods OK if, and only if:

* `ApiMod` and the unsafe mods you load have no security issues of their own. This is an unknown and you can never be sure.
* Only ApiMod-style unsafe mods are loaded. They should be sure to tighten up their state before finishing `init.lua`. This is up to you to enforce.
* The issues these mods fix are the only issues that allows a safe mod to hijack an unsafe mod's privileges. This is an unknown and you can never be sure.
* The unsafe mods are _first_ in load order, and `ApiMod-disable-unsafe` is enabled before any untrusted mod (order should be `ApiMod`, unsafe mods, `ApiMod-disable-unsafe`, other mods). This is up to you to enforce.

Note that liquidcake, the author, still does not trust this setup enough to enable unsafe mods, though!

=== Safe mods

To properly sandbox untrusted _safe_ mods _even with unsafe mods disabled_, you'll need:

* A lot of bravado, as even with everything that is know to be bad "fixed", there are probably still holes.
* An up-to-date `lua51.dll`, replacing the ancient one shipped with Noita. You could try this: https://github.com/liquidcake1/LuaJIT-noita
* A thorough review of all of the 100+ C functions that Noita makes available to all mods, and fixes of any issues found. This has not been done, and considering what is known of the code in the game, it seems likely that were it done, there would be issues that would need fixing.

=== Conclusion

Even installing mods from Steam right now is a crapshoot with all of the AI mods released from unknown authors. A malicious actor could easily generate a trash mod and inject naughty code into it. Or release it without naughty code and make an update later which added it. Or take over the Steam account of a real trustworthy mod author and make a new mod release which took over your machine.

A better approach is probably to just run Noita in a virtual machine, or on a completely distinct machine.

Export Your Mods Features!
--------------------------

```lua
-- My cool mod
my_api = {}
function my_api.add_shiftable_creature(xml_filename, weight_from, weight_to)
  ...
end
function my_api.shift_random_creature()
  ...
end
function my_api.get_shiftable_creatures()
  return ...
end
ApiMod.register("creature_shifts", my_api)
```

```lua
-- Some other cool mod
ApiMod.get("creature_shifts").add_shiftable_creature("mods/dunkis/bald.xml", 0, 10000)
```

What's Actually Going On?
-------------------------

=== Lifetime

Basic values like numbers and strings are copied, but when tables and functions pass between mods, the receiver holds onto a reference to it. If that comes back to your mod, what you get is your original value. This means 

```lua
do
  local my_val
  ApiMod.register("store", function (value) my_val = value end)
  ApiMod.register("get", function () return my_val end)
end
-- variable my_val is no longer directly accessible to us, but ApiMod keeps its value alive.
```

```lua
do
  local my_secret = "hunter2"
  ApiMod.get("store")(my_secret)
end
assert(ApiMod.get("get")() == "hunter2") -- secret's out, oh no!
```

```lua
do
  my_table = {secret = "hunter2"}
  ApiMod.get("store")(my_table)
end
assert(ApiMod.get("get")().secret == "hunter2") -- secret's out, oh no!
-- Hang about, though...
ApiMod.get("get")().secret = nil
assert(ApiMod.get("get")().secret == nil) -- phew
```

=== Tables

Tables sent to other mods are _editable_, and changes are visible to all mods, straight away. They work with metatables, and the metatable can be set or edited after sharing it.

```lua
some_api = ApiMod.get("some_api")
my_table = {}
some_api.store(my_table)
my_table.foo = 1  -- Changes will reflect in some_api's copy.
assert(some_api.give_it_back().foo == 1)  -- Yep, it will be
setmetatable(my_table, {__index = {bar = 2}})
assert(some_api.give_it_back().bar == 2)  -- Even this!
```

==== Readonly Tables

If you want to disallow edits, you can do so by setting the table's metatable, and adding the key `__apimod_settable`. If you set this to `false`, editing is disabled from other mods; you can also set it to a function to intercept _all_ edits from outside; it's called with `(table, key, value)`. Finally you can set it to some other value and ApiMod will run the assignment on that instead (`getmetatable(obj).__apimod_settable[key] = value`). You can set `__index` and `__newindex` as with a normal table; `__apimod_edit` will be checked first, and if it's not there, the usual Lua algorithm is used (if the key is present in the table, use it, else use `__index` or `__newindex`).

```lua
ApiMod.register("set", function(table) table.foo = "bar" end)
ApiMod.register("run", function(f, ...) return f(...) end)
```

Then here's some examples:

```lua
my_table = {}
ApiMod.get("set")(my_table)
assert(my_table.foo == "bar")
```

```lua
my_table = {}
my_other_table = {}
setmetatable(my_table, {__apimod_settable = my_other_table})
ApiMod.get("set")(my_table)
assert(my_other_table.foo == "bar")
assert(my_table.foo == nil)
```

```lua
my_table = {}
my_metatable = {}
last_edited = nil
function my_metatable:__apimod_settable(key, value)
  last_edited = {key, value}
end
setmetatable(my_table, my_metatable)
ApiMod.get("set")(my_table)
assert(last_edited[1] == "foo")
assert(my_table.foo == nil)

-- Unlike __newindex, __apimod_settable intercepts sets on existing calls, too.
my_table.foo = "baz"
last_edited = nil;
ApiMod.get("set")(my_table)
assert(last_edited[1] == "foo")
assert(my_table.foo == "baz")

-- Be aware that edits made by _this_ Lua state bypass __apimod_settable!
last_edited = nil
ApiMod.get("run")(function(table) table.foo = "bar" end, my_table)  -- this is _our_ function, so runs here!
assert(last_edited[1] == nil)
assert(my_table.foo == "bar")

-- __newindex still works, just like in Lua normally
my_metatable.__newindex = my_metatable.__apimod_settable
my_metatable.__apimod_settable = nil
last_edited = nil;
ApiMod.get("set")(my_table)
assert(last_edited[1] == nil)
assert(my_table.foo == "bar")

my_table.foo = nil
ApiMod.get("set")(my_table)
assert(last_edited[1] == "foo")
assert(my_table.foo == "bar")
```

One caveat here: When a table is returned to your mod, it's the REAL table. This means that `__apimod_settable` will be ignored, and it'll be editable as normal. If authors want it, it may later be possible to add `__apimod_always_proxy` to the metatable to force returned tables to appear like they came from elsewhere, but currently this is technically difficult because of the structures ApiMod uses (specifically, both halves of the proxy need a registry table keyed by the `lua_State*`, so they'll collide and probably break things).

=== Return Values

Return values are sent to the calling mod in the same way as parameters are sent in, so everything above applies to them, too.

```lua
ApiMod.register("get", function(tab, key) return tab[key] end)
local secret = {}
ApiMod.register("get_secret", function(key) return secret end)
ApiMod.register("set_secret", function(key, value) secret[key] = value end)
```

```lua
assert(ApiMod.get("get")({foo = "bar"}, "foo") == "bar")
their_secret = ApiMod.get("get_secret")()
assert(their_secret["foo"] == nil)
ApiMod.get("set_secret")("foo", "bar")
assert(their_secret["foo"] == "bar")
```

Export Unsafe Functionality
---------------------------

Check out [ApiMod-pollnet](ApiMod-pollnet/mod/init.lua) for an example which exports networking via the popular "pollnet" binding from [probable-basilisk](https://github.com/probable-basilisk/pollnet).

To fix known issues with mods able to inject code into each other, be very careful; see below.

If you want something more complex, keep the unsafe core small and then write a second, safe, mod which uses `ApiMod.get()` to export the unsafe part as a low level API which you're happy for any mod to use, then use `ApiMod.register` _there_ to export the high level API. It's obviously not as efficient this way but it's much less likely to do anything naughty.

* DO NOT `dofile()` ANYTHING, without each file you `dofile()` taking similar care!
* CLEAR AT LEAST THE UNSAFE GLOBALS. It's possible for other mods to append code after yours; give them nothing interesting to work with. Ideally wrap your entire module in a block as locals, then use `ApiMod` to keep it alive.
* Export only what you need. The less you export, the less likely you are to export something that will cause problems.
* If using metatables, remember that someone can do `ApiMod.get("your_unsafe_mod").make_new().unsafe_func(whatever_they_like)`. In this case, your `self` will be the transferred `whatever_they_like` rather than the table you ran `setmetatable` on. The foreign mod can also directly inspect your table as you `__index` implementation will only run on fields which are _absent_, so be sure you're happy with this. `ApiMod-pollnet` works around this by making a new metatable for each socket it exports which simply closes and overrides `self` to avoid both issues.

```lua
do
  -- Wrap EVERYTHING in local in this block, including any unsafe globals you
  -- need after this init block runs.
  -- It's simplest to just copy all globals you need as locals.
  -- ApiMod will keep alive anything you register for you, and Lua will in turn
  -- keep the locals you use in them alive, so you can safely drop out of scope
  -- and keep nothing at all in your globals.
  local my_log_file = io.open("log", "a")
  local assert = assert
  local function log (s)
    assert(type(s) == "string", "Can only log strings")
    my_log_file:write(s .. "\n")
  end
  local api = {
    log = log,
  }
  ApiMod.register("logging", api)
end

-- CLEAR THE GLOBALS. Use a whitelist if you must keep some, and don't keep
-- anything that's unsafe. There are ways for other mods to sneak code in which
-- runs after `init.lua` in your state; leave them nothing fun to work with!
do
  local t = {}
  for varname, _ in pairs(_G) do
    table.insert(t, varname)
  end
  table.sort(t)
  local collectgarbage = collectgarbage
  for _, varname in ipairs(t) do
    if varname ~= "_G" then
      _G[varname] = nil
    end
  end
  t = nil
  collectgarbage()
end
```

Building
--------

Copy a full Noita install into a subdirectory called Noita. You can also symlink, but be aware the scripts will modify files in the `mods` directory. On a Debian system with `make` installed, you should just be able to run `make run`.

If you just want to run tests, you can either do the copy above, or make a directory called `test_env` and place Noita's `lua51.dll` into it, then `make test`.

The build procedure will pull a Debian snapshot system to build in, in an attempt to make the build reproducible. If you get a failure in `sha256sums`, try running `make sha256sums` first; this will regenerate the file, and probably in doing so prove that the build is not in fact reproducible.
