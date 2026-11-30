#include <string>
#include <windows.h>
#include <detours.h>
#include "utils.h"

#pragma comment(lib, "detours.lib")

typedef struct _compat {
    bool        admin;   // run as admin
    std::string mode;    // os mode
    bool        notheme; // disable themes
    uint32_t    color;   // color mode
    bool        vga;     // vga mode
} tcompat;

static tcompat compat;

void load_compat(const std::string filename)
{
    compat.admin = ini_read_bool(filename, "compatibility", "admin");
    compat.mode = str_upper(ini_read_str(filename, "compatibility", "mode"));
    compat.notheme = ini_read_bool(filename, "compatibility", "notheme");
    compat.color = ini_read_int(filename, "compatibility", "color");
    compat.vga = ini_read_bool(filename, "compatibility", "vga");

    if (compat.mode == "WINME") {
        compat.mode = "WIN98";
    } else if (compat.mode == "NT4") {
        compat.mode = "NT4SP5";
    } else if (compat.mode == "WINXP") {
        compat.mode = "WINXPSP3";
    } else if (compat.mode == "VISTA") {
        compat.mode = "VISTARTM";
    } else if (compat.mode == "WIN7") {
        compat.mode = "WIN7RTM";
    } else if (compat.mode == "WIN8") {
        compat.mode = "WIN8RTM";
    }

    if (compat.mode == "WIN95"    || compat.mode == "WIN98" ||
        compat.mode == "NT4SP5"   || compat.mode == "WIN2000" ||
        compat.mode == "WINXPSP2" || compat.mode == "WINXPSP3") {
        compat.admin = true;
    }
}

std::string compat_string()
{
    std::string value;
    auto append = [&value](const std::string &sub) {
        if (sub.empty()) return;
        if (!value.empty()) value.append(" ");
        value.append(sub);
    };

    append(compat.mode);
    if (compat.notheme) {
        append("DISABLETHEMES");
    }
    if (compat.color == 8 || compat.color == 256) {
        append("256COLOR");
    } else if (compat.color == 16 || compat.color == 65536) {
        append("16BITCOLOR");
    }
    if (compat.vga) {
        append("640x480");
    }

    return value;
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                     LPSTR lpCmdLine, int nCmdShow)
{
    const char *smartcda = "smartcda";

    std::string loader = get_module_file_name(0);
    if (loader.empty()) {
        MessageBox(0, "can not detect program path.", smartcda, 0);
        return -1;
    }
    std::string basepath(loader, 0, loader.rfind(L'\\'));
    std::string config = basepath + '\\' + smartcda + ".ini";
    std::string cdahook = basepath + '\\' + smartcda + ".dll";

    load_compat(config);

    if (compat.admin && !is_run_as_admin()) {
        SHELLEXECUTEINFO sei;
        memset(&sei, 0, sizeof(sei));
        sei.cbSize = sizeof(sei);
        sei.lpVerb = "runas";
        sei.lpFile = loader.c_str();
        sei.nShow = SW_NORMAL;
        ShellExecuteEx(&sei);
        return 0;
    }

    std::string game = ini_read_str(config, smartcda, "game");
    if (game.empty()) {
        MessageBox(0, "invalid game settings.", smartcda, 0);
    }
    game = basepath + '\\' + game;
    std::string gamepath(game, 0, game.rfind('\\'));

    // add audiere.dll to path
    std::string path = get_env("PATH");
    path = basepath + ';' + path;
    SetEnvironmentVariable("PATH", path.c_str());

    // compatibility mode
    std::string clayer = compat_string();
    if (!clayer.empty()) {
        SetEnvironmentVariable("__COMPAT_LAYER", clayer.c_str());
    }

    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    return DetourCreateProcessWithDll(
               game.c_str(), nullptr, nullptr, nullptr, FALSE,
               CREATE_DEFAULT_ERROR_MODE, nullptr,
               gamepath.c_str(), &si, &pi, cdahook.c_str(), nullptr) ?
           0 : -1;
}
