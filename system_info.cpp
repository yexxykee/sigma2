#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winternl.h>
#include <lmcons.h>
#include <iphlpapi.h>
#include <psapi.h>
#include <wininet.h>
#include <tlhelp32.h>
#include <winreg.h>
#include <winsvc.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <chrono>
#include <thread>
#include <fstream>
#include <filesystem>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "ntdll.lib")

class SystemInfoGatherer {
private:
    std::string m_hwId;
    std::string m_externalIP;
    std::string m_country;
    std::string m_city;
    std::string m_computerName;
    std::string m_username;
    std::string m_osVersion;
    std::string m_buildNumber;
    std::string m_architecture;
    std::string m_cpuInfo;
    std::string m_memoryInfo;
    std::string m_gpuInfo;
    std::string m_motherboardInfo;
    std::string m_biosInfo;
    std::string m_networkAdapters;
    std::string m_installedSoftware;
    std::string m_runningProcesses;
    std::string m_services;
    std::string m_registryInfo;
    std::string m_fileSystemInfo;
    std::string m_securityInfo;
    std::string m_performanceInfo;
    
public:
    SystemInfoGatherer() {
        Initialize();
    }
    
    void Initialize() {
        // Initialize Winsock
        WSADATA wsaData;
        WSAStartup(MAKEWORD(2, 2), &wsaData);
        
        // Gather all system information
        GatherBasicInfo();
        GatherHardwareInfo();
        GatherNetworkInfo();
        GatherSoftwareInfo();
        GatherSecurityInfo();
        GatherPerformanceInfo();
    }
    
    ~SystemInfoGatherer() {
        WSACleanup();
    }
    
    void GatherBasicInfo() {
        // Computer name
        char computerName[MAX_COMPUTERNAME_LENGTH + 1];
        DWORD size = sizeof(computerName);
        GetComputerNameA(computerName, &size);
        m_computerName = computerName;
        
        // Username
        char username[UNLEN + 1];
        size = sizeof(username);
        GetUserNameA(username, &size);
        m_username = username;
        
        // OS Version
        OSVERSIONINFOEX osvi;
        ZeroMemory(&osvi, sizeof(OSVERSIONINFOEX));
        osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEX);
        GetVersionEx((OSVERSIONINFO*)&osvi);
        
        std::stringstream ss;
        ss << "Windows " << osvi.dwMajorVersion << "." << osvi.dwMinorVersion;
        if (osvi.dwMajorVersion == 10) {
            ss << " (Windows 10/11)";
        }
        m_osVersion = ss.str();
        
        // Build number
        ss.str("");
        ss << osvi.dwBuildNumber;
        m_buildNumber = ss.str();
        
        // Architecture
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        m_architecture = (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64) ? "x64" : "x86";
    }
    
    void GatherHardwareInfo() {
        // CPU Information
        int cpuInfo[4];
        char cpuBrand[0x40];
        __cpuid(cpuInfo, 0x80000002);
        memcpy(cpuBrand, cpuInfo, sizeof(cpuInfo));
        __cpuid(cpuInfo, 0x80000003);
        memcpy(cpuBrand + 16, cpuInfo, sizeof(cpuInfo));
        __cpuid(cpuInfo, 0x80000004);
        memcpy(cpuBrand + 32, cpuInfo, sizeof(cpuInfo));
        m_cpuInfo = std::string(cpuBrand);
        
        // Memory Information
        MEMORYSTATUSEX memInfo;
        memInfo.dwLength = sizeof(MEMORYSTATUSEX);
        GlobalMemoryStatusEx(&memInfo);
        
        std::stringstream ss;
        ss << (memInfo.ullTotalPhys / (1024 * 1024 * 1024)) << " GB RAM";
        m_memoryInfo = ss.str();
        
        // GPU Information
        GatherGPUInfo();
        
        // Motherboard Information
        GatherMotherboardInfo();
        
        // BIOS Information
        GatherBIOSInfo();
        
        // HWID Generation
        GenerateHWID();
    }
    
    void GatherGPUInfo() {
        // Get GPU information from registry
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}", 
                         0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            
            DWORD index = 0;
            char subKeyName[256];
            DWORD subKeyNameSize = sizeof(subKeyName);
            
            while (RegEnumKeyExA(hKey, index, subKeyName, &subKeyNameSize, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
                HKEY hSubKey;
                if (RegOpenKeyExA(hKey, subKeyName, 0, KEY_READ, &hSubKey) == ERROR_SUCCESS) {
                    char driverDesc[256];
                    DWORD driverDescSize = sizeof(driverDesc);
                    
                    if (RegQueryValueExA(hSubKey, "DriverDesc", nullptr, nullptr, (LPBYTE)driverDesc, &driverDescSize) == ERROR_SUCCESS) {
                        if (m_gpuInfo.empty()) {
                            m_gpuInfo = driverDesc;
                        } else {
                            m_gpuInfo += "; " + std::string(driverDesc);
                        }
                    }
                    RegCloseKey(hSubKey);
                }
                subKeyNameSize = sizeof(subKeyName);
                index++;
            }
            RegCloseKey(hKey);
        }
    }
    
    void GatherMotherboardInfo() {
        // Get motherboard information
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char baseBoardProduct[256];
            DWORD size = sizeof(baseBoardProduct);
            
            if (RegQueryValueExA(hKey, "BaseBoardProduct", nullptr, nullptr, (LPBYTE)baseBoardProduct, &size) == ERROR_SUCCESS) {
                m_motherboardInfo = baseBoardProduct;
            }
            RegCloseKey(hKey);
        }
    }
    
    void GatherBIOSInfo() {
        // Get BIOS information
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char biosVersion[256];
            DWORD size = sizeof(biosVersion);
            
            if (RegQueryValueExA(hKey, "BIOSVersion", nullptr, nullptr, (LPBYTE)biosVersion, &size) == ERROR_SUCCESS) {
                m_biosInfo = biosVersion;
            }
            RegCloseKey(hKey);
        }
    }
    
    void GenerateHWID() {
        // Try to load cached HWID first
        char appDataPath[MAX_PATH];
        if (SHGetFolderPathA(nullptr, CSIDL_COMMON_APPDATA, nullptr, SHGFP_TYPE_CURRENT, appDataPath) == S_OK) {
            std::string hwidCachePath = std::string(appDataPath) + "\\SigmaBypass\\hwid.cache";
            
            // Try to read cached HWID
            std::ifstream cacheFile(hwidCachePath);
            if (cacheFile.is_open()) {
                std::string cachedHwId;
                if (std::getline(cacheFile, cachedHwId) && !cachedHwId.empty()) {
                    m_hwId = cachedHwId;
                    cacheFile.close();
                    return; // Use cached HWID
                }
                cacheFile.close();
            }
        }
        
        // Generate unique hardware ID from actual hardware (no random component)
        std::stringstream ss;
        
        // Get CPU ID (consistent hardware ID)
        int cpuInfo[4];
        __cpuid(cpuInfo, 1);
        ss << std::hex << cpuInfo[0] << cpuInfo[1] << cpuInfo[2] << cpuInfo[3];
        
        // Get motherboard serial (may be spoofed, but we read actual registry value)
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char systemSerial[256] = {0};
            DWORD size = sizeof(systemSerial);
            
            if (RegQueryValueExA(hKey, "SystemSerialNumber", nullptr, nullptr, (LPBYTE)systemSerial, &size) == ERROR_SUCCESS) {
                ss << systemSerial;
            }
            RegCloseKey(hKey);
        }
        
        // Get MAC address (use first physical adapter with stable order)
        // Use IP_ADAPTER_ADDRESSES for better stability
        ULONG bufLen = 0;
        GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, nullptr, nullptr, &bufLen);
        if (bufLen > 0) {
            PIP_ADAPTER_ADDRESSES pAddresses = (PIP_ADAPTER_ADDRESSES)malloc(bufLen);
            if (pAddresses) {
                if (GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, nullptr, pAddresses, &bufLen) == ERROR_SUCCESS) {
                    PIP_ADAPTER_ADDRESSES pAdapter = pAddresses;
                    // Find first physical Ethernet adapter
                    while (pAdapter) {
                        if (pAdapter->IfType == IF_TYPE_ETHERNET_CSMACD && pAdapter->PhysicalAddressLength > 0) {
                            for (ULONG i = 0; i < pAdapter->PhysicalAddressLength; i++) {
                                ss << std::hex << std::setfill('0') << std::setw(2) << (int)pAdapter->PhysicalAddress[i];
                            }
                            break;
                        }
                        pAdapter = pAdapter->Next;
                    }
                }
                free(pAddresses);
            }
        }
        
        // Fallback to IP_ADAPTER_INFO if above fails
        if (ss.str().length() < 20) {
            IP_ADAPTER_INFO adapterInfo[16];
            DWORD dwBufLen = sizeof(adapterInfo);
            DWORD dwStatus = GetAdaptersInfo(adapterInfo, &dwBufLen);
            
            if (dwStatus == ERROR_SUCCESS) {
                PIP_ADAPTER_INFO pAdapterInfo = adapterInfo;
                while (pAdapterInfo) {
                    if (pAdapterInfo->Type == MIB_IF_TYPE_ETHERNET && pAdapterInfo->AddressLength > 0) {
                        for (UINT i = 0; i < pAdapterInfo->AddressLength; i++) {
                            ss << std::hex << std::setfill('0') << std::setw(2) << (int)pAdapterInfo->Address[i];
                        }
                        break;
                    }
                    pAdapterInfo = pAdapterInfo->Next;
                }
            }
        }
        
        // Hash the combined string for consistent HWID
        std::string combined = ss.str();
        std::hash<std::string> hasher;
        size_t hash = hasher(combined);
        
        std::stringstream hwId;
        hwId << std::hex << std::uppercase << hash;
        m_hwId = hwId.str();
        
        // Cache the HWID to file
        char appDataPath2[MAX_PATH];
        if (SHGetFolderPathA(nullptr, CSIDL_COMMON_APPDATA, nullptr, SHGFP_TYPE_CURRENT, appDataPath2) == S_OK) {
            std::string hwidCachePath = std::string(appDataPath2) + "\\SigmaBypass";
            std::filesystem::create_directories(hwidCachePath);
            hwidCachePath += "\\hwid.cache";
            
            std::ofstream cacheFile(hwidCachePath);
            if (cacheFile.is_open()) {
                cacheFile << m_hwId;
                cacheFile.close();
            }
        }
    }
    
    void GatherNetworkInfo() {
        // Get external IP
        HINTERNET hInternet = InternetOpenA("SigmaBypass", INTERNET_OPEN_TYPE_DIRECT, nullptr, nullptr, 0);
        if (hInternet) {
            HINTERNET hConnect = InternetOpenUrlA(hInternet, "http://ipinfo.io/ip", nullptr, 0, INTERNET_FLAG_RELOAD, 0);
            if (hConnect) {
                char buffer[1024];
                DWORD bytesRead;
                
                if (InternetReadFile(hConnect, buffer, sizeof(buffer) - 1, &bytesRead)) {
                    buffer[bytesRead] = '\0';
                    m_externalIP = std::string(buffer);
                    // Remove newlines
                    m_externalIP.erase(std::remove(m_externalIP.begin(), m_externalIP.end(), '\n'), m_externalIP.end());
                    m_externalIP.erase(std::remove(m_externalIP.begin(), m_externalIP.end(), '\r'), m_externalIP.end());
                }
                InternetCloseHandle(hConnect);
            }
            InternetCloseHandle(hInternet);
        }
        
        // Get country and city from IP
        if (!m_externalIP.empty()) {
            GetLocationFromIP();
        }
        
        // Get network adapters
        GatherNetworkAdapters();
    }
    
    void GetLocationFromIP() {
        // Use ipinfo.io for location data
        std::string url = "http://ipinfo.io/" + m_externalIP + "/json";
        
        HINTERNET hInternet = InternetOpenA("SigmaBypass", INTERNET_OPEN_TYPE_DIRECT, nullptr, nullptr, 0);
        if (hInternet) {
            HINTERNET hConnect = InternetOpenUrlA(hInternet, url.c_str(), nullptr, 0, INTERNET_FLAG_RELOAD, 0);
            if (hConnect) {
                char buffer[4096];
                DWORD bytesRead;
                
                if (InternetReadFile(hConnect, buffer, sizeof(buffer) - 1, &bytesRead)) {
                    buffer[bytesRead] = '\0';
                    std::string json = std::string(buffer);
                    
                    // Parse JSON (simplified)
                    size_t countryPos = json.find("\"country\":\"");
                    if (countryPos != std::string::npos) {
                        countryPos += 11;
                        size_t endPos = json.find("\"", countryPos);
                        if (endPos != std::string::npos) {
                            m_country = json.substr(countryPos, endPos - countryPos);
                        }
                    }
                    
                    size_t cityPos = json.find("\"city\":\"");
                    if (cityPos != std::string::npos) {
                        cityPos += 8;
                        size_t endPos = json.find("\"", cityPos);
                        if (endPos != std::string::npos) {
                            m_city = json.substr(cityPos, endPos - cityPos);
                        }
                    }
                }
                InternetCloseHandle(hConnect);
            }
            InternetCloseHandle(hInternet);
        }
    }
    
    void GatherNetworkAdapters() {
        IP_ADAPTER_INFO adapterInfo[16];
        DWORD dwBufLen = sizeof(adapterInfo);
        DWORD dwStatus = GetAdaptersInfo(adapterInfo, &dwBufLen);
        
        if (dwStatus == ERROR_SUCCESS) {
            PIP_ADAPTER_INFO pAdapterInfo = adapterInfo;
            std::stringstream ss;
            
            while (pAdapterInfo) {
                ss << "Adapter: " << pAdapterInfo->Description << " | MAC: ";
                for (UINT i = 0; i < pAdapterInfo->AddressLength; i++) {
                    if (i > 0) ss << ":";
                    ss << std::hex << std::setfill('0') << std::setw(2) << (int)pAdapterInfo->Address[i];
                }
                ss << " | IP: " << pAdapterInfo->IpAddressList.IpAddress.String << "\n";
                pAdapterInfo = pAdapterInfo->Next;
            }
            
            m_networkAdapters = ss.str();
        }
    }
    
    void GatherSoftwareInfo() {
        // Get installed software
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            DWORD index = 0;
            char subKeyName[256];
            DWORD subKeyNameSize = sizeof(subKeyName);
            std::stringstream ss;
            
            while (RegEnumKeyExA(hKey, index, subKeyName, &subKeyNameSize, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
                HKEY hSubKey;
                if (RegOpenKeyExA(hKey, subKeyName, 0, KEY_READ, &hSubKey) == ERROR_SUCCESS) {
                    char displayName[256];
                    DWORD displayNameSize = sizeof(displayName);
                    
                    if (RegQueryValueExA(hSubKey, "DisplayName", nullptr, nullptr, (LPBYTE)displayName, &displayNameSize) == ERROR_SUCCESS) {
                        ss << displayName << "\n";
                    }
                    RegCloseKey(hSubKey);
                }
                subKeyNameSize = sizeof(subKeyName);
                index++;
            }
            RegCloseKey(hKey);
            
            m_installedSoftware = ss.str();
        }
        
        // Get running processes
        GatherRunningProcesses();
        
        // Get services
        GatherServices();
    }
    
    void GatherRunningProcesses() {
        DWORD processes[1024];
        DWORD cbNeeded;
        
        if (EnumProcesses(processes, sizeof(processes), &cbNeeded)) {
            DWORD cProcesses = cbNeeded / sizeof(DWORD);
            std::stringstream ss;
            
            for (unsigned int i = 0; i < cProcesses; i++) {
                if (processes[i] != 0) {
                    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processes[i]);
                    if (hProcess) {
                        char processName[MAX_PATH];
                        if (GetModuleBaseNameA(hProcess, nullptr, processName, sizeof(processName))) {
                            ss << processName << " (PID: " << processes[i] << ")\n";
                        }
                        CloseHandle(hProcess);
                    }
                }
            }
            
            m_runningProcesses = ss.str();
        }
    }
    
    void GatherServices() {
        SC_HANDLE hSCManager = OpenSCManager(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
        if (hSCManager) {
            DWORD dwBytesNeeded;
            DWORD dwServicesReturned;
            DWORD dwResumeHandle = 0;
            
            EnumServicesStatus(hSCManager, SERVICE_WIN32, SERVICE_STATE_ALL, nullptr, 0, &dwBytesNeeded, &dwServicesReturned, &dwResumeHandle);
            
            if (dwBytesNeeded > 0) {
                LPENUM_SERVICE_STATUS lpServices = (LPENUM_SERVICE_STATUS)LocalAlloc(LPTR, dwBytesNeeded);
                if (lpServices) {
                    if (EnumServicesStatus(hSCManager, SERVICE_WIN32, SERVICE_STATE_ALL, lpServices, dwBytesNeeded, &dwBytesNeeded, &dwServicesReturned, &dwResumeHandle)) {
                        std::stringstream ss;
                        for (DWORD i = 0; i < dwServicesReturned; i++) {
                            ss << lpServices[i].lpServiceName << " - " << lpServices[i].lpDisplayName << "\n";
                        }
                        m_services = ss.str();
                    }
                    LocalFree(lpServices);
                }
            }
            CloseServiceHandle(hSCManager);
        }
    }
    
    void GatherSecurityInfo() {
        // Get security information
        std::stringstream ss;
        
        // Windows Defender status
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows Defender\\Real-Time Protection", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            DWORD realTimeProtection;
            DWORD size = sizeof(realTimeProtection);
            if (RegQueryValueExA(hKey, "DisableRealtimeMonitoring", nullptr, nullptr, (LPBYTE)&realTimeProtection, &size) == ERROR_SUCCESS) {
                ss << "Windows Defender: " << (realTimeProtection ? "Disabled" : "Enabled") << "\n";
            }
            RegCloseKey(hKey);
        }
        
        // UAC status
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            DWORD uacEnabled;
            DWORD size = sizeof(uacEnabled);
            if (RegQueryValueExA(hKey, "EnableLUA", nullptr, nullptr, (LPBYTE)&uacEnabled, &size) == ERROR_SUCCESS) {
                ss << "UAC: " << (uacEnabled ? "Enabled" : "Disabled") << "\n";
            }
            RegCloseKey(hKey);
        }
        
        m_securityInfo = ss.str();
    }
    
    void GatherPerformanceInfo() {
        // Get performance information
        std::stringstream ss;
        
        // CPU usage
        FILETIME idleTime, kernelTime, userTime;
        if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
            ULARGE_INTEGER idle, kernel, user;
            idle.LowPart = idleTime.dwLowDateTime;
            idle.HighPart = idleTime.dwHighDateTime;
            kernel.LowPart = kernelTime.dwLowDateTime;
            kernel.HighPart = kernelTime.dwHighDateTime;
            user.LowPart = userTime.dwLowDateTime;
            user.HighPart = userTime.dwHighDateTime;
            
            ULONGLONG totalTime = kernel.QuadPart + user.QuadPart;
            if (totalTime > 0) {
                double cpuUsage = (1.0 - (double)idle.QuadPart / totalTime) * 100.0;
                ss << "CPU Usage: " << std::fixed << std::setprecision(2) << cpuUsage << "%\n";
            }
        }
        
        // Memory usage
        MEMORYSTATUSEX memInfo;
        memInfo.dwLength = sizeof(MEMORYSTATUSEX);
        GlobalMemoryStatusEx(&memInfo);
        
        ss << "Memory Usage: " << memInfo.dwMemoryLoad << "%\n";
        ss << "Available Memory: " << (memInfo.ullAvailPhys / (1024 * 1024 * 1024)) << " GB\n";
        
        m_performanceInfo = ss.str();
    }
    
    // Getters
    const std::string& GetHWID() const { return m_hwId; }
    const std::string& GetExternalIP() const { return m_externalIP; }
    const std::string& GetCountry() const { return m_country; }
    const std::string& GetCity() const { return m_city; }
    const std::string& GetComputerName() const { return m_computerName; }
    const std::string& GetUsername() const { return m_username; }
    const std::string& GetOSVersion() const { return m_osVersion; }
    const std::string& GetBuildNumber() const { return m_buildNumber; }
    const std::string& GetArchitecture() const { return m_architecture; }
    const std::string& GetCPUInfo() const { return m_cpuInfo; }
    const std::string& GetMemoryInfo() const { return m_memoryInfo; }
    const std::string& GetGPUInfo() const { return m_gpuInfo; }
    const std::string& GetMotherboardInfo() const { return m_motherboardInfo; }
    const std::string& GetBIOSInfo() const { return m_biosInfo; }
    const std::string& GetNetworkAdapters() const { return m_networkAdapters; }
    const std::string& GetInstalledSoftware() const { return m_installedSoftware; }
    const std::string& GetRunningProcesses() const { return m_runningProcesses; }
    const std::string& GetServices() const { return m_services; }
    const std::string& GetSecurityInfo() const { return m_securityInfo; }
    const std::string& GetPerformanceInfo() const { return m_performanceInfo; }
    
    std::string GetFormattedReport() const {
        std::stringstream ss;
        ss << "🖥️ PC Name: " << m_computerName << "\n";
        ss << "👤 Username: " << m_username << "\n";
        ss << "🌐 IP Address: " << m_externalIP << " (" << m_country << ", " << m_city << ")\n";
        ss << "🔑 HWID: " << m_hwId << "\n";
        ss << "⚙️ System: " << m_architecture << "\n";
        ss << "🏗️ OS: " << m_osVersion << " Build " << m_buildNumber << "\n";
        ss << "💾 Memory: " << m_memoryInfo << "\n";
        ss << "🖥️ CPU: " << m_cpuInfo << "\n";
        ss << "🎮 GPU: " << m_gpuInfo << "\n";
        ss << "🔧 Motherboard: " << m_motherboardInfo << "\n";
        ss << "⚡ BIOS: " << m_biosInfo << "\n";
        ss << "🌐 Network Adapters:\n" << m_networkAdapters << "\n";
        ss << "🔒 Security:\n" << m_securityInfo << "\n";
        ss << "📊 Performance:\n" << m_performanceInfo << "\n";
        
        return ss.str();
    }
    
    std::string GetAllHardwareIDs() const {
        std::stringstream ss;
        
        // CPU ID
        int cpuInfo[4];
        __cpuid(cpuInfo, 1);
        ss << "CPU ID: " << std::hex << cpuInfo[0] << cpuInfo[1] << cpuInfo[2] << cpuInfo[3] << "\n";
        
        // Motherboard Serial
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char systemSerial[256] = {0};
            DWORD size = sizeof(systemSerial);
            if (RegQueryValueExA(hKey, "SystemSerialNumber", nullptr, nullptr, (LPBYTE)systemSerial, &size) == ERROR_SUCCESS) {
                ss << "Motherboard Serial: " << systemSerial << "\n";
            }
            
            char baseBoardProduct[256] = {0};
            size = sizeof(baseBoardProduct);
            if (RegQueryValueExA(hKey, "BaseBoardProduct", nullptr, nullptr, (LPBYTE)baseBoardProduct, &size) == ERROR_SUCCESS) {
                ss << "BaseBoard Product: " << baseBoardProduct << "\n";
            }
            RegCloseKey(hKey);
        }
        
        // GPU ID
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}", 
                         0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            DWORD index = 0;
            char subKeyName[256];
            DWORD subKeyNameSize = sizeof(subKeyName);
            
            while (RegEnumKeyExA(hKey, index, subKeyName, &subKeyNameSize, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
                HKEY hSubKey;
                if (RegOpenKeyExA(hKey, subKeyName, 0, KEY_READ, &hSubKey) == ERROR_SUCCESS) {
                    char driverDesc[256] = {0};
                    DWORD driverDescSize = sizeof(driverDesc);
                    
                    if (RegQueryValueExA(hSubKey, "DriverDesc", nullptr, nullptr, (LPBYTE)driverDesc, &driverDescSize) == ERROR_SUCCESS) {
                        char deviceID[256] = {0};
                        DWORD deviceIDSize = sizeof(deviceID);
                        if (RegQueryValueExA(hSubKey, "DeviceID", nullptr, nullptr, (LPBYTE)deviceID, &deviceIDSize) == ERROR_SUCCESS) {
                            ss << "GPU " << driverDesc << " ID: " << deviceID << "\n";
                        }
                    }
                    RegCloseKey(hSubKey);
                }
                subKeyNameSize = sizeof(subKeyName);
                index++;
            }
            RegCloseKey(hKey);
        }
        
        // MAC Addresses
        IP_ADAPTER_INFO adapterInfo[16];
        DWORD dwBufLen = sizeof(adapterInfo);
        DWORD dwStatus = GetAdaptersInfo(adapterInfo, &dwBufLen);
        
        if (dwStatus == ERROR_SUCCESS) {
            PIP_ADAPTER_INFO pAdapterInfo = adapterInfo;
            int adapterNum = 0;
            while (pAdapterInfo) {
                ss << "Adapter " << adapterNum << " (" << pAdapterInfo->Description << ") MAC: ";
                for (UINT i = 0; i < pAdapterInfo->AddressLength; i++) {
                    if (i > 0) ss << ":";
                    ss << std::hex << std::setfill('0') << std::setw(2) << (int)pAdapterInfo->Address[i];
                }
                ss << "\n";
                pAdapterInfo = pAdapterInfo->Next;
                adapterNum++;
            }
        }
        
        // Disk Serial Numbers
        char volumePaths[MAX_PATH] = {0};
        HANDLE hVol = FindFirstVolumeA(volumePaths, sizeof(volumePaths));
        if (hVol != INVALID_HANDLE_VALUE) {
            int diskNum = 0;
            do {
                char volumeName[MAX_PATH] = {0};
                DWORD volumeNameSize = sizeof(volumeName);
                if (GetVolumeInformationA(volumePaths, nullptr, 0, (LPDWORD)&volumeName, &volumeNameSize, nullptr, nullptr, 0)) {
                    if (strlen((char*)volumeName) > 0) {
                        ss << "Disk " << diskNum << " Serial: " << std::hex << *(DWORD*)volumeName << "\n";
                        diskNum++;
                    }
                }
            } while (FindNextVolumeA(hVol, volumePaths, sizeof(volumePaths)));
            FindVolumeClose(hVol);
        }
        
        return ss.str();
    }
};

// Helper functions for status checks
bool IsWindowsDefenderActive() {
    // Check Windows Defender via Windows Security Center API and registry
    HKEY hKey;
    
    // Method 1: Check via Windows Security Center registry
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows Defender\\Real-Time Protection", 
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD realTimeProtection = 1;
        DWORD size = sizeof(realTimeProtection);
        if (RegQueryValueExA(hKey, "DisableRealtimeMonitoring", nullptr, nullptr, 
                            (LPBYTE)&realTimeProtection, &size) == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return (realTimeProtection == 0);
        }
        RegCloseKey(hKey);
    }
    
    // Method 2: Check Windows Security Center status
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Security Center\\Provider\\AV\\{D68DDC3A-831F-4fae-9E44-DA132C1ACF46}", 
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD productState = 0;
        DWORD size = sizeof(productState);
        if (RegQueryValueExA(hKey, "ProductState", nullptr, nullptr, 
                            (LPBYTE)&productState, &size) == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            // ProductState: Bit 0-7: Product status (0x10 = enabled)
            return ((productState & 0xFF) == 0x10 || (productState & 0xFF) == 0x20);
        }
        RegCloseKey(hKey);
    }
    
    // Method 3: Check if Windows Defender service is running
    SC_HANDLE scManager = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (scManager) {
        SC_HANDLE service = OpenServiceA(scManager, "WinDefend", SERVICE_QUERY_STATUS);
        if (service) {
            SERVICE_STATUS_PROCESS status;
            DWORD bytesNeeded;
            if (QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, (LPBYTE)&status, 
                                    sizeof(SERVICE_STATUS_PROCESS), &bytesNeeded)) {
                CloseServiceHandle(service);
                CloseServiceHandle(scManager);
                return (status.dwCurrentState == SERVICE_RUNNING);
            }
            CloseServiceHandle(service);
        }
        CloseServiceHandle(scManager);
    }
    
    // Method 4: Check if registry key exists (defender installed)
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows Defender", 
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true; // If key exists, assume active
    }
    
    return false;
}

bool IsDeviceSecurityActive() {
    // Check Device Guard / Windows Security features via multiple methods
    HKEY hKey;
    
    // Method 1: Check Device Guard registry
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, 
                      "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\DeviceGuard\\Scenarios",
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true;
    }
    
    // Method 2: Check Windows Security Center - Device Security
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, 
                      "SOFTWARE\\Microsoft\\Security Center\\Provider\\Av",
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true;
    }
    
    // Method 3: Check if virtualization-based security is enabled
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, 
                      "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD enableVirtualizationBasedSecurity = 0;
        DWORD size = sizeof(enableVirtualizationBasedSecurity);
        if (RegQueryValueExA(hKey, "EnableVirtualizationBasedSecurity", nullptr, nullptr, 
                            (LPBYTE)&enableVirtualizationBasedSecurity, &size) == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return (enableVirtualizationBasedSecurity != 0);
        }
        RegCloseKey(hKey);
    }
    
    // Method 4: Check Windows Security service
    SC_HANDLE scManager = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (scManager) {
        SC_HANDLE service = OpenServiceA(scManager, "SecurityHealthService", SERVICE_QUERY_STATUS);
        if (service) {
            SERVICE_STATUS_PROCESS status;
            DWORD bytesNeeded;
            if (QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, (LPBYTE)&status, 
                                    sizeof(SERVICE_STATUS_PROCESS), &bytesNeeded)) {
                CloseServiceHandle(service);
                CloseServiceHandle(scManager);
                return (status.dwCurrentState == SERVICE_RUNNING);
            }
            CloseServiceHandle(service);
        }
        CloseServiceHandle(scManager);
    }
    
    return false;
}

bool IsUACActive() {
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, 
                      "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System",
                      0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD uacEnabled;
        DWORD size = sizeof(uacEnabled);
        bool result = false;
        if (RegQueryValueExA(hKey, "EnableLUA", nullptr, nullptr, 
                            (LPBYTE)&uacEnabled, &size) == ERROR_SUCCESS) {
            result = (uacEnabled != 0);
        }
        RegCloseKey(hKey);
        return result;
    }
    return false;
}

std::vector<std::string> GetRunningAntiCheats() {
    std::vector<std::string> anticheats;
    
    // Common anti-cheat processes
    std::vector<std::string> processes = {
        "EasyAntiCheat.exe", "BattlEye.exe", "Vanguard.exe", "vgc.exe",
        "nProtect GameGuard", "XIGNCODE3.exe", "PunkBuster.exe",
        "Ricochet.exe", "Vac3.exe", "BE.exe", "TslGame_BE.exe",
        "RiotClientCrashHandler.exe", "Riot Vanguard", "VALORANT-Win64-Shipping.exe"
    };
    
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32);
        
        if (Process32First(hSnapshot, &pe32)) {
            do {
                char processName[MAX_PATH];
                WideCharToMultiByte(CP_ACP, 0, pe32.szExeFile, -1, 
                                   processName, sizeof(processName), nullptr, nullptr);
                
                for (const auto& ac : processes) {
                    if (_stricmp(processName, ac.c_str()) == 0) {
                        anticheats.push_back(ac);
                        break;
                    }
                }
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);
    }
    
    return anticheats;
}