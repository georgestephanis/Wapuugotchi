/*
  Wapuu.cpp - Library for a Wapuu virtual pet.
  Created by George Stephanis, January 16th, 2018.
  License: GPLv3+
*/

#include "Arduino.h"
#include "Wapuu.h"

// ponytail: 1 tick = 1 second. All tuning lives here; adjust after playtesting.
static const int STAGE_AGES[] = { 0, 60, 3600, 14400, 86400 };  // age each stage starts
static const int NEGLECT_LIMIT = 900;   // ticks of ignored needs = 1 care mistake
static const int GRUMPY_MISTAKES = 3;   // this many mistakes by adulthood = Grumpuu
static const int SICK_ODDS = 900;       // 1-in-N per tick while dirty or starving
static const int MAX = 1023;

static int clamp( int v ) {
  return v < 0 ? 0 : ( v > MAX ? MAX : v );
}

Wapuu::Wapuu() {
  this->stage = EGG;
  this->hunger = 512;
  this->happiness = 768;
  this->health = MAX;
  this->poops = 0;
  this->age = 0;
  this->sick = false;
  this->grumpy = false;
  this->care_mistakes = 0;
  this->neglect_ticks = 0;
  this->friends = 0;
}

int Wapuu::evolve() {
  if ( this->stage < DEAD ) {
    this->stage++;
  }
  if ( this->stage == ADULT ) {
    this->grumpy = this->care_mistakes >= GRUMPY_MISTAKES;
  }
  return this->stage;
}

void Wapuu::tick() {
  if ( this->is_dead() ) {
    return;
  }

  this->age++;

  if ( this->stage < OLD && this->age >= STAGE_AGES[ this->stage + 1 ] ) {
    this->evolve();
  }

  // Eggs just sit there.
  if ( this->stage == EGG ) {
    return;
  }

  int ouchies = 0;

  this->hunger++;
  if ( this->hunger > MAX ) {
    this->hunger = MAX;
    ouchies++;
  }

  if ( this->age % 2 == 0 && --this->happiness < 0 ) {
    this->happiness = 0;
    ouchies++;
  }

  ouchies += this->poops;

  if ( 0 == this->age % 200 ) {
    this->poops++;
  }

  if ( !this->sick && ( this->poops > 0 || this->hunger == MAX ) && random( SICK_ODDS ) == 0 ) {
    this->sick = true;
  }
  if ( this->sick ) {
    ouchies += 2;
  }

  if ( this->stage == OLD ) {
    ouchies++;
  }

  // Ignoring its needs for too long counts against you.
  if ( this->needs_attention() ) {
    if ( ++this->neglect_ticks >= NEGLECT_LIMIT ) {
      this->care_mistakes++;
      this->neglect_ticks = 0;
    }
  } else {
    this->neglect_ticks = 0;
  }

  this->health = clamp( ouchies > 0 ? this->health - ouchies : this->health + 1 );
  if ( this->health == 0 ) {
    this->stage = DEAD;
  }
}

void Wapuu::report() {
  Serial.printf(
      "Stage: %s | Age: %d | Hunger: %d | Happy: %d | Health: %d | Poops: %d | Sick: %d | Mistakes: %d | Friends: %d",
      this->get_stage_name(),
      this->age,
      this->hunger,
      this->happiness,
      this->health,
      this->poops,
      this->sick,
      this->care_mistakes,
      this->friends
    );
  Serial.println();
}

bool Wapuu::feed() {
  if ( this->is_dead() || this->stage == EGG ) {
    Serial.println( "Wapuu can't eat right now." );
    return false;
  }
  if ( this->hunger <= 100 ) {
    Serial.println( "Wapuu isn't hungry right now." );
    return false;
  }
  Serial.println( "Feeding Wapuu some food!" );
  this->hunger -= 100;
  this->health = clamp( this->health + 20 );
  return true;
}

bool Wapuu::clean_poop() {
  if ( this->poops == 0 ) {
    Serial.println( "No poops to scoop." );
    return false;
  }
  Serial.println( "Scooping the poops!" );
  this->poops = 0;
  return true;
}

bool Wapuu::give_medicine() {
  if ( !this->sick ) {
    Serial.println( "Wapuu isn't sick." );
    return false;
  }
  Serial.println( "Wapuu feels better!" );
  this->sick = false;
  return true;
}

void Wapuu::play( bool won ) {
  if ( this->is_dead() || this->stage == EGG ) {
    return;
  }
  this->happiness = clamp( this->happiness + ( won ? 200 : 50 ) );
  this->hunger = clamp( this->hunger + 20 );  // playing works up an appetite
}

void Wapuu::visit( bool other_is_sick ) {
  if ( this->is_dead() || this->stage == EGG ) {
    return;
  }
  this->friends++;
  this->happiness = clamp( this->happiness + 150 );
  if ( other_is_sick && random( 3 ) == 0 ) {
    this->sick = true;
  }
}

bool Wapuu::needs_attention() {
  if ( this->is_dead() || this->stage == EGG ) {
    return false;
  }
  return this->hunger >= 768 || this->poops > 0 || this->sick || this->happiness <= 256;
}

bool Wapuu::is_dead() {
  return this->stage == DEAD;
}

const char* Wapuu::get_stage_name() {
  static const char* names[] = { "Eggpuu", "Newpuu", "Teenpuu", "Wapuu", "Oldpuu", "Deadpuu" };
  if ( this->grumpy && ( this->stage == ADULT || this->stage == OLD ) ) {
    return this->stage == ADULT ? "Grumpuu" : "Oldgrump";
  }
  return names[ this->stage ];
}

int Wapuu::get_stage() { return this->stage; }
int Wapuu::get_age() { return this->age; }
int Wapuu::get_hunger() { return this->hunger; }
int Wapuu::get_happiness() { return this->happiness; }
int Wapuu::get_health() { return this->health; }
int Wapuu::get_poops() { return this->poops; }
bool Wapuu::is_sick() { return this->sick; }
bool Wapuu::is_grumpy() { return this->grumpy; }
int Wapuu::get_care_mistakes() { return this->care_mistakes; }
int Wapuu::get_friends() { return this->friends; }
