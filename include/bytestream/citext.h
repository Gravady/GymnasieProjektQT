#ifndef CITEXT_H
#define CITEXT_H

#include <include/bytestream/cifile.h>
#include <include/util/citime.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <optional>

#include <QTextStream>
#include <QString>

#define CLEARTEXT_DEBUG_DATA_FILE L"\\citext_debug_context.txt"
#define CLEARTEXT_INFO_DATA_FILE L"\\citext_info.txt"

//NOTE:CITEXT is currently not in use by the program and is for debugging purposes only
//NOTE:CITEXT is for storing cleartext information, usually for debugging and logging activity
//Should be dumped in sequences where a debug sequence is seperated by time and date 
//aswell as -------- lines until the end and start

class CITEXT : public CIFILE
{
public:
	CITEXT(std::string fileName) : CIFILE(fileName) {

	}

	CITEXT(const char* fileName) : CIFILE(fileName) {

	}

	CITEXT(QString fileName) : CIFILE(fileName) {

	}

	~CITEXT() {
	}
private:
	FileType fileType = FileType::CLEARTEXT;
public:
	void openFile() override;
	void saveFile() override;

	//Depends on if autoPathFinding is true in which case a conditional will be made and provide a default file
	[[nodiscard]] static std::string getDefaultDebugDataFile() noexcept;
	[[nodiscard]] static std::string getDefaultInfoFile() noexcept;

	std::optional<bool> startupAndExitEntry(const std::vector<std::string>& startupClearTextFile) noexcept;
	std::optional<bool> dumpIntoFile(const std::string& stringLiteral) noexcept;
};

#endif
