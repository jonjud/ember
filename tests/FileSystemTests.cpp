#include "Engine/Core/FileSystem.hpp"
#include "TestSupport.hpp"

#include <string>

int main()
{
    const std::string asciiPath = "Assets/Sprites/player.png";
    EMBER_CHECK(ember::PathToUtf8(ember::PathFromUtf8(asciiPath)) == asciiPath);

    const std::string utf8Path =
        "Assets/\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA1/sprite.png";
    EMBER_CHECK(ember::PathToUtf8(ember::PathFromUtf8(utf8Path)) == utf8Path);

    EMBER_CHECK(ember::PathFromUtf8("").empty());
    return 0;
}
