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
#ifndef _WIN32
// This stuff is needed for the thread priority manipulation
#include <sched.h>
#include <linux/sched.h>
#include <linux/sched/types.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h> 
#include <alsa/asoundlib.h>
#include <execinfo.h>
#include <signal.h>
#endif

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
// Needed for DNS lookup
#include <netinet/in.h>
#include <arpa/nameser.h>
#include <resolv.h>
#include <arpa/inet.h>
#endif

#include <iostream>
#include <string>
#include <chrono>
#include <thread>

#include "kc1fsz-tools/Log.h"
#include "kc1fsz-tools/linux/StdClock2.h"
#include "kc1fsz-tools/MicroDNS.h"
#include "kc1fsz-tools/NetUtils.h"

#include "RegisterTask.h"
#include "StatsTask.h"
#include "EventLoop.h"
#include "ConfigPoller.h"
#include "ThreadUtil.h"
#include "TimerTask.h"

#include "service-thread.h"

using namespace std;
using namespace kc1fsz;

namespace kc1fsz {
    namespace amp {
/**
 * @param reqQueue A queue of inbound requests from other threads.
 */
void serviceThread(const std::string* cfgFileName, kc1fsz::Log* loga,
    const char* version, StatsCounters* counters,
    threadsafequeue2<MessageCarrier>* reqQueue) {

    Log& log = *loga;
    
    amp::setThreadName("amp-svc");

    log.info("service_thread start");

    // Sleep waiting to change real-time status
    std::this_thread::sleep_for(std::chrono::seconds(10));
    amp::lowerThreadPriority();

    StdClock2 clock;

    // This task is responsible for periodically re-asserting the node's registration
    RegisterTask registerTask(log, clock);

    // This task is responsible for periodically re-posting the node's statistics
    // (the stats say which program it is too: "amp-win-2026.12.28")
    StatsTask statsTask(log, clock, (std::string("amp-win-") + version).c_str());
    statsTask.setCounters(counters);

    // This timer task checks for messages on the request queue 
    // and distributes them appropriately.
    TimerTask timer2(log, clock, 2, 
        [&log, reqQueue, &statsTask]() {
            MessageCarrier msg;
            if (reqQueue->try_pop(msg, 10)) {
                // The node list for stats reporting
                if (msg.isSignal(Message::SignalType::LINK_REPORT))
                    statsTask.setNodeList((const char*)msg.body());
            }
        }
    );

    // This task looks at the configuration document and re-processes it when it 
    // changes.
    amp::ConfigPoller cfgPoller(log, cfgFileName->c_str(), 
        // This function will be called on any update to the configuration document.
        [&log, &registerTask, &statsTask](const json& cfg) {
            // How often the full stats report goes out (optional, seconds, 
            // ASL itself uses 60 and no less than 30)
            if (cfg.contains("aslStatIntervalSec") && cfg["aslStatIntervalSec"].is_number_integer() &&
                cfg["aslStatIntervalSec"].get<int>() >= 5)
                statsTask.setIntervalMs(cfg["aslStatIntervalSec"].get<int>() * 1000);

            try {
                if (!cfg["aslRegUrl"].is_string())
                    throw invalid_argument("aslRegUrl is missing/invalid");
                if (!cfg["aslStatUrl"].is_string())
                    throw invalid_argument("aslStatUrl is missing/invalid");
                if (!cfg["iaxPort"].is_string())
                    throw invalid_argument("iaxPort is missing/invalid");
                if (!cfg["node"].is_string())
                    throw invalid_argument("node is missing/invalid");
                if (!cfg["password"].is_string())
                    throw invalid_argument("password is missing/invalid");

                // An app (loginMode "app") has no node number: no registration,
                // no stats
                const bool app = cfg.contains("loginMode") && cfg["loginMode"] == "app";
                const std::string node = app ? "" : cfg["node"].get<std::string>();
                if (app)
                    log.info("App login: not registered with AllStarLink (no node number)");

                registerTask.configure(
                    cfg["aslRegUrl"].get<std::string>().c_str(), 
                    node.c_str(), 
                    cfg["password"].get<std::string>().c_str(), 
                    std::stoi(cfg["iaxPort"].get<std::string>()));

                statsTask.configure(
                    cfg["aslStatUrl"].get<std::string>().c_str(), 
                    node.c_str());
            }
            catch (exception& ex) {
                log.error("Failed to load configuration: %s", ex.what());
            }
        }
    );

    // Main loop        
    Runnable2* tasks2[] = { &registerTask, &statsTask, &cfgPoller, &timer2 };
    EventLoop::run(log, clock, 0, 0, tasks2, std::size(tasks2));

    // #### TODO: NEED A CLEAN WAY TO EXIT THIS THREAD
}

    }
}
