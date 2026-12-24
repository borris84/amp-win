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
#include <stdexcept>
#include <cstring>
#include <functional>
#include <sstream>

#include "kc1fsz-tools/Common.h"

// amp-core
#include "WebUi.h"
#include "LineIAX2.h"
#include "AppTokenSourceCurl.h"
#include "IAX2Util.h"
#include "Bridge.h"

// amp-win
#include "LineRadioWin.h"
#include "NoiseReducer.h"
#include "LocalAuthenticatorStd.h"
#include "config-handler.h"

using namespace std;

namespace kc1fsz {
    namespace amp {

static bool getCfgString(const json& cfg, const char* name, std::function<void(const char* c)> f) {
    if (cfg.contains(name) && cfg[name].is_string()) {
        f(cfg[name].get<std::string>().c_str());
        return true;
    }
    return false;
}

static bool getCfgUint(const json& cfg, const char* name, std::function<void(unsigned u)> f) {
    if (cfg.contains(name) && cfg[name].is_string()) {
        try {
            f(std::stoi(cfg[name].get<std::string>()));
            return true;
        } catch (std::exception&) {
        }
    }
    return false;
}

static bool cfgFlag(const json& cfg, const char* name) {
    bool on = false;
    getCfgString(cfg, name, [&on](const char* c) { on = strcmp(c, "1") == 0; });
    return on;
}

/**
 * Takes the configuration document (JSON) and applies it to the entire system. 
 * This is called at the start and any time that the configuration changes.
 */
int configHandler(Log& log, const json& cfg, WebUi& webUi, LineIAX2& iax2Channel1, 
    AppAuthValidator& appAuthValidator, AppTokenSourceCurl& appTokenSource, 
    LocalAuthenticatorStd& locAuth,
    LineRadioWin& radio2, Bridge& bridge10, int iaxPortOverride) {

    webUi.setConfig(cfg);

    getCfgString(cfg, "callsign", [&radio2](const char* c) { radio2.setCallsign(c); });
    getCfgUint(cfg, "hangDelay",  [&radio2](unsigned i) { radio2.setHangDelay(i); });
    getCfgString(cfg, "courtesyEnable", [&radio2](const char* c) { 
        radio2.setCourtesyEnabled(strcmp(c, "1") == 0); });
    getCfgString(cfg, "courtesyToneLocal", [&radio2](const char* c) { 
        radio2.setCourtesyTone(LineRadio::COURTESY_LOCAL, c); });
    getCfgString(cfg, "courtesyToneRemote", [&radio2](const char* c) { 
        radio2.setCourtesyTone(LineRadio::COURTESY_REMOTE, c); });
    getCfgString(cfg, "courtesyToneUnlinked", [&radio2](const char* c) { 
        radio2.setCourtesyTone(LineRadio::COURTESY_UNLINKED, c); });
    getCfgString(cfg, "courtesyToneMonitor", [&radio2](const char* c) { 
        radio2.setCourtesyTone(LineRadio::COURTESY_MONITOR, c); });
    getCfgString(cfg, "rxDenoise", [&radio2](const char* c) { 
        radio2.setCaptureFilter(strcmp(c, "1") == 0 ? std::make_unique<amp::NoiseReducer>() : nullptr); });
    getCfgString(cfg, "dtmfMute", [&radio2](const char* c) { radio2.setDtmfMute(strcmp(c, "1") == 0); });
    getCfgUint(cfg, "courtesyDelay",  [&radio2](unsigned i) { radio2.setCourtesyDelay(i); });
    getCfgUint(cfg, "rxDelay",  [&radio2](unsigned i) { radio2.setCaptureDelay(i); });

    getCfgString(cfg, "node", [&log, &bridge10, &iax2Channel1](const char* localNode) {
        if (localNode[0] != 0) {
            log.important("Local node is %s", localNode);
            bridge10.setLocalNodeNumber(localNode);
            iax2Channel1.setPokeNodeNumber(localNode);
        }
    });

    // Node or app login (loginMode): as an app, this calls nodes with the
    // AllStarLink account's call sign and password (ASL002) and has no node 
    // number: it isn't registered, and it is known by the call sign
    {
        auto str = [&cfg](const char* k) {
            return cfg.contains(k) && cfg[k].is_string() ? cfg[k].get<std::string>() : std::string();
        };
        const string identity = WebUi::localIdentity(cfg);
        if (str("loginMode") == "app") {
            const char* url = getenv("AMP_APPAUTH_REQUEST_URL");
            appTokenSource.configure(identity, str("appPassword"), str("appClientId"),
                str("appTokenUrl").empty() ? (url ? url : "") : str("appTokenUrl"));
            iax2Channel1.setAppLogin(&appTokenSource, identity.c_str());
            if (!identity.empty())
                bridge10.setLocalNodeNumber(identity.c_str());
            if (identity.empty() || str("appPassword").empty())
                log.error("App login needs the AllStarLink call sign and password");
            else
                log.important("App login: calls go as %s (no node number)", identity.c_str());
        }
        else
            iax2Channel1.setAppLogin(nullptr, "");
    }

    // Kerchunk filter: the nodes are comma-separated
    getCfgString(cfg, "kfnodes", [&bridge10](const char* kfnodes) {
        vector<string> l;
        std::istringstream tokenStream(kfnodes);
        string token;
        while (std::getline(tokenStream, token, ',')) {
            trim(token);
            if (!token.empty())
                l.push_back(token);
        }
        bridge10.setKerchunkFilterNodes(l);
    });
    getCfgUint(cfg, "kfdelay", [&bridge10](unsigned i) { bridge10.setKerchunkFilterDelayMs(i); });

    getCfgString(cfg, "callsign", [&iax2Channel1](const char* c) { iax2Channel1.setCallSign(c); });
    getCfgString(cfg, "privateKey", [&iax2Channel1](const char* c) { iax2Channel1.setPrivateKey(c); });
    // (optional: a file of the nodes that may connect without registering)
    getCfgString(cfg, "authFile", [&locAuth](const char* c) { if (c[0]) locAuth.load(c); });

    // ASL App Authentication: lets the AllStarLink apps connect
    const bool appAuth = cfgFlag(cfg, "appAuth");
    iax2Channel1.setAppAuthValidator(appAuth ? &appAuthValidator : 0);
    log.info("App connections %s", appAuth ? "enabled" : "disabled");

    // The CODECs offered and their order (ConfigPoller fills it in, Opus first)
    std::string priority = "opus,slin16,slin8,g726,ulaw";
    getCfgString(cfg, "codecPriority", [&priority](const char* c) { priority = c; });
    std::vector<uint64_t> codecs;
    std::string codecErr;
    if (!parseCodecPriority(priority, codecs, codecErr)) {
        log.error("codecPriority: %s; using opus,slin16,slin8,g726,ulaw", codecErr.c_str());
        parseCodecPriority("opus,slin16,slin8,g726,ulaw", codecs, codecErr);
    }
    setCodecPriority(codecs);
    log.info("CODECs offered, in order: %s", codecPriorityString().c_str());

    int iaxPort = iaxPortOverride;
    if (iaxPort == 0) {
        if (!cfg["iaxPort"].is_string())
            throw invalid_argument("iaxPort is missing/invalid");
        iaxPort = std::stoi(cfg["iaxPort"].get<std::string>());
    }
    int rc = iax2Channel1.open(AF_INET, iaxPort);
    if (rc < 0) 
        log.error("Failed to open IAX2 line %d", rc);
    else
        log.important("Opened IAX connection on port %d", iaxPort);

    string setupMode;
    if (cfg.contains("setupMode") && cfg["setupMode"].is_string())
        setupMode = cfg["setupMode"].get<std::string>();

    if (!setupMode.empty() && setupMode != "0") {
        log.error("Setup mode invalid: %s", setupMode.c_str());
        return -1;
    }

    // The PC's default sound devices. Duplex mode 1 is the local echo.
    unsigned duplexMode = 0;
    getCfgUint(cfg, "duplexmode", [&duplexMode](unsigned i) { duplexMode = i; });
    float echoGainDb = 0;
    getCfgString(cfg, "echogain", [&echoGainDb](const char* c) { 
        try { echoGainDb = std::stof(c); } catch (std::exception&) { } });

    rc = radio2.open(0, 0, duplexMode == 1, echoGainDb);
    if (rc < 0) {
        if (rc == -12)
            log.error("Unable to open sound device, busy");
        else 
            log.error("Unable to open sound device");
        return -1;
    }

    return 0;
}

    }
}
