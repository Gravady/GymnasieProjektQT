#ifndef WINDOW_ELEMENTS_H
#define WINDOW_ELEMENTS_H

#include <include/windows/win.h>

#include <QEvent>
#include <QBoxLayout>
#include <QFrame>
#include <QWidget>
#include <QMainWindow>
#include <QAction>
#include <QStackedWidget>
#include <QComboBox>
#include <QLabel>
#include <QPainter>
#include <QApplication>
#include <QScrollArea>
#include <QStyleOption>
#include <QProgressBar>
#include <QFont>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QCalendarWidget>
#include <QFormLayout>
#include <QDateTime>

#include <QtCharts/QValueAxis>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineseries>

#include <functional>
#include <memory>
#include <tuple>
#include <unordered_map>
#include <type_traits>
#include <utility>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <include/gui/frame.h>
#include <include/gui/popup.h>
#include <include/gui/image.h>
#include <include/bytestream/citext.h>
#include <include/bytestream/cijson.h>

class IMenuStack;
class ContentArea;
class MainWindow;
class SideMenu;

class ClickFilter : public QObject
{
	Q_OBJECT
public:
	explicit ClickFilter(QObject* parentMenuStack, std::function<void()> actionCallback_)
		: QObject(parentMenuStack), actionCallback(std::move(actionCallback_)) {
		this->has_click_event = true;
	}

	explicit ClickFilter(QObject* objectClick) : qtItem(objectClick) {
		this->has_click_event = true;
	}

	ClickFilter(ClickFilter&& other) noexcept : QObject(other.parent()) {
		this->actionCallback = std::move(other.actionCallback);
		this->has_click_event = other.has_click_event;
		this->qtItem = other.qtItem;
	}

	ClickFilter& operator=(ClickFilter&& other) noexcept {
		if (this != &other) {
			this->setParent(other.parent());
			this->actionCallback = std::move(other.actionCallback);
			this->has_click_event = other.has_click_event;
			this->qtItem = other.qtItem;
		}
		return *this;
	}

	ClickFilter(const ClickFilter&) = delete;
	ClickFilter& operator=(const ClickFilter&) = delete;

	friend class MenuStack;
	friend class WidgetItemMemory;
protected:
	std::function<void()> actionCallback;
	bool has_click_event = false;
	QObject* qtItem = nullptr;
signals:
	void clicked();
public:
	template <typename T>
	T* castToQTItem(QObject* obj) {
		return qobject_cast<T*>(obj);
	}
	bool registerActionCallback(std::function<void()> actionCallback_) noexcept;
	bool connectAction(QObject* obj, std::optional<std::function<void()>> actionEvent);
	bool eventFilter(QObject* obj, QEvent* event) override;
	[[nodiscard]] std::function<void()> getActionCallBack();
};

class WidgetItemMemory
{
public:
	explicit WidgetItemMemory(IMenuStack* menuStack) : derivedClassPtr(menuStack) {}

	WidgetItemMemory(WidgetItemMemory&&) = default;
	WidgetItemMemory& operator=(WidgetItemMemory&&) = default;

	WidgetItemMemory(WidgetItemMemory&) = delete;
	WidgetItemMemory operator=(WidgetItemMemory&) = delete;
protected:
	std::unordered_map<QObject*, ClickFilter*> itemClickEventList;
	std::unordered_map<QObject*, std::string> itemIdentity;

	IMenuStack* derivedClassPtr = nullptr;
	QComboBox* comboBoxItem = nullptr;

public:
	[[nodiscard]] ClickFilter* getClickItemEvent(QWidget* widget) noexcept;
	[[nodiscard]] const std::string_view getItemId(QWidget* widget) noexcept;

	void registerWidgetItemEvent(QWidget* widget, ClickFilter&& clickfilter);
	void addItem(QObject* widget, std::string name);
	void clearMemory() noexcept;
};

class MenuStack : public QObject
{
	Q_OBJECT
public:
	explicit MenuStack(MenuStack&&) = default;
	MenuStack& operator=(MenuStack&&) = default;

	MenuStack(QObject* parent = nullptr) : QObject(parent) {
		pageIndexing = std::make_shared<std::unordered_map<PageIndex, ContentArea*>>();
		globalInstance = this;
	}

	enum class PageIndex
	{
		Menu = 0x0,
		Tracking = 0x1,
		Connect = 0x2,
		Goals = 0x3,
		Settings = 0x4,
		Installation = 0x5
	};

public:
	static MenuStack* globalInstance;
private:
	QWidget* widgetParent = nullptr;
	std::vector<WidgetItemMemory*> pWidgetItemMemoryV;
	QStackedWidget windowWidgets;
	PageIndex menuPageIndex = PageIndex::Menu;
	MainWindow* mainWindow = nullptr;
	ContentArea* currentWindow = nullptr;
	SideMenu* sideMenuStack = nullptr;
	bool has_registered_pages = false;
	uint8_t registered_page_count = 0;

	std::shared_ptr<std::unordered_map <PageIndex, ContentArea*>> pageIndexing;
	std::pair<QWidget*, std::function<void()>> currentWidgetEvent{ nullptr, nullptr };
	std::pair<QWidget*, std::optional<QBoxLayout*>> currentBoxLayout{ nullptr, std::nullopt };
public:
	QWidget* getStackWidget() { return &windowWidgets; }

	void registerPageToIndex(ContentArea* widget, PageIndex pageIndex) noexcept;

	ContentArea* getWindowFromIndex(PageIndex index) noexcept;

	PageIndex getCurrentPageIndex() const noexcept { return this->menuPageIndex; }

	void addSideMenuWidgetItem(SideMenu* menu) noexcept;

	void addToCurrentEvent(QWidget* widget, std::function<void()> event) noexcept;

	[[nodiscard]] void switchToWindow(PageIndex index) noexcept;
	void swtichToMenu() noexcept;

	ContentArea* getCurrentWindow() const noexcept { return this->currentWindow; }
	QWidget* getDisplayWidget() { return &windowWidgets; }
	static MenuStack* getGlobalInstance() { return globalInstance; }
};

class IMenuStack : public QWidget
{
	Q_OBJECT
public:
	explicit IMenuStack(QWidget* parent = nullptr);

	IMenuStack(const IMenuStack&) = delete;
	IMenuStack& operator=(const IMenuStack&) = delete;
	virtual ~IMenuStack() = default;

	friend class MenuStack;
	friend class WidgetItemMemory;

protected:
	QBoxLayout* m_layout = nullptr;
	WidgetItemMemory pWidgetItemMemory;
	MainWindow* pMainWindow = nullptr;
	bool isWindowSetup = false;
public:
	void setupWindow() noexcept;
	void setMainWindow(MainWindow* mainWindow) noexcept { this->pMainWindow = mainWindow; }

	virtual void configureLayout(QBoxLayout* layout, QBoxLayout::Direction direction) {}
	virtual void configureLayout(QBoxLayout::Direction direction) {}
	virtual void configureLayout() {}
	virtual void configureItems() {}
	virtual void paintEvent(QPaintEvent* event);

	virtual void spawnUIElements() = 0;
};

class SideMenu : public IMenuStack
{
	Q_OBJECT
public:
	explicit SideMenu(QWidget* parent = nullptr);
private:
	QBoxLayout* side_menu_layout = nullptr;
public:
	void configureLayout() override;
	void spawnUIElements() override;
};

class ContentArea : public IMenuStack
{
	Q_OBJECT
public:
	explicit ContentArea(QWidget* parent = nullptr);
	~ContentArea() override = default;

	void configureLayout() override;
	void spawnUIElements() override;
};

class Menu : public ContentArea
{
	Q_OBJECT
public:
	explicit Menu(QWidget* parent = nullptr);
	~Menu() override = default;
	QBoxLayout* menu_layout = nullptr;
private:
	void configureLayout() override;
	void spawnUIElements() override;
};

class MenuTodaysGoals : public QFrame
{
	Q_OBJECT
public:
	explicit MenuTodaysGoals(QWidget* parent = nullptr);
	QBoxLayout* internalLayout = nullptr;
	QWidget* scrollContainer = nullptr;
};

class MenuWeeklyProgress : public QFrame
{
	Q_OBJECT
public:
	explicit MenuWeeklyProgress(QWidget* parent = nullptr);
	QBoxLayout* internalLayout = nullptr;
	QWidget* scrollContainer = nullptr;
};

class Tracking : public ContentArea
{
	Q_OBJECT
public:
	explicit Tracking(QWidget* parent = nullptr);
	~Tracking() override = default;
	QBoxLayout* m_layout = nullptr;
private:
	void configureLayout() override;
	void spawnUIElements() override;
};

class LoadingBar : public QFrame
{
	Q_OBJECT
public:
	explicit LoadingBar(QWidget* parent = nullptr);
	QBoxLayout* internalLayout = nullptr;
	QWidget* progressContainer = nullptr;
};

class PieChart : public QFrame
{
	Q_OBJECT
public:
	explicit PieChart(QWidget* parent = nullptr);
	QBoxLayout* internalLayout = nullptr;
	QWidget* chartContainer = nullptr;
};

class Connect : public ContentArea
{
	Q_OBJECT
public:
	explicit Connect(QWidget* parent = nullptr);
	void spawnUIElements() override;
};

class Goals : public ContentArea
{
	Q_OBJECT
public:
	explicit Goals(QWidget* parent = nullptr);
	~Goals() override = default;
	QBoxLayout* m_layout = nullptr;
private:
	void configureLayout() override;
	void spawnUIElements() override;
};

class Calendar : public QFrame
{
	Q_OBJECT
public:
	explicit Calendar(QWidget* parent = nullptr);
	QBoxLayout* internalLayout = nullptr;
	QWidget* chartContainer = nullptr;
};


class Settings : public ContentArea
{
	Q_OBJECT
public:
	explicit Settings(QWidget* parent = nullptr);
	void spawnUIElements() override;
};

class Installation : public ContentArea
{
	Q_OBJECT
public:
	explicit Installation(QWidget* parent = nullptr);
	void spawnUIElements() override;
};

#endif