# Ampersand Windows Server User/Install Documentation

At the moment the Ampersand Server provides a basic [All Star Link](https://www.allstarlink.org/) node
for desktop radio-less use. Future releases will enable more functionality. Send
comments/questions to Bruce MacKinnon (KC1FSZ) using the e-mail address in [QRZ](https://www.qrz.com/db/KC1FSZ).

To avoid any confusion: this program provides **a full ASL node** that is capable of placing
outgoing calls and receiving incoming calls. You do not need to have a second Linux server.

This is experimental work that explores the potential of ASL linking 
without the use of the Asterisk PBX system. [Project documentation is here](https://mackinnon.info/ampersand/). 

All of the testing of this system is happening on:
* Windows 10 and Windows 11 (64-bit)
* LogiTech Logi Zone 750 USB headset

If you are looking for a cloud-based "virtual or "hub" server, the [Ampersand Hub Project](https://github.com/Ampersand-ASL/amp-hub) is a 
better choice for you.

The [change log is located here](../CHANGELOG.md). I try to keep it up to date.

> [!IMPORTANT]
> If you are using the AllStarLink system please [make a dontation](https://www.allstarlink.org/about/donate.php) to support the network. 

# Credits

Thanks to Frank (KG9M) for his assistance with design and testing of this system.

Network Setup (IPv4)
====================

There are other detailed sources of information about ASL network configuration so 
I won't repeat everything here. It's **no different from what is required 
for Asterisk or the IaxRpt phone**. Bottom line:

* Make sure you are clear on what IAX (UDP) port your node is using. This assignment
happens on the [ASL Portal](https://www.allstarlink.org/portal/servers.php). UDP port 4569 is the common default.
* Make sure that your IAX port is properly configured on the Ampersand Configuration 
screen (see below).
* If you expect to receive inbound calls make sure that your IAX port is opened/forwarded through your firewall/NAT system.
* If you expect to receive inbound calls make sure that your IAX port is opened on any Windows firewall tools that are running on your machine (if applicable).
* You can test your network connection using the 55553 parrot. If the 55553 parrot
tells you that your "network test succeeded" that means that your firewall is open
and that you can accept inbound calls.

Network Setup (IPv6)
====================

(To follow shortly)

Installation Instructions (Windows)
===================================

Download the latest release:

* Most PCs (Intel or AMD): [amp-win-x64.zip](https://github.com/borris84/amp-win/releases/latest/download/amp-win-x64.zip)
* ARM PCs (Snapdragon, Surface Pro X): [amp-win-arm64.zip](https://github.com/borris84/amp-win/releases/latest/download/amp-win-arm64.zip)

Unzip the .zip file in convenient location.

Running the Server (Windows)
============================

Shut down any other AllStar servers that use the same IAX port number or ASL node number.

Open a command window and run the Ampersand.exe executable. This is a console application.

Point you browser to http://127.0.0.1:8080 to see the user interface (or other port
if you have changed the default).

These command-line options can be used if you want to override defaults:

* --httport (defaults to 8080).  Used to change the port that the web UI runs on.
* --httppwd (defaults to none).  Used to set the password for access to the web UI. Username
is always **user**.  Please pay attention to shell quoting rules when using passwords that 
contain special characters.
* --config (defaults $USERPROFILE/amp-win.json). Used to change the location of the configuration file.
* --trace Used to turn on extended network tracing.
* --capture Used to turn on network packet capture.
* --iaxport Used to override the IAX port in the configuration.
* --callnode Used to connect to a node as soon as the server starts.

The --httppwd option us useful in cases where the Ampersand server is running 
on an insecure network. The command would look like this:

    Ampersand --httppwd secret123

Setup/Configuration (Windows)
============================

Press the "Configuration" tab at the top of the screen to get to the configuration screen
that looks like this:

![Amp2](amp-server-config.jpg)

This configuration should be very consistent with that used on the ASL system. Fill 
in your node number, password, and IAX port number. All other defaults should be enough to get you started.

### Node Or App Login

**Connect As** chooses how Ampersand is known on the AllStarLink network:

- **A node** (the usual way): your node number and its password, as on an ASL system. The
  node is registered with AllStarLink, so other nodes can call it, and it can call them.
- **An app**: your allstarlink.org call sign and password, as the AllStarLink apps
  (RepeaterPhone, DVSwitch Mobile) use. No node number is needed, but Ampersand isn't
  registered, so nobody can call it: it only connects to other nodes. Each call gets a
  one-time token from AllStarLink (ASL App Authentication, ASL002); the node you call 
  checks it and sees you by your call sign. The node must accept app connections.

The password isn't shown on the page once it is saved (the field says so): leave the field
empty to keep it, or type a new one. A wrong password, or an account whose call sign
AllStarLink hasn't validated, is said in the log and on the main page ("AllStarLink login
failed"). As an app, private nodes and explicit `radio@` targets are still called as
before; nodes by number go as the app.

### Permanent Links

The main page has **Permanent Links**: nodes that are connected now, again whenever they
drop (after 5 seconds, then less and less often, up to a minute apart), and whenever
Ampersand starts. Type the node number (or an explicit URI such as
`iax:radio@192.0.2.5:4569/1999,NONE`), choose Transceive or Monitor and press **Add
Permanent Link**. The list shows each one and how it is doing (connected, connecting,
down); **Remove** takes it away and drops it. **Disconnect All** leaves them. They are kept
in `amp-win-links.json`, next to the configuration file (`%USERPROFILE%` unless `--config`
says otherwise), or the file that the `AMP_LINKS_FILE` environment variable names.

Under Advanced Settings:

* **App Connections** lets the AllStarLink apps connect to your node (ASL App Authentication).
* **CODEC Priority**: see below.
* **Private Key** is the node's ED25519 key, if it has one.

The settings for USB radio interfaces, EchoLink and SA818 radios are only on Linux, so they
aren't shown here.

> [!IMPORTANT]
> At the moment there is no support for selecting audio input/output devices on the 
configuration screen. Ampersand will use whatever has been selected as the "master"
when it opens them. If you change the settings in Windows while a node is connected, 
disconnect it for a few seconds and connect again.

The microphone and the speaker are only open while they are needed: while a node is connected, while 
you press PTT (DTMF commands and the parrot work without a connection), and for 5 seconds after that.
The speaker is also opened for anything else that there is to hear. When nothing is connected, wait a 
moment after you press PTT before you speak or send DTMF: the microphone has to be opened first.

Here's what my settings look like in the Windows control panel:

![Windows Sound](win-sound.jpg)

### CODEC Priority

The CODECs the node offers, and the order it prefers them in, are under **CODEC Priority** in
Advanced Settings on the configuration page. Each CODEC has a check box and **Move up** /
**Move down** buttons (the list works with a keyboard and a screen reader: focus stays on the
button you press, and each change is announced). Press **Save** at the bottom of the page.

The default is Opus first: `opus,slin16,slin8,g726,ulaw`. 48K linear is only offered if you
turn it on, and goes where you put it.

G.726 is directly under 8K linear, ahead of mu-law, because there are still many HamVoIP nodes that
prefer G.726. With mu-law ahead of it, they can skip over mu-law and not negotiate a CODEC at all, so
the call fails. Settings that were saved by an earlier version keep their order, which had mu-law first: if you
have trouble with HamVoIP nodes, move G.726 up above mu-law and press **Save**.

* **Opus** (48 kHz, up to 20 kHz audio): the best choice with nodes that have it. If the
other node doesn't, the call uses the next one you offer. Holds up well when packets are lost.
* **48K Linear**: uncompressed 48 kHz (~800 kbps each way per call), only with other
Ampersand nodes.
* **G.722** (16 kHz): wideband, with little bandwidth.
* **16K Linear**, **8K Linear**, **mu-law**, **G.726**: always offered, since nearly every 
node has them. Their order can be changed.

When a node calls in, its own preference comes first; your order decides when it has none
that you offer. When your node calls out, it asks for the first CODEC in your list.

In the configuration file it is the `codecPriority` setting: the names, most preferred
first, separated by commas:

    "codecPriority": "opus,g722,slin16,slin8,g726,ulaw"

The names are `opus`, `slin48`, `g722`, `slin16`, `slin8`, `ulaw` and `g726`. Opus, 48K 
linear and G.722 are off if they aren't in the list; the others are always offered (any 
that you leave out go at the end). A file from before this setting keeps what its 
`codecG722` and `codecSlin48` switches turned on, with Opus first; those switches, and
`codecOpus`, aren't used any more.

### Audio Delay

The audio that comes in is held for a moment, so that packets that are late still get here in 
time to be played. How long follows what each connection needs: about 40 to 60 ms on a good one,
up to 200 ms on a bad one. It was always 200 ms before. If you hear short dropouts, raise the minimum. 
These are environment variables:

    AMP_JITTER_MIN_MS=40        (the default; 20 to 500)
    AMP_JITTER_MAX_MS=200       (the default)

The same number for both is a fixed delay.

### Noise Reduction

**Receive Noise Reduction (RNNoise)** on the configuration page takes background noise out of
what your microphone hears. It is off until you check it. It is made for voices: speech and
steady tones come through, but music and data may not. DTMF still works, and 
the level meters show the audio as it was received. It adds 10 ms of delay. If there is only hiss and
nobody talks it takes longer to work, and it does less.

### Audio Processing

The **Audio Processing** section of the configuration page has an equalizer, dynamics and filters. They work
like those of USBRadioPlus (from rpt_advanced), and the settings have the same names in the configuration 
file. Everything is off until you turn it on. There are two chains, each with its own settings:

* **Receive**: what this node hears from your microphone, before it is sent to other nodes.
* **Transmit**: what you hear from other nodes. The speech and the tones that this node makes are not changed. Your own
audio is, when the sidetone is on, and so is a sound file that is played.

Each chain opens to show its parts: 

* **Band-Pass Filter**: takes out what is below and above the voice.
* **Equalizer**: bass, middle and treble.
* **Expander**: makes the noise between words quieter.
* **AGC**: brings quiet and loud stations to the same loudness, slowly. It holds its gain in pauses.
* **De-esser**: softens sharp S sounds.
* **Compressor** and **Band Limiter**: make loud parts quieter, in one band or in three.
* **Peak Limiter**: nothing gets over its ceiling. It looks ahead, which adds a few milliseconds of delay (5 at first).

The numbered ones can be put in another order with **Move earlier** and **Move later**. **Measurements** shows what each 
of them does while there is audio.

**Apply Audio Settings** saves this section only, and you hear the change within a second or two without a break in 
the audio. (Enter in one of its fields does the same.) **Save** at the end of the page saves it too.

#### Presets

Choose a **Preset** and use **Load Preset** to start from a set of settings. That doesn't turn the chain on, and nothing 
changes until you apply it. **Save Preset** keeps the settings that you have now under a name of your own, for both chains. 
Under **Your presets** you can delete them, export them to a file, and import a file from another computer.

The limiter for received audio, at -2 dBFS, is still the last thing before other nodes and can't be turned off.

### DTMF

Digits that your microphone sends are commands for your own node, and always start 
with `*`:

| DTMF     | Function                        |
|----------|---------------------------------|
| *1nnnnn  | Disconnects a node              |
| *2nnnnn  | Connects to a node in monitor mode |
| *3nnnnn  | Connects to a node (transceive) |
| *4nnnnn  | Command mode: the digits after it go to node nnnnn, which must be connected, until `#` |
| *71, *806 | Disconnects everything except the permanent links |
| *811nnnnn | Removes a permanent link, and disconnects the node |
| *812nnnnn | Makes a permanent link in monitor mode |
| *813nnnnn | Makes a permanent link (transceive) |
| *76      | This node's parrot: it plays back what you send, and says how loud it was if speech is on. `#` or `*76` ends it |

The parrot says the peak and the average of what you sent, and how loud that is by the average (of the 
loudest second, in dBFS), which follows how loud a voice sounds:

| Average          | The parrot says                 |
|------------------|---------------------------------|
| -16 and up       | Level is way, way too high      |
| -19 to -17       | Level is critically high        |
| -22 to -20       | Level is high                   |
| -30 to -23       | Level is good                   |
| -39 to -31       | Level is low                    |
| -59 to -40       | Level is very low               |
| under -59        | Sorry, I didn't hear anything (nothing is played back) |

A command is carried out with its last digit when it can't be anything else. For that the program has
AllStarLink's list of nodes, which it downloads after it starts and then once a day, and keeps in 
`amp-win-nodes.txt` next to the settings file (`AMP_ASTDB_FILE`). `AMP_ASTDB_URL=OFF` turns that off. A number that isn't in the list, ex: 
a private node, is dialed about 3 seconds after the last digit, or right away with `#` after it.

A permanent link is dialed again whenever it drops, and after a restart. `*811`, `*812` and `*813` do the same as 
the permanent links on the web page, with the numbers that AllStarLink 3 uses. Only your own microphone can use them, not the 
nodes that are connected to yours. If speech is on, it says what was done.

In place of nnnnn, `0` is the last node that you connected to, disconnected or used `*4` with, as in 
AllStarLink: `*40` is command mode for it, `*10` disconnects it and `*30` connects to it again.

In command mode every digit goes to that node as you press it, over as many transmissions as you
like, `*` too. `#` ends it, and it also ends when the node disconnects. A high tone says that it has 
started, a low one that it is over, and a longer, lower one that the node isn't connected. For example, on
the parrot: `*40`, then 4 for its test tone, 4 to stop it, and `#`. 

**Stop Sending After DTMF** on the configuration page (on by default; `dtmfMute` in the settings 
file) keeps commands off the network: as soon as a digit is heard, nothing more of that 
transmission is sent, neither tones nor voice, until you key again. The other stations hear at 
most the start of the first tone. 

**Send DTMF** on the main page sends any number of digits at once: type them and press Enter.
**Send to** chooses who gets them: the node that is connected (or this node if there is none), 
this node, or one of the nodes by number. The DTMF buttons go to the same place. For example, on 
the parrot (55553), 4 is a 1 kHz tone and 6 a real time echo. Digits for other nodes go as 
data, as AllStarLink's own software sends them, not as sound.

### Courtesy Tones

A courtesy tone plays when a transmission ends. They are off until you check **Courtesy
Tones** on the configuration page. There are four:

- **Tone After You Key (Stations Linked):** you stopped talking, and at least one node or
  app is linked.
- **Tone After A Linked Station Keys:** a linked station stopped talking.
- **Tone After You Key (Nothing Linked):** as the first one, but nobody is there to hear you.
- **Tone After You Key (Monitor Mode):** as the first one, but you only monitor what is linked, so
  nobody hears you. If at least one linked station does hear you, the first one plays.

Each is (frequency,milliseconds,level), with up to four frequencies that play together:
`(500,400,50,2048)` is 500 and 400 Hz for 50 ms. The level is that of each frequency (32767
is full scale; they are turned down together if they would clip). A frequency of 0 is a
pause. Several in a row make a melody: `(440,100,2048)(660,100,2048)`. The default is `(440,0,100,2048)`, and
`(660,0,100,2048)(440,0,100,2048)` (high, then low) for monitor mode. An empty one is silent. **Courtesy Delay** is the wait before the tone.
It isn't used after a linked station that says that it unkeyed, as nearly all of them do: that tone plays right away.
The tone after you key always plays, also when a linked station is talking: you hear it over them. Theirs follows when they 
stop, unless they stop at about the same time as you: then there is only yours.
There is no tone after speech, the parrot or a recording, only after somebody has talked.

### Favorites Configuration

A user-defined list of frequently-called nodes can be configured. 

![Favorites 2](fav2.jpg)

This list is entered on the Configuration Tab. The list should be comma-separated
with a colon between the node number and text description.  For example:

    2002:ASL Parrot,55553:ASL Parrot,672731:AMP Hub,27339:East Cost Reflector,51018:W6EK SFARC

![Favorites 1](fav1.jpg)

Be sure to press "Save" at the bottom of the screen after making a configuration change.

Network Debugging Hints
=======================

* Pay close attention to the UDP port number you are using. Each ASL Node 
number is associated with an ASL Server. Each ASL Server is assigned a 
UDP port for IAX traffic (4569 by default). Sometimes people get confused about this 
when they start running multiple nodes.
* Just because your node can call out doesn't mean that you can accept 
inbound calls. The firewall/NAT adjustments described above aren't required to 
make outgoing calls - only to receive incoming ones.
* A valid ASL registration is required for some nodes to accept your call.
*ASL parrots often do not require registration* so if you find that your
call is accepted by a parrot but not by other nodes it is likely that your 
registration is invalid. Check your password.
* The ASL registration process takes some time to propagate. When your node
first starts up your calls may not be accepted. Wait about 15 minutes and try again.
* If you are using a VPN and you turn it on or off this will likely have the effect of 
changing your internet-facing IP address. Wait about 15 minutes for the ASL registration
process to see your new IP address and propagate it through the network.
* Test using parrot 55553 **before asking for network help**. This parrot will provide 
information about whether (a) your node is registered and (b) whether your 
node is reachable from the outside.

Audio Level Hints
=================

Setting audio levels can be tricky because of the many variables involved. There
are two things that need to be adjusted.

**The audio that you send to the AllStar network** which comes from either (a) your 
radio receiver or (b) your microphone on a radio-less node. This level is displayed
on the "USB RX" line of the level meter on the Home tab. It is important to adjust 
your node to avoid clipping of this audio. A good target is around -6dBFS peak.

**The audio that you receive from the AllStar network** which is sent to either (a)
your radio transmitter or (b) your speaker on a radio-less node. This level is 
displayed on the "USB TX" line of the level meter on the Home tab. It is important
to adjust your system to avoid excessive deviation on a transmitter. 

Use the 55553 parrot to test audio and get feedback on your level. Good receive audio
should peak around -6dB. 

> [!NOTE]
> The terminology can be counter-intuitive to users of radio-less nodes
since they typically think of the audio that comes from their microphone as "transmit" 
audio. Keep in mind that the terms are defined from the perspective of a radio-connected
system. When you key the microphone on a radio-less node the level being displayed
is what is being **received** from the microphone connection.

Speech
======

With **Speech** checked on the configuration page, you hear which nodes connect and disconnect, 
when a connection fails, and when command mode starts and ends. It is off until you check it, and
only you hear it: it isn't sent to the nodes that you are connected to, except that a node that 
gives yours a DTMF command is told what came of it.

- **Announce Connections**: the nodes that connect to yours, or only what follows a DTMF command. "Those, and all nodes behind them" also announces the nodes that come and go farther out, 
  and where: "Node 5 2 3 7 9 0 connected to node 5 0 6 3 1 1". AllStarLink nodes tell each other that, and an amp-hub does 
  if `AMP_LINK_TELEMETRY=ON` is set there. Where nobody says it, you hear which of your own links the node is 
  behind: "Node 5 2 3 7 9 0 connected behind node 5 0 6 3 1 7". What a node already has behind it when it connects isn't 
  announced, a node that leaves is announced after about 10 seconds, and more than three at once are only 
  counted. On a busy network that is a lot of talk. When a node connects to yours or disconnects, those that still wait to be said are dropped.
- **Say Nodes By** is the node number, the call sign, or both. The call sign comes from the 
  AllStarLink node list; a node that isn't in it is said by its number.
- **Read Text Messages** reads what connected nodes send to yours or to everyone (`rpt sendtext` 
  and `rpt sendall` on AllStarLink). It is off until you check it.
- **Lower Speech While Someone Talks**: speech never interrupts the conversation. It is played over
  it, this much quieter (9 dB unless you change it, 0 for no difference).
- **Wait Until Nobody Is Transmitting** holds speech until you and the network have been quiet for a
  second.
- **Voice** has the voices that are installed in Windows: the SAPI 5 ones for 64-bit programs, and 
  the ones that you add under Settings > Time & language > Speech. Narrator's natural voices aren't 
  among them. "Windows' default voice" is the one chosen in the Control Panel under Speech 
  Recognition > Text to Speech.
- The speed is about right in words a minute, but the voices differ. SAPI goes from about 60 to 540.
- **Listen** plays a text in your browser with the voice, speed, pitch and volume that are on the
  page, without sending or saving anything.

Work In Process (Windows)
=========================

_NOTE: I'm not an expert on Windows software distribution so any input will
be appreciated!_

* Create a more sophisticated way to select audio input/output devices.
* Provide instructions for making a Windows Service for people who want to leave
the server running all the time.
* Write the log to a file in a good location.

Asking For Help
===============

I'm happy to take any questions, but keep in mind that I'm not an expert on
Windows administration.

Please **do not** post questions that are specific to the Ampersand Server on the [AllStarLink Community Forum](https://community.allstarlink.org/). That forum
is friendly and is very useful for general AllStarLink questions, but they are
primarily focused on supporting the Asterisk/app_rpt based software.


