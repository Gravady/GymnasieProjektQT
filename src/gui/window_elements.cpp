#include <include/gui/window_elements.h>
#include <include/assets/sound.h>
#include <include/bytestream/cijson.h>
#include <QStyleOption>
#include <QPainter>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QtCharts/QPieSeries>
#include <QCalendarWidget>
#include <QTextCharFormat>
#include <algorithm>

bool ClickFilter::registerActionCallback(std::function<void()> actionCallback_) noexcept {
	this->actionCallback = std::move(actionCallback_);
	return true;
}

bool ClickFilter::connectAction(QObject* obj, std::optional<std::function<void()>> actionEvent) {
	qtItem = qobject_cast<QWidget*>(obj);
	if (!qtItem) return false;
	if (actionEvent.has_value()) this->actionCallback = std::move(*actionEvent);
	QObject::connect(this, &ClickFilter::clicked, this, [this]() {
		if (actionCallback) actionCallback();
		});

	return true;
}

bool ClickFilter::eventFilter(QObject* obj, QEvent* event) {
	if (qtItem && obj == qtItem && event->type() == QEvent::MouseButtonRelease) {
		emit clicked();
		return true;
	}
	return QObject::eventFilter(obj, event);
}

std::function<void()> ClickFilter::getActionCallBack() { return this->actionCallback; }

ClickFilter* WidgetItemMemory::getClickItemEvent(QWidget* widget) noexcept {
	auto it = itemClickEventList.find(static_cast<QObject*>(widget));
	return (it != itemClickEventList.end()) ? it->second : nullptr;
}

const std::string_view WidgetItemMemory::getItemId(QWidget* widget) noexcept {
	auto it = itemIdentity.find(static_cast<QObject*>(widget));
	return (it != itemIdentity.end()) ? std::string_view(it->second) : std::string_view();
}

void WidgetItemMemory::registerWidgetItemEvent(QWidget* widget, ClickFilter&& clickfilter) {
	auto* heapFilter = new ClickFilter(widget, clickfilter.getActionCallBack());
	if (heapFilter->connectAction(widget, std::nullopt)) {
		itemClickEventList.emplace(static_cast<QObject*>(widget), heapFilter);
		widget->installEventFilter(heapFilter);
	}
}

void WidgetItemMemory::addItem(QObject* widget, std::string name) {
	itemIdentity.emplace(widget, name);
}

void WidgetItemMemory::clearMemory() noexcept {
	this->itemIdentity.clear();
	this->itemClickEventList.clear();
}

MenuStack* MenuStack::globalInstance = nullptr;

void MenuStack::registerPageToIndex(ContentArea* widget, PageIndex pageIndex) noexcept {
	if (!widget) return;
	pageIndexing->emplace(pageIndex, widget);
	windowWidgets.addWidget(widget);
	this->registered_page_count++;
	if (this->registered_page_count >= 6) this->has_registered_pages = true;
}

ContentArea* MenuStack::getWindowFromIndex(PageIndex index) noexcept {
	auto it = pageIndexing->find(index);
	return (it != pageIndexing->end()) ? it->second : nullptr;
}

void MenuStack::addSideMenuWidgetItem(SideMenu* menu) noexcept {
	sideMenuStack = menu;
}

void MenuStack::addToCurrentEvent(QWidget* widget, std::function<void()> event) noexcept {
	currentWidgetEvent = std::make_pair(widget, event);
}

void MenuStack::switchToWindow(PageIndex index) noexcept {
	XAudioHandler& audioHandler = XAudioHandler::getInstance();
	audioHandler.playSound("kewl_click.wav", 0.5f);
	auto* nextWindow = getWindowFromIndex(index);
	if (!nextWindow) return;

	windowWidgets.setCurrentWidget(nextWindow);
	this->currentWindow = nextWindow;
	this->currentWindow->setupWindow();
}

void MenuStack::swtichToMenu() noexcept {
	switchToWindow(PageIndex::Menu);
}

IMenuStack::IMenuStack(QWidget* parent)
	: QWidget(parent), pWidgetItemMemory(this)
{
}

void IMenuStack::setupWindow() noexcept {
	if (!isWindowSetup) {
		configureLayout();
		spawnUIElements();
		isWindowSetup = true;
	}
}

void IMenuStack::paintEvent(QPaintEvent* event) {
	QStyleOption opt;
	opt.initFrom(this);
	QPainter p(this);
	style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

SideMenu::SideMenu(QWidget* parent) : IMenuStack(parent) {}

void SideMenu::spawnUIElements() {
	this->setObjectName("side_menu");
	this->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

	pWidgetItemMemory.clearMemory();

	auto logoImage = new QLabel(this);
	logoImage->setObjectName("side_menu_logo_image");
	logoImage->setMinimumHeight(50);
	logoImage->setAlignment(Qt::AlignCenter);
	logoImage->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	QString path = "LogoGym.png";
	new GUIIMAGE(path, logoImage, true);
	if (side_menu_layout) side_menu_layout->addWidget(logoImage);

	auto setupMenuLabel = [&](QLabel* label, const QString& text, const QString& objName) {
		label->setText(text);
		label->setObjectName(objName);
		label->setAlignment(Qt::AlignCenter);
		label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
		if (side_menu_layout) side_menu_layout->addWidget(label);
		};

	auto menu = new QLabel(this);
	ClickFilter menuClickFilter = ClickFilter(menu, [this]() {
		auto* manager = MenuStack::getGlobalInstance();
		if (manager) manager->swtichToMenu();
		});
	pWidgetItemMemory.registerWidgetItemEvent(menu, std::move(menuClickFilter));
	setupMenuLabel(menu, "Menu", "side_menu_label_menu");
	pWidgetItemMemory.addItem(menu, "SideMenu_Menu");

	auto tracking = new QLabel(this);
	ClickFilter trackingClickFilter = ClickFilter(tracking, [this]() {
		auto* manager = MenuStack::getGlobalInstance();
		if (manager) manager->switchToWindow(MenuStack::PageIndex::Tracking);
		});
	pWidgetItemMemory.registerWidgetItemEvent(tracking, std::move(trackingClickFilter));
	setupMenuLabel(tracking, "Tracking", "side_menu_label_tracking");
	pWidgetItemMemory.addItem(tracking, "SideMenu_Tracking");

	auto connect = new QLabel(this);
	ClickFilter connectClickFilter = ClickFilter(connect, [this]() {
		auto* manager = MenuStack::getGlobalInstance();
		if (manager) manager->switchToWindow(MenuStack::PageIndex::Connect);
		});
	pWidgetItemMemory.registerWidgetItemEvent(connect, std::move(connectClickFilter));
	setupMenuLabel(connect, "Connect", "side_menu_label_connect");
	pWidgetItemMemory.addItem(connect, "SIdeMenu_Connect");

	auto goals = new QLabel(this);
	ClickFilter goalsClickFilter = ClickFilter(goals, [this]() {
		auto* manager = MenuStack::getGlobalInstance();
		if (manager) manager->switchToWindow(MenuStack::PageIndex::Goals);
		});
	pWidgetItemMemory.registerWidgetItemEvent(goals, std::move(goalsClickFilter));
	setupMenuLabel(goals, "Goals", "side_menu_label_goals");
	pWidgetItemMemory.addItem(goals, "SideMenu_Goals");

	auto settings = new QLabel(this);
	ClickFilter settingsClickFilter = ClickFilter(settings, [this]() {
		auto* manager = MenuStack::getGlobalInstance();
		if (manager) manager->switchToWindow(MenuStack::PageIndex::Settings);
		});
	pWidgetItemMemory.registerWidgetItemEvent(settings, std::move(settingsClickFilter));
	setupMenuLabel(settings, "Settings", "side_menu_label_settings");
	pWidgetItemMemory.addItem(settings, "SideMenu_Settings");

	auto installation = new QLabel(this);
	ClickFilter installationClickFilter = ClickFilter(installation, [this]() {
		auto* manager = MenuStack::getGlobalInstance();
		if (manager) manager->switchToWindow(MenuStack::PageIndex::Installation);
		});
	pWidgetItemMemory.registerWidgetItemEvent(installation, std::move(installationClickFilter));
	setupMenuLabel(installation, "Installation", "side_menu_label_installation");
	pWidgetItemMemory.addItem(installation, "SideMenu_Installation");

	auto exit = new QLabel(this);
	ClickFilter exitClickFilter = ClickFilter(exit, [this]() {
		QApplication::quit();
		});
	pWidgetItemMemory.registerWidgetItemEvent(exit, std::move(exitClickFilter));
	setupMenuLabel(exit, "Exit", "side_menu_label_exit");
	pWidgetItemMemory.addItem(exit, "SideMenu_Exit");
}

void SideMenu::configureLayout() {
	if (!pMainWindow || !pMainWindow->rootLayout) return;
	side_menu_layout = new QVBoxLayout(this);
	side_menu_layout->setContentsMargins(0, 0, 0, 0);
	side_menu_layout->setSpacing(0);
	this->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
	pMainWindow->rootLayout->addWidget(this);
}

ContentArea::ContentArea(QWidget* parent) : IMenuStack(parent) {
	this->setObjectName("content_area_base");
}


void ContentArea::spawnUIElements() {}

void ContentArea::configureLayout() {
	if (!this->m_layout) {
		this->m_layout = new QVBoxLayout(this);
		this->m_layout->setContentsMargins(0, 0, 0, 0);
	}
}

MenuTodaysGoals::MenuTodaysGoals(QWidget* parent) : QFrame(parent) {
	this->setObjectName("goal_container_box");

	QVBoxLayout* mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(0, 0, 0, 0);

	QScrollArea* scrollArea = new QScrollArea(this);
	scrollArea->setWidgetResizable(true);
	scrollArea->setFrameShape(QFrame::NoFrame);
	scrollArea->setObjectName("goals_scroll_area");

	scrollContainer = new QWidget();
	scrollContainer->setObjectName("scroll_container");

	internalLayout = new QVBoxLayout(scrollContainer);
	internalLayout->setContentsMargins(0, 0, 0, 0);
	internalLayout->setSpacing(0);
	internalLayout->setAlignment(Qt::AlignTop);

	QLabel* title = new QLabel("Today's Goals", scrollContainer);
	title->setObjectName("todays_goals_title");
	internalLayout->addWidget(title);

	std::string currentDate = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
	CIJSON storage(CIJSON::getDefaultValuePath());

	std::vector<CIJSON::CalendarEntry> entries = storage.getEntriesForDate(currentDate);

	if (entries.empty()) {
		qDebug() << "Empty map for date:" << QString::fromStdString(currentDate);
		QLabel* noGoals = new QLabel("No goals found (Empty Map).", scrollContainer);
		noGoals->setObjectName("goals_empty_label");
		internalLayout->addWidget(noGoals);
	}
	else {
		uint8_t i = 0;
		for (const auto& entry : entries) {
			uint8_t progress = storage.getProcentageCompleteForEntry(currentDate, entry.appName);
			QString displayName = entry.taskName.empty() ?
				QString::fromStdString(entry.appName) :
				QString::fromStdString(entry.taskName);

			QString labelText = QString("- %1: %2% Complete").arg(displayName).arg(progress);
			QLabel* goalLabel = new QLabel(labelText, scrollContainer);
			goalLabel->setObjectName("goal_entry_label");
			goalLabel->setProperty("alternate", (i % 2 == 0));
			internalLayout->addWidget(goalLabel);
			i++;
		}
	}

	scrollArea->setWidget(scrollContainer);
	mainLayout->addWidget(scrollArea);
}

MenuWeeklyProgress::MenuWeeklyProgress(QWidget* parent) : QFrame(parent) {
	this->setObjectName("progress_container_box");

	QVBoxLayout* mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(0, 0, 0, 0);

	QScrollArea* scrollArea = new QScrollArea(this);
	scrollArea->setWidgetResizable(true);
	scrollArea->setFrameShape(QFrame::NoFrame);
	scrollArea->setObjectName("progress_scroll_area");

	scrollContainer = new QWidget();
	scrollContainer->setObjectName("scroll_container");

	internalLayout = new QVBoxLayout(scrollContainer);
	internalLayout->setContentsMargins(0, 0, 0, 0);
	internalLayout->setSpacing(0);
	internalLayout->setAlignment(Qt::AlignTop);

	QLabel* title = new QLabel("Weekly Progress", scrollContainer);
	title->setObjectName("weekly_progress_title");
	internalLayout->addWidget(title);

	CIJSON storage(CIJSON::getDefaultValuePath());
	std::string todayStr = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
	QDate today = QDate::currentDate();

	std::vector<std::string> weekDays = storage.getWeekDates(todayStr);

	for (int i = 0; i < (int)weekDays.size(); ++i) {
		std::string dateStr = weekDays[i];
		QDate entryDate = QDate::fromString(QString::fromStdString(dateStr), "yyyy-MM-dd");

		QString displayDate = entryDate.toString("dddd (MMM d)");
		QString statusText;
		QString statusCode;

		if (entryDate > today) {
			statusText = "---";
			statusCode = "future";
		}
		else {
			uint8_t appCount = storage.getNumberOfAppsForDay(dateStr);
			if (appCount == 0) {
				statusText = "NO DATA";
				statusCode = "nodata";
			}
			else {
				uint8_t progress = storage.getProcentageCompleteForDay(dateStr);
				if (progress >= 100) {
					statusText = "COMPLETE (100%)";
					statusCode = "complete";
				}
				else {
					statusText = QString("UNCOMPLETE (%1%)").arg(progress);
					statusCode = "uncomplete";
				}
			}
		}

		QLabel* progLabel = new QLabel(QString("%1: %2").arg(displayDate).arg(statusText), scrollContainer);
		progLabel->setObjectName("weekly_progress_label");
		progLabel->setProperty("alternate", (i % 2 == 0));
		progLabel->setProperty("status", statusCode);
		internalLayout->addWidget(progLabel);
	}

	scrollArea->setWidget(scrollContainer);
	mainLayout->addWidget(scrollArea);
}

Menu::Menu(QWidget* parent) : ContentArea(parent) {}

void Menu::spawnUIElements() {
	this->setObjectName("content_area_menu");
	pWidgetItemMemory.clearMemory();

	auto welcomeText = new QLabel(this);
	welcomeText->setText("Welcome User!");
	welcomeText->setObjectName("menu_welcome_label");
	pWidgetItemMemory.addItem(welcomeText, "Menu_Welcome");
	if (this->m_layout) this->m_layout->addWidget(welcomeText);

	QWidget* splitContainer = new QWidget(this);
	QHBoxLayout* splitLayout = new QHBoxLayout(splitContainer);
	splitLayout->setContentsMargins(0, 0, 0, 0);
	splitLayout->setSpacing(20);

	MenuTodaysGoals* goalsWidget = new MenuTodaysGoals(splitContainer);
	MenuWeeklyProgress* progressWidget = new MenuWeeklyProgress(splitContainer);

	splitLayout->addWidget(goalsWidget, 1);
	splitLayout->addWidget(progressWidget, 1);

	if (this->m_layout) this->m_layout->addWidget(splitContainer);
}

void Menu::configureLayout() {
	this->m_layout = new QVBoxLayout(this);
	this->m_layout->setAlignment(Qt::AlignTop);
	this->m_layout->setContentsMargins(20, 20, 20, 20);
}

LoadingBar::LoadingBar(QWidget* parent) : QFrame(parent) {
	internalLayout = new QVBoxLayout(this);
	QProgressBar* progressBar = new QProgressBar(this);
	internalLayout->addWidget(progressBar);
	this->setLayout(internalLayout);

	progressBar->setRange(0, 100);
	progressBar->setObjectName("loading_progress_bar");
	progressBar->setTextVisible(true);
	progressBar->setAlignment(Qt::AlignCenter);

	CIJSON storage(CIJSON::getDefaultValuePath());
	std::string dateKey = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
	auto entries = storage.getEntriesForDate(dateKey);

	if (entries.empty()) {
		progressBar->setValue(0);
		progressBar->setFormat("No Data Found");
		progressBar->setProperty("hasData", false);
	}
	else {
		double aggregateTotal = 0;
		double aggregateSpent = 0;

		for (const auto& entry : entries) {
			aggregateTotal += entry.totalTime;
			aggregateSpent += entry.timeSpent;
		}

		int overallProgress = 0;
		if (aggregateTotal > 0) {
			overallProgress = static_cast<int>((aggregateSpent / aggregateTotal) * 100);
		}

		progressBar->setValue(overallProgress);
		progressBar->setFormat("Current Progress... %p%");
		progressBar->setProperty("hasData", true);
	}
}

PieChart::PieChart(QWidget* parent) : QFrame(parent) {
	internalLayout = new QVBoxLayout(this);
	this->setObjectName("pie_chart_container");

	CIJSON storage(CIJSON::getDefaultValuePath());
	std::string dateKey = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
	auto entries = storage.getEntriesForDate(dateKey);

	QPieSeries* series = new QPieSeries();
	QChart* chart = new QChart();

	if (entries.empty()) {
		QPieSlice* noDataSlice = series->append("No Data", 100);
		noDataSlice->setColor(QColor("#95a5a6"));
		noDataSlice->setLabelVisible(true);
		chart->setTitle("No Data Found for Today");
	}
	else {
		double totalDaySeconds = 0;
		for (const auto& entry : entries) {
			totalDaySeconds += entry.totalTime;
		}

		for (const auto& entry : entries) {
			double percentage = (totalDaySeconds > 0) ? (static_cast<double>(entry.totalTime) / totalDaySeconds) * 100.0 : 0;
			QString label = QString::fromStdString(entry.appName) + QString(" (%1%)").arg(percentage, 0, 'f', 1);
			series->append(label, entry.totalTime);
		}

		if (!series->slices().isEmpty()) {
			QPieSlice* firstSlice = series->slices().at(0);
			firstSlice->setExploded(true);
			firstSlice->setLabelVisible(true);
		}

		chart->setTitle("Today's Task Distribution");
	}

	chart->addSeries(series);
	chart->legend()->setAlignment(Qt::AlignBottom);
	chart->setBackgroundRoundness(0);

	QChartView* chartView = new QChartView(chart);
	chartView->setRenderHint(QPainter::Antialiasing);

	internalLayout->addWidget(chartView);
}

Tracking::Tracking(QWidget* parent) : ContentArea(parent) {}

void Tracking::spawnUIElements() {
	if (!m_layout) configureLayout();
	this->setObjectName("content_area_tracking");
	pWidgetItemMemory.clearMemory();

	LoadingBar* loadingBar = new LoadingBar(this);
	PieChart* pieChart = new PieChart(this);
	m_layout->addWidget(loadingBar);
	m_layout->addWidget(pieChart);
}

void Tracking::configureLayout() {
	if (!m_layout) {
		m_layout = new QVBoxLayout(this);
		m_layout->setContentsMargins(20, 20, 20, 20);
	}
}

Connect::Connect(QWidget* parent) : ContentArea(parent) {}
void Connect::spawnUIElements() {
	if (!m_layout) configureLayout();
}

Goals::Goals(QWidget* parent) : ContentArea(parent) {}

void Goals::spawnUIElements() {
	if (!m_layout) configureLayout();
	Calendar* calendarWidget = new Calendar(this);
	this->m_layout->addWidget(calendarWidget, 1);
}

void Goals::configureLayout() {
	if (!m_layout) {
		m_layout = new QVBoxLayout(this);
		m_layout->setContentsMargins(20, 20, 20, 20);
	}
}

Calendar::Calendar(QWidget* parent) : QFrame(parent) {
	internalLayout = new QVBoxLayout(this);
	internalLayout->setContentsMargins(0, 0, 0, 0);

	QCalendarWidget* calendar = new QCalendarWidget(this);
	calendar->setGridVisible(true);
	calendar->setFirstDayOfWeek(Qt::Monday);
	calendar->setNavigationBarVisible(true);
	calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
	internalLayout->addWidget(calendar);

	calendar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	calendar->setObjectName("calendar_widget");

	connect(calendar, &QCalendarWidget::activated, this, [this](const QDate& date) {
		if (date < QDate::currentDate()) {
			InfoDialog diag("You cannot add or modify entries for past dates.", this);
			diag.exec();
			return;
		}
		CalendarEntryPopup popup(date, this);
		if (popup.exec() == QDialog::Accepted) {
			qDebug() << "Saved for date:" << date.toString();
		}
		});

	CIJSON storage(CIJSON::getDefaultConfigPath());
	std::vector<std::string> lastSevenDays = storage.getLastSevenDays();
	std::reverse(lastSevenDays.begin(), lastSevenDays.end());

	if (!lastSevenDays.empty()) {
		QString rangeText = QString::fromStdString(lastSevenDays.front() + " - " + lastSevenDays.back());
		QLabel* rangeLabel = new QLabel(rangeText, this);
		rangeLabel->setObjectName("calendar_range_label");
		rangeLabel->setAlignment(Qt::AlignCenter);
		internalLayout->addWidget(rangeLabel);
	}

	QLineSeries* series = new QLineSeries();
	for (int i = 0; i < (int)lastSevenDays.size(); ++i) {
		uint8_t percentage = storage.getProcentageCompleteForDay(lastSevenDays[i]);
		series->append(i, (double)percentage);
	}

	QChart* chart = new QChart();
	chart->addSeries(series);

	QValueAxis* axisX = new QValueAxis();
	axisX->setRange(0, 6);
	axisX->setVisible(false);
	chart->addAxis(axisX, Qt::AlignBottom);
	series->attachAxis(axisX);

	QValueAxis* axisY = new QValueAxis();
	axisY->setRange(0, 100);
	axisY->setLabelFormat("%d%%");
	chart->addAxis(axisY, Qt::AlignLeft);
	series->attachAxis(axisY);

	chart->legend()->hide();
	chart->setMargins(QMargins(0, 0, 0, 0));
	chart->setBackgroundVisible(false);

	QChartView* chartView = new QChartView(chart);
	chartView->setRenderHint(QPainter::Antialiasing);
	chartView->setMaximumHeight(100);
	internalLayout->addWidget(chartView);
}

Settings::Settings(QWidget* parent) : ContentArea(parent) {}
void Settings::spawnUIElements() {
	if (!this->layout()) {
		m_layout = new QVBoxLayout(this);
		this->setLayout(m_layout);
	}
	else {
		m_layout = qobject_cast<QVBoxLayout*>(this->layout());
	}

	std::string configPath = CIJSON::getDefaultConfigPath();
	CIJSON storage(configPath);

	struct Item { std::string key; QString title; QStringList opts; };
	std::vector<Item> items = {
		{"restriction", "Restriction", {"Easy", "Medium", "Hard"}},
		{"sound", "Sound", {"Off", "On"}},
		{"auto_update", "Auto Update", {"Off", "On"}}
	};

	QHBoxLayout* rowLayout = new QHBoxLayout();
	rowLayout->setSpacing(30);
	rowLayout->addStretch(2);

	for (const auto& item : items) {
		std::string jsonPointer = "/UserConfig/" + item.key;
		std::string val = storage.getValue<std::string>(jsonPointer, "");

		if (val.empty()) {
			val = item.opts.first().toStdString();
			storage.setValueNoSave(val, "UserConfig", item.key);
			storage.saveFile();
		}

		QFrame* box = new QFrame(this);
		box->setObjectName("settingBox");
		box->setMinimumWidth(180);
		box->setMaximumWidth(220);

		QVBoxLayout* boxLayout = new QVBoxLayout(box);
		boxLayout->setContentsMargins(15, 20, 15, 20);
		boxLayout->setSpacing(10);

		QLabel* label = new QLabel(item.title, box);
		label->setObjectName("settingLabel");
		label->setAlignment(Qt::AlignCenter);

		QComboBox* combo = new QComboBox(box);
		combo->setObjectName("settingCombo");
		combo->addItems(item.opts);
		combo->setCurrentText(QString::fromStdString(val));

		connect(combo, &QComboBox::currentTextChanged, this, [item, configPath](const QString& text) {
			CIJSON updateStorage(configPath);
			updateStorage.setValueNoSave(text.toStdString(), "UserConfig", item.key);
			updateStorage.saveFile();
			XAudioHandler::getInstance().update();
			qDebug() << "[JSON Settings Log] Saved" << item.title << "->" << text;
			});

		boxLayout->addWidget(label);
		boxLayout->addWidget(combo);
		rowLayout->addWidget(box);
	}

	rowLayout->addStretch(2);
	m_layout->addStretch(1);
	m_layout->addLayout(rowLayout);
	m_layout->addStretch(1);
}

Installation::Installation(QWidget* parent) : ContentArea(parent) {}
void Installation::spawnUIElements() {
	this->setObjectName("content_area_installation");
	if (!m_layout) configureLayout();

	QVBoxLayout* centerWrapper = new QVBoxLayout();
	centerWrapper->addStretch(1);

	QVBoxLayout* verticalLayout = new QVBoxLayout();
	verticalLayout->setContentsMargins(0, 0, 0, 0);
	verticalLayout->setSpacing(10);

	QStringList buttonNames = { "Uninstall", "Update", "Version Update", "License", "More" };

	for (int i = 0; i < buttonNames.size(); ++i) {
		QString name = buttonNames[i];
		QPushButton* btn = new QPushButton(name, this);
		btn->setObjectName("installButton");
		btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		btn->setMinimumHeight(80);
		btn->setProperty("alternate", (i % 2 != 0));

		connect(btn, &QPushButton::clicked, this, [this, name]() {
			if (name == "UnInstall") {
				YesOrNo confirmDialog("Are you sure you want to uninstall the application?", this);
				if (confirmDialog.exec() == QDialog::Accepted) {
					InfoDialog dialog("No you dont", this);
					dialog.exec();
				}
				else {
					InfoDialog dialog("Good", this);
					dialog.exec();
				}
			}
			else if (name == "Update") {
				InfoDialog dialog("No Updates;(", this);
				dialog.exec();
			}
			else if (name == "Version Update") {
				InfoDialog dialog("Always the newest version;)", this);
				dialog.exec();
			}
			else if (name == "License") {
				InfoDialog dialog("This software is licensed under the MIT License.", this);
				dialog.exec();
			}
			});

		verticalLayout->addWidget(btn);
	}

	QHBoxLayout* horizontalCentering = new QHBoxLayout();
	horizontalCentering->addStretch(2);
	horizontalCentering->addLayout(verticalLayout, 6);
	horizontalCentering->addStretch(2);

	centerWrapper->addLayout(horizontalCentering);
	centerWrapper->addStretch(1);
	this->m_layout->addLayout(centerWrapper);
}