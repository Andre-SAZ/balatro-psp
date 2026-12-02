#pragma once

#include <string>

namespace balatro {

enum class NativeSaveResult {
    Ok = 0,
    Cancelled,
    Error,
    Unsupported
};

constexpr int kNativeSlotCount = 3;

// Native PSP "Saved Data Utility" (the same system dialog every PSP game uses).
// Data is stored in ms0:/PSP/SAVEDATA/BALATRO00SLOT1..3 and shows up in the XMB under
// Game > Saved Data Utility. Both calls are blocking: they run the system dialog until the
// player confirms or cancels.
//
// slot is in/out: initial focus on entry, chosen slot (0..2) on success.
NativeSaveResult nativeSaveDialog(const std::string& blob, const std::string& title,
                                  const std::string& detail, int& slot);
NativeSaveResult nativeLoadDialog(std::string& outBlob, int& slot);

} // namespace balatro
