#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include "inc/main.h"
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

typedef void (*scriptRegister_t)(HMODULE, void(*)());
typedef void (*scriptUnregister_t)(HMODULE);
typedef void (*scriptWait_t)(DWORD);

static scriptWait_t pScriptWait = nullptr;
static bool g_registered = false;

void SafeWait(DWORD ms) {
    if (pScriptWait) pScriptWait(ms);
}

void ShowNotify(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_NOTIFICATION(false, true);
}

void ScriptMain() {
    bool notified = false;
    while (true) {
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (!notified && ENTITY::DOES_ENTITY_EXIST(playerPed)) {
            ShowNotify("~g~Mod C++ iOS (.shv.dylib) da hoat dong!");
            notified = true;
        }
        SafeWait(0);
    }
}

void* InitThread(void* arg) {
    for (int i = 0; i < 120; i++) {
        scriptRegister_t reg = (scriptRegister_t)dlsym(RTLD_DEFAULT, "scriptRegister");
        pScriptWait = (scriptWait_t)dlsym(RTLD_DEFAULT, "scriptWait");
        if (reg && pScriptWait) {
            reg((HMODULE)&InitThread, ScriptMain);
            g_registered = true;
            break;
        }
        sleep(1);
    }
    return nullptr;
}

__attribute__((constructor))
static void OnLoad() {
    pthread_t tid;
    pthread_create(&tid, nullptr, InitThread, nullptr);
    pthread_detach(tid);
}

__attribute__((destructor))
static void OnUnload() {
    if (g_registered) {
        scriptUnregister_t unreg = (scriptUnregister_t)dlsym(RTLD_DEFAULT, "scriptUnregister");
        if (unreg) unreg((HMODULE)&InitThread);
    }
}
