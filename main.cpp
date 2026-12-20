extern "C" {
#include "inc/main.h"
}
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"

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
        WAIT(0);
    }
}

__attribute__((constructor))
static void OnLoad() {
    scriptRegister((HMODULE)&OnLoad, ScriptMain);
}

__attribute__((destructor))
static void OnUnload() {
    scriptUnregister((HMODULE)&OnLoad);
}
