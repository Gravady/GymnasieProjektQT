#ifndef SOUND_H
#define SOUND_H
#include <include/windows/win.h>
#include <xaudio2.h>
#include <wrl/client.h>
#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include <mutex>
#include <deque>

struct SoundData
{
    WAVEFORMATEXTENSIBLE wfx = { 0 };
    std::vector<BYTE> audioBuffer;
    XAUDIO2_BUFFER buffer = { 0 };
};

struct VoiceNode
{
    IXAudio2SourceVoice* pSourceVoice;
    bool inUse;
    SoundData* soundData;
};

class XAudioHandler
{
public:
    explicit XAudioHandler(const std::string& masterDir) noexcept {
        setMasterSoundDir(masterDir);
    }
    explicit XAudioHandler() noexcept = default;
    XAudioHandler(XAudioHandler&) = delete;
    XAudioHandler operator=(XAudioHandler&) = delete;
    XAudioHandler(XAudioHandler&&) = default;
    XAudioHandler& operator=(XAudioHandler&&) = default;
    XAudioHandler* operator->() { return this; }
    static XAudioHandler& getInstance() {
        static XAudioHandler instance;
        return instance;
    }
    ~XAudioHandler() {
        cleanup();
    }
public:
    BOOL init();
    VOID update();
    VOID enabledSound() { isEnabled = true; }
    BOOL isSoundEnabled() const { return isEnabled; }
    VOID setMasterSoundDir(const std::string& masterDir = "") noexcept
    {
        if (masterDir != "") masterSoundDir = masterDir;
    }
    [[nodiscard]] std::string getFullSoundPath(const std::string& filePath);
    VOID playSound(const std::string& filePath, float volume = 1.0f);
    VOID stopSound();
    VOID cleanup();
private:
    Microsoft::WRL::ComPtr<IXAudio2> pXAudio2;
    IXAudio2MasteringVoice* pMasterVoice = nullptr;
    std::vector<VoiceNode> voicePool;
    std::deque<std::unique_ptr<SoundData>> activeSounds;
    std::mutex soundMutex;
    BOOL isEnabled = false;
    BOOL isPlaying = false;
    std::string masterSoundDir = "";
    std::string currentSoundPath = "";
    std::unique_ptr<SoundData> loadWav(const std::string& path);
};
#endif