#include <include/bytestream/cijson.h>
#include <QFileInfo>
#include <QDir>

std::string CIJSON::getDefaultValuePath() noexcept {
    std::stringstream sstr;
    sstr << getDefaultAppDataPath() << "/CIJson/" << JSON_USER_DATA_FILE;
    return sstr.str();
}

std::string CIJSON::getDefaultConfigPath() noexcept {
    std::stringstream sstr;
    sstr << getDefaultAppDataPath() << "/CIJson/" << JSON_CONFIG_DATA_FILE; 
    return sstr.str(); 
}

std::string CIJSON::getDefaultDirPath() noexcept {
    std::stringstream sstr;
    sstr << getDefaultAppDataPath() << "/CIJson";
    return sstr.str();
}

std::vector<CIJSON::CalendarEntry> CIJSON::getEntriesForDate(const std::string& dateKey) noexcept {
    std::vector<CalendarEntry> entries;
    try {
        if (Data.contains(dateKey) && Data[dateKey].is_object()) {
            auto dayData = Data[dateKey];
            for (auto it = dayData.begin(); it != dayData.end(); ++it) {
                auto val = it.value();

                CalendarEntry entry;
                entry.appName = it.key();
                entry.taskName = val.value("task_name", "");
                entry.appPath = val.value("app_path", "");
                entry.totalTime = val.value("total_time", (uint16_t)0);
                entry.timeSpent = val.value("time_spent", (uint16_t)0);
                entry.hasFullPath = val.value("has_full_path", false);

                entries.push_back(entry);
            }
        }
    }
    catch (...) {
        qDebug() << "Error parsing calendar entries for date: " << QString::fromStdString(dateKey);
        return std::vector<CalendarEntry>();
    }

    return entries;
}

std::vector<std::string> CIJSON::getWeekDates(const std::string& dateKey) noexcept {
    std::vector<std::string> weekDates;
    QDate date = QDate::fromString(QString::fromStdString(dateKey), "yyyy-MM-dd");

    if (!date.isValid()) {
        return weekDates;
    }
    int dayNum = date.dayOfWeek();
    QDate monday = date.addDays(-(dayNum - 1));

    for (int i = 0; i < 7; ++i) {
        QDate current = monday.addDays(i);
        weekDates.push_back(current.toString("yyyy-MM-dd").toStdString());
    }

    return weekDates;
}

std::vector<std::string> CIJSON::getLastSevenDays() noexcept {
    std::vector<std::string> days;
    days.reserve(7);
    QDate today = QDate::currentDate();
    for (int i = 0; i < 7; ++i) {
        days.push_back(today.addDays(-i).toString("yyyy-MM-dd").toStdString());
    }
    return days;
}

std::vector<std::string> CIJSON::getWeeklyProgress(const std::string& dateKey) noexcept {
    std::vector<std::string> progress;
    QDate endDate = QDate::fromString(QString::fromStdString(dateKey), "yyyy-MM-dd");

    if (endDate.isValid()) {
        for (int i = 6; i >= 0; --i) {
            QDate current = endDate.addDays(-i);
            std::string dayStr = current.toString("yyyy-MM-dd").toStdString();

            uint8_t dayProgress = getProcentageCompleteForDay(dayStr);
            progress.push_back(std::to_string(dayProgress));
        }
    }

    return progress;
}

bool CIJSON::flushBiWeeklyData(const std::string& dateKey) noexcept {
    try {
        QDate referenceDate = QDate::fromString(QString::fromStdString(dateKey), "yyyy-MM-dd");
        if (!referenceDate.isValid()) return false;
        QDate twoWeeksAgo = referenceDate.addDays(-14);
        int dayNum = twoWeeksAgo.dayOfWeek();
        QDate thresholdDate = twoWeeksAgo.addDays(-(dayNum - 1));

        bool changed = false;
        std::vector<std::string> keys;
        for (auto it = Data.begin(); it != Data.end(); ++it) {
            keys.push_back(it.key());
        }

        for (const std::string& key : keys) {
            QDate entryDate = QDate::fromString(QString::fromStdString(key), "yyyy-MM-dd");
            if (entryDate.isValid() && entryDate < thresholdDate) {
                this->removeValue("/" + key);
                changed = true;
            }
        }

        return changed;
    }
    catch (...) {
        return false;
    }
}

uint8_t CIJSON::getNumberOfAppsForDay(const std::string& dateKey) noexcept {
    try {
        if (Data.contains(dateKey) && Data[dateKey].is_object()) {
            return static_cast<uint8_t>(Data[dateKey].size());
        }
    }
    catch (...) {
        qDebug() << "Could not get number of apps for date: " << QString::fromStdString(dateKey);
        return 0;
    }
    return 0;
}

uint8_t CIJSON::getProcentageCompleteForEntry(const std::string& dateKey, const std::string& appName) noexcept {
    try {
        if (Data.contains(dateKey) && Data[dateKey].contains(appName)) {
            auto& entry = Data[dateKey][appName];
            uint16_t total = entry.value("total_time", (uint16_t)0);
            uint16_t spent = entry.value("time_spent", (uint16_t)0);
            if (total == 0) return 0;
            if (spent >= total) return 100;

            return static_cast<uint8_t>((static_cast<float>(spent) / total) * 100);
        }
    }
    catch (...) {
        qDebug() << "Error calculating percentage for app:" << QString::fromStdString(appName);
    }
    return 0; 
}

uint8_t CIJSON::getProcentageCompleteForDay(const std::string& dateKey) noexcept {
    try {
        if (Data.contains(dateKey) && Data[dateKey].is_object()) {
            auto& dayData = Data[dateKey];

            if (dayData.empty()) return 0;

            float totalPercentage = 0.0f;
            int count = 0;

            for (auto it = dayData.begin(); it != dayData.end(); ++it) {
                totalPercentage += getProcentageCompleteForEntry(dateKey, it.key());
                count++;
            }
            return (count == 0) ? 0 : static_cast<uint8_t>(totalPercentage / count);
        }
    }
    catch (...) {
        qDebug() << "Error calculating daily percentage for date:" << QString::fromStdString(dateKey);
    }
    return 0;
}

std::unordered_map<std::string, std::string> CIJSON::getAppNameAndTime(const std::string& dateKey) noexcept {
    std::unordered_map<std::string, std::string> entries;
    try {
        if (Data.contains(dateKey) && Data[dateKey].is_object()) {
            auto dayData = Data[dateKey];

            for (auto it = dayData.begin(); it != dayData.end(); ++it) {
                auto val = it.value();
                std::string appName = it.key();
                int timeSpent = val.value("time_spent", 0);
                entries[appName] = std::to_string(timeSpent);
            }
        }
    }
    catch (...) {
        qDebug() << "Error parsing calendar entries for date: " << QString::fromStdString(dateKey);
        return std::unordered_map<std::string, std::string>();
    }

    return entries;
}

void CIJSON::openFile() {
    qDebug() << "Opening file:" << QString::fromStdString(this->fileName);

    QFileInfo fileInfo(QString::fromStdString(this->fileName));
    QDir().mkpath(fileInfo.absolutePath());

    setFileName(fileInfo.absoluteFilePath());

    if (!open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "File doesn't exist yet or couldn't open, creating new data";
        Data = nlohmann::json::object();
        return;
    }

    try {
        QByteArray bytes = readAll();
        if (!bytes.isEmpty()) {
            Data = nlohmann::json::parse(bytes.toStdString());
            qDebug() << "Loaded existing data from file";
        }
        else {
            Data = nlohmann::json::object();
            qDebug() << "File was empty, creating new data";
        }
    }
    catch (...) {
        Data = nlohmann::json::object();
        qDebug() << "Error parsing JSON, creating new data";
    }
    close();
}

void CIJSON::saveFile() {
    qDebug() << "Attempting to save file:" << QString::fromStdString(this->fileName);

    QFileInfo fileInfo(QString::fromStdString(this->fileName));
    qDebug() << "File directory:" << fileInfo.absolutePath();

    QDir().mkpath(fileInfo.absolutePath());
    setFileName(fileInfo.absoluteFilePath());

    if (!open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Failed to open file for writing:" << fileInfo.absoluteFilePath();
        return;
    }

    std::string output = Data.dump(4);
    qint64 bytesWritten = write(output.c_str(), output.size());
    close();

    qDebug() << "File saved successfully:" << fileInfo.absoluteFilePath() << "(" << bytesWritten << "bytes)";
}

void CIJSON::removeValue(const std::string& jsonPtr) noexcept {
    try {
        openFile();

        qDebug() << "Attempting to remove:" << QString::fromStdString(jsonPtr);
        qDebug() << "Data before removal:" << QString::fromStdString(Data.dump(2));

        size_t lastSlash = jsonPtr.find_last_of('/');
        if (lastSlash != std::string::npos && lastSlash > 0) {
            std::string parentPath = jsonPtr.substr(0, lastSlash);
            std::string key = jsonPtr.substr(lastSlash + 1);

            qDebug() << "Parent path:" << QString::fromStdString(parentPath);
            qDebug() << "Key to remove:" << QString::fromStdString(key);

            auto parentPtr = nlohmann::json::json_pointer(parentPath);
            if (Data.contains(parentPtr) && Data[parentPtr].is_object()) {
                if (Data[parentPtr].contains(key)) {
                    Data[parentPtr].erase(key);
                    qDebug() << "Successfully erased key";
                }
                else {
                    qDebug() << "Key not found in parent object";
                }
            }
            else {
                qDebug() << "Parent path not found or not an object";
            }
        }

        qDebug() << "Data after removal:" << QString::fromStdString(Data.dump(2));
        saveFile();
    }
    catch (const std::exception& e) {
        qDebug() << "Exception in removeValue:" << e.what();
    }
    catch (...) {
        qDebug() << "Unknown exception in removeValue";
    }
}