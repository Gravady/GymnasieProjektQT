#include <include/assets/sound.h>
#include <include/windows/win_utils.h>
#include <include/assets/decode.h>
#include <include/bytestream/cijson.h>
#include <algorithm>

BOOL XAudioHandler::init() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return FALSE;

    if (FAILED(hr = XAudio2Create(&pXAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR))) return FALSE;
    if (FAILED(hr = pXAudio2->CreateMasteringVoice(&pMasterVoice))) return FALSE;

    char path[MAX_PATH];
    if (GetModuleFileNameA(NULL, path, MAX_PATH)) {
        std::string exePath = path;
        size_t lastSlash = exePath.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            masterSoundDir = exePath.substr(0, lastSlash);
        }
    }

    isEnabled = true;
    return TRUE;
}

VOID XAudioHandler::update() {
    std::string configPath = CIJSON::getDefaultConfigPath();
    CIJSON storage(configPath);
    std::string soundSetting = storage.getValue<std::string>("/UserConfig/sound", "On");
    isEnabled = (soundSetting != "Off");
}

std::string XAudioHandler::getFullSoundPath(const std::string& filePath) {
    return masterSoundDir + "\\" + filePath;
}

VOID XAudioHandler::playSound(const std::string& filePath, float volume) {
    if (!isEnabled || !pXAudio2) return;

    std::string fullPath = (masterSoundDir != "" && filePath.find(':') == std::string::npos)
        ? getFullSoundPath(filePath) : filePath;

    auto nextSoundData = std::make_unique<SoundData>();
    AudioDecode decoder;
    std::string ext = decoder.getAudioExtension(fullPath);

    bool loadSuccess = false;
    if (ext == "mp3" || ext == "m4a" || ext == "aac") {
        loadSuccess = decoder.audioFileToPCM(fullPath, nextSoundData->audioBuffer, (WAVEFORMATEX&)nextSoundData->wfx);
    }
    else {
        auto wav = loadWav(fullPath);
        if (wav) {
            nextSoundData = std::move(wav);
            loadSuccess = true;
        }
    }

    if (!loadSuccess || nextSoundData->audioBuffer.empty()) return;

    WAVEFORMATEX* pFormat = (WAVEFORMATEX*)&nextSoundData->wfx;
    if (pFormat->wFormatTag == WAVE_FORMAT_PCM || pFormat->wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
        pFormat->nBlockAlign = (pFormat->nChannels * pFormat->wBitsPerSample) / 8;
        pFormat->nAvgBytesPerSec = pFormat->nSamplesPerSec * pFormat->nBlockAlign;
    }

    nextSoundData->buffer.AudioBytes = (UINT32)nextSoundData->audioBuffer.size();
    nextSoundData->buffer.pAudioData = nextSoundData->audioBuffer.data();
    nextSoundData->buffer.Flags = XAUDIO2_END_OF_STREAM;

    IXAudio2SourceVoice* pVoice = nullptr;
    VoiceNode* selectedNode = nullptr;

    for (auto& node : voicePool) {
        XAUDIO2_VOICE_STATE state;
        node.pSourceVoice->GetState(&state);
        if (state.BuffersQueued == 0) {
            pVoice = node.pSourceVoice;
            selectedNode = &node;
            break;
        }
    }

    if (!pVoice) {
        if (FAILED(pXAudio2->CreateSourceVoice(&pVoice, pFormat))) return;
        voicePool.push_back({ pVoice, true, nullptr });
        selectedNode = &voicePool.back();
    }

    pVoice->Stop(0);
    pVoice->FlushSourceBuffers();

    std::lock_guard<std::mutex> lock(soundMutex);

    activeSounds.erase(
        std::remove_if(activeSounds.begin(), activeSounds.end(),
            [this](const std::unique_ptr<SoundData>& sd) {
                for (auto& node : voicePool) {
                    if (node.soundData == sd.get()) {
                        XAUDIO2_VOICE_STATE state;
                        node.pSourceVoice->GetState(&state);
                        if (state.BuffersQueued > 0) {
                            return false;
                        }
                    }
                }
                return true;
            }),
        activeSounds.end()
    );

    activeSounds.push_back(std::move(nextSoundData));
    SoundData* soundData = activeSounds.back().get();
    selectedNode->soundData = soundData;

    if (FAILED(pVoice->SubmitSourceBuffer(&soundData->buffer))) {
        activeSounds.pop_back();
        selectedNode->soundData = nullptr;
        return;
    }

    pVoice->SetVolume(volume);
    pVoice->Start(0);
    isPlaying = true;
}

VOID XAudioHandler::stopSound() {
    for (auto& node : voicePool) {
        if (node.pSourceVoice) {
            node.pSourceVoice->Stop(0);
            node.pSourceVoice->FlushSourceBuffers();
        }
    }
    std::lock_guard<std::mutex> lock(soundMutex);
    activeSounds.clear();
    isPlaying = false;
}

std::unique_ptr<SoundData> XAudioHandler::loadWav(const std::string& path) {
    auto sd = std::make_unique<SoundData>();
    memset(&sd->wfx, 0, sizeof(sd->wfx));

    HMMIO hFile = mmioOpenA((LPSTR)path.c_str(), NULL, MMIO_READ | MMIO_ALLOCBUF);
    if (!hFile) return nullptr;

    MMCKINFO parent = { 0 };
    parent.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    if (mmioDescend(hFile, &parent, NULL, MMIO_FINDRIFF) != MMSYSERR_NOERROR) {
        mmioClose(hFile, 0);
        return nullptr;
    }

    MMCKINFO child = { 0 };
    child.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (mmioDescend(hFile, &child, &parent, MMIO_FINDCHUNK) != MMSYSERR_NOERROR) {
        mmioClose(hFile, 0);
        return nullptr;
    }

DWORD fmtSize = static_cast<DWORD>(std::min((DWORD)child.cksize, (DWORD)sizeof(WAVEFORMATEXTENSIBLE)));
    mmioRead(hFile, (HPSTR)&sd->wfx, fmtSize);
    mmioAscend(hFile, &child, 0);

    child.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (mmioDescend(hFile, &child, &parent, MMIO_FINDCHUNK) != MMSYSERR_NOERROR) {
        mmioClose(hFile, 0);
        return nullptr;
    }

    sd->audioBuffer.resize(child.cksize);
    mmioRead(hFile, (HPSTR)sd->audioBuffer.data(), child.cksize);
    mmioClose(hFile, 0);

    return sd;
}

void XAudioHandler::cleanup() {
    stopSound();
    for (auto& node : voicePool) {
        if (node.pSourceVoice) {
            node.pSourceVoice->DestroyVoice();
        }
    }
    voicePool.clear();
    if (pMasterVoice) {
        pMasterVoice->DestroyVoice();
        pMasterVoice = nullptr;
    }
    pXAudio2.Reset();
    CoUninitialize();
}