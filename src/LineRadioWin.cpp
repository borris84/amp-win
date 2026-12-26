/**
 * Copyright (C) 2025, Bruce MacKinnon KC1FSZ
 * Copyright (C) 2026, Patrick Perdue, N2DYI
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

 // NOTE: There are no sockets here, but we do this to avoid a compiler
// warning: "Include winsock2 before windows.h"
#include <winsock2.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
// _beginthreadex
#include <process.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <cassert>
#include <cmath>

#include "kc1fsz-tools/Log.h"

#include "Message.h"
#include "LineRadioWin.h"
#include "Transcoder_SLIN_48K.h"

using namespace std;

namespace kc1fsz {

// The devices stay open for this long after they were last needed, so that they aren't
// opened again for each press of the PTT
static const uint32_t KEEP_OPEN_MS = 5000;
// After a problem with a device it is tried again this often
static const unsigned RETRY_MS = 1000;

namespace {

/** A COM interface that is released at the end of the scope */
template<class T> struct ComPtr {
    T* p = nullptr;
    ComPtr() = default;
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    ~ComPtr() { if (p) p->Release(); }
    T* operator->() const { return p; }
};

}

/** 48K mono, 16 bits, on the default device (eRender or eCapture) */
static const char* openClient(EDataFlow flow, REFERENCE_TIME duration, 
    ComPtr<IAudioClient2>& client, UINT32& bufferSize, HRESULT& rc) {

    ComPtr<IMMDeviceEnumerator> enumerator;
    rc = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, 
        __uuidof(IMMDeviceEnumerator), (LPVOID*)&enumerator.p);
    if (FAILED(rc))
        return "listing the devices";
    ComPtr<IMMDevice> device;
    rc = enumerator->GetDefaultAudioEndpoint(flow, eConsole, &device.p);
    if (FAILED(rc))
        return "finding a device";
    rc = device->Activate(__uuidof(IAudioClient2), CLSCTX_ALL, nullptr, (LPVOID*)&client.p);
    if (FAILED(rc))
        return "activating the device";

    WAVEFORMATEX format = {};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = 48000;
    format.wBitsPerSample = 16;
    format.nBlockAlign = (format.nChannels * format.wBitsPerSample) / 8;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

    const DWORD flags = AUDCLNT_STREAMFLAGS_RATEADJUST | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
        AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
    rc = client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, duration, 0, &format, nullptr);
    if (FAILED(rc))
        return "setting up the device";
    rc = client->GetBufferSize(&bufferSize);
    if (FAILED(rc))
        return "asking for the buffer size";
    return nullptr;
}

/*
DEVELOPER NOTES
---------------

I've spent too many hours of my life chasing deadlocks, non-reproducible bugs, 
and other random behaviors caused by subtle mistakes in multithreaded programs. 

My advice: JUST DON'T DO IT. 

There are very few cases where multi-threading is really needed, and the downside 
of complexity and potential for defects usually outweighs the upside. MY IMPORTANT 
RULE OF THUMB: When forced into MT programming, "shared" objects should be strictly 
avoided. The threads should only interact via a few (thread-safe) message queues. 

In This Case
------------

The code below does something that I generally try hard to avoid: multi-threaded
programming. In this case, it is unavoidable given that the Windows WASAPI audio
API doesn't provide a asynchronous eventing model.

There are two threads:

* One for dealing with outbound (playing) audio. The _playQueue is shared between
the "main" thread and the _playThread.
* One for dealing with inbound (capturing) audio. The _captureQueue is shared 
between the "main" thread and the _captureThread.

*/
LineRadioWin::LineRadioWin(Log& log, Clock& clock, MessageConsumer& consumer, 
    unsigned busId, unsigned callId, unsigned destBusId, unsigned destCallId,
    unsigned signalDestLineId, unsigned networkDestLineId)
:   LineRadio(log, clock, consumer, busId, callId, destBusId, destCallId, signalDestLineId, 
    networkDestLineId),
    _run(true) {

    // Get the audio threads running
    unsigned int threadID;
    _playThreadH = (HANDLE)_beginthreadex(NULL, 0, _playThread, (void*)this, 0, &threadID);
    _captureThreadH = (HANDLE)_beginthreadex(NULL, 0, _captureThread, (void*)this, 0, &threadID);
}

LineRadioWin::~LineRadioWin() {
    _run.store(false);
    WaitForSingleObject(_playThreadH, INFINITE);
    WaitForSingleObject(_captureThreadH, INFINITE);
}

int LineRadioWin::open(const char* deviceName, const char* hidName, bool echo, 
    float echoGainDb) {    
    _signalOpen(echo, echoGainDb);
    return 0;
}

void LineRadioWin::close() {
    _signalClose();
}

void LineRadioWin::consume(const Message& msg) {
    // (LineRadio follows the COS signals)
    LineRadio::consume(msg);
}

/**
 * This is activity that happens on the "main" thread.
 */
bool LineRadioWin::run2() {

    _updateWanted();

    // Captured audio streaming in from the audio thread. LineRadio takes it from 
    // here (the COS decides what is sent on, and it keeps the time stamps and the 
    // statistics), just as with the USB interface on Linux.
    unsigned frameCount = 0;
    PCM16Frame frame;
    // A thread-safe atomic pull from the capture queue
    while (_captureQueueMTSafe.try_pop(frame)) {
        assert(frame.size() == BLOCK_SIZE_48K);
        _processCapturedAudio(frame.data(), BLOCK_SIZE_48K);
        frameCount++;
    }
    return frameCount > 0;
}

void LineRadioWin::_updateWanted() {

    const uint32_t now = _clock.time();
    const bool inUse = _cosActive || (_connected && _connected());
    if (_played && now - _playedMs >= KEEP_OPEN_MS)
        _played = false;

    // (the output with the PTT too: a courtesy tone or the parrot comes after it)
    if (inUse) {
        _captureNeededMs = _playNeededMs = now;
        _captureWanted.store(true);
        _playWanted.store(true);
        return;
    }
    if (_captureWanted.load() && now - _captureNeededMs >= KEEP_OPEN_MS)
        _captureWanted.store(false);
    if (_played)
        _playWanted.store(true);
    else if (_playWanted.load() && now - _playNeededMs >= KEEP_OPEN_MS)
        _playWanted.store(false);
}

// ===== Play Related =========================================================

LineRadio::PlayStatus LineRadioWin::_playPCM48k(int16_t* pcm48k_2, unsigned blockSize) {  

    assert(blockSize == BLOCK_SIZE_48K);

    _playedMs = _clock.time();
    _played = true;
    _updateWanted();

    // A thread-safe push of the audio onto the play thread
    _playQueueMTSafe.push(PCM16Frame(pcm48k_2, BLOCK_SIZE_48K));

    return PlayStatus::STATUS_OK;
}

// ===== PLAY THREAD ==========================================================

unsigned LineRadioWin::_playThread(void* o) {    
    return ((LineRadioWin*)o)->_playThread();
}

unsigned LineRadioWin::_playThread() {

    _log.info("LineRadioWin play thread start");

    const char* lastProblem = nullptr;
    while (_run.load()) {
        if (!_playWanted.load()) {
            lastProblem = nullptr;
            Sleep(10);
            continue;
        }
        HRESULT rc = S_OK;
        const char* problem = _playSession(rc);
        if (!problem) {
            lastProblem = nullptr;
            continue;
        }
        // (once, until it is another one)
        if (problem != lastProblem)
            _log.error("Sound output: %s failed (%08lx)", problem, (unsigned long)rc);
        lastProblem = problem;
        // What there is to play meanwhile is lost
        for (unsigned ms = 0; ms < RETRY_MS && _run.load() && _playWanted.load(); ms += 20) {
            _playQueueMTSafe.clear();
            Sleep(20);
        }
    }
    return 0;
}

const char* LineRadioWin::_playSession(HRESULT& rc) {

    // This controls the size of the buffer (250 ms, in units of 100 ns), and also how 
    // long buffers get filled before audio can be heard.
    ComPtr<IAudioClient2> client;
    UINT32 playBufferSize = 0;
    if (const char* problem = openClient(eRender, 2500000, client, playBufferSize, rc))
        return problem;
    ComPtr<IAudioRenderClient> renderClient;
    rc = client->GetService(__uuidof(IAudioRenderClient), (LPVOID*)&renderClient.p);
    if (FAILED(rc))
        return "getting the render service";
    rc = client->Start();
    if (FAILED(rc))
        return "starting";
    _log.info("Sound output open, buffer %u samples", (unsigned)playBufferSize);

    while (_run.load() && _playWanted.load()) {

        // Any outgoing audio?
        if (_playQueueMTSafe.empty()) {
            // WARNING: on Windows this will typically result in a 15-20ms sleep.
            // Buffers have been configured so that we can get away with sleeping
            // for a full audio frame period.
            Sleep(5);
            continue;
        }

        // The padding is the amount of audio in the buffer that hasn't been played yet:
        // what is left of the buffer can be written without overwriting any of that.
        UINT32 padding = 0;
        rc = client->GetCurrentPadding(&padding);
        if (FAILED(rc))
            return "asking for the space in the buffer";
        // Is there room for a full frame in the hardware?
        if (playBufferSize - padding < BLOCK_SIZE_48K) {
            // Not yet: it is played when there is
            Sleep(5);
            continue;
        }

        PCM16Frame frame;
        if (!_playQueueMTSafe.try_pop(frame))
            continue;
        // NOTE: This is flowing directly into the hardware
        int16_t* buffer = nullptr;
        rc = renderClient->GetBuffer(BLOCK_SIZE_48K, (BYTE**)&buffer);
        if (FAILED(rc))
            return "getting a buffer";
        memcpy(buffer, frame.data(), BLOCK_SIZE_48K * sizeof(int16_t));
        // IMPORTANT: Release when finished
        rc = renderClient->ReleaseBuffer(BLOCK_SIZE_48K, 0);
        if (FAILED(rc))
            return "playing";
    }

    client->Stop();
    _log.info("Sound output closed");
    return nullptr;
}

// ===== CAPTURE THREAD ========================================================

unsigned LineRadioWin::_captureThread(void* o) {    
    return ((LineRadioWin*)o)->_captureThread();
}

unsigned LineRadioWin::_captureThread() {

    _log.info("LineRadioWin capture thread start");

    const char* lastProblem = nullptr;
    while (_run.load()) {
        if (!_captureWanted.load()) {
            lastProblem = nullptr;
            Sleep(10);
            continue;
        }
        HRESULT rc = S_OK;
        const char* problem = _captureSession(rc);
        if (!problem) {
            lastProblem = nullptr;
            continue;
        }
        // (once, until it is another one)
        if (problem != lastProblem)
            _log.error("Sound input: %s failed (%08lx)", problem, (unsigned long)rc);
        lastProblem = problem;
        for (unsigned ms = 0; ms < RETRY_MS && _run.load() && _captureWanted.load(); ms += 20)
            Sleep(20);
    }
    return 0;
}

const char* LineRadioWin::_captureSession(HRESULT& rc) {

    // This controls the size of the capture buffer (40 ms, in units of 100 ns), and also 
    // how much lag is built into the capture process.
    ComPtr<IAudioClient2> client;
    UINT32 captureBufferSize = 0;
    if (const char* problem = openClient(eCapture, 400000, client, captureBufferSize, rc))
        return problem;
    ComPtr<IAudioCaptureClient> captureClient;
    rc = client->GetService(__uuidof(IAudioCaptureClient), (LPVOID*)&captureClient.p);
    if (FAILED(rc))
        return "getting the capture service";
    rc = client->Start();
    if (FAILED(rc))
        return "starting";
    _log.info("Sound input open, buffer %u samples", (unsigned)captureBufferSize);

    // (nothing from the last time)
    _captureBufferSize = 0;

    while (_run.load() && _captureWanted.load()) {

        // NOTE: Most of this work happens regardless of whether the COS 
        // signal is active. We do this to keep all of the audio capture buffers
        // clear. But most of the time the audio is just discarded, or possibly
        // just used for CTCSS/squelch detection.

        // Work hard until a complete frame is captured
        while (_captureBufferSize < BLOCK_SIZE_48K && _run.load() && _captureWanted.load()) {

            BYTE* captureBuffer = nullptr;
            UINT32 nFrames = 0;
            DWORD flags = 0;
            rc = captureClient->GetBuffer(&captureBuffer, &nFrames, &flags, NULL, NULL);
            if (FAILED(rc))
                return "capturing";
            // Nothing yet (there is no buffer to release)
            if (rc == AUDCLNT_S_BUFFER_EMPTY)
                continue;

            // (more than there is room for is dropped)
            const unsigned n = std::min((unsigned)nFrames, MAX_CAPTURE_BUFFER_SIZE - _captureBufferSize);
            if (flags & AUDCLNT_BUFFERFLAGS_SILENT)
                memset(_captureBuffer + _captureBufferSize, 0, n * sizeof(int16_t));
            else
                memcpy(_captureBuffer + _captureBufferSize, captureBuffer, n * sizeof(int16_t));
            _captureBufferSize += n;

            rc = captureClient->ReleaseBuffer(nFrames);
            if (FAILED(rc))
                return "releasing the buffer";
        }

        // Send as many full frames back if possible
        while (_captureBufferSize >= BLOCK_SIZE_48K) {
            // Send the oldest complete block of audio. All of it goes, so that 
            // LineRadio's capture delay (rxDelay) stays full; LineRadio drops 
            // what comes while the COS is off.
            _captureQueueMTSafe.push(PCM16Frame(_captureBuffer, BLOCK_SIZE_48K));

            // If there is anything left over then shift left - overlapping move
            if (_captureBufferSize > BLOCK_SIZE_48K) 
                ::memmove(_captureBuffer, _captureBuffer + BLOCK_SIZE_48K, 
                    (_captureBufferSize - BLOCK_SIZE_48K) * sizeof(int16_t));

            _captureBufferSize -= BLOCK_SIZE_48K;
        }

        // WARNING: on Windows this will typically result in a 15-20ms sleep.
        // Buffers have been configured so that we can get away with sleeping
        // for a full audio frame period.
        Sleep(1);
    }

    client->Stop();
    _log.info("Sound input closed");
    return nullptr;
}

}
