#ifndef SCREEN_H
#define SCREEN_H

#include <include/windows/win.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include <QObject>
#include <QScreen>
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QWindow>
#include <QGuiApplication>

#include <vector>

#include <winuser.h>

//Move only function wrapper for screen related functionality
//TODO:Needs proper disect tommorow

class SCREEN;

//Handler for mutliple screens
class SCREEN_HANDLER
{
public:
	SCREEN_HANDLER() = default;
	SCREEN_HANDLER(const SCREEN_HANDLER& handler) = delete;
	SCREEN_HANDLER(SCREEN_HANDLER&& handler) = default;
	SCREEN_HANDLER& operator=(const SCREEN_HANDLER& handler) = delete;
	SCREEN_HANDLER& operator=(SCREEN_HANDLER&& handler) = default;
	~SCREEN_HANDLER() = default;
protected:
	std::vector<SCREEN> screens;
public:
	void initializeScreens();
	std::vector<SCREEN>& getScreens();

	//Runs for each monitor found
	static BOOL CALLBACK MonitorEnumProc(
		HMONITOR hMonitor,
		HDC hdcMonitor,
		LPRECT lprcMonitor,
		LPARAM dwData);
};


//Fix HDC memory ownership
class SCREEN
{
public:
	SCREEN() = default;
	SCREEN(const SCREEN& screen) = delete;
	SCREEN(SCREEN&& screen) = default;

	explicit SCREEN(HMONITOR monitor) : hMonitor(monitor){
		hMonitorInfo.cbSize = sizeof(MONITORINFOEXA);
		if (GetMonitorInfo(hMonitor, (LPMONITORINFO)&hMonitorInfo)) {
			this->screen_width = static_cast<uint16_t>(hMonitorInfo.rcMonitor.right - hMonitorInfo.rcMonitor.left);
			this->screen_height = static_cast<uint16_t>(hMonitorInfo.rcMonitor.bottom - hMonitorInfo.rcMonitor.top);
			this->deviceName = hMonitorInfo.szDevice;
			//1920x1080 native resolution 
			this->relativeX = static_cast<double>(screen_width) / 1920;
			this->relativeY = static_cast<double>(screen_height) / 1080;
			this->screen = GetDC(nullptr);
			this->qtScreen = QGuiApplication::primaryScreen();
			for (QScreen* s : QGuiApplication::screens()) {
				if (s->name() == QString::fromLocal8Bit(this->deviceName.c_str())) {
					this->qtScreen = s;
					break;
				}
			}
		}
	}

	SCREEN& operator=(const SCREEN& screen) = delete;
	SCREEN& operator=(SCREEN&& screen) = default;

	~SCREEN() {
		ReleaseDC(nullptr, screen);
	};
	uint16_t screen_width;
	uint16_t screen_height;
	uint16_t system_dpiX;
	uint16_t system_dpiY;
	uint16_t refresh_rate;
	double relativeX;
	double relativeY;
	std::string deviceName;
	HMONITOR hMonitor;
	MONITORINFOEXA hMonitorInfo;
	HDC screen;
	POINT mousePosition;
	QScreen* qtScreen;
public:
	void centerAppOnScreen(QMainWindow* mainWindow);

	//NOTE: Attaching something that can see where the mouse is from a requested range 
	void initMonitorInfo();

	//Get the relative values to multiply with the native 1920x1080 resolution
	[[nodiscard]] std::pair<double, double> getRelativeValues() noexcept;

	[[maybe_unused]] POINT getMousePosition() noexcept;

	inline void getScreenResolution(
		uint16_t& width,
		uint16_t& height) const noexcept;
	
	[[nodiscard]] std::pair<uint16_t, uint16_t> getScreenResolution() const noexcept;

	[[nodiscard]] std::string_view getDeviceName() const noexcept;

	inline void getSystemDPI(
		uint16_t& dpiX,
		uint16_t& dpiY);

	inline void getSystemDPI();
	
	inline void changeRefreshRate(
		uint16_t width,
		uint16_t height,
		uint16_t refreshRate);

	[[nodiscard]] BOOL isPrimary() const noexcept;	
};

#endif