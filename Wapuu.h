/*
  Wapuu.h - Library for a Wapuu virtual pet.
  Created by George Stephanis, January 16th, 2018.
  License: GPLv3+

  Plain data + logic, no hardware. Trivially copyable so the sketch can
  save it straight to flash with EEPROM.put().
*/

#ifndef Wapuu_h
#define Wapuu_h

#include "Arduino.h"

enum WapuuStage { EGG, BABY, TEEN, ADULT, OLD, DEAD };

class Wapuu {
  private:
    int stage;      // WapuuStage
    int hunger;     // 0 (full) - 1023 (starving)
    int happiness;  // 0 (miserable) - 1023 (delighted)
    int health;     // 0 (dead) - 1023 (max)
    int poops;
    int age;        // ticks lived
    bool sick;
    bool grumpy;    // adult form, decided by care mistakes at ADULT

    int care_mistakes;
    int neglect_ticks;  // consecutive ticks spent needing attention
    int friends;        // other badges visited

  public:
    Wapuu();

    int evolve();

    // Advance one tick (1 second). Hunger, poops, sickness, aging, etc.
    void tick();

    void report();

    // Care actions. Each returns false if it did nothing.
    bool feed();
    bool clean_poop();
    bool give_medicine();
    void play( bool won );

    // Met another badge's Wapuu. Sickness can spread.
    void visit( bool other_is_sick );

    // Hungry, dirty, sick or sad: the badge should call for help.
    bool needs_attention();

    bool is_dead();
    const char* get_stage_name();

    int get_stage();
    int get_age();
    int get_hunger();
    int get_happiness();
    int get_health();
    int get_poops();
    bool is_sick();
    bool is_grumpy();
    int get_care_mistakes();
    int get_friends();
};

#endif
