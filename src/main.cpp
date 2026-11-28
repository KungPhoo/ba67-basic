
#if defined(__EMSCRIPTEN__)
    #include "os_sdl2.h"
// miniaudio needs user interaction to init.
// err: An AudioContext was prevented from starting automatically. It must be created or resumed after a user gesture on the page.

// using OsBackend     = OsSDL2;
using OsSoundsystem = NullSoundSystem;
#else
//     // OsWindowsConsole os;

    #include "os_fpl.h"
// using OsBackend = OsFPL;

    #if defined(BA67_SOUND_BACKEND_NONE)
using OsSoundsystem = NullSoundSystem;
    #else
        #include "soundsystem_soloud.h"
using OsSoundsystem = SoundSystemSoLoud;
    #endif

#endif


#ifdef _WIN32
    #include <Windows.h>
    #include "os_windows_console.h"
#else
    #include "os_posix_console.h"
#endif

#include "basic.h"
#include "unicode.h"
#include <iostream>
#include <vector>

Os* getOsGraphics() {
#if defined(__EMSCRIPTEN__)
    static OsSDL2 os;
#else
    static OsFPL os;
#endif
    return &os;
}

Os* getOsConsole() {
#ifdef _WIN32
    static OsWindowsConsole os;
#else
    static OsPosixConsole os;
#endif
    return &os;
}



#if _DEBUG
    #include "markdown_parser.h"
#endif

#if 0
void cmdWHATEVER(Basic* basic, const std::vector<BA67::Value>& values) {
    // attention! values contains operators (COMMA)
    for (auto& v : values)
    {
        basic->printUtf8String(
            BA67::ValueToString(v).c_str());
    }
}
Basic::Value fktFOO$(Basic* basic, const std::vector<BA67::Value>& values) {
    // attention! values contains operators (COMMA)
    return {"foo"};
}
int main(){
    ...
    // here's how to add your own commands
    basic.commands["WHATEVER"] = cmdWHATEVER;
    // and functions
    basic.functions["FOO$"] = fktFOO$;
    return basic.parseInput("WHATEVER foo$(1,2,3)");
}
#endif

void printfHelp();

// ---------------------------------------
// MAIN
// ---------------------------------------
int main(int argc, char** argv) {
    if (argc == 1) {
        std::cout << "BA67 BASIC\n";
    }
#if _DEBUG
    MarkdownParser::ParseAndApplyManual();
#endif

    // ARGV to UTF-8
    std::vector<std::string> args; // utf-8
#ifdef _WIN32
    (void)argc;
    (void)argv;
    LPWSTR* szArglist;
    int nArgs;
    szArglist = ::CommandLineToArgvW(GetCommandLineW(), &nArgs);
    if (NULL == szArglist) {
        return printf("CommandLineToArgvW failed\n");
    }
    for (int i = 0; i < nArgs; i++) {
        args.push_back(Unicode::toUtf8String(reinterpret_cast<const char16_t*>(szArglist[i])));
    }
    LocalFree(szArglist);
    szArglist = nullptr;
#else
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
#endif


    auto& sets = Os::settings;

#if defined(BA67_GRAPHICS_ENABLE_OPENGL_ON)
    sets.renderMode = BA68settings::RenderMode::OpenGL;
#endif

    #if defined(__linux__)
    if (!getenv("DISPLAY")) {
        printf("DISPLAY not set. Missing X11 display, default to text-output.\n");
        sets.renderMode = BA68settings::RenderMode::Text;
    }
    #endif


    args.push_back(""); // ensure [i] and [i+1]
    for (size_t i = 0; i + 1 < args.size(); ++i) {

        printf("%s\n", args[i].c_str());

        if (args[i] == "--help") {
            printfHelp();
            exit(0);
        }
        if (args[i] == "--fullscreen") {
            sets.fullscreen = true;
        }
        if (args[i] == "--video") {
            if (args[i + 1] == "opengl") {
                sets.renderMode = BA68settings::RenderMode::OpenGL;
                printf("Render mode: OpenGL\n");
            } else if (args[i + 1] == "software") {
                sets.renderMode = BA68settings::RenderMode::Software;
                printf("Render mode: Software\n");
            } else {
                sets.renderMode = BA68settings::RenderMode::Text;
                printf("Render mode: Text Console\n");
            }
        }
        if (args[i] == "--width") {
            sets.winWidth = uint32_t(atoi(args[i + 1].c_str()));
        }
        if (args[i] == "--height") {
            sets.winHeight = uint32_t(atoi(args[i + 1].c_str()));
        }
        if (args[i] == "--crtemulation") {
            if (args[i + 1] == "true") {
                sets.emulateCRT = true;
            } else {
                sets.emulateCRT = false;
            }
        }
        if (args[i] == "--demo") {
            if (args[i + 1] == "true") {
                sets.demoMode = true;
            } else {
                sets.demoMode = false;
            }
        }
    }

    // OsBackend os;
    OsSoundsystem sound;

    Os* os = (sets.renderMode == BA68settings::RenderMode::Text) ? getOsConsole() : getOsGraphics();
    Basic basic(os, &sound);
    basic.init();

    // load boot.bas
    try {
        if (basic.loadProgram("boot.bas")) {
            basic.parseInput("RUN");
            basic.parseInput("NEW");
        } else {
            printf("boot.bas not found\n");
            printf("cd: %s\n", os->getCurrentDirectory().c_str());
        }
    } catch (...) {
        printf("exception while executing boot.bas\n");
    }

    // run bas program from command line
    for (size_t i = 1; i < args.size(); ++i) {
        if (
            (args[i].ends_with(".bas") || args[i].ends_with(".ba67"))
            && basic.loadProgram(args[i])) {
            basic.parseInput("RUN");
            break;
        }
    }
#if defined(__EMSCRIPTEN__)
    basic.parseInput("CHDIR \"CLOUD\": CATALOG:");
#endif


    basic.runInterpreter();
    return int(basic.cpu.RAM[krnl.STATUS]);
}

void printfHelp() {
    printf("BA68 BASIC interpreter. www.ba67.org/\n");
    printf("\n");
    printf("--help                      show this help\n");
    printf("--video        software     (default) use X11 or Windows GDI\n");
    printf("               opengl       Use OpenGL 1.1 glDrawPixels\n");
    printf("               text         Use console text output (no sprites)\n");
    printf("--crtemulation true         (default) enable the CRT RGB emulation\n");
    printf("               false        disable the CRT RGB emulation\n");
    printf("--demo         true         demo mode - slow typing\n");
    printf("               false        (default) normal mode\n");
    printf("--width        n            Initial width of window\n");
    printf("--height       n            Initial height of window\n");
}