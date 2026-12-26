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
#pragma once

#include <winsock2.h>
#include <atomic>
#include <functional>

#include "kc1fsz-tools/threadsafequeue.h"

#include "PCM16Frame.h"
#include "LineRadio.h"

namespace kc1fsz {

/**
 * An audio interface line for MSFT Windows. Uses the WASAPI audio API.
 *
 * The devices are only open while they are needed: both of them while a node is 
 * connected or the PTT is pressed (DTMF commands and the parrot work without a 
 * connection), the output also while something is played, and for a few seconds after 
 * that. The default devices are looked up each time.
 */
class LineRadioWin : public LineRadio {
public:

    LineRadioWin(Log&, Clock&, MessageConsumer& consumer, unsigned busId, unsigned callId,
        unsigned destBusId, unsigned destCallId, unsigned signalDestLineId, 
        unsigned networkDestLineId);
    ~LineRadioWin();

    int open(const char* deviceName, const char* hidName, bool echo = false, 
        float echoGainDb = 0.0);    
    void close();

    /** Tells whether any node is connected (called on the main thread) */
    void setConnectedCheck(std::function<bool()> f) { _connected = f; }

    // ----- MessageConsumer --------------------------------------------------

    void consume(const Message& msg);

    // ----- Runnable ---------------------------------------------------------

    bool run2();

protected:

    /**
     * This function is called to do the actual playing of the 48K PCM.
     */
    LineRadio::PlayStatus _playPCM48k(int16_t* pcm48k_2, unsigned blockSize);

private:

    static unsigned _playThread(void*);
    unsigned _playThread();
    static unsigned _captureThread(void*);
    unsigned _captureThread();

    /** 
     * Opens the device and uses it until it isn't needed any more, or until there is a 
     * problem with it. 
     * @returns nullptr, or what failed (rc says why)
     */
    const char* _playSession(HRESULT& rc);
    const char* _captureSession(HRESULT& rc);

    /** Decides whether the devices are needed (main thread) */
    void _updateWanted();

    std::atomic<bool> _run;

    // Main thread
    std::function<bool()> _connected;
    uint32_t _captureNeededMs = 0, _playNeededMs = 0, _playedMs = 0;
    bool _played = false;
    // Set on the main thread
    std::atomic<bool> _captureWanted { false }, _playWanted { false };

    HANDLE _playThreadH = 0;
    // This queue passes play audio out to the audio thread
    threadsafequeue<PCM16Frame> _playQueueMTSafe;

    HANDLE _captureThreadH = 0;
    // This queue passes capture audio out of the audio thread
    threadsafequeue<PCM16Frame> _captureQueueMTSafe;
    static const unsigned MAX_CAPTURE_BUFFER_SIZE = BLOCK_SIZE_48K * 4;
    int16_t _captureBuffer[MAX_CAPTURE_BUFFER_SIZE];
    unsigned _captureBufferSize = 0;
};

}
