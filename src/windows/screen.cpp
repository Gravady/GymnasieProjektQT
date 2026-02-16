#include <include/windows/screen.h>

//-----SCREEN_HANDLER CLASS IMPLEMENTATIONS-----//

std::vector<SCREEN>& SCREEN_HANDLER::getScreens() {
	return this->screens;
}

BOOL CALLBACK SCREEN_HANDLER::MonitorEnumProc(
	HMONITOR hMonitor,
	HDC hdcMonitor,
	LPRECT lprcMonitor,
	LPARAM dwData)
{
	SCREEN_HANDLER* self = reinterpret_cast<SCREEN_HANDLER*>(dwData);
	self->screens.emplace_back(SCREEN(hMonitor));
	return TRUE;
}
	
void SCREEN_HANDLER::initializeScreens() {
	screens.clear();
	EnumDisplayMonitors(NULL, NULL, SCREEN_HANDLER::MonitorEnumProc, reinterpret_cast<LPARAM>(this));
}

//-----SCREEN CLASS IMPLEMENTATIONS-----//

void SCREEN::centerAppOnScreen(QMainWindow* mainWindow) {
	if (!mainWindow) {
		qDebug() << "Error: mainWindow is null";
		return;
	}
	/*
	this->setAttribute(Qt::WA_WState_Created);
	WId wide = this->winId();
	HWND hwnd = reinterpret_cast<HWND>(wide);
	HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
	this->screen = new SCREEN(hMon);
	*/

	QScreen* targetScreen = this->qtScreen ? this->qtScreen : QGuiApplication::primaryScreen();

	if (!this->qtScreen) {
		qDebug() << "Error: qtScreen is null! Attempting to recover...";
		this->qtScreen = QGuiApplication::primaryScreen(); 
		if (!this->qtScreen) return;
	}

	const QRect screenGeometry = targetScreen->availableGeometry();
	const QRect windowGeometry = mainWindow->frameGeometry();

	// Proper math: Center the window on the screen
	int x = screenGeometry.left() + (screenGeometry.width() - windowGeometry.width()) / 2;
	int y = screenGeometry.top() + (screenGeometry.height() - windowGeometry.height()) / 2;

	mainWindow->move(x, y);
}

void SCREEN::initMonitorInfo() {
	hMonitor = MonitorFromPoint(this->mousePosition, MONITOR_DEFAULTTONEAREST);
}

[[nodiscard]] std::pair<double, double> SCREEN::getRelativeValues() noexcept {
	return { this->relativeX, this->relativeY };
}


[[nodiscard]] std::pair<uint16_t, uint16_t> SCREEN::getScreenResolution() const noexcept {
	return { this->screen_width, this->screen_height };
}


inline void SCREEN::getScreenResolution(uint16_t& width,uint16_t& height) const noexcept
{
	width = static_cast<uint16_t>(GetSystemMetrics(SM_CXSCREEN));
	height = static_cast<uint16_t>(GetSystemMetrics(SM_CYSCREEN));
}

inline void SCREEN::getSystemDPI(uint16_t& dpiX, uint16_t& dpiY)
{
	dpiX = static_cast<uint16_t>(GetDeviceCaps(screen, LOGPIXELSX));
	dpiY = static_cast<uint16_t>(GetDeviceCaps(screen, LOGPIXELSY));
}

inline void SCREEN::getSystemDPI()
{
	system_dpiX = static_cast<uint16_t>(GetDeviceCaps(screen, LOGPIXELSX));
	system_dpiY = static_cast<uint16_t>(GetDeviceCaps(screen, LOGPIXELSY));
}

[[nodiscard]] std::string_view SCREEN::getDeviceName() const noexcept {
	return this->deviceName;
}

inline void SCREEN::changeRefreshRate(uint16_t width, uint16_t height, uint16_t refreshRate)
{
	DEVMODEA monitorDevMode;
	ZeroMemory(&monitorDevMode, sizeof(DEVMODE));
	monitorDevMode.dmSize = sizeof(DEVMODE);
	monitorDevMode.dmPelsWidth = width;
	monitorDevMode.dmPelsHeight = height;
	monitorDevMode.dmDisplayFrequency = refreshRate;
	monitorDevMode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
	LONG result = ChangeDisplaySettingsExA(this->deviceName.c_str(), &monitorDevMode, NULL, CDS_FULLSCREEN, NULL);
	if (result != DISP_CHANGE_SUCCESSFUL) {
		
	}
}

[[maybe_unused]] POINT SCREEN::getMousePosition() noexcept {
	GetCursorPos(&mousePosition);
	return this->mousePosition;
}

BOOL SCREEN::isPrimary() const noexcept {
	return (hMonitorInfo.dwFlags & MONITORINFOF_PRIMARY) != 0;
}
