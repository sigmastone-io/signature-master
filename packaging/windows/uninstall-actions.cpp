// SPDX-FileCopyrightText: 2026 Sigmastone OÜ
// SPDX-License-Identifier: Apache-2.0

// The two custom actions of the MSI. Both run only when the product is removed, and never when
// an upgrade removes the older version; signature-master.wxs schedules them and holds the paths
// and the text.
//
//   AskAboutUserData        asks whether to remove the user's settings and signature log as
//                           well, with a Yes/No message box that Windows Installer shows
//                           itself. Yes sets REMOVEUSERDATA=1; the RemoveFile rows in the MSI
//                           then remove the files. Without a user interface (msiexec /qn) there
//                           is no answer, and the data is kept.
//   RemoveStartWithWindows  deletes the "Start with Windows" entry, which the application writes
//                           itself and the MSI therefore cannot remove with a registry table.
//
// Neither action fails the removal: whatever goes wrong here, the product is still removed.

#include <windows.h>

#include <msi.h>
#include <msiquery.h>

#include <string>

namespace {

std::wstring property(MSIHANDLE session, const wchar_t* name) {
    wchar_t empty[1] = L"";
    DWORD size = 0;
    if (MsiGetPropertyW(session, name, empty, &size) != ERROR_MORE_DATA) {
        return {};
    }
    std::wstring value(++size, L'\0');
    if (MsiGetPropertyW(session, name, value.data(), &size) != ERROR_SUCCESS) {
        return {};
    }
    value.resize(size);
    return value;
}

bool exists(const std::wstring& path) {
    return !path.empty() && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

} // namespace

extern "C" __declspec(dllexport) UINT __stdcall AskAboutUserData(MSIHANDLE session) {
    // Nothing to ask about if this user never ran the desk.
    if (!exists(property(session, L"SM_SETTINGSFILE")) &&
        !exists(property(session, L"SM_DATADIR"))) {
        return ERROR_SUCCESS;
    }
    // SetProperty has filled in the paths; the text is final.
    const std::wstring question = property(session, L"SM_UNINSTALLQUESTION");
    if (question.empty()) {
        return ERROR_SUCCESS;
    }

    // The text goes in a field, not in the template, so that a bracket in a path is not
    // taken for a property reference.
    PMSIHANDLE record = MsiCreateRecord(1);
    MsiRecordSetStringW(record, 0, L"[1]");
    MsiRecordSetStringW(record, 1, question.c_str());

    // No is the default button. Without a user interface the call returns 0, which is no answer.
    const int answer = MsiProcessMessage(
        session,
        static_cast<INSTALLMESSAGE>(INSTALLMESSAGE_USER | MB_YESNO | MB_ICONQUESTION |
                                    MB_DEFBUTTON2),
        record);
    if (answer == IDYES) {
        MsiSetPropertyW(session, L"REMOVEUSERDATA", L"1");
    }
    return ERROR_SUCCESS;
}

// Deferred and impersonated, so it runs as the user who removes the product. The value's name is
// the one Settings::setStartWithWindows writes.
extern "C" __declspec(dllexport) UINT __stdcall RemoveStartWithWindows(MSIHANDLE) {
    HKEY user = nullptr;
    if (RegOpenCurrentUser(KEY_READ, &user) != ERROR_SUCCESS) {
        return ERROR_SUCCESS;
    }
    HKEY run = nullptr;
    if (RegOpenKeyExW(user, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                      KEY_SET_VALUE, &run) == ERROR_SUCCESS) {
        RegDeleteValueW(run, L"SignatureMaster");
        RegCloseKey(run);
    }
    RegCloseKey(user);
    return ERROR_SUCCESS;
}
