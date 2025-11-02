# Sigma Bypass - System Cleaner

A modern Windows application for system cleaning and privacy protection with a beautiful glassmorphism UI.

## Features

### 🔐 Authentication
- Password-protected access (default: "sigma")
- Automatic login with saved credentials
- Secure password storage

### 🧹 System Cleaning
- **START Button**: Cleans temp folders, AppData, Prefetch, and log files
- **CUSTOM START Button**: Allows targeting specific files/folders for deletion
- **Privacy Protector**: HWID spoofing for privacy protection
- **Xbox Apps Deletion**: Removes all Xbox-related applications

### 🎨 Modern UI
- Glassmorphism design with white and pink theme
- Smooth animations and transitions
- Responsive button interactions
- Professional glassmorphism effects

### 📊 System Information
- Comprehensive system data gathering
- Hardware identification (HWID)
- Network information with geolocation
- Performance metrics
- Security status

### 🔒 Privacy & Security
- HWID spoofing capabilities
- Safe exit with complete trace removal
- Registry cleaning
- Recent files clearing

### 📝 Logging
- Discord webhook integration
- Comprehensive system reporting
- Real-time operation logging
- Error tracking and reporting

## System Requirements

- Windows 10/11 (x64)
- Administrator privileges required
- Visual Studio 2022 or later (for building)
- CMake 3.16+

## Building

1. Clone the repository
2. Open Command Prompt as Administrator
3. Run `build.bat`
4. The executable will be created in the `output` folder

## Usage

1. Run the application as Administrator
2. Enter password: "sigma"
3. Choose your cleaning option:
   - **START**: Standard system cleaning
   - **CUSTOM START**: Target specific files/folders
   - **PRIVACY PROTECTOR**: Activate HWID spoofing
   - **DELETE XBOX**: Remove Xbox applications
4. Use the settings menu (⚙️) for:
   - **Repair App**: Restart the application
   - **Safe Exit**: Complete removal of all traces

## Security Features

- Admin privilege verification
- Secure password storage
- Comprehensive logging
- Safe exit functionality
- Registry trace removal

## Discord Integration

The application logs all operations to a Discord webhook with detailed system information including:
- PC Name and Username
- IP Address and Location
- Hardware ID (HWID)
- System specifications
- Performance metrics
- Security status

## Legal Notice

This software is for educational purposes only. Users are responsible for complying with all applicable laws and regulations. The developers are not responsible for any misuse of this software.

## Technical Details

- **Language**: C++17
- **UI Framework**: Direct2D + DirectWrite
- **Build System**: CMake
- **Target Platform**: Windows 10/11 x64
- **Dependencies**: Windows API, Direct2D, DirectWrite

## File Structure

```
├── main.cpp              # Main application entry point
├── system_info.cpp       # System information gathering
├── system_cleaner.cpp    # Cleaning and system modification
├── ui_enhanced.cpp       # Modern UI components
├── password_dialog.cpp   # Authentication dialog
├── resource.rc           # Windows resources
├── CMakeLists.txt        # Build configuration
├── build.bat            # Build script
└── README.md            # This file
```

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## License

This project is licensed under the MIT License - see the LICENSE file for details.

## Support

For support and questions, please open an issue on GitHub.

---

**⚠️ Warning**: This software requires administrator privileges and performs system-level operations. Use with caution and ensure you have backups of important data.
