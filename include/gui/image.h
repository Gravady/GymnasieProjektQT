#ifndef IMAGE_H
#define IMAGE_H

#include <QObject>
#include <QPixmap>
#include <QLabel>
#include <QPointer>
#include <QFileInfo>

#define SET_IMAGE_PATH "C:/Users/markar6/source/repos/GymnasieProjektQT/GymnasieProjektQT/img/"

class GUIIMAGE : public QObject
{
    Q_OBJECT
public:
    explicit GUIIMAGE(const QString& fileName, QLabel* imageLabel, bool autoResize = false);

    void setAutomaticResize(bool set);
    bool load(const QString& fileName);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void updateDisplay();
    QPixmap originalPixmap;
    QPointer<QLabel> targetLabel;
    bool automaticResize;
};

#endif