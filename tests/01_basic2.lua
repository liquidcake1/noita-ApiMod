local test_api = ApiMod.get("test")

ApiMod.get("test")

function a (x)
   test_api.set("bar", x)
   coroutine.yield()
end
thing_to_proxy = {}
thing_to_proxy.foo = "bar"
L = coroutine.create(a)
coroutine.resume(L, thing_to_proxy)
collectgarbage()
proxied = test_api.get("bar") -- looks up state[test's proxy of thing_to_proxy], this is still OK

test_api.set("bar", nil) -- looks up state[L]["bar"] but L is gone!!!!
test_api.generate_garbage()

local pollnet = ApiMod.get("pollnet")
