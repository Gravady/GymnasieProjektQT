#ifndef FILE_H
#define FILE_H

#include <include/windows/win.h>
#include <include/windows/win_utils.h>

#include <QFile>
#include <QDirIterator>
#include <QFileInfo>
#include <QString>
#include <QByteArray>
#include <QDateTime>
#include <QTextStream>

#include <optional>
#include <sstream>

// CIFILE = Custom Implementation File
enum class FileType
{
	UNKNOWN = 0x0,
	CLEARTEXT = 0x1,
	JSON = 0x2,
};

//CIFILE base class for file manipulation
class CIFILE : public QFile
{
public:
	explicit CIFILE(QString fileName)
		: QFile(fileName),
		fileInfo(fileName)
	{
		if (!fileName.isEmpty()) {
			setConfigPerms();
		}
	}

	explicit CIFILE(std::string fileName)
		: CIFILE(QString::fromStdString(fileName)) {
	}

	explicit CIFILE(const char* fileName)
		: CIFILE(QString::fromUtf8(fileName)) {
	}

	explicit CIFILE() : QFile() {}

	virtual ~CIFILE() = default;

	CIFILE(CIFILE&&) = default;
	CIFILE& operator=(CIFILE&&) = default;

	CIFILE(const CIFILE&) = delete;
	CIFILE& operator=(const CIFILE&) = delete;

	//Current file session handler
	class FileSession
	{
	public:
		explicit FileSession(CIFILE* file) : fileSession(file) {
			if (fileSession) {
				fileSession->openFile();
			}
		}
		~FileSession() {
			if (fileSession) {
				fileSession->saveFile();
			}
		}
	private:
		CIFILE* fileSession = nullptr;
	};

protected:
	FileType fileType = FileType::UNKNOWN;
	QString fileContext;
	uint8_t currentLine = 0;
	QByteArray lineContext;
	QFileInfo fileInfo;
	QString fullFileName;
public:
	virtual void openFile() = 0;
	virtual void saveFile() = 0;

	static [[nodiscard]] std::string getDefaultAppDataPath() noexcept;
	FileType getFileType();
	[[nodiscard]] std::string getDefaultDirPath() noexcept;
	[[nodiscard]] std::string getFullPath(const std::string& filePath);

	void setConfigPerms() noexcept;
	QString readAllFile();
	QString getMasterDir();
	QString getLastMod(); // yyyy-MM-dd HH:mm:ss
};

#endif 