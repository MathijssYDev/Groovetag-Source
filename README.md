# GrooveTag Music Player
GrooveTag is a ESP-32 Dev Module based design. It serves as a physical control interface while also supporting music streaming. The GrooveTag has the ability to change the music based on codes programed on nfc NTAG's placed ontop of the reader.

### What does the GrooveTag feature
| Type   |  |
| --------- | :-------: |
| MCU    |    ESP32    |
| Interface |    Encoder (with press), RFID-RC522 module    |
| Audio |    MAX98357 (D-class I2S amplifier)    |
| Feedback |    5v Stepper Motor, Pixel RGB led strip    |


### What does the GrooveTag support?
| Direct Control interface   | Supported |
| --------- | :-------: |
| Spotify    |    Yes    |
| Music Assistant |    Yes    |
| Bluetooth |    Yes    |

| Streaming   | Supported |
| --------- | :-------: |
| HTTP    |    Yes    |
| Bluetooth |    Yes    |

## How to use
To use the GrooveTag, power the device via the USB-C port.

Continue to setup the device and set preferences by entering the Accesspoint by pressing the encoder 4 times. If the DNS server doesn't present a screen directly after connecting, search for the address `192.168.1.4:80` in the web browser.

| Encoder   | Function |
| --------- | :-------: |
| 1 Click    |    Pause/ Unpause    |
| 2 Click's |    Next    |
| 3 Click's |    Previous    |
| 4 Click's |    Host Accesspoint (WiFi) for config    |
| hold |    Poweroff/Poweron    |