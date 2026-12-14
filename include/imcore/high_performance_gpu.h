#pragma once

// Asks hybrid-GPU drivers (NVIDIA Optimus / AMD PowerXpress) to use the high performance GPU.
// The symbols have to be exported by the executable itself, so invoke the macro in the application's
// main.cpp at namespace scope (no trailing semicolon):
//
//   IMCORE_PREFER_HIGH_PERFORMANCE_GPU()
#if defined(_WIN32)
#define IMCORE_PREFER_HIGH_PERFORMANCE_GPU()                                            \
    extern "C" {                                                                        \
    __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;               \
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 0x00000001;        \
    }
#else
#define IMCORE_PREFER_HIGH_PERFORMANCE_GPU()
#endif
