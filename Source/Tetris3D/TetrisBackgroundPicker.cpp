#include "TetrisBackgroundPicker.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include <commdlg.h>
#endif

namespace TetrisBackgroundPicker
{
    bool IsSupportedImage(const FString& Path)
    {
        const FString Extension = FPaths::GetExtension(Path).ToLower();
        return Extension == TEXT("png") || Extension == TEXT("jpg") ||
            Extension == TEXT("jpeg") || Extension == TEXT("bmp");
    }

    bool SelectImage(FString& OutPath)
    {
#if PLATFORM_WINDOWS
        // Native runtime API, not the non-redistributable UE DesktopPlatform module.
        // OFN_NOCHANGEDIR prevents the dialog from changing the process working directory.
        TArray<WCHAR> Buffer;
        Buffer.SetNumZeroed(32768);
        OPENFILENAMEW Dialog = {};
        Dialog.lStructSize = sizeof(Dialog);
        Dialog.hwndOwner = GetActiveWindow();
        Dialog.lpstrFile = Buffer.GetData();
        Dialog.nMaxFile = static_cast<DWORD>(Buffer.Num());
        Dialog.lpstrFilter = L"Images (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0\0";
        Dialog.lpstrTitle = L"Select background image";
        Dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
            OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
        if (!GetOpenFileNameW(&Dialog)) return false;
        const FString Selected(Buffer.GetData());
        if (!IsSupportedImage(Selected) || !IFileManager::Get().FileExists(*Selected)) return false;
        OutPath = Selected;
        return true;
#else
        return false;
#endif
    }
}
