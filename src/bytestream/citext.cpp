#include <include/bytestream/citext.h>

//NOTE:This might need to be fixed later

void CITEXT::openFile() {
    QString fullPath = QString::fromStdString(getFullPath(this->fileName().toStdString()));
    setFileName(fullPath);
    QDir().mkpath(QFileInfo(fullPath).absolutePath());

    if (!isOpen()) {
        if (!open(QIODevice::ReadWrite | QIODevice::Append | QIODevice::Text)) {
            return;
        }
    }
}

void CITEXT::saveFile() {
    if (this->fileName().isEmpty()) return;
    if (isOpen()) close();
}

[[nodiscard]] std::string CITEXT::getDefaultDebugDataFile() noexcept {
    CITEXT instance("");
    std::stringstream pathParse;
    pathParse << instance.getDefaultAppDataPath() << CLEARTEXT_DEBUG_DATA_FILE;
    return pathParse.str();
}

[[nodiscard]] std::string CITEXT::getDefaultInfoFile() noexcept {
    CITEXT instance("");
    std::stringstream pathParse;
    pathParse << instance.getDefaultAppDataPath() << CLEARTEXT_INFO_DATA_FILE;
    return pathParse.str();
}

//Example
/*
Closing time first and opening time, opening time is when first debug log was sent and endtime is
//when debug time stopped sending
--------[2026/01/25 | 05:07 CE+1]----------
Loggging information 1
Loggging information 2
Loggging information 3
Loggging information 4
Loggging information 5
--------[2026/01/2025 | 06:08 CE+1]----------

--------[2026/01/26| 06:08 CE+1]----------
Logging information 1
Logging information 2
--------[2026/01/26 | 07:21 CE+1]-----------
*/

std::optional<bool> CITEXT::startupAndExitEntry(const std::vector<std::string>& startupClearTextFile) noexcept {
    static std::once_flag flag;
    static bool success = false;
    static bool executed = false;

    std::call_once(flag, [this]() {
        bool internalSuccess = false;
        if (this->isOpen() && this->isWritable()) {
            qint64 pos = this->size() - 1;
            char ch;
            while (pos >= 0) {
                if (this->seek(pos) && this->getChar(&ch)) {
                    if (ch == '\n' || ch == '\r') break;
                }
                --pos;
            }

            QTextStream outStream(this);
            QString separator(20, '-');
            outStream << Qt::endl << separator
                << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")
                << separator << Qt::endl;
            outStream.flush();
            internalSuccess = !outStream.status() == QTextStream::WriteFailed;
        }

        success = internalSuccess;
        executed = true;
        });

    if (!executed) return std::nullopt;
    return success;
}

std::optional<bool> CITEXT::dumpIntoFile(const std::string& stringLiteral) noexcept {
	FileSession session(this);
	if (!stringLiteral.empty()) {
		auto qString = QString::fromStdString(stringLiteral);
	}
	else {
		return NULL;
	}
	quint64 pos = this->size() - 1;
	QByteArray lineContext;
	char ch;
	while (pos >= 0) {
		this->seek(pos);
		this->getChar(&ch);
		if ((ch == '\n' || ch== '\r') && lineContext.isEmpty()) break;
		if (ch != '\n' && ch != '\r')
			lineContext.prepend(ch);
		--pos;
	}
	QTextStream streamLine(this); 
	streamLine << QString::fromStdString(stringLiteral) << Qt::endl;
}

