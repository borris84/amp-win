# Change Log

## Unreleased (borris84 fork)

* App login (your call sign and AllStarLink password instead of a node number) works with ASL3 and other Asterisk nodes. 
They refused the call with "No such context/extension", because it asked for the node in a way that only Ampersand understood.
* **Audio processing**, after USBRadioPlus from rpt_advanced: equalizer, expander, AGC, de-esser, compressor, limiters and 
a band-pass filter, set up separately for what the node hears and for what you hear from it (not its speech and tones). 
It is a section of the configuration page that opens part by part, with presets and measurements. Off until you turn it on. 
Changes are heard within a second or two, without a break in the audio.
* The courtesy tone after you key always plays, over whoever is talking on a linked node. Before, it was left out if
somebody else was talking when you unkeyed.
* The answer to a POKE ("are you there?") is the same as Asterisk's. Transceive (the Mac app) didn't take ours, so its 
connect button stayed off for this node.
* Text, key-up and other messages from nodes are acknowledged right away, and again when they are sent again. Without 
that, a SharkRF M1KE with newer firmware gave up on its call after some seconds and called again, over and over.
* A node that calls again without having hung up replaces its earlier call (from the same address only). The log says 
why a node hung up, when it gives a reason.
* Speech: no stray comma after a node number at the end of a sentence, which some voices could read out.
* Speech: when a node connects or disconnects here, the announcements about nodes behind the links that still wait
are dropped, only the one being said is finished. On a busy network they went on for minutes after you disconnected.
* Courtesy tones: the one after a linked station plays right away when that station says that it unkeyed. 
**Courtesy Delay** is only for stations that stop without saying so, and for your own transmissions.
* Courtesy tones: there is none after speech, the parrot or a recording any more, only after somebody has talked.
* Speech: **Announce Connections** can include the nodes that come and go behind the ones that you are connected to, 
and which node each one is connected to. It is off until you choose it.
* Less delay: what comes in from the network was always held for 200 ms, so that late packets could still 
be played. Now it is held for as long as each connection needs, 40 to 200 ms (`AMP_JITTER_MIN_MS` and 
`AMP_JITTER_MAX_MS`). See "Audio delay" in docs/user.md.
* Fixed: the second block of each transmission had the same time as the first one.
* What the microphone hears is never sent on over -2 dBFS: a limiter with a look-ahead of 1 ms, which is always on. 
The level meter shows the audio before it.
* DTMF commands for the permanent links, with AllStarLink 3's numbers: `*811` and a node removes one, `*812` makes one 
in monitor mode and `*813` in transceive mode. `*806` is the same as `*71`: it disconnects everything except the 
permanent links.
* The version that AllStarLink's stats show says which program it is: "amp-win-2026.12.28", not only "2026.12.28".
* AllStarLink's new stats system: the links to a node's stats on the web page go to its new address, 
www.allstarlink.org/stats.
* A node that is keyed very often sends fewer key and unkey reports to AllStarLink: a burst of 25, then one 
every 10 seconds, and none for at least a minute if the server says there are too many. It allows 60 in 5 minutes, 
and blocks an address that keeps going over that.
* The microphone and the speaker are only open while a node is connected, you press PTT or there is 
something to hear, and for 5 seconds after that. They were open all the time. The default devices of Windows
are looked up each time, and a device that is unplugged or fails is opened again.
* The parrot (`*76`) judges the level from the average (the loudest second) in place of the peak, 
which follows how loud a voice sounds. There are seven levels: way, way too high (-16 dBFS and up), 
critically high (-19), high (-22), good (-30), low (-39), very low (-59), and below that "Sorry, I didn't 
hear anything." The peak is still said.
* The parrot (`*76`) is ready right away: it no longer says "Parrot connected. Stand by." and 
"Node is unregistered" first, only "Ready to record."
* What you hear could stop until the program was restarted, when more audio arrived than the sound 
device had room for. Now it waits.
* Node 2000 can be called: it went to an address that was left over from testing.
* Courtesy tones: a fourth one, for when you key while you only monitor what is linked and nobody 
hears you. It is high and then low by default, so that it can be told from the others.
* Configuration page: a screen reader reads the Say Nodes By setting as it does the others, without 
the text around it.
* CODEC Priority: G.726 is now directly under 8K linear by default, ahead of mu-law. Many HamVoIP nodes
prefer G.726, and with mu-law ahead of it they can skip over mu-law and not negotiate at all. This is for new 
installs: saved settings keep their order, so on a node that you already have, move G.726 up above 
mu-law on the configuration page. See "CODEC Priority" in docs/user.md.
* The parrot (`*76`) can be left with `#` or `*76` again, and says how loud the recording was ("Level is 
good.") after the peak and the average, before it plays it. Its white noise (DTMF 3) was silent.
* Speech, with the voices that are installed in Windows (SAPI): nodes that connect and disconnect, 
connections that fail, command mode, and text messages if you like. Off until it is turned on under
Speech on the configuration page. It is played over the conversation, 9 dB quieter while someone 
talks, or it waits until nobody does. See "Speech" in docs/user.md.
* DTMF can be sent to another node: Send DTMF on the main page takes any number of digits at
once, for the node that is connected, one that you choose, or this node, and says what was
sent. The DTMF buttons go there too (they only ever went to this node).
* DTMF commands are carried out with their last digit, not about 3 seconds later: the program 
has AllStarLink's list of nodes now, and knows when a number is complete. `#` ends one that isn't in the list.
* Command mode, as in AllStarLink: `*4` and a node, and the DTMF that follows goes to it until `#`.
`0` is the last node: `*40`, and `*10`, `*20` and `*30` too. See "DTMF" in docs/user.md.
* Stop Sending After DTMF on the configuration page, on by default: once a digit is heard, 
nothing more of that transmission goes to the network.
* DTMF commands need their `*`: 111 was taken as *11 (disconnect node 1).
* DTMF from the microphone is recognized much more reliably. The digits 3, B and C were mostly missed
unless their lower tone was the stronger one, others were lost to a short dropout, and tones that 
differ in level by more than 4 dB (or 8 dB, the other way) weren't heard. Voices are taken for a digit less often too.

* Opus: the last few milliseconds of a transmission were heard at the start of the next one
(a click, or a bit of a word). Fixed for what is sent and what is received; it is gone 
completely when the other end has this version too.

* Receive Noise Reduction (RNNoise) on the configuration page, off by default: takes 
background noise out of what your microphone hears. See "Noise Reduction" in docs/user.md.

* Courtesy tones: a check box turns them on, **off by default**, and there are three: after
you talk with stations linked, after a linked station talks, and after you talk with nothing
linked. All are 440 Hz for 100 ms until you change them. This replaces the one tone there
was ("courtesyTone"), which was always on: its setting isn't used any more.
Each can have up to four frequencies at the same time, ex: `(500,400,50,2048)`.

* The default favorites have 55553 (Parrot) instead of 61057, which is gone. If you have
saved your favorites, they are kept.

* App login (ASL App Authentication, ASL002): **Connect As** on the configuration page is
a node (the node number and its password, as before) or an app (an allstarlink.org call
sign and password, as the AllStarLink apps use). As an app Ampersand has no node number
and isn't registered: it calls nodes with a one-time token for each call, and they see it
by its call sign. The password isn't shown on the page. See "Node Or App Login" in
docs/user.md.

* Permanent links, on the main page: a list of them with how each is doing, a form to add
one (transceive or monitor) and a Remove button for each. They are kept in
`amp-win-links.json` next to the configuration and dialed again whenever they drop and when
Ampersand starts. Disconnect All leaves them.

* Audio at full scale from 8K and 16K CODECs (ulaw, 8K linear, GSM, G.722, 16K linear):
the filters that take it to and from 48K go over full scale on it (up to about +2 dBFS),
and that came out as cracks (the sample wrapped around to the other sign). It now goes
through a look-ahead limiter at -0.1 dBFS instead; anything under full scale is unchanged
(2 ms later). Brought up to date with amp-core.

* No more pokes to 61057.nodes.allstarlink.org: the node looked it up every 2 minutes
(logging an error whenever it couldn't) and poked it to keep a firewall hole open, and
that node is gone. Pokes from other nodes are still answered.

## 2026-12-12 (borris84 fork)

* Brought up to date with the rest of Ampersand (the current amp-core): G.722, Opus and 
48K linear CODECs, ASL App Authentication, 
private keys, courtesy tone and hang time settings, the log page, and the current bridge,
jitter buffer and IAX2 code.
* CODEC priority (codecPriority, and CODEC Priority on the configuration page, which works
with a keyboard and a screen reader): which CODECs are offered and in what order. Opus is
first by default; 48K linear only if it is turned on. Outgoing calls ask for the first one.
* Builds for both x64 and arm64 (Windows on ARM), as GitHub releases with stable download
links (amp-win-x64.zip, amp-win-arm64.zip).
* curl now uses Windows' own TLS (Schannel), and everything is linked statically: 
Ampersand.exe needs no other DLLs.
* The microphone audio goes through the same processing as on Linux (the receive audio
delay, DTMF, and the time stamps of the frames).
* The configuration page leaves out the settings that only apply on Linux (USB radio 
interfaces, EchoLink, SA818).

## 20250512

* Cleaned up a logic error with re-transmit, not holding all messages (except ACK)
in the retransmit buffer, regardless of whether ACK is needed.
* Per request of Joe KA9OPL, added audio feedback on DTMF buttons.

## 2026-03-05

* Added local echo duplex mode and local echo gain.

## 2026-02-25

* Problems with the 8K linear CODEC have been addressed.
* The accessibility of the user interface has been improved. (Thanks
to Joe KA9OPL for his help on this)
* Node statistics have been enabled. You should be able to see your node
using the [ASL stats page like this](https://stats.allstarlink.org/stats/672733).

## 2026-02-22

* Removed support for SLIN8, having problems.
* Improved UI accessibility, particularly the PTT button. Thanks to Joe KA9OPL.

## 2026-02-16

* The --httppwd command-line option was added to allow a password to be set
for the user interface. By default there is no authentication required. Thanks to 
Smitty WB1G for this suggestion.
* Internal changes have been made to improve performance and scalability.
* Problems with CODEC negotiation have been addressed.
* Support for the G.726 AAL2 CODEC has been added.

## 2026-02-09

* Now statically linking the CA Certs file downloaded from 
the Curl website to simplify deployment. Please 
see https://curl.se/docs/caextract.html.
* Took latest amp-core with multiple performance improvements.
