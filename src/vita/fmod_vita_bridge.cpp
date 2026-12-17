#include <psp2/io/stat.h>

extern "C" {
    #include "so_util/so_util.h"
    extern so_default_dynlib default_dynlib[];
    extern size_t default_dynlib_size;
}

so_module fmod_mod, fmodstudio_mod;

const char* load_first_available(so_module* mod, const char* path1, const char* path2, uintptr_t base_addr) {
    SceIoStat stat;
    const char* chosen = (sceIoGetstat(path1, &stat) >= 0) ? path1 : path2;
    so_file_load(mod, chosen, base_addr);
    return chosen;
}

void fmod_vita_init() {
    load_first_available(&fmod_mod, "app0:libfmodL.so", "app0:libfmod.so", 0x98000000);
    so_relocate(&fmod_mod);
    so_resolve(&fmod_mod, default_dynlib, default_dynlib_size, 0);
    so_flush_caches(&fmod_mod);
    so_initialize(&fmod_mod);

    load_first_available(&fmodstudio_mod, "app0:libfmodstudioL.so", "app0:libfmodstudio.so", 0x9A000000);
    so_relocate(&fmodstudio_mod);
    so_resolve(&fmodstudio_mod, default_dynlib, default_dynlib_size, 0);
    so_flush_caches(&fmodstudio_mod);
    so_initialize(&fmodstudio_mod);
}