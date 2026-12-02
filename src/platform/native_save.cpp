#include "native_save.hpp"

#if defined(__psp__) || defined(PSP)

#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <psputility.h>

#include <cstdio>
#include <cstring>
#include <vector>

namespace balatro {

namespace {

constexpr const char* kGameName = "BALATRO00";
constexpr const char* kFileName = "DATA.BIN";
constexpr size_t kMaxBlob = 256 * 1024;

alignas(64) unsigned char gDataBuf[kMaxBlob];
alignas(64) unsigned int gDisplayList[2048];
alignas(64) unsigned char gIconBuf[64 * 1024];

void slotNameFor(int slot, char out[20]) {
    std::memset(out, 0, 20);
    std::snprintf(out, 20, "SLOT%d", slot + 1);
}

int slotFromName(const char* name) {
    if (std::strncmp(name, "SLOT", 4) == 0 && name[4] >= '1' && name[4] <= '9') {
        const int s = name[4] - '1';
        if (s >= 0 && s < kNativeSlotCount) return s;
    }
    return 0;
}

size_t loadIcon() {
    FILE* f = std::fopen("assets/xmb/ICON0.PNG", "rb");
    if (!f) return 0;
    const size_t n = std::fread(gIconBuf, 1, sizeof(gIconBuf), f);
    std::fclose(f);
    return n;
}

void initDialogCommon(SceUtilitySavedataParam& p) {
    std::memset(&p, 0, sizeof(p));
    p.base.size = sizeof(SceUtilitySavedataParam);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &p.base.language);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &p.base.buttonSwap);
    p.base.graphicsThread = 0x11;
    p.base.accessThread = 0x13;
    p.base.fontThread = 0x12;
    p.base.soundThread = 0x10;
    std::strncpy(p.gameName, kGameName, sizeof(p.gameName) - 1);
    std::strncpy(p.fileName, kFileName, sizeof(p.fileName) - 1);
    p.overwrite = 1;
    p.bind = 0;
    p.focus = PSP_UTILITY_SAVEDATA_FOCUS_LATEST;
}

// The system dialog draws with the GE on top of whatever is in the draw buffer.
// SDL's PSP renderer owns the GU context, so we drive a tiny raw GU frame loop for the
// duration of the dialog: clear -> finish -> sync -> utility update -> vblank -> swap.
// An even number of swaps is always performed so SDL's front/back buffer bookkeeping stays valid.
int runDialogLoop(int (*getStatus)(), void (*update)(int), int (*shutdown)()) {
    int swaps = 0;
    int guard = 0;
    bool shuttingDown = false;
    for (;;) {
        sceGuStart(GU_DIRECT, gDisplayList);
        sceGuScissor(0, 0, 480, 272);
        sceGuClearColor(0xFF1A1410);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        sceGuFinish();
        sceGuSync(0, 0);

        const int status = getStatus();
        if (status == PSP_UTILITY_DIALOG_VISIBLE) {
            update(1);
        } else if (status == PSP_UTILITY_DIALOG_QUIT) {
            if (!shuttingDown) {
                shutdown();
                shuttingDown = true;
            }
        }

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
        ++swaps;

        if (status == PSP_UTILITY_DIALOG_NONE) break;
        if (++guard > 60 * 60 * 30) break; // 30 min safety net
    }
    if (swaps % 2 != 0) {
        sceGuStart(GU_DIRECT, gDisplayList);
        sceGuClearColor(0xFF1A1410);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }
    return 0;
}

NativeSaveResult mapResult(const SceUtilitySavedataParam& p) {
    if (p.base.result == 0) return NativeSaveResult::Ok;
    if (p.base.result == 1) return NativeSaveResult::Cancelled;
    return NativeSaveResult::Error;
}

void fillSlotList(char list[kNativeSlotCount + 1][20]) {
    for (int i = 0; i < kNativeSlotCount; ++i) slotNameFor(i, list[i]);
    std::memset(list[kNativeSlotCount], 0, 20);
}

} // namespace

NativeSaveResult nativeSaveDialog(const std::string& blob, const std::string& title,
                                  const std::string& detail, int& slot) {
    if (blob.empty() || blob.size() > kMaxBlob) return NativeSaveResult::Error;
    std::memcpy(gDataBuf, blob.data(), blob.size());

    static char saveNameList[kNativeSlotCount + 1][20];
    fillSlotList(saveNameList);

    SceUtilitySavedataParam p;
    initDialogCommon(p);
    p.mode = PSP_UTILITY_SAVEDATA_LISTSAVE;
    slotNameFor(slot, p.saveName);
    p.saveNameList = saveNameList;
    p.dataBuf = gDataBuf;
    p.dataBufSize = static_cast<SceSize>(blob.size());
    p.dataSize = static_cast<SceSize>(blob.size());

    std::snprintf(p.sfoParam.title, sizeof(p.sfoParam.title), "Balatro PSP");
    std::snprintf(p.sfoParam.savedataTitle, sizeof(p.sfoParam.savedataTitle), "%s", title.c_str());
    std::snprintf(p.sfoParam.detail, sizeof(p.sfoParam.detail), "%s", detail.c_str());
    p.sfoParam.parentalLevel = 0;

    const size_t iconSize = loadIcon();
    static PspUtilitySavedataListSaveNewData newData;
    std::memset(&newData, 0, sizeof(newData));
    static char newTitle[32];
    std::snprintf(newTitle, sizeof(newTitle), "New Save");
    newData.title = newTitle;
    if (iconSize > 0) {
        p.icon0FileData.buf = gIconBuf;
        p.icon0FileData.bufSize = static_cast<SceSize>(iconSize);
        p.icon0FileData.size = static_cast<SceSize>(iconSize);
        newData.icon0.buf = gIconBuf;
        newData.icon0.bufSize = static_cast<SceSize>(iconSize);
        newData.icon0.size = static_cast<SceSize>(iconSize);
    }
    p.newData = &newData;

    if (sceUtilitySavedataInitStart(&p) != 0) return NativeSaveResult::Error;
    runDialogLoop(sceUtilitySavedataGetStatus, sceUtilitySavedataUpdate, sceUtilitySavedataShutdownStart);

    const NativeSaveResult r = mapResult(p);
    if (r == NativeSaveResult::Ok) slot = slotFromName(p.saveName);
    return r;
}

NativeSaveResult nativeLoadDialog(std::string& outBlob, int& slot) {
    static char saveNameList[kNativeSlotCount + 1][20];
    fillSlotList(saveNameList);
    std::memset(gDataBuf, 0, sizeof(gDataBuf));

    SceUtilitySavedataParam p;
    initDialogCommon(p);
    p.mode = PSP_UTILITY_SAVEDATA_LISTLOAD;
    slotNameFor(slot, p.saveName);
    p.saveNameList = saveNameList;
    p.dataBuf = gDataBuf;
    p.dataBufSize = static_cast<SceSize>(kMaxBlob);
    p.dataSize = 0;

    if (sceUtilitySavedataInitStart(&p) != 0) return NativeSaveResult::Error;
    runDialogLoop(sceUtilitySavedataGetStatus, sceUtilitySavedataUpdate, sceUtilitySavedataShutdownStart);

    const NativeSaveResult r = mapResult(p);
    if (r == NativeSaveResult::Ok) {
        if (p.dataSize == 0 || p.dataSize > kMaxBlob) return NativeSaveResult::Error;
        outBlob.assign(reinterpret_cast<const char*>(gDataBuf), p.dataSize);
        slot = slotFromName(p.saveName);
    }
    return r;
}

} // namespace balatro

#else // Non-PSP (host) builds

namespace balatro {

NativeSaveResult nativeSaveDialog(const std::string&, const std::string&, const std::string&, int&) {
    return NativeSaveResult::Unsupported;
}

NativeSaveResult nativeLoadDialog(std::string&, int&) {
    return NativeSaveResult::Unsupported;
}

} // namespace balatro

#endif
