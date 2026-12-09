#include "cli/folder_picker.h"

#ifdef _WIN32

#include <windows.h>
#include <shobjidl.h>

namespace {

std::wstring to_wide(const std::string& utf8) {
    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    std::wstring wide(size > 0 ? size - 1 : 0, L'\0');
    if (size > 1)
        MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, wide.data(), size);
    return wide;
}

}

folder_choice pick_folder(const std::string& title) {
    folder_choice choice{pick_status::unavailable, {}};

    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    IFileOpenDialog* dialog = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&dialog)))) {
        DWORD options = 0;
        dialog->GetOptions(&options);
        dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        dialog->SetTitle(to_wide(title).c_str());

        HRESULT shown = dialog->Show(GetForegroundWindow());
        if (shown == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
            choice.status = pick_status::cancelled;
        } else if (SUCCEEDED(shown)) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialog->GetResult(&item))) {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                    choice = {pick_status::picked, std::filesystem::path(path)};
                    CoTaskMemFree(path);
                }
                item->Release();
            }
        }
        dialog->Release();
    }

    if (SUCCEEDED(init))
        CoUninitialize();
    return choice;
}

#else

#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>

namespace {

bool has_command(const char* name) {
    std::string check = std::string("command -v ") + name + " >/dev/null 2>&1";
    return std::system(check.c_str()) == 0;
}

std::string shell_quote(const std::string& s) {
    std::string quoted = "'";
    for (char c : s) {
        if (c == '\'')
            quoted += "'\\''";
        else
            quoted += c;
    }
    return quoted + "'";
}

folder_choice run_picker(const std::string& command) {
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe)
        return {pick_status::unavailable, {}};

    std::string output;
    char buffer[512];
    while (std::fgets(buffer, sizeof(buffer), pipe))
        output += buffer;

    int status = pclose(pipe);
    while (!output.empty() && (output.back() == '\n' || output.back() == '\r'))
        output.pop_back();

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0 && !output.empty())
        return {pick_status::picked, std::filesystem::path(output)};
    return {pick_status::cancelled, {}};
}

}

folder_choice pick_folder(const std::string& title) {
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY"))
        return {pick_status::unavailable, {}};

    if (has_command("zenity"))
        return run_picker("zenity --file-selection --directory --title=" + shell_quote(title) +
                          " 2>/dev/null");
    if (has_command("kdialog"))
        return run_picker("kdialog --getexistingdirectory . --title " + shell_quote(title) +
                          " 2>/dev/null");
    return {pick_status::unavailable, {}};
}

#endif
