#include <initguid.h> 

#include <include/assets/decode.h>
#include <include/windows/win_utils.h>

#include <propvarutil.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

// Link necessary libraries
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "propsys.lib")

bool AudioDecode::audioFileToPCM(const std::string& filePath, std::vector<BYTE>& outBuffer, WAVEFORMATEX& outWfx) {
    // NOTE: In production, move MFStartup to main app init
    HRESULT hr = MFStartup(MF_VERSION);
    if (FAILED(hr)) return FALSE;

    IMFSourceReader* pReader = nullptr;
    IMFMediaType* pPartialType = nullptr;
    IMFMediaType* pUncompressedType = nullptr;
    BOOL success = FALSE;

    std::wstring wPath = WINUTILS::narrowStringToWide(filePath);
    hr = MFCreateSourceReaderFromURL(wPath.c_str(), NULL, &pReader);

    if (SUCCEEDED(hr)) {
        hr = MFCreateMediaType(&pPartialType);
        if (SUCCEEDED(hr)) {
            pPartialType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
            pPartialType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);

            hr = pReader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, pPartialType);

            if (SUCCEEDED(hr)) {
                hr = pReader->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &pUncompressedType);
                if (SUCCEEDED(hr)) {
                    WAVEFORMATEX* pWfxTemp = nullptr;
                    UINT32 wfxSize = 0;

                    if (SUCCEEDED(MFCreateWaveFormatExFromMFMediaType(pUncompressedType, &pWfxTemp, &wfxSize))) {
                        memcpy(&outWfx, pWfxTemp, sizeof(WAVEFORMATEX));
                        CoTaskMemFree(pWfxTemp);
                    }

                    while (true) {
                        DWORD flags = 0;
                        IMFSample* pSample = nullptr;
                        hr = pReader->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, nullptr, &pSample);

                        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
                            success = TRUE;
                            if (pSample) pSample->Release();
                            break;
                        }

                        if (FAILED(hr) || !pSample) {
                            if (pSample) pSample->Release();
                            break;
                        }

                        IMFMediaBuffer* pMediaBuffer = nullptr;
                        if (SUCCEEDED(pSample->ConvertToContiguousBuffer(&pMediaBuffer))) {
                            BYTE* pAudioData = nullptr;
                            DWORD currentLength = 0;
                            if (SUCCEEDED(pMediaBuffer->Lock(&pAudioData, nullptr, &currentLength))) {
                                if (pAudioData && currentLength > 0) {
                                    size_t oldSize = outBuffer.size();
                                    outBuffer.resize(oldSize + currentLength);
                                    memcpy(outBuffer.data() + oldSize, pAudioData, currentLength);
                                }
                                pMediaBuffer->Unlock();
                            }
                            pMediaBuffer->Release();
                        }
                        pSample->Release();
                    }
                }
            }
        }
    }

    if (pUncompressedType) pUncompressedType->Release();
    if (pPartialType) pPartialType->Release();
    if (pReader) pReader->Release();

    MFShutdown();
    return success;
}

std::string AudioDecode::getAudioExtension(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos != std::string::npos && dotPos < filePath.length() - 1) {
        return filePath.substr(dotPos + 1);
    }
    return "";
}

bool AudioDecode::hasNonRawAudio(const std::string& filePath) {
    std::string audioExtension = getAudioExtension(filePath);
    return (audioExtension == "mp3" || audioExtension == "m4a" || audioExtension == "aac");
}