#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <fstream>
#include <filesystem>
#include "resource.h"

extern HWND g_hWnd;
extern bool g_isAuthenticated;

// Password dialog procedure
INT_PTR CALLBACK PasswordDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG: {
            // Center the dialog
            RECT rect, parentRect;
            GetWindowRect(hDlg, &rect);
            GetWindowRect(GetParent(hDlg), &parentRect);
            
            int x = parentRect.left + (parentRect.right - parentRect.left - (rect.right - rect.left)) / 2;
            int y = parentRect.top + (parentRect.bottom - parentRect.top - (rect.bottom - rect.top)) / 2;
            
            SetWindowPos(hDlg, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            
            // Set focus to password edit
            SetFocus(GetDlgItem(hDlg, IDC_PASSWORD_EDIT));
            return TRUE;
        }

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_LOGIN_BUTTON: {
                    char password[256];
                    GetDlgItemTextA(hDlg, IDC_PASSWORD_EDIT, password, sizeof(password));
                    
                    // Log attempt without plaintext
                    extern void LogToDiscord(const std::string& message);
                    LogToDiscord(std::string("Auth attempt: length=") + std::to_string((int)strlen(password)));

                    if (strcmp(password, "sigma") == 0) {
                        // Password correct - save to file
                        try {
                            std::filesystem::create_directories("C:\\ProgramData\\SigmaBypass");
                            std::ofstream file("C:\\ProgramData\\SigmaBypass\\auth.dat");
                            if (file.is_open()) {
                                file << "authenticated";
                                file.close();
                            }
                        } catch (...) {
                            // Log error
                        }
                        
                        g_isAuthenticated = true;
                        LogToDiscord("Auth success");
                        EndDialog(hDlg, IDOK);
                        InvalidateRect(g_hWnd, nullptr, TRUE);
                    } else {
                        MessageBox(hDlg, L"Invalid password!", L"Error", MB_OK | MB_ICONERROR);
                        LogToDiscord("Auth failed");
                        SetDlgItemText(hDlg, IDC_PASSWORD_EDIT, L"");
                    }
                    break;
                }
                
                case IDC_CANCEL_BUTTON:
                    EndDialog(hDlg, IDCANCEL);
                    PostQuitMessage(0);
                    break;
            }
            break;

        case WM_CLOSE:
            EndDialog(hDlg, IDCANCEL);
            PostQuitMessage(0);
            break;
    }
    return FALSE;
}
