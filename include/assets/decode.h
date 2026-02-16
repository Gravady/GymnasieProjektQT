#ifndef DECODE_H
#define DECODE_H

#include <include/windows/win.h>

#include <vector>
#include <string>

class Decode
{
public:
    virtual ~Decode() = default;
};

class AudioDecode : public Decode
{
public:
	//OutBuffer for raw sound data, and outWfx for the format of the raw sound data
    bool audioFileToPCM(
        const std::string& filePath,
        std::vector<BYTE>& outBuffer,
        WAVEFORMATEX& outWfx);

    static std::string getAudioExtension(const std::string& filePath);
    static bool hasNonRawAudio(const std::string& filePath);
};

#endif