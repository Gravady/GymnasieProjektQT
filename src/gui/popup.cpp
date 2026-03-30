#include <include/gui/popup.h>
#include <include/bytestream/cijson.h>
#include <include/assets/sound.h>
#include <QLocale>
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <QFileDialog>
#include <QToolButton>
#include <QHBoxLayout>
#include <QStandardPaths>

static void playNotifySound() {
	XAudioHandler& audioHandler = XAudioHandler::getInstance();
	audioHandler.playSound("notify_sound.wav", 0.5f);
}

IPopup::IPopup(QWidget* parent) : QDialog(parent) {
	setWindowModality(Qt::WindowModal);
}

CalendarEntryPopup::CalendarEntryPopup(const QDate& date, QWidget* parent)
	: IPopup(parent), m_selectedDate(date)
{
	setWindowTitle("Add Calendar Entry");
	setMinimumSize(450, 550);

	QVBoxLayout* mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(25, 25, 25, 25);
	mainLayout->setSpacing(15);

	dateLabel = new QLabel("Entries for: " + QLocale().toString(date, QLocale::LongFormat), this);
	dateLabel->setObjectName("popup_header_label");
	mainLayout->addWidget(dateLabel);

	mainLayout->addWidget(new QLabel("Task Name:", this));
	taskInput = new QLineEdit(this);
	taskInput->setObjectName("popup_input_field");
	taskInput->setMinimumHeight(40);
	mainLayout->addWidget(taskInput);

	mainLayout->addWidget(new QLabel("Executeable Task Path:", this));

	QHBoxLayout* appLayout = new QHBoxLayout();
	appLayout->setSpacing(5);
	appLayout->setContentsMargins(0, 0, 0, 0);

	appInput = new QLineEdit(this);
	appInput->setObjectName("popup_input_field");
	appInput->setMinimumHeight(40);
	appLayout->addWidget(appInput);

	QToolButton* browseBtn = new QToolButton(this);
	browseBtn->setText("...");
	browseBtn->setMinimumHeight(40);
	browseBtn->setMinimumWidth(40);
	appLayout->addWidget(browseBtn);

	mainLayout->addLayout(appLayout);
	connect(browseBtn, &QToolButton::clicked, this, [this]() {
		std::cout << "Pressing button";
		QString initialPath = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
		if (initialPath.isEmpty()) {
			initialPath = QDir::homePath();
		}

		QString fileName = QFileDialog::getOpenFileName(this,
			"Select Application",
			initialPath,
			"Executables (*.exe);;All Files (*.*)");
		

		if (!fileName.isEmpty()) {
			appInput->setText(QDir::toNativeSeparators(fileName));
		}
		});

	mainLayout->addWidget(new QLabel("Duration (Timer):", this));
	timerContainer = new QWidget(this);
	timerContainer->setObjectName("popup_timer_container");
	QHBoxLayout* timerLayout = new QHBoxLayout(timerContainer);
	timerLayout->setContentsMargins(0, 0, 0, 0);
	timerLayout->setSpacing(10);

	auto setupSpin = [&](const QString& suffix, int max) {
		QSpinBox* sb = new QSpinBox(this);
		sb->setObjectName("popup_spinbox");
		sb->setRange(0, max);
		sb->setSuffix(suffix);
		sb->setMinimumHeight(40);
		return sb;
		};

	hourSpin = setupSpin("h", 23);
	minSpin = setupSpin("m", 59);
	secSpin = setupSpin("s", 59);

	timerLayout->addWidget(hourSpin);
	timerLayout->addWidget(minSpin);
	timerLayout->addWidget(secSpin);
	mainLayout->addWidget(timerContainer);

	QPushButton* addBtn = new QPushButton("Add Item", this);
	addBtn->setObjectName("popup_btn_action");
	addBtn->setMinimumHeight(45);
	mainLayout->addWidget(addBtn);

	QFrame* line = new QFrame(this);
	line->setObjectName("popup_divider_line");
	line->setFrameShape(QFrame::HLine);
	line->setFrameShadow(QFrame::Sunken);
	mainLayout->addWidget(line);

	mainLayout->addWidget(new QLabel("Existing Entries:", this));
	entryDropdown = new QComboBox(this);
	entryDropdown->setObjectName("popup_dropdown");
	entryDropdown->setMinimumHeight(40);
	mainLayout->addWidget(entryDropdown);

	QPushButton* removeBtn = new QPushButton("Remove Selected Item", this);
	removeBtn->setObjectName("popup_btn_destructive");
	removeBtn->setMinimumHeight(45);
	mainLayout->addWidget(removeBtn);

	mainLayout->addStretch();
	refreshEntryList();

	QHBoxLayout* buttonRow = new QHBoxLayout();
	QPushButton* okBtn = new QPushButton("Save & Finish", this);
	QPushButton* cancelBtn = new QPushButton("Cancel", this);

	okBtn->setObjectName("popup_btn_confirm");
	cancelBtn->setObjectName("popup_btn_cancel");

	okBtn->setMinimumHeight(40);
	cancelBtn->setMinimumHeight(40);

	buttonRow->addWidget(okBtn);
	buttonRow->addWidget(cancelBtn);
	mainLayout->addLayout(buttonRow);

	connect(addBtn, &QPushButton::clicked, this, &CalendarEntryPopup::onAddEntry);
	connect(removeBtn, &QPushButton::clicked, this, &CalendarEntryPopup::onRemoveEntry);
	connect(okBtn, &QPushButton::clicked, this, &CalendarEntryPopup::onConfirm);
	connect(cancelBtn, &QPushButton::clicked, this, &CalendarEntryPopup::onCancel);
}

bool CalendarEntryPopup::validateInputs() {
	QStringList missing;
	if (taskInput->text().trimmed().isEmpty()) missing << "Task Name";
	if (appInput->text().trimmed().isEmpty()) missing << "Associated App";
	if (hourSpin->value() == 0 && minSpin->value() == 0 && secSpin->value() == 0) missing << "Duration";

	if (!missing.isEmpty()) {
		InfoDialog diag("Missing parameters: " + missing.join(", "), this);
		diag.exec();
		return false;
	}
	return true;
}

void CalendarEntryPopup::onAddEntry() {
	if (!validateInputs()) return;

	QString rawPath = appInput->text();
	QFileInfo appInfo(rawPath);

	std::string appName = appInfo.fileName().toStdString();
	if (appName.empty()) appName = rawPath.toStdString();

	CIJSON storage(CIJSON::getDefaultValuePath());
	std::string dateKey = m_selectedDate.toString("yyyy-MM-dd").toStdString();

	int totalSeconds = (hourSpin->value() * 3600) + (minSpin->value() * 60) + secSpin->value();
	bool hasFullPath = appInfo.exists() && appInfo.isAbsolute();

	storage.setValueNoSave(totalSeconds, dateKey, appName, "total_time");
	storage.setValueNoSave(0, dateKey, appName, "time_spent");
	storage.setValueNoSave(taskInput->text().toStdString(), dateKey, appName, "task_name");
	storage.setValueNoSave(rawPath.toStdString(), dateKey, appName, "app_path");
	storage.setValueNoSave(hasFullPath, dateKey, appName, "has_full_path");

	storage.saveFile();
	refreshEntryList();

	taskInput->clear();
	appInput->clear();
	hourSpin->setValue(0);
	minSpin->setValue(0);
	secSpin->setValue(0);
}

void CalendarEntryPopup::refreshEntryList() {
	entryDropdown->clear();

	CIJSON storage(CIJSON::getDefaultValuePath());
	std::string dateKey = m_selectedDate.toString("yyyy-MM-dd").toStdString();
	auto entries = storage.getEntriesForDate(dateKey);

	if (entries.empty()) {
		entryDropdown->addItem("No entries for this date");
		entryDropdown->setEnabled(false);
	}
	else {
		entryDropdown->setEnabled(true);
		for (const auto& entry : entries) {
			int hours = entry.totalTime / 3600;
			int minutes = (entry.totalTime % 3600) / 60;
			int seconds = entry.totalTime % 60;

			QString displayText = QString::fromStdString(entry.appName);
			if (!entry.taskName.empty()) displayText += " - " + QString::fromStdString(entry.taskName);
			displayText += QString(" (%1h %2m %3s)").arg(hours).arg(minutes).arg(seconds);

			entryDropdown->addItem(displayText, QString::fromStdString(entry.appName));
		}
	}
}

void CalendarEntryPopup::onRemoveEntry() {
	if (!entryDropdown->isEnabled() || entryDropdown->count() == 0) return;

	QString appName = entryDropdown->currentData().toString();
	if (appName.isEmpty()) return;

	YesOrNo confirmDialog("Are you sure you want to remove this entry?", this);
	if (confirmDialog.exec() == QDialog::Accepted) {
		CIJSON storage(CIJSON::getDefaultValuePath());
		std::string dateKey = m_selectedDate.toString("yyyy-MM-dd").toStdString();
		std::string jsonPtr = "/" + dateKey + "/" + appName.toStdString();

		qDebug() << "Removing entry with pointer:" << QString::fromStdString(jsonPtr);
		storage.removeValue(jsonPtr);
		refreshEntryList();
	}
}

void CalendarEntryPopup::onConfirm() {
	accept();
}

void CalendarEntryPopup::onCancel() {
	reject();
}

YesOrNo::YesOrNo(const QString& message, QWidget* parent) : IPopup(parent) {
	playNotifySound();
	setWindowTitle("Confirm Action");
	setMinimumSize(500, 300);

	QVBoxLayout* mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(0, 0, 0, 20);
	mainLayout->setSpacing(20);

	QLabel* msgLabel = new QLabel(message, this);
	msgLabel->setObjectName("popupMessageLabel");
	msgLabel->setWordWrap(true);
	msgLabel->setAlignment(Qt::AlignCenter);
	mainLayout->addWidget(msgLabel);

	QHBoxLayout* btnContainer = new QHBoxLayout();
	btnContainer->setSpacing(20);
	btnContainer->addStretch();

	QPushButton* yesBtn = new QPushButton("Yes", this);
	yesBtn->setObjectName("popup_btn_confirm");
	yesBtn->setMinimumHeight(50);
	yesBtn->setMinimumWidth(120);

	QPushButton* noBtn = new QPushButton("No", this);
	noBtn->setObjectName("popup_btn_cancel");
	noBtn->setMinimumHeight(50);
	noBtn->setMinimumWidth(120);

	btnContainer->addWidget(yesBtn);
	btnContainer->addWidget(noBtn);
	btnContainer->addStretch();

	mainLayout->addLayout(btnContainer);

	connect(yesBtn, &QPushButton::clicked, this, &QDialog::accept);
	connect(noBtn, &QPushButton::clicked, this, &QDialog::reject);
}

InfoDialog::InfoDialog(const QString& message, QWidget* parent) : IPopup(parent) {
	playNotifySound();
	setWindowTitle("Info");
	setMinimumSize(500, 300);

	QVBoxLayout* mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(0, 0, 0, 20);
	mainLayout->setSpacing(20);

	QLabel* msgLabel = new QLabel(message, this);
	msgLabel->setObjectName("popupMessageLabel");
	msgLabel->setWordWrap(true);
	msgLabel->setAlignment(Qt::AlignCenter);
	msgLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	mainLayout->addWidget(msgLabel);

	QPushButton* okBtn = new QPushButton("Ok", this);
	okBtn->setObjectName("popup_btn_confirm");
	okBtn->setMinimumHeight(50);

	QHBoxLayout* btnContainer = new QHBoxLayout();
	btnContainer->addStretch();
	btnContainer->addWidget(okBtn);
	btnContainer->addStretch();

	mainLayout->addLayout(btnContainer);
	connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
}