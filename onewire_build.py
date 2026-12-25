"""Allow upstream OneWire 2.3.8 warnings only in its own translation unit."""
Import("env")


def compile_onewire(env, node):
    local = env.Clone()
    local.Append(CCFLAGS=["-Wno-error"], CXXFLAGS=["-Wno-error"])
    return local.Object(node)[0]


env.AddBuildMiddleware(compile_onewire, "*/OneWire/OneWire.cpp")
