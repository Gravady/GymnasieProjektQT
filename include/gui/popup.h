#ifndef POPUP_H
#define POPUP_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QComboBox>
#include <QFrame>
#include <QDate>

class IPopup : public QDialog
{
    Q_OBJECT
public:
    explicit IPopup(QWidget* parent = nullptr);
};

//Calendar popup for adding entries
class CalendarEntryPopup : public IPopup
{
    Q_OBJECT
public:
    explicit CalendarEntryPopup(const QDate& date, QWidget* parent = nullptr);

private slots:
    void onAddEntry();
    void onRemoveEntry();
    void onConfirm();
    void onCancel();

private:
    void refreshEntryList();
    bool validateInputs();

    QDate m_selectedDate;
    QLabel* dateLabel;
    QLineEdit* taskInput;
    QLineEdit* appInput;
    QWidget* timerContainer;
    QSpinBox* hourSpin;
    QSpinBox* minSpin;
    QSpinBox* secSpin;
    QComboBox* entryDropdown;
};

class YesOrNo : public IPopup
{
    Q_OBJECT
public:
    explicit YesOrNo(const QString& question, QWidget* parent = nullptr);
};

class InfoDialog : public IPopup
{
    Q_OBJECT
public:
    explicit InfoDialog(const QString& message, QWidget* parent = nullptr);
};

#endif /