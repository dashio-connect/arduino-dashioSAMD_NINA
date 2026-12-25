/*
 DashioLayoutUploadSAMD.cpp - DashioMQTT::enableLayoutUpload() and enableStoreAndForward(), as DashioESP's.
 Created by C. Tuffnell, Dashio Connect Limited

 For more information, visit: https://dashio.io/documents/

 MIT License

 Copyright (c) 2026 Craig Tuffnell, DashIO Connect Limited

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
*/

#include "DashioSAMD_NINA.h"
#include "DashioServerUpload.h"
#include "DashioStoreAndForward.h"
#include "DashioControls.h"

// Only linked into a sketch that calls enableLayoutUpload() or enableStoreAndForward(): DashioMQTT reaches it through
// layoutUpload. One upload at a time, from run() only
namespace {
DashServerUpload upload;
DashStoreAndForward saf;
}

bool DashioMQTT::handleLayoutUpload(DashioMQTT *mqtt, MessageData *message) {
    String reply((char *)0);
    if (message == nullptr) {
        reply = upload.tick(millis());
    } else if ((message->control == config) && (message->idStr == DASH_SERVER_ID)) { // CFG DASH <columns>
        reply = upload.start(mqtt->dashioDevice, message->payloadStr, millis());
    } else if ((message->control == dataTransfer) && (message->idStr == "CFG")) { // DATA CFG SVR_ACK|SVR_NACK
        reply = upload.reply(message, millis());
    } else {
        return false;
    }
    if (reply.length() > 0) {
        mqtt->sendMessage(reply, announce_topic);
    }
    return true;
}

// Login is seen as the MQTT client becoming connected: hostConnect() has subscribed and sent WHO by then, and run()
// calls this first, so before the session's first message
bool DashioMQTT::handleStoreAndForward(DashioMQTT *mqtt, MessageData *message) {
    if (message != nullptr) {
        DashStoreAndForward::report(mqtt->dashioDevice, saf.received(message, upload.busy()));
        return handleLayoutUpload(mqtt, message); // SAF END isn't taken: it still reaches the sketch's callback
    }
    String ste((char *)0);
    DashSafEvent event = saf.tick(mqtt->dashioDevice, mqttClient.connected(), upload.busy(), millis(), ste);
    if (ste.length() > 0) {
        mqtt->sendMessage(ste, announce_topic);
    }
    DashStoreAndForward::report(mqtt->dashioDevice, event);
    return handleLayoutUpload(mqtt, nullptr);
}

void DashioMQTT::enableLayoutUpload() {
    layoutUpload = &handleLayoutUpload;
    MessageData::controlHook = dashLibraryControl; // DATA parsed
}

void DashioMQTT::enableStoreAndForward() {
    layoutUpload = &handleStoreAndForward;
    MessageData::controlHook = dashLibraryControl; // DATA parsed for the layout upload
}
