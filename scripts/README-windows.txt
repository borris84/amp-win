Ampersand for Windows @VERSION@ (@ARCH@)
========================================

An AllStarLink node on your Windows PC: your microphone and speakers are
the radio, and a web page in your browser is the control panel (with the
PTT button).

To start it, run Ampersand.exe. Windows may ask whether to let it through
the firewall: allow it on private networks (and public ones too if other
nodes are to reach it there). Then open http://localhost:8080 in your
browser.

The settings are kept in amp-win.json in your user folder
(C:\Users\<you>\amp-win.json). Options:

  Ampersand.exe --httpport 8081      Another port for the web page
  Ampersand.exe --httppwd <secret>   A password for the web page
  Ampersand.exe --config <file>      Another settings file
  Ampersand.exe --callnode <node>    Connect to a node right away
  Ampersand.exe --help               All of them

The node uses your PC's default microphone and speakers (Settings > System
> Sound). For other nodes to call in, forward the IAX port (4569 UDP
unless you change it) on your router to this PC.

Ampersand is free software (GNU GPL v3, see LICENSE), from the Ampersand
ASL project by Bruce MacKinnon KC1FSZ: https://github.com/Ampersand-ASL
The noise reduction is RNNoise (see LICENSE-RNNoise.txt).
This build: https://github.com/borris84/amp-win
