# GCC 10 compiles C++ as C++14 by default. The flexlib classes need C++17.
Import("env")
env.Append(CXXFLAGS=["-std=gnu++17"])
