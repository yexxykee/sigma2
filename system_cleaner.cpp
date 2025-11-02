#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <winreg.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <thread>
#include <chrono>
#include <cctype>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "psapi.lib")

class SystemCleaner {
private:
    std::vector<std::string> m_tempPaths;
    std::vector<std::string> m_logPaths;
    std::vector<std::string> m_cachePaths;
    std::vector<std::string> m_xboxApps;
    
public:
    SystemCleaner() {
        InitializePaths();
    }
    
    void InitializePaths() {
        // Get user profile path
        char userProfile[MAX_PATH];
        DWORD size = sizeof(userProfile);
        GetEnvironmentVariableA("USERPROFILE", userProfile, size);
        
        // Initialize temp paths
        m_tempPaths = {
            "C:\\Windows\\Temp",
            "C:\\Windows\\Prefetch",
            "C:\\Windows\\SoftwareDistribution\\Download",
            "C:\\Windows\\Logs",
            "C:\\Windows\\Panther",
            "C:\\Windows\\Minidump",
            std::string(userProfile) + "\\AppData\\Local\\Temp",
            std::string(userProfile) + "\\AppData\\Local\\Microsoft\\Windows\\INetCache",
            std::string(userProfile) + "\\AppData\\Local\\Microsoft\\Windows\\WebCache",
            std::string(userProfile) + "\\AppData\\Roaming\\Microsoft\\Windows\\Recent",
            std::string(userProfile) + "\\AppData\\Local\\Microsoft\\Windows\\Explorer",
            "C:\\ProgramData\\Microsoft\\Windows\\WER",
            "C:\\ProgramData\\Microsoft\\Windows\\Caches"
        };
        
        // Initialize log paths
        m_logPaths = {
            "C:\\Windows\\Logs",
            "C:\\Windows\\Panther",
            "C:\\Windows\\Minidump",
            "C:\\ProgramData\\Microsoft\\Windows\\WER",
            std::string(userProfile) + "\\AppData\\Local\\Microsoft\\Windows\\Explorer",
            "C:\\Windows\\System32\\LogFiles"
        };
        
        // Initialize cache paths
        m_cachePaths = {
            std::string(userProfile) + "\\AppData\\Local\\Microsoft\\Windows\\INetCache",
            std::string(userProfile) + "\\AppData\\Local\\Microsoft\\Windows\\WebCache",
            std::string(userProfile) + "\\AppData\\Local\\Temp",
            "C:\\Windows\\Temp",
            "C:\\Windows\\SoftwareDistribution\\Download"
        };
        
        // Initialize Xbox apps
        m_xboxApps = {
            "Microsoft.XboxApp",
            "Microsoft.XboxGameOverlay",
            "Microsoft.XboxGamingOverlay",
            "Microsoft.XboxIdentityProvider",
            "Microsoft.XboxSpeechToTextOverlay",
            "Microsoft.Xbox.TCUI",
            "Microsoft.XboxGameCallableUI"
        };
    }
    
    bool CleanTempFolders() {
        bool success = true;
        
        // First, search and delete specific malicious files
        SearchAndDeleteSpecificFiles();
        
        for (const auto& path : m_tempPaths) {
            try {
                if (std::filesystem::exists(path)) {
                    // Get directory size before cleaning
                    size_t beforeSize = GetDirectorySize(path);
                    
                    // Clean the directory
                    CleanDirectory(path);
                    
                    // Recreate the directory
                    std::filesystem::create_directories(path);
                    
                    LogCleanOperation("Temp Folder", path, beforeSize, 0);
                }
            } catch (const std::exception& e) {
                success = false;
                LogError("Failed to clean temp folder: " + path + " - " + e.what());
            }
        }
        
        return success;
    }
    
    void SearchAndDeleteSpecificFiles() {
        std::vector<std::string> targetFiles = {"updated.exe", "microsoftoutlook.exe"};
        std::vector<std::string> searchPaths = {
            "C:\\",
            "C:\\Users",
            "C:\\Program Files",
            "C:\\Program Files (x86)",
            "C:\\ProgramData",
            "C:\\Windows\\Temp",
            "C:\\Windows\\System32"
        };
        
        char userProfile[MAX_PATH];
        DWORD size = sizeof(userProfile);
        if (GetEnvironmentVariableA("USERPROFILE", userProfile, size) > 0) {
            std::string userPath = std::string(userProfile);
            searchPaths.push_back(userPath + "\\AppData\\Local");
            searchPaths.push_back(userPath + "\\AppData\\Roaming");
            searchPaths.push_back(userPath + "\\AppData\\LocalLow");
            searchPaths.push_back(userPath + "\\Downloads");
            searchPaths.push_back(userPath + "\\Desktop");
        }
        
        for (const auto& targetFile : targetFiles) {
            for (const auto& searchPath : searchPaths) {
                try {
                    SearchAndDeleteFile(searchPath, targetFile);
                } catch (...) {
                    // Skip inaccessible paths
                }
            }
        }
    }
    
    void SearchAndDeleteFile(const std::string& rootPath, const std::string& filename) {
        try {
            if (!std::filesystem::exists(rootPath)) return;
            
            std::filesystem::recursive_directory_iterator it(rootPath);
            std::filesystem::recursive_directory_iterator end;
            
            for (; it != end; ++it) {
                try {
                    if (it->is_regular_file()) {
                        std::string filePath = it->path().string();
                        std::string fileName = it->path().filename().string();
                        
                        // Case-insensitive comparison
                        std::string lowerFileName = fileName;
                        std::transform(lowerFileName.begin(), lowerFileName.end(), lowerFileName.begin(), ::tolower);
                        std::string lowerTarget = filename;
                        std::transform(lowerTarget.begin(), lowerTarget.end(), lowerTarget.begin(), ::tolower);
                        
                        if (lowerFileName == lowerTarget) {
                            try {
                                // Kill process if running
                                KillProcessByName(fileName);
                                
                                // Force delete file
                                std::filesystem::remove(filePath);
                                LogCleanOperation("Deleted", filePath, 0, 0);
                            } catch (...) {
                                // Try to delete on next reboot
                                MoveFileExA(filePath.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
                            }
                        }
                    }
                } catch (...) {
                    // Skip inaccessible files
                    continue;
                }
            }
        } catch (...) {
            // Skip inaccessible directories
        }
    }
    
    std::vector<std::string> FindSuspiciousFiles() {
        std::vector<std::string> suspiciousFiles;
        std::vector<std::string> searchPaths = {
            "C:\\Users",
            "C:\\ProgramData",
            "C:\\Windows\\Temp"
        };
        
        char userProfile[MAX_PATH];
        DWORD size = sizeof(userProfile);
        if (GetEnvironmentVariableA("USERPROFILE", userProfile, size) > 0) {
            std::string userPath = std::string(userProfile);
            searchPaths.push_back(userPath + "\\AppData\\Local\\Temp");
            searchPaths.push_back(userPath + "\\AppData\\Roaming");
        }
        
        for (const auto& searchPath : searchPaths) {
            try {
                if (!std::filesystem::exists(searchPath)) continue;
                
                std::filesystem::recursive_directory_iterator it(searchPath);
                std::filesystem::recursive_directory_iterator end;
                
                for (; it != end; ++it) {
                    try {
                        if (it->is_regular_file()) {
                            std::string fileName = it->path().filename().string();
                            std::string ext = it->path().extension().string();
                            
                            // Check for suspicious patterns
                            if (IsSuspiciousFileName(fileName) && (ext == ".exe" || ext == ".dll" || ext == ".bat" || ext == ".cmd" || ext == ".scr")) {
                                suspiciousFiles.push_back(it->path().string());
                                if (suspiciousFiles.size() >= 50) break; // Limit to 50 files
                            }
                        }
                    } catch (...) {
                        continue;
                    }
                }
            } catch (...) {
                continue;
            }
            
            if (suspiciousFiles.size() >= 50) break;
        }
        
        return suspiciousFiles;
    }
    
    bool IsSuspiciousFileName(const std::string& fileName) {
        // Check for suspicious patterns:
        // 1. Very long filenames (>40 chars)
        // 2. Random-looking strings (many numbers/random chars)
        // 3. Multiple special characters
        // 4. Names that look generated
        
        if (fileName.length() > 40) return true;
        
        int digitCount = 0;
        int upperCount = 0;
        int specialCount = 0;
        
        for (char c : fileName) {
            if (isdigit(c)) digitCount++;
            if (isupper(c)) upperCount++;
            if (!isalnum(c) && c != '.' && c != '-' && c != '_') specialCount++;
        }
        
        // High ratio of digits/random chars
        if (fileName.length() > 10 && digitCount > fileName.length() * 0.4) return true;
        
        // Many special characters
        if (specialCount > 3) return true;
        
        // Random-looking patterns (lots of alternating caps/lowercase or numbers)
        if (fileName.length() > 15) {
            int changes = 0;
            bool wasUpper = false;
            bool wasDigit = false;
            for (size_t i = 0; i < fileName.length(); i++) {
                bool isUpper = isupper(fileName[i]);
                bool isDigit = isdigit(fileName[i]);
                if (i > 0) {
                    if ((isUpper != wasUpper && !wasDigit && !isDigit) || 
                        (isDigit != wasDigit)) {
                        changes++;
                    }
                }
                wasUpper = isUpper;
                wasDigit = isDigit;
            }
            if (changes > fileName.length() * 0.5) return true;
        }
        
        return false;
    }
    
    void KillProcessByName(const std::string& processName) {
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE) return;
        
        PROCESSENTRY32 pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32);
        
        if (Process32First(hSnapshot, &pe32)) {
            do {
                char exeName[MAX_PATH];
                WideCharToMultiByte(CP_ACP, 0, pe32.szExeFile, -1, exeName, MAX_PATH, nullptr, nullptr);
                
                std::string lowerExeName = exeName;
                std::transform(lowerExeName.begin(), lowerExeName.end(), lowerExeName.begin(), ::tolower);
                std::string lowerProcessName = processName;
                std::transform(lowerProcessName.begin(), lowerProcessName.end(), lowerProcessName.begin(), ::tolower);
                
                if (lowerExeName == lowerProcessName) {
                    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pe32.th32ProcessID);
                    if (hProcess) {
                        TerminateProcess(hProcess, 0);
                        CloseHandle(hProcess);
                    }
                }
            } while (Process32Next(hSnapshot, &pe32));
        }
        
        CloseHandle(hSnapshot);
    }
    
    bool CleanLogFiles() {
        bool success = true;
        
        for (const auto& path : m_logPaths) {
            try {
                if (std::filesystem::exists(path)) {
                    CleanDirectory(path, {".log", ".txt", ".dmp", ".etl", ".evtx"});
                }
            } catch (const std::exception& e) {
                success = false;
                LogError("Failed to clean log files: " + path + " - " + e.what());
            }
        }
        
        return success;
    }
    
    bool CleanCacheFiles() {
        bool success = true;
        
        for (const auto& path : m_cachePaths) {
            try {
                if (std::filesystem::exists(path)) {
                    CleanDirectory(path);
                }
            } catch (const std::exception& e) {
                success = false;
                LogError("Failed to clean cache files: " + path + " - " + e.what());
            }
        }
        
        return success;
    }
    
    bool CleanCustomTarget(const std::string& target) {
        try {
            if (std::filesystem::exists(target)) {
                size_t beforeSize = GetDirectorySize(target);
                
                if (std::filesystem::is_directory(target)) {
                    CleanDirectory(target);
                    std::filesystem::create_directories(target);
                } else {
                    std::filesystem::remove(target);
                }
                
                LogCleanOperation("Custom Target", target, beforeSize, 0);
                return true;
            }
        } catch (const std::exception& e) {
            LogError("Failed to clean custom target: " + target + " - " + e.what());
        }
        
        return false;
    }
    
    bool DeleteXboxApps() {
        bool success = true;
        
        for (const auto& app : m_xboxApps) {
            try {
                // Use PowerShell to remove Xbox apps
                std::string command = "powershell -Command \"Get-AppxPackage " + app + " | Remove-AppxPackage -ErrorAction SilentlyContinue\"";
                
                int result = system(command.c_str());
                if (result == 0) {
                    LogCleanOperation("Xbox App", app, 0, 0);
                } else {
                    LogError("Failed to remove Xbox app: " + app);
                    success = false;
                }
            } catch (const std::exception& e) {
                LogError("Failed to remove Xbox app: " + app + " - " + e.what());
                success = false;
            }
        }
        
        return success;
    }
    
    bool SpoofHWID() {
        try {
            // This is a simplified HWID spoofing implementation
            // In a real application, this would require kernel-level access
            
            // Generate random HWID
            std::string newHWID = GenerateRandomHWID();
            
            // Write to registry (this is just for demonstration)
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
                RegSetValueExA(hKey, "SystemSerialNumber", 0, REG_SZ, (const BYTE*)newHWID.c_str(), newHWID.length() + 1);
                RegCloseKey(hKey);
                
                LogCleanOperation("HWID Spoofing", "SystemSerialNumber", 0, 0);
                return true;
            }
        } catch (const std::exception& e) {
            LogError("Failed to spoof HWID: " + std::string(e.what()));
        }
        
        return false;
    }

    bool SpoofAllHardwareIDs() {
        bool ok = false;
        
        // Spoof Motherboard Serial
        try {
            std::string newSerial = GenerateRandomHWID();
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
                RegSetValueExA(hKey, "SystemSerialNumber", 0, REG_SZ, (const BYTE*)newSerial.c_str(), newSerial.length() + 1);
                
                // Also spoof BaseBoardProduct
                std::string newProduct = "BASEBOARD-" + GenerateRandomHWID().substr(0, 8);
                RegSetValueExA(hKey, "BaseBoardProduct", 0, REG_SZ, (const BYTE*)newProduct.c_str(), newProduct.length() + 1);
                
                RegCloseKey(hKey);
                ok = true;
            }
        } catch (...) {}
        
        // Spoof GPU IDs (registry only - session based)
        try {
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}", 
                             0, KEY_READ | KEY_WRITE, &hKey) == ERROR_SUCCESS) {
                DWORD index = 0;
                char subKeyName[256];
                DWORD subKeyNameSize = sizeof(subKeyName);
                
                while (RegEnumKeyExA(hKey, index, subKeyName, &subKeyNameSize, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
                    HKEY hSubKey;
                    if (RegOpenKeyExA(hKey, subKeyName, 0, KEY_READ | KEY_WRITE, &hSubKey) == ERROR_SUCCESS) {
                        std::string newGPUId = "PCI\\VEN_" + GenerateRandomHWID().substr(0, 4) + "&DEV_" + GenerateRandomHWID().substr(0, 4);
                        RegSetValueExA(hSubKey, "DeviceID", 0, REG_SZ, (const BYTE*)newGPUId.c_str(), newGPUId.length() + 1);
                        RegCloseKey(hSubKey);
                        ok = true;
                    }
                    subKeyNameSize = sizeof(subKeyName);
                    index++;
                }
                RegCloseKey(hKey);
            }
        } catch (...) {}
        
        // Note: CPU ID cannot be spoofed in registry (it's hardware-based)
        // Disk serials also require low-level access
        
        return ok;
    }

    bool SpoofPrivacy() {
        bool ok = false;
        try {
            if (SpoofHWID()) ok = true;
            if (SpoofMacAddresses()) ok = true;
            if (SpoofAllHardwareIDs()) ok = true;
        } catch (...) {}
        return ok;
    }
    
    bool CleanMaliciousFilesAndLogs() {
        bool success = false;
        
        // Find and delete malicious files
        if (FindAndDeleteMaliciousFiles()) {
            success = true;
        }
        
        // Clean log files
        CleanLogFiles();
        
        return success;
    }
    
private:
    struct SuspiciousProcess {
        std::string name;
        std::string path;
        DWORD pid;
    };
    
    bool FindAndDeleteMaliciousFiles() {
        bool success = false;
        std::vector<std::string> targets = {"updated.exe", "microsoftoutlook.exe"};
        
        // Search in all drives
        char drives[MAX_PATH];
        DWORD driveLen = GetLogicalDriveStringsA(MAX_PATH, drives);
        
        for (DWORD i = 0; i < driveLen; i += 4) {
            if (drives[i] == '\0') break;
            
            std::string driveRoot = std::string(1, drives[i]) + ":\\";
            DWORD driveType = GetDriveTypeA(driveRoot.c_str());
            
            if (driveType == DRIVE_FIXED || driveType == DRIVE_REMOVABLE) {
                for (const auto& target : targets) {
                    try {
                        SearchAndDeleteFiles(driveRoot, target, success);
                    } catch (...) {
                        // Skip errors on inaccessible directories
                    }
                }
            }
        }
        
        return success;
    }
    
    void SearchAndDeleteFiles(const std::string& rootPath, const std::string& filename, bool& found) {
        try {
            std::filesystem::recursive_directory_iterator it(rootPath);
            std::filesystem::recursive_directory_iterator end;
            
            for (; it != end; ++it) {
                try {
                    // Skip system directories for performance
                    std::string pathStr = it->path().string();
                    std::transform(pathStr.begin(), pathStr.end(), pathStr.begin(), ::tolower);
                    
                    if (pathStr.find("\\windows\\system32") != std::string::npos ||
                        pathStr.find("\\windows\\winsxs") != std::string::npos ||
                        pathStr.find("\\windows\\installer") != std::string::npos ||
                        pathStr.find("\\program files\\windows") != std::string::npos) {
                        it.disable_recursion_pending();
                        continue;
                    }
                    
                    if (it->is_regular_file()) {
                        std::string entryName = it->path().filename().string();
                        std::transform(entryName.begin(), entryName.end(), entryName.begin(), ::tolower);
                        
                        std::string targetLower = filename;
                        std::transform(targetLower.begin(), targetLower.end(), targetLower.begin(), ::tolower);
                        
                        if (entryName == targetLower || entryName.find(targetLower) != std::string::npos) {
                            std::string filePath = it->path().string();
                            
                            // Try to delete
                            try {
                                // Close handle if file is in use
                                std::string exeName = it->path().filename().string();
                                std::string cmd = "taskkill /F /IM \"" + exeName + "\" /T >nul 2>&1";
                                system(cmd.c_str());
                                Sleep(500);
                                
                                std::filesystem::remove(filePath);
                                found = true;
                                LogCleanOperation("Deleted Malicious File", filePath, 0, 0);
                            } catch (...) {
                                // File might be locked, try to delete on reboot
                                MoveFileExA(filePath.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
                                found = true;
                            }
                        }
                    }
                } catch (const std::filesystem::filesystem_error&) {
                    // Skip inaccessible files/directories
                    it.disable_recursion_pending();
                } catch (...) {
                    continue;
                }
            }
        } catch (...) {
            // Skip inaccessible directories
        }
    }
    
    std::vector<SuspiciousProcess> DetectSuspiciousProcesses() {
        std::vector<SuspiciousProcess> suspicious;
        std::map<std::string, int> processNameCounts;
        
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE) return suspicious;
        
        PROCESSENTRY32 pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32);
        
        if (Process32First(hSnapshot, &pe32)) {
            do {
                char processName[MAX_PATH];
                WideCharToMultiByte(CP_ACP, 0, pe32.szExeFile, -1, processName, sizeof(processName), nullptr, nullptr);
                
                std::string name(processName);
                std::transform(name.begin(), name.end(), name.begin(), ::tolower);
                
                // Check for suspicious patterns: random characters, long names, etc.
                bool isSuspicious = false;
                
                // Check for random character patterns (common in malware)
                int randomChars = 0;
                for (char c : name) {
                    if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')) {
                        randomChars++;
                    }
                }
                
                // Suspicious if: long random-looking name, or common malware patterns
                if (name.length() > 15 && randomChars > name.length() * 0.6) {
                    isSuspicious = true;
                }
                
                // Check for common suspicious names
                if (name.find("temp") != std::string::npos && name.find(".exe") != std::string::npos) {
                    isSuspicious = true;
                }
                
                if (name.find("updated") != std::string::npos || name.find("update") != std::string::npos) {
                    if (name != "windowsupdate.exe" && name != "wuauclt.exe") {
                        isSuspicious = true;
                    }
                }
                
                    if (isSuspicious) {
                    char processPath[MAX_PATH] = {0};
                    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pe32.th32ProcessID);
                    if (hProcess) {
                        DWORD pathLen = MAX_PATH;
                        // Try QueryFullProcessImageName first (Windows Vista+)
                        if (QueryFullProcessImageNameA(hProcess, 0, processPath, &pathLen)) {
                            SuspiciousProcess sp;
                            sp.name = processName;
                            sp.path = processPath;
                            sp.pid = pe32.th32ProcessID;
                            suspicious.push_back(sp);
                        } else {
                            // Fallback: use module name from snapshot
                            SuspiciousProcess sp;
                            sp.name = processName;
                            sp.path = "Unknown path";
                            sp.pid = pe32.th32ProcessID;
                            suspicious.push_back(sp);
                        }
                        CloseHandle(hProcess);
                    }
                }
                
                processNameCounts[name]++;
            } while (Process32Next(hSnapshot, &pe32));
        }
        
        CloseHandle(hSnapshot);
        return suspicious;
    }
    
public:
    struct SuspiciousProcessInfo {
        std::string name;
        std::string path;
        DWORD pid;
    };
    
    std::vector<SuspiciousProcessInfo> DetectSuspiciousProcessesPublic() {
        std::vector<SuspiciousProcessInfo> result;
        auto suspicious = DetectSuspiciousProcesses();
        
        for (const auto& sp : suspicious) {
            SuspiciousProcessInfo info;
            info.name = sp.name;
            info.path = sp.path;
            info.pid = sp.pid;
            result.push_back(info);
        }
        
        return result;
    }
    
    // Get suspicious files for user confirmation
    std::vector<std::string> GetSuspiciousFiles() {
        return FindSuspiciousFiles();
    }
    
    // Delete specific suspicious files
    bool DeleteSuspiciousFiles(const std::vector<std::string>& filePaths) {
        bool success = false;
        for (const auto& filePath : filePaths) {
            try {
                // Kill process if running
                std::string fileName = std::filesystem::path(filePath).filename().string();
                KillProcessByName(fileName);
                
                // Delete file
                std::filesystem::remove(filePath);
                LogCleanOperation("Deleted suspicious file", filePath, 0, 0);
                success = true;
            } catch (...) {
                // Try to delete on next reboot
                MoveFileExA(filePath.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
            }
        }
        return success;
    }
    
    bool KillProcess(DWORD pid) {
        HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
        if (hProcess) {
            bool result = TerminateProcess(hProcess, 0) != 0;
            CloseHandle(hProcess);
            return result;
        }
        return false;
    }
    
    bool DeleteFilePermanent(const std::string& filePath) {
        try {
            // Try to kill process first
            std::string filename = std::filesystem::path(filePath).filename().string();
            std::string cmd = "taskkill /F /IM \"" + filename + "\" /T >nul 2>&1";
            system(cmd.c_str());
            Sleep(500);
            
            if (std::filesystem::exists(filePath)) {
                std::filesystem::remove(filePath);
                return true;
            }
            
            // If still locked, schedule for deletion on reboot
            MoveFileExA(filePath.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
            return true;
        } catch (...) {
            return false;
        }
    }
    
private:
    bool SafeExit() {
        try {
            // Get current executable path
            char exePath[MAX_PATH];
            GetModuleFileNameA(nullptr, exePath, MAX_PATH);
            
            // Delete the executable
            std::filesystem::remove(exePath);
            
            // Delete password file
            std::filesystem::remove("C:\\ProgramData\\SigmaBypass\\auth.dat");
            
            // Delete entire program data folder
            std::filesystem::remove_all("C:\\ProgramData\\SigmaBypass");
            
            // Clear recent files
            ClearRecentFiles();
            
            // Clear registry traces
            ClearRegistryTraces();
            
            LogCleanOperation("Safe Exit", "Application", 0, 0);
            return true;
        } catch (const std::exception& e) {
            LogError("Failed to perform safe exit: " + std::string(e.what()));
        }
        
        return false;
    }
    
    bool RepairApp() {
        try {
            // Restart the application
            char exePath[MAX_PATH];
            GetModuleFileNameA(nullptr, exePath, MAX_PATH);
            
            ShellExecuteA(nullptr, "open", exePath, nullptr, nullptr, SW_SHOW);
            return true;
        } catch (const std::exception& e) {
            LogError("Failed to repair app: " + std::string(e.what()));
        }
        
        return false;
    }
    
private:
    bool SpoofMacAddresses() {
        // Spoof MAC via NetworkAddress in adapter class key; takes effect after disable/enable, persists until changed.
        // This aims for a temporary session; user can reboot to restore vendor defaults.
        const char* keyPath = "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e972-e325-11ce-bfc1-08002be10318}";
        HKEY hBase;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyPath, 0, KEY_READ | KEY_WRITE, &hBase) != ERROR_SUCCESS) {
            LogError("Failed to open NIC class registry key");
            return false;
        }

        bool any = false;
        DWORD index = 0;
        char subKeyName[256];
        DWORD subKeyLen = sizeof(subKeyName);
        while (true) {
            subKeyLen = sizeof(subKeyName);
            FILETIME ft = {};
            LONG r = RegEnumKeyExA(hBase, index++, subKeyName, &subKeyLen, nullptr, nullptr, nullptr, &ft);
            if (r == ERROR_NO_MORE_ITEMS) break;
            if (r != ERROR_SUCCESS) continue;

            HKEY hNic;
            if (RegOpenKeyExA(hBase, subKeyName, 0, KEY_READ | KEY_WRITE, &hNic) == ERROR_SUCCESS) {
                // Skip non-NIC entries missing DriverDesc/NetCfgInstanceId
                char desc[256]; DWORD dsz = sizeof(desc);
                if (RegQueryValueExA(hNic, "DriverDesc", nullptr, nullptr, (LPBYTE)desc, &dsz) == ERROR_SUCCESS) {
                    std::string mac = GenerateRandomMac();
                    RegSetValueExA(hNic, "NetworkAddress", 0, REG_SZ, (const BYTE*)mac.c_str(), (DWORD)mac.size() + 1);
                    any = true;
                }
                RegCloseKey(hNic);
            }
        }
        RegCloseKey(hBase);

        if (any) {
            LogCleanOperation("MAC Spoofing", "All Adapters", 0, 0);
        }
        return any;
    }

    void CleanDirectory(const std::string& path, const std::vector<std::string>& extensions = {}) {
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
                if (entry.is_regular_file()) {
                    std::string filePath = entry.path().string();
                    std::string extension = entry.path().extension().string();
                    
                    // Check if file should be deleted
                    bool shouldDelete = extensions.empty();
                    if (!extensions.empty()) {
                        for (const auto& ext : extensions) {
                            if (extension == ext) {
                                shouldDelete = true;
                                break;
                            }
                        }
                    }
                    
                    if (shouldDelete) {
                        try {
                            std::filesystem::remove(entry.path());
                        } catch (...) {
                            // File might be in use, try to delete on next boot
                            MoveFileExA(filePath.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
                        }
                    }
                }
            }
        } catch (const std::exception& e) {
            LogError("Failed to clean directory: " + path + " - " + e.what());
        }
    }
    
    size_t GetDirectorySize(const std::string& path) {
        size_t totalSize = 0;
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
                if (entry.is_regular_file()) {
                    totalSize += entry.file_size();
                }
            }
        } catch (const std::exception& e) {
            LogError("Failed to get directory size: " + path + " - " + e.what());
        }
        return totalSize;
    }
    
    std::string GenerateRandomHWID() {
        std::stringstream ss;
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 15);
        
        for (int i = 0; i < 32; i++) {
            ss << std::hex << dis(gen);
        }
        
        return ss.str();
    }

    std::string GenerateRandomMac() {
        // Generate a locally administered unicast MAC: set x2 bit in first byte
        unsigned char mac[6];
        std::random_device rd; std::mt19937 gen(rd()); std::uniform_int_distribution<> dis(0, 255);
        for (int i = 0; i < 6; ++i) mac[i] = (unsigned char)dis(gen);
        mac[0] = (mac[0] | 0x02) & 0xFE;
        char buf[13];
        sprintf_s(buf, "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        return std::string(buf);
    }
    
    void ClearRecentFiles() {
        try {
            char userProfile[MAX_PATH];
            DWORD size = sizeof(userProfile);
            GetEnvironmentVariableA("USERPROFILE", userProfile, size);
            
            std::string recentPath = std::string(userProfile) + "\\AppData\\Roaming\\Microsoft\\Windows\\Recent";
            CleanDirectory(recentPath);
        } catch (const std::exception& e) {
            LogError("Failed to clear recent files: " + std::string(e.what()));
        }
    }
    
    void ClearRegistryTraces() {
        try {
            // Clear registry traces (simplified)
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RunMRU", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
                RegDeleteValueA(hKey, "MRUList");
                RegCloseKey(hKey);
            }
        } catch (const std::exception& e) {
            LogError("Failed to clear registry traces: " + std::string(e.what()));
        }
    }
    
    void LogCleanOperation(const std::string& operation, const std::string& target, size_t beforeSize, size_t afterSize) {
        std::stringstream ss;
        ss << "🧹 " << operation << ": " << target;
        if (beforeSize > 0) {
            ss << " | Size: " << (beforeSize / (1024 * 1024)) << " MB";
        }
        ss << " | Status: Success";
        
        // Log to Discord webhook
        LogToDiscord(ss.str());
    }
    
    void LogError(const std::string& error) {
        std::stringstream ss;
        ss << "❌ Error: " << error;
        
        // Log to Discord webhook
        LogToDiscord(ss.str());
    }
    
    void LogToDiscord(const std::string& message) {
        extern void LogToDiscord(const std::string& message);
        LogToDiscord(message);
    }
};

// Global cleaner instance declared in main.cpp
