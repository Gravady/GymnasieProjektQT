#include <include/gui/image.h>
#include <QEvent>
#include <QResizeEvent>
#include <QDebug>

GUIIMAGE::GUIIMAGE(const QString& fileName, QLabel* imageLabel, bool autoResize)
    : QObject(imageLabel), targetLabel(imageLabel), automaticResize(autoResize)
{
    if (targetLabel) {
        if (load(fileName)) {
            targetLabel->installEventFilter(this);
            updateDisplay();
        }
    }
}

bool GUIIMAGE::load(const QString& fileName) {
    QString tryPath = SET_IMAGE_PATH + fileName;
    if (QFileInfo::exists(tryPath) && originalPixmap.load(tryPath)) {
        return true;
    }
    if (originalPixmap.load(fileName)) {
        return true;
    }

    qWarning() << "GUIIMAGE: Failed to load image from both" << tryPath << "and" << fileName;
    return false;
}

void GUIIMAGE::setAutomaticResize(bool set) {
    automaticResize = set;
    updateDisplay();
}

bool GUIIMAGE::eventFilter(QObject* watched, QEvent* event) {
    if (watched == targetLabel && event->type() == QEvent::Resize && automaticResize) {
        updateDisplay();
    }
    return QObject::eventFilter(watched, event);
}

void GUIIMAGE::updateDisplay() {
    if (!targetLabel || originalPixmap.isNull()) return;

    if (automaticResize && !targetLabel->size().isEmpty()) {
        targetLabel->setPixmap(originalPixmap.scaled(targetLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
    }
    else {
        targetLabel->setPixmap(originalPixmap);
    }
}