#ifndef CIJSON_H
#define CIJSON_H

#include <include/bytestream/cifile.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <string>
#include <sstream>

#include <QDateTime>

// Define constants for file paths
#define JSON_USER_DATA_FILE "calendar_entries.json"
#define JSON_CONFIG_DATA_FILE "config.json"

class CIJSON : public CIFILE
{
public:
    CIJSON(std::string filePath = "") : CIFILE("")
    {
        // Store the actual path in the member variable
        this->fileName = filePath.empty() ? CIJSON::getDefaultValuePath() : filePath;
        openFile();
        if (Data.empty()) {
            Data = nlohmann::json::object();
        }
    }
    struct CalendarEntry
    {
        std::string appName;
        std::string taskName;
        std::string appPath;
        uint16_t totalTime;
        uint16_t timeSpent;
        bool hasFullPath;
    };
private:
    nlohmann::json Data;
    std::string fileName;
    FileType fileType = FileType::JSON;
public:
    void openFile() override;
    void saveFile() override;
    static std::string getDefaultValuePath() noexcept;
    static std::string getDefaultConfigPath() noexcept;
    static std::string getDefaultDirPath() noexcept;

    std::vector<CIJSON::CalendarEntry> getEntriesForDate(const std::string& dateKey) noexcept;
    std::vector<std::string> getWeekDates(const std::string& dateKey) noexcept;
    std::vector<std::string> getWeeklyProgress(const std::string& dateKey) noexcept;
	std::vector<std::string> getLastSevenDays() noexcept;

    bool flushBiWeeklyData(const std::string& dateKey) noexcept;
    std::unordered_map<std::string, std::string> getAppNameAndTime(const std::string& dateKey) noexcept;
    uint8_t getNumberOfAppsForDay(const std::string& dateKey) noexcept;

    uint8_t getProcentageCompleteForDay(const std::string& dateKey) noexcept;
    uint8_t getProcentageCompleteForEntry(const std::string& dateKey, const std::string& entryKey) noexcept;

    template <typename ...Args>
    static std::string getIndent(Args&&... args) noexcept {
        return (std::string("") + ... + ("/" + std::string(std::forward<Args>(args))));
    }
    template <typename T>
    [[nodiscard]] T getValue(const std::string& jsonPtr, const T& defaultValue) noexcept {
        try {
            auto ptr = nlohmann::json::json_pointer(jsonPtr);
            if (Data.contains(ptr)) {
                return Data[ptr].get<T>();
            }
        }
        catch (...) {}
        return defaultValue;
    }

    //Default JSON saveValue implemenation
    template <typename T, typename ...Args>
    void setValue(const T& value, Args&&... nestedKeys) noexcept {
        qDebug() << "Setting value with save";
        try {
            std::string path = getIndent(std::forward<Args>(nestedKeys)...);
            Data[nlohmann::json::json_pointer(path)] = value;
            saveFile();
        }
        catch (...) {}
    }

    template <typename T, typename ...Args>
    void setValueNoSave(const T& value, Args&&... nestedKeys) noexcept {
        qDebug() << "Setting value without save";
        try {
            std::string path = getIndent(std::forward<Args>(nestedKeys)...);
            Data[nlohmann::json::json_pointer(path)] = value;
        }
        catch (...) {
            qDebug() << "Error setting value without save";
        }
    }

    template <typename T>
    void setValue(const std::string& jsonPtr, const T& value) noexcept {
        qDebug() << "Setting value with save (jsonPtr version)";
        try {
            Data[nlohmann::json::json_pointer(jsonPtr)] = value;
            saveFile();
        }
        catch (...) {}
    }
    void removeValue(const std::string& jsonPtr) noexcept;
};
#endif