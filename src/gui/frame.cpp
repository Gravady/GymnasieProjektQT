#include <include/gui/frame.h>

MainWindow::MainWindow(QWidget* parent, const QString& window_name)
    : QMainWindow(parent)
{
    setWindowTitle(window_name);
    resize(1920 * this->relativeLength * x_mod, 1080 * this->relativeLength * y_mod);
    y_mod = 1.0;
    x_mod = 1.0;
}

void MainWindow::updateResMod() {
    SCREEN screen = SCREEN(MonitorFromWindow((HWND)this->winId(), MONITOR_DEFAULTTONEAREST));
    y_mod = static_cast<double>(screen.screen_height) / 1080.0;
    x_mod = static_cast<double>(screen.screen_width) / 1920.0;
	resize(1920 * this->relativeLength * x_mod, 1080 * this->relativeLength * y_mod);
	this->update();
    this->show();
}

bool MainWindow::hasCentralWidget() const noexcept {
    return QMainWindow::centralWidget() != nullptr;
}

void MainWindow::shutDownUI() {
	this->close();
}

void MainWindow::addToRootLayout(QWidget* widget) noexcept {
    if (!widget || !rootLayout)
        return;

    rootLayout->addWidget(widget);
}

void MainWindow::setupUIFrame(){
    screen = new SCREEN();
    centralWidgetObj = new QWidget(this);
    setCentralWidget(centralWidgetObj);
    rootLayout = new QHBoxLayout(centralWidgetObj);
    
    centralWidgetObj->setLayout(rootLayout);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    centralWidgetObj->setObjectName("centralWidgetObj");
    screen->centerAppOnScreen(this);
    qDebug() << "Setting up MainWindow";
}

void MainWindow::attachWidgetToRoot(QWidget* widget) noexcept {
	rootLayout->addWidget(widget);
}

void MainWindow::detachWidgetFromRoot(QWidget* widget) noexcept {
    if(widget!=this->permanentWidget) rootLayout->removeWidget(widget);
}

void MainWindow::attachPermanentWidgetToRoot(QWidget* permanentWidget_) {
    if (!permanentWidget) this->permanentWidget = permanentWidget_;
}

std::pair<double, double> MainWindow::getResMod() const noexcept {
	return { x_mod, y_mod };
}

void MainWindow::mainWindowStretch() noexcept{
    rootLayout->setStretch(0, 1);
    rootLayout->setStretch(1, 3);
    qDebug() << "Applying stretch";
}
