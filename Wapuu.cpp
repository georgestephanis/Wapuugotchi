/*
  Wapuu.cpp - Library for a Wapuu virtual pet.
  Created by George Stephanis, January 16th, 2018.
  License: GPLv3+
*/

#include "Arduino.h"
#include "Wapuu.h"

#define STAGE_DEAD 5

// Age (in ticks) at which each stage begins. Index = stage.
// ponytail: 1 tick = 1 second; tune these once it's on real hardware.
static const int STAGE_AGES[] = { 0, 60, 3600, 14400, 86400 };

static const char* STAGE_NAMES[] = { "Eggpuu", "Newpuu", "Teenpuu", "Wapuu", "Oldpuu", "Deadpuu" };

Wapuu::Wapuu() {
  this->stage = 0;
  this->hunger = 512;
  this->health = 1023;
  this->poops = 0;
  this->age = 0;
}

int Wapuu::evolve() {
  if ( this->stage < STAGE_DEAD ) {
    this->stage++;
  }
  return this->stage;
}

void Wapuu::tick() {
  if ( this->is_dead() ) {
    return;
  }

  this->age++;

  // Grow up when old enough. Oldpuu is the last living stage.
  if ( this->stage < 4 && this->age >= STAGE_AGES[ this->stage + 1 ] ) {
    this->evolve();
  }

  // Eggs just sit there.
  if ( this->stage == 0 ) {
    return;
  }

  int ouchies = 0;

  this->hunger++;
  if ( this->hunger > 1023 ) {
    this->hunger = 1023;
    ouchies++;
  }

  // Only lose health if there's untidied poops.
  ouchies += this->poops;

  // Old age wears you down.
  if ( this->stage == 4 ) {
    ouchies++;
  }

  // Make a poop every 200 ticks?  May need tweaking.
  if ( 0 == this->age % 200 ) {
    this->poops++;
  }

  // Apply all the health dings, or if all is shipshape, heal a point.
  if ( ouchies > 0 ) {
    this->health -= ouchies;
  } else {
    this->health++;
  }

  // Bound checking.
  if ( this->health > 1023 ) {
    this->health = 1023;
  } else if ( this->health <= 0 ) {
    this->health = 0;
    this->stage = STAGE_DEAD;
  }
}

void Wapuu::report() {
  Serial.printf(
      "Stage: %s | Age: %d | Hunger: %d | Health: %d | Poops: %d",
      this->get_stage_name(),
      this->age,
      this->hunger,
      this->health,
      this->poops
    );
  Serial.println();
}

void Wapuu::feed() {
  if ( this->is_dead() || this->stage == 0 ) {
    Serial.println( "Wapuu can't eat right now." );
  } else if ( this->hunger > 100 ) {
    Serial.println( "Feeding Wapuu some food!" );
    this->hunger -= 100;
    this->health += 20;

    if ( this->health > 1023 ) {
      this->health = 1023;
    }
  } else {
    Serial.println( "Wapuu isn't hungry right now." );
  }
}

void Wapuu::clean_poop() {
  if ( this->poops > 0 ) {
    Serial.println( "Scooping the poops!" );
  } else {
    Serial.println( "No poops to scoop." );
  }
  this->poops = 0;
}

bool Wapuu::is_dead() {
  return this->stage == STAGE_DEAD;
}

const char* Wapuu::get_stage_name() {
  return STAGE_NAMES[ this->stage ];
}

int Wapuu::get_stage() {
  return this->stage;
}

int Wapuu::get_age() {
  return this->age;
}

int Wapuu::get_hunger() {
  return this->hunger;
}

int Wapuu::get_health() {
  return this->health;
}

int Wapuu::get_poops() {
  return this->poops;
}
