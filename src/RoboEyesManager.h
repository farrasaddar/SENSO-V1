#ifndef ROBO_EYES_MANAGER_H
#define ROBO_EYES_MANAGER_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include <FluxGarage_RoboEyes.h>

class RoboEyesManager
{
private:
  Adafruit_SSD1306 &display;
  RoboEyes<Adafruit_SSD1306> roboEyes;
  int buzzerPin;
  int volumeLevel = 3; // Default Max Volume (0 = Mute, 1 = Low, 2 = Mid, 3 = High)

  void playTone(int freq, int duration) {
    if (buzzerPin >= 0 && volumeLevel > 0) {
      // Menyesuaikan durasi nada berdasarkan level volume agar karakter suara berubah
      int adjustedDuration = (duration * volumeLevel) / 3;
      if (adjustedDuration > 0) {
        tone(buzzerPin, freq, adjustedDuration);
      }
    }
  }

public:
  RoboEyesManager(Adafruit_SSD1306 &disp)
      : display(disp), roboEyes(disp), buzzerPin(-1) {}

  void setVolumeLevel(int level) {
    if (level >= 0 && level <= 3) {
      volumeLevel = level;
    }
  }

  int getVolumeLevel() const {
    return volumeLevel;
  }

  void begin(int screenWidth, int screenHeight, int refreshDelay, int bPin = -1)
  {
    buzzerPin = bPin;
    if (buzzerPin >= 0) pinMode(buzzerPin, OUTPUT);
    
    roboEyes.begin(screenWidth, screenHeight, refreshDelay);
    roboEyes.setAutoblinker(OFF);
    roboEyes.setIdleMode(OFF);
    
    setMoodDefault();
  }

  void update()
  {
    roboEyes.update();
  }

  void triggerBlink()
  {
    roboEyes.blink();
  }

  void lookAround()
  {
    setMoodDefault();
    playTone(523, 100);
    roboEyes.setPosition(E);
    roboEyes.update();
    delay(400);

    playTone(659, 100);
    roboEyes.setPosition(W);
    roboEyes.update();
    delay(400);

    playTone(784, 150);
    roboEyes.setPosition(DEFAULT);
    roboEyes.update();
  }

  void setMoodDefault()
  {
    roboEyes.setMood(DEFAULT);
    roboEyes.setWidth(32, 32);
    roboEyes.setHeight(36, 36);
    roboEyes.setBorderradius(8, 8);
    roboEyes.setPosition(DEFAULT);
    roboEyes.setHFlicker(OFF);
    roboEyes.setVFlicker(OFF);
    roboEyes.setSweat(OFF);
    roboEyes.setCuriosity(OFF);
  }

  void setMoodHappy()
  {
    setMoodDefault();
    roboEyes.setMood(HAPPY);
    roboEyes.anim_laugh();
    playTone(784, 150);
  }

  void setMoodAngry()
  {
    setMoodDefault();
    roboEyes.setMood(ANGRY);
    roboEyes.setHFlicker(ON, 2);
    playTone(200, 300);
  }

  void setMoodSleepy()
  {
    setMoodDefault();
    roboEyes.setMood(TIRED);
    roboEyes.setHeight(20, 20);
    playTone(400, 200);
  }

  void setMoodAsleep()
  {
    setMoodDefault();
    roboEyes.setPosition(S);
    roboEyes.setHeight(3, 3);
    roboEyes.setBorderradius(0, 0);
    playTone(300, 300);
  }

  void setMoodScared()
  {
    setMoodDefault();
    roboEyes.setMood(TIRED);
    roboEyes.setSweat(ON);
    roboEyes.setVFlicker(ON, 3);
    roboEyes.setHFlicker(ON, 3);
    playTone(900, 100);
  }

  void setMoodWink()
  {
    setMoodDefault();
    roboEyes.setMood(HAPPY);
    roboEyes.blink(true, false);
    playTone(987, 150);
  }
};

#endif