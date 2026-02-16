#include <include/bytestream/cifile.h>

[[nodiscard]] std::string CIFILE::getDefaultAppDataPath() noexcept {
	PWSTR path = nullptr;
	std::string result;
	HRESULT hr = SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, NULL, &path);
	if (SUCCEEDED(hr)) {
		result = QString::fromWCharArray(path).toStdString();
		CoTaskMemFree(path);
	}
	return result;
}

FileType CIFILE::getFileType() {
	if (this->fileType != FileType::UNKNOWN) {
		return this->fileType;
	}
	if (this->fileName().isEmpty()) {
		return FileType::UNKNOWN;
	}

	QFileInfo fileInfo(this->fileName());
	auto fileExt = fileInfo.suffix().toLower();
	if (fileExt == "json") {
		return FileType::JSON;
	}
	else if (fileExt == "txt" || fileExt == "cfg" || fileExt == "ini") {
		return FileType::CLEARTEXT;
	}
	return FileType::UNKNOWN;
}

[[nodiscard]] std::string CIFILE::getDefaultDirPath() noexcept {
	std::string base = getDefaultAppDataPath();
	if (base.empty()) return "";

	std::stringstream defaultDirPath{};
	defaultDirPath << base;
	FileType type = getFileType();

	switch (type) {
	case FileType::CLEARTEXT:
		defaultDirPath << "\\CIText";
		break;
	case FileType::JSON:
		defaultDirPath << "\\CIJson";
		break;
	default:
		return ""; 
	}
	return defaultDirPath.str();
}

[[nodiscard]] std::string CIFILE::getFullPath(const std::string& filePath) {
	std::stringstream fullPath;
	fullPath
		<< getDefaultDirPath().c_str()
		<< filePath;
	return fullPath.str();
}

void CIFILE::setConfigPerms() noexcept {
	setPermissions(this->fileName(), QFile::ReadOwner | QFile::WriteOwner);
}

QString CIFILE::readAllFile() {
	if (!this->open(QIODevice::ReadOnly | QIODevice::Text)) {
		return QString();
	}
	QTextStream stream(this);
	return stream.readAll();
}

QString CIFILE::getMasterDir() {
	return QFileInfo(this->fileName()).absolutePath();
}

QString CIFILE::getLastMod(){
	QDateTime lastModified = this->fileInfo.lastModified();
	return lastModified.toString("yyyy - MM - dd HH : mm:ss");
}

