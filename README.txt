ESP32 LYRICS PLAYER WITH 2.8 INCH TFT AND MAX98357A
===================================================

WHAT IT DOES
You choose a song or video on your mobile or laptop. The TFT shows the
lyrics in time with the music, on a background that moves with the sound.
The speaker plays the song through the MAX98357A.

HOW IT WORKS
The ESP32 makes its own Wi-Fi and a web page. The browser draws the
background and lyrics and sends them to the ESP32 with the sound. Because
the browser draws the letters, Tamil, Hindi, English and other languages
work if your mobile or laptop can show them.

IN THIS FOLDER
  ESP32_Lyrics_Player   Arduino sketch (no extra libraries needed)
  Lyrics_Maker          Optional laptop tool that listens to a song and
                        writes the lyrics file for you


STEP 1: WIRING (same as the earlier video and audio project)
Unplug USB before connecting or changing wires.

  TFT pin       ESP32 pin
  ---------     ---------
  VCC           3.3V  (check the voltage printed on your display)
  GND           GND
  CS            GPIO 15
  RESET         GPIO 4
  DC (or RS)    GPIO 2
  SDI (MOSI)    GPIO 23
  SCK           GPIO 18
  LED           3.3V
  SDO (MISO)    GPIO 19

  MAX98357A     ESP32 pin
  ---------     ---------
  VIN           5V (also marked VIN)
  GND           GND
  BCLK          GPIO 26
  LRC           GPIO 25
  DIN           GPIO 22
  GAIN, SD      leave unconnected

  Speaker (4 or 8 ohm): to + and - on the MAX98357A.
  Never connect a speaker wire to GND. It can damage the amplifier.


STEP 2: UPLOAD
1. In Arduino IDE, install "esp32 by Espressif Systems" in Boards
   Manager and choose the board "ESP32 Dev Module" and your port.
2. Extract the zip and open ESP32_Lyrics_Player/ESP32_Lyrics_Player.ino
   Keep audio.h, font.h and webpage.h in the same folder.
3. Click Upload. If it stops at "Connecting....", hold the BOOT button.
4. You should see four colour bars, hear two tones, and then see the
   Wi-Fi details on the TFT.


STEP 3: PLAY A SONG
1. Connect to the Wi-Fi "ESP32-TFT", password 12345678.
   Stay connected if it says "no internet", and turn off mobile data.
2. Open http://192.168.4.1 in the browser (http, not https).
3. Tap "Choose a song or video". MP3 and MP4 work best.
4. Add the lyrics in one of the ways below.
The page shows a preview of what is on the TFT.


STEP 4: ADD THE LYRICS (choose one way)

A) The MP3 already contains lyrics
   They are loaded by themselves.

B) You have a lyrics file
   Tap "Add a lyrics file". LRC and SRT files contain the times. With an
   LRC file that has word times, each word changes colour as it is sung.

C) You have only the words
   1. Paste them into the box, one line per row.
   2. Tap "Match to the song". The song starts from the beginning.
   3. Tap "Line starts now" at the moment each line begins.
   4. Tap "Save lyrics file" to keep the result for next time.

D) You have nothing: let the laptop listen to the song
   Do this while connected to your NORMAL internet, not ESP32-TFT.
   1. Install Python 3 from python.org (on Windows, tick "Add to PATH").
   2. Open a terminal in the Lyrics_Maker folder and run:
         pip install -r requirements.txt
   3. Copy the song into that folder and run:
         python make_lyrics.py song.mp3
      For Tamil:   python make_lyrics.py song.mp3 --language ta
      For Hindi:   python make_lyrics.py song.mp3 --language hi
   4. It creates song.lrc. Use it as in B.
   Speech recognition makes mistakes with singing, loud music and some
   languages. Correct the words in the box on the page. "--model medium"
   is usually more accurate, but slower and a larger download.

If the lyrics are a little early or late, move "Lyrics earlier / later".


STEP 5: CHANGE THE BACKGROUND
  Automatic         The video, the album cover from the MP3, or a moving
                    pattern with colours chosen from the song title
  Waves, Equaliser, Stars, Glow
                    Patterns that move with the music
  Use my own photo  Any picture from your device
  Colours           Change the pattern colours and the lyrics colour


PROBLEMS

No lyrics appear
  Check that the box contains lyrics and that their times fit the song.

"These lyrics have no times"
  Use "Match to the song", or add an LRC or SRT file.

No sound
  Tap the page once and raise "Speaker volume". Then try "Sound test". If
  the test is silent, check VIN 5V, BCLK 26, LRC 25, DIN 22 and GND.

Sound breaks up
  Move closer to the ESP32 and keep the page open and the screen on.

ESP32 restarts when the sound is loud
  The power is weak. Lower the volume or use a better USB cable or port.

White or dark TFT
  Check the wiring. If the back of the display says ST7789, change
  DISPLAY_IS_ILI9341 from 1 to 0 in the sketch.

Wrong colours, upside down or mirrored
  Use the buttons under "Test and fix".

The page does not open
  Check that you are on the ESP32-TFT Wi-Fi and mobile data is off.
