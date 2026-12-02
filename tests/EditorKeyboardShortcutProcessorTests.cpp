#include "Editor/EditorKeyboardShortcutProcessor.hpp"

#include <cstdlib>
#include <iostream>

namespace
{
int failures = 0;
void Check(bool ok, const char* message)
{
    if (!ok) { std::cerr << "FAILED: " << message << '\n'; ++failures; }
}
SDL_KeyboardEvent Key(SDL_Keycode code, SDL_Keymod mod = SDL_KMOD_NONE)
{
    SDL_KeyboardEvent key{};
    key.key = code;
    key.mod = mod;
    return key;
}
}

int main()
{
    using namespace ember;
    int docs=0, select=0, undo=0, redo=0, save=0, play=0, stop=0, duplicate=0, remove=0;
    EditorKeyboardShortcutActions actions{
        .showDocumentation=[&]{++docs;}, .selectAll=[&]{++select;},
        .undo=[&]{++undo;}, .redo=[&]{++redo;}, .saveScene=[&]{++save;},
        .startPlayMode=[&]{++play;}, .stopPlayMode=[&]{++stop;},
        .duplicateSelection=[&]{++duplicate;}, .deleteSelection=[&]{++remove;}
    };
    Check(EditorKeyboardShortcutProcessor::Process(Key(SDLK_F1),false,false,actions),"F1 handled");
    Check(!EditorKeyboardShortcutProcessor::Process(Key(SDLK_F1),true,false,actions),"Captured key ignored");
    Check(docs==1,"Keyboard capture prevents F1 action");
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_Z,SDL_KMOD_CTRL),false,false,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_Z,static_cast<SDL_Keymod>(SDL_KMOD_CTRL|SDL_KMOD_SHIFT)),false,false,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_Y,SDL_KMOD_CTRL),false,false,actions);
    Check(undo==1 && redo==2,"Undo/redo shortcuts dispatch correctly");
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_S,SDL_KMOD_CTRL),false,false,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_A,SDL_KMOD_CTRL),false,false,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_D,SDL_KMOD_CTRL),false,false,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_DELETE),false,false,actions);
    Check(save==1 && select==1 && duplicate==1 && remove==1,"Scene shortcuts dispatch");
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_F5),false,false,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_F5,SDL_KMOD_SHIFT),false,false,actions);
    Check(play==1 && stop==1,"F5 starts and Shift+F5 stops Play Mode");
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_A,SDL_KMOD_CTRL),false,true,actions);
    (void) EditorKeyboardShortcutProcessor::Process(Key(SDLK_F1),false,true,actions);
    Check(select==1 && docs==2,"Play Mode blocks scene editing but keeps global shortcuts");
    Check(!EditorKeyboardShortcutProcessor::Process(Key(SDLK_Q),false,false,actions),"Unknown key ignored");
    if(failures){std::cerr<<failures<<" keyboard shortcut test(s) failed.\n";return EXIT_FAILURE;}
    std::cout<<"All keyboard shortcut processor tests passed.\n";
    return EXIT_SUCCESS;
}
