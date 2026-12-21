// The part of ScriptHookRDR2.dll's interface this mod uses. The import library is generated at build time.
#pragma once
#include <windows.h>
#include <cstring>
#include <type_traits>

#define SHV __declspec(dllimport)
typedef void (*KeyboardHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
SHV void keyboardHandlerRegister(KeyboardHandler handler);
SHV void keyboardHandlerUnregister(KeyboardHandler handler);
SHV void scriptWait(DWORD time);
SHV void scriptRegister(HMODULE module, void (*main)());
SHV void scriptUnregister(HMODULE module);
SHV void nativeInit(UINT64 hash);
SHV void nativePush64(UINT64 value);
SHV PUINT64 nativeCall();
SHV UINT64* getGlobalPtr(int globalId);

template <typename T> void Push(T value) {
    static_assert(sizeof(T) <= 8);
    UINT64 raw = 0;
    std::memcpy(&raw, &value, sizeof(T));
    nativePush64(raw);
}
template <typename R, typename... A> R Invoke(UINT64 hash, A... args) {
    nativeInit(hash);
    (Push(args), ...);
    UINT64* result = nativeCall();
    if constexpr (!std::is_void_v<R>) {
        R value{};
        if (result) std::memcpy(&value, result, sizeof(R));
        return value;
    }
}
