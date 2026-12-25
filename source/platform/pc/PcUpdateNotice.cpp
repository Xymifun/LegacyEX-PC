#include "platform/pc/PcUpdateNotice.hpp"

#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcSettings.hpp"

#include "game/client/render/Font.hpp"
#include "game/client/render/Renderer.hpp"
#include "game/client/render/Textures.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Minecraft.hpp"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include <atomic>
#include <string>

static const int SHOW_TIME = 5000;
static const int FADE_TIME = 1000;

static const int TEXT_SCALE = 2;
static const int LINE_HEIGHT = 10;
static const int MARGIN = 5;
static const int LINE_COUNT = 3;
static const wchar_t* const LINES[LINE_COUNT] = {L"Update available!", L"Try updating in the launcher or using the",
                                                 L"update script in your game folder."};

static std::string buildText;
static std::string newUpdate;
static std::atomic<bool> updateFound(false);
static bool titleInFront = false;
static unsigned long long showStart = 0;

static std::string FindValue(const std::string& text, const std::string& key)
{
    size_t start = 0;
    while (start < text.size())
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(start, end - start);
        if (line.compare(0, key.size() + 1, key + " ") == 0)
        {
            std::string value = line.substr(key.size() + 1);
            return value.substr(0, value.find_first_of(" \r"));
        }
        start = end + 1;
    }
    return "";
}

static void* CheckThread(void*)
{
    std::string latest;
    if (!PcOsDownloadText(FindValue(buildText, "check"), &latest))
    {
        printf("[pc] update: could not check for updates\n");
        return 0;
    }
    const std::string files = FindValue(latest, "files");
    const std::string assets = FindValue(latest, "assets");
    if (files.empty() || assets.empty())
        return 0;
    const bool same = files == FindValue(buildText, "files") && assets == FindValue(buildText, "assets");
    const long long latestTime = atoll(FindValue(latest, "time").c_str());
    const long long ourTime = atoll(FindValue(buildText, "time").c_str());
    if (same || latestTime <= ourTime)
    {
        printf("[pc] update: no newer build\n");
        return 0;
    }
    printf("[pc] update: a newer build is out (%s)\n", FindValue(latest, "build").c_str());
    newUpdate = files + "-" + assets;
    updateFound = true;
    return 0;
}

void PcUpdateNoticeStart()
{
    FILE* file = fopen((PcOsProgramFolder() + "BUILD.txt").c_str(), "rb");
    if (file == 0)
        return;
    char buffer[2048];
    const size_t size = fread(buffer, 1, sizeof(buffer), file);
    fclose(file);
    buildText.assign(buffer, size);
    if (FindValue(buildText, "check").empty())
        return;
    pthread_t thread;
    if (pthread_create(&thread, 0, CheckThread, 0) == 0)
        pthread_detach(thread);
}

void PcUpdateNoticeTitleDrawn(bool inFront)
{
    titleInFront = inFront;
}

static void DrawNotice(float alpha)
{
    Minecraft* minecraft = Minecraft::GetInstance();
    if (minecraft == NULL || minecraft->mFont == NULL)
        return;
    Font* font = minecraft->mFont;

    int width = 0;
    for (int i = 0; i < LINE_COUNT; i++)
    {
        if (font->width(LINES[i]) > width)
            width = font->width(LINES[i]);
    }
    const int x = 1280 / TEXT_SCALE - MARGIN - width;
    const int y = 720 / TEXT_SCALE - MARGIN - LINE_COUNT * LINE_HEIGHT;

    gRenderer->StartFrame();
    GlStateManager::matrixMode(1);
    GlStateManager::loadIdentity();
    GlStateManager::ortho(0.0, 1280.0, 720.0, 0.0, 1000.0, 3000.0);
    GlStateManager::matrixMode(0);
    GlStateManager::loadIdentity();
    GlStateManager::translatef(0.0f, 0.0f, -2000.0f);
    GlStateManager::scalef(static_cast<float>(TEXT_SCALE), static_cast<float>(TEXT_SCALE), 1.0f);
    GlStateManager::disableDepthTest();
    GlStateManager::disableAlphaTest();
    GlStateManager::enableBlend();
    GlStateManager::blendFunc(4, 5);
    GlStateManager::color4f(1.0f, 1.0f, 1.0f, 1.0f);
    minecraft->mTextures->clearLastBoundId();
    const unsigned int color = (static_cast<unsigned int>(alpha * 255.0f) << 24) | 0xFFFF00;
    for (int i = 0; i < LINE_COUNT; i++)
        font->drawShadow(LINES[i], x, y + i * LINE_HEIGHT, static_cast<int>(color));
    minecraft->mTextures->clearLastBoundId();
    GlStateManager::enableAlphaTest();
    GlStateManager::color4f(1.0f, 1.0f, 1.0f, 1.0f);
}

void PcUpdateNoticeDraw()
{
    const bool onTitle = titleInFront;
    titleInFront = false;
    if (!updateFound || PcSettingsUpdateNotice() == newUpdate)
        return;
    if (!onTitle)
    {
        showStart = 0;
        return;
    }
    const unsigned long long now = PcOsMonotonicNanoseconds() / 1000000;
    if (showStart == 0)
        showStart = now;
    const int time = static_cast<int>(now - showStart);
    if (time >= SHOW_TIME + FADE_TIME)
    {
        PcSettingsSetUpdateNotice(newUpdate);
        PcSettingsSave();
        return;
    }
    float alpha = 1.0f;
    if (time > SHOW_TIME)
        alpha = 1.0f - static_cast<float>(time - SHOW_TIME) / FADE_TIME;
    if (alpha > 0.05f)
        DrawNotice(alpha);
}
