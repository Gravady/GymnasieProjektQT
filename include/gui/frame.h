#ifndef FRAME_H
#define FRAME_H

#include <include/windows/win.h>
#include <include/windows/screen.h>

#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QString>
#include <QRect>

#include <utility>
#include <string>

//Simple prinitng functionality without formatting for early debugging
//#include <include/util/print.h>


//Strucutrised tree for qt layout design
/*
QApplication
 └── QMainWindow
	 ├── menuBar()        (optional)
	 ├── toolBar(s)       (optional)
	 ├── statusBar()      (optional)
	 └── rootWidget (QWidget)   ← REQUIRED
		 └── rootLayout (QBoxLayout / QGridLayout) <- QWidget attach
			 ├── QWidget (visual container)
			 │   └── layout
			 │       ├── QWidget
			 │       └── QWidget
			 ├── layout (non-visual)
			 │   ├── QWidget
			 │   └── QWidget
			 └── QWidget
*/

//Window workflow for different panels, will register things like button tasks and communicate 
//with the other parts of the 
class WindowWorkFlow
{
public:
private:
public:
};

//Mainwindow and other GUI elements need to assesed based on the users system
//and screen resolution, so we need to pass the window name to the constructor
//HACK: All of the MainWindow properties need to be later reevaluted to fit the design

class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	MainWindow(QWidget* parent = nullptr, const QString& window_name = "Default Window");
private:
	WindowWorkFlow workFlow;
	QWidget* centralWidgetObj = nullptr; 
	double y_mod = 1.0;
	double x_mod = 1.0;
	double relativeLength = 0.5;
	SCREEN* screen;
	QWidget* permanentWidget;
public:
	QHBoxLayout* rootLayout; //Root layout for main window to position left and right, attached rootWidget
public:
	void updateResMod();
	bool hasCentralWidget() const noexcept;
	void shutDownUI();
	void addToRootLayout(QWidget* widget) noexcept;
	void setupUIFrame(); //Void for now
	//Template checker?
	void attachWidgetToRoot(QWidget* widget) noexcept;
	void attachPermanentWidgetToRoot(QWidget* permanentWidget_);
	void detachWidgetFromRoot(QWidget* widget) noexcept;
	std::pair<double, double> getResMod() const noexcept;
	void mainWindowStretch() noexcept;
};


#endif