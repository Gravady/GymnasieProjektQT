#include <include/windows/screen.h>

#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>

#include <iostream>

#include <include/windows/debug.h>
#include <include/gui/frame.h>
#include <include/gui/window_elements.h>
#include <include/process/startup.h>
#include <include/assets/sound.h>

int main(int argc, char* argv[])
{

	XAudioHandler::getInstance().init();
	XAudioHandler::getInstance().setMasterSoundDir("C:/Users/markar6/source/repos/GymnasieProjektQT/GymnasieProjektQT/bin/audio");
	XAudioHandler::getInstance().update();

	QApplication app(argc, argv);
	STARTUP::init();
	uint8_t testvalue = 42;

	DEBUG::enableConsoleColors();
	DEBUG_INFO::displayDebuggingContext(
		L"This is a debugging test",
		L"Explanation here",
		DEBUG::DebugType::DEBUG_ERROR,
		testvalue);

	QString fullPath = "C:/Users/markar6/source/repos/GymnasieProjektQT/GymnasieProjektQT/Resources/style.qss";
	QFile qssFile(fullPath);

	if (qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
		QTextStream stream(&qssFile);
		QString styleSheet = stream.readAll();
		qssFile.close();
		app.setStyleSheet(styleSheet);
		qDebug() << "Style applied from:" << fullPath;
	}
	else {
		qDebug() << "File NOT found at:" << fullPath;
		qDebug() << "Error:" << qssFile.errorString();
	}

	std::cout << "Starting Gymnasie Projekt QT Application..." << std::endl;

	MainWindow* mainWindow = new MainWindow(nullptr, "Gymnasie Projekt QT");
	mainWindow->setupUIFrame();

	SideMenu* sideMenu = new SideMenu(mainWindow);
	sideMenu->setMainWindow(mainWindow);
	sideMenu->setupWindow();

	mainWindow->attachPermanentWidgetToRoot(sideMenu);
	mainWindow->attachWidgetToRoot(sideMenu);

	ContentArea* contentArea = new ContentArea(mainWindow);
	contentArea->setMainWindow(mainWindow);
	contentArea->setupWindow();
	mainWindow->attachWidgetToRoot(contentArea);

	mainWindow->mainWindowStretch();

	MenuStack* stack = new MenuStack(mainWindow);
	stack->addSideMenuWidgetItem(sideMenu);

	if (contentArea->layout()) {
		contentArea->layout()->addWidget(stack->getStackWidget());
	}

	stack->registerPageToIndex(new Menu(contentArea), MenuStack::PageIndex::Menu);
	stack->registerPageToIndex(new Tracking(contentArea), MenuStack::PageIndex::Tracking);
	stack->registerPageToIndex(new Connect(contentArea), MenuStack::PageIndex::Connect);
	stack->registerPageToIndex(new Goals(contentArea), MenuStack::PageIndex::Goals);
	stack->registerPageToIndex(new Settings(contentArea), MenuStack::PageIndex::Settings);
	stack->registerPageToIndex(new Installation(contentArea), MenuStack::PageIndex::Installation);

	stack->switchToWindow(MenuStack::PageIndex::Menu);
	mainWindow->show();
	return app.exec();
}