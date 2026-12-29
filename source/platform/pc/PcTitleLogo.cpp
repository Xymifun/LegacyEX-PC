#include "platform/pc/PcTitleLogo.hpp"

#include "platform/pc/PcButtonGlyphs.hpp"
#include "platform/pc/PcDisplay.hpp"
#include "platform/pc/PcPaths.hpp"
#include "platform/pc/PcSettings.hpp"

#include "game/client/render/TexturePack.hpp"
#include "game/client/render/TexturePackRepository.hpp"
#include "game/core/DLCPack.hpp"
#include "game/core/Minecraft.hpp"

#include <string.h>
#include <string>

namespace
{
const char* const sFiles[kPcTitleLogoCount] = {
    "Default",
    "WiiU",
    "Xbox360",
    "XboxOne",
    "PS3",
    "PS4",
    "PSVita"};
const wchar_t* const sNames[kPcTitleLogoCount] = {
    L"Default",
    L"Wii U",
    L"Xbox 360",
    L"Xbox One",
    L"PS3",
    L"PS4",
    L"PS Vita"};
const wchar_t* const STOCK_LOGO_PACKS[] = {
    L"Candy Texture Pack",
    L"Cartoon Texture Pack",
    L"City Texture Pack",
    L"Fantasy Texture Pack",
    L"Halloween 2015",
    L"Natural Texture Pack",
    L"Pattern Texture Pack",
    L"Plastic Texture Pack",
    L"Steampunk Texture Pack",
    L"Super Cute Texture Pack"};

enum Variant
{
    eVariant_None,
    eVariant_Normal,
    eVariant_Festive
};

Variant SelectedVariant()
{
    Minecraft* mc = Minecraft::GetInstance();
    if (mc == 0 || mc->mTexturePackRepository == 0)
        return eVariant_Normal;
    TexturePack* pk = mc->mTexturePackRepository->getSelected();
    if (pk == 0 || pk == TexturePackRepository::defaultTexturePack)
        return eVariant_Normal;
    DLCPack* dlc = pk->getDLCPack();
    if (dlc == 0)
        return eVariant_None;
    std::wstring name = dlc->getName();
    const size_t half = name.size() / 2;
    if (name.substr(0, half) == name.substr(half))
        name.erase(half);
    if (name == L"Festive")
        return eVariant_Festive;
    for (unsigned int i = 0; i < sizeof(STOCK_LOGO_PACKS) / sizeof(STOCK_LOGO_PACKS[0]); ++i)
    {
        if (name == STOCK_LOGO_PACKS[i])
            return eVariant_Normal;
    }
    return eVariant_None;
}
}

const wchar_t* PcTitleLogoName(int lg)
{
    return lg >= 0 && lg < kPcTitleLogoCount ? sNames[lg] : sNames[0];
}

int PcTitleLogoTexture(const char* name, int textureId, bool* smooth)
{
    const int lg = PcSettingsTitleLogo();
    if (lg < 0 || lg >= kPcTitleLogoCount)
        return textureId;
    const bool small = strcmp(name, "MenuTitleSmall") == 0;
    if (strcmp(name, "MenuTitle") != 0 && !small)
        return textureId;
    const Variant variant = SelectedVariant();
    if (variant == eVariant_None)
        return textureId;
    int res = variant == eVariant_Festive ? PcUiTexture("PC/TitleLogos/Festive.png") : -1;
    if (res < 0)
        res = PcUiTexture(std::string("PC/TitleLogos/") + sFiles[lg] + ".png");
    if (res < 0)
        return textureId;
    int w = 0;
    int h = 0;
    PcGetRenderSize(&w, &h);
    *smooth = (small ? 321 : 571) * h / 720 < 800;
    return res;
}
