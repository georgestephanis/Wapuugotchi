/*
 * Wapuugotchi
 * by George Stephanis
 * https://github.com/georgestephanis/wapuugotchi
 *
 * Buttons: A = previous menu item, B = select, C = next menu item.
 * Over serial (74880 baud) type a/b/c to press buttons, plus:
 *   x = fast-forward 10 minutes, r = new egg, s = save now.
 */

#include <Wire.h>
#include <Bounce2.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <espnow.h>
#include <SFE_MicroOLED.h>

#include "Wapuu.h"
#include "Sprites.h"
#include "SimpleTimer.h"

#define PIN_RESET 255
#define DC_JUMPER 0
#define PIN_A D7
#define PIN_B D6
#define PIN_C D5
#define PIN_SPEAKER D8

#define SAVE_MAGIC 0x57505532  // "WPU2"; bump when Wapuu's fields change
#define SAVE_EVERY 600         // ticks between autosaves
#define PAL_TIMEOUT 15000      // ms before a badge stops counting as nearby
#define REVISIT_AFTER 1800000  // ms before the same badge counts as a new visit

MicroOLED oled( PIN_RESET, DC_JUMPER );
Bounce bounce_a, bounce_b, bounce_c;
SimpleTimer timer;
Wapuu wapuu;

const char* MENU[] = { "Feed", "Play", "Clean", "Meds", "Stats" };
const int MENU_LEN = 5;
int menu = 0;

char serial_button = 0;

// The Arduino IDE generates these; declared here so other compilers (the web build) work too.
void read_serial();
void show_wapuu();

/* ---------- Sound ---------- */

void beep( int freq, int ms ) {
  tone( PIN_SPEAKER, freq, ms );
}

void chirp() {
  beep( 1760, 80 );
  delay( 100 );
  beep( 2093, 120 );
}

/* ---------- Saving ---------- */

struct SaveData {
  uint32_t magic;
  Wapuu wapuu;
};

void save() {
  SaveData d = { SAVE_MAGIC, wapuu };
  EEPROM.put( 0, d );
  EEPROM.commit();
  Serial.println( "Saved." );
}

void load() {
  SaveData d;
  EEPROM.get( 0, d );
  if ( d.magic == SAVE_MAGIC ) {
    wapuu = d.wapuu;
    Serial.println( "Loaded saved Wapuu." );
  } else {
    Serial.println( "No save found, starting a new egg." );
  }
}

/* ---------- Buttons ---------- */

// Returns 'a', 'b', 'c' for a fresh press (physical or typed), else 0.
char read_button() {
  bounce_a.update();
  bounce_b.update();
  bounce_c.update();

  char b = 0;
  if ( bounce_a.fell() ) b = 'a';
  if ( bounce_b.fell() ) b = 'b';
  if ( bounce_c.fell() ) b = 'c';
  if ( serial_button ) {
    b = serial_button;
    serial_button = 0;
  }
  if ( b ) {
    beep( 880, 30 );
  }
  return b;
}

char wait_button() {
  char b;
  while ( !( b = read_button() ) ) {
    read_serial();
    delay( 10 );
  }
  return b;
}

/* ---------- Screen ---------- */

void print_line( int line, String text ) {
  oled.setCursor( 0, line * oled.getFontHeight() );
  oled.print( text );
}

// Center and print a small title, hold it, then clear.
void printTitle( String title, int font ) {
  oled.clear( PAGE );
  oled.setFontType( font );
  oled.setCursor( oled.getLCDWidth() / 2 - oled.getFontWidth() * title.length() / 2,
                  oled.getLCDHeight() / 2 - oled.getFontHeight() / 2 );
  oled.print( title );
  oled.display();
  Serial.println( "[screen] " + title );
  delay( 1500 );
  oled.clear( PAGE );
  oled.setFontType( 0 );
}

/* ---------- Social (ESP-NOW) ---------- */

struct Beacon {
  uint32_t magic;
  uint8_t stage;
  uint8_t sick;
};

struct Pal {
  uint8_t mac[6];
  unsigned long seen;
  unsigned long visited;
};

uint8_t BROADCAST[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
Pal pals[8];  // ponytail: fixed table, oldest gets overwritten; plenty for a meetup

// Filled in by the radio callback, handled in loop().
volatile bool beacon_waiting = false;
uint8_t beacon_mac[6];
Beacon beacon;

void on_receive( uint8_t* mac, uint8_t* data, uint8_t len ) {
  if ( beacon_waiting || len != sizeof( Beacon ) ) return;
  memcpy( &beacon, data, len );
  if ( beacon.magic != SAVE_MAGIC ) return;
  memcpy( beacon_mac, mac, 6 );
  beacon_waiting = true;
}

void send_beacon() {
  Beacon b = { SAVE_MAGIC, (uint8_t) wapuu.get_stage(), wapuu.is_sick() };
  esp_now_send( BROADCAST, (uint8_t*) &b, sizeof( b ) );
}

void setup_radio() {
  WiFi.mode( WIFI_STA );
  WiFi.disconnect();
  wifi_set_channel( 1 );
  if ( esp_now_init() != 0 ) {
    Serial.println( "ESP-NOW init failed; no social features." );
    return;
  }
  esp_now_set_self_role( ESP_NOW_ROLE_COMBO );
  esp_now_add_peer( BROADCAST, ESP_NOW_ROLE_COMBO, 1, NULL, 0 );
  esp_now_register_recv_cb( on_receive );
  timer.setInterval( 5000, send_beacon );
}

void handle_beacon() {
  if ( !beacon_waiting ) return;

  Pal* pal = &pals[0];
  for ( Pal& p : pals ) {
    if ( memcmp( p.mac, beacon_mac, 6 ) == 0 ) { pal = &p; break; }
    if ( p.seen < pal->seen ) pal = &p;  // remember the stalest slot in case it's new
  }
  if ( memcmp( pal->mac, beacon_mac, 6 ) != 0 ) {
    memcpy( pal->mac, beacon_mac, 6 );
    pal->visited = 0;
  }
  pal->seen = millis();

  bool other_sick = beacon.sick;
  int other_stage = beacon.stage;
  beacon_waiting = false;

  if ( other_stage != EGG && other_stage != DEAD && wapuu.get_stage() != EGG && !wapuu.is_dead()
       && ( pal->visited == 0 || millis() - pal->visited > REVISIT_AFTER ) ) {
    pal->visited = millis();
    wapuu.visit( other_sick );
    Serial.printf( "Visit from %02X:%02X:%02X:%02X:%02X:%02X\n",
                   beacon_mac[0], beacon_mac[1], beacon_mac[2], beacon_mac[3], beacon_mac[4], beacon_mac[5] );
    chirp();
    printTitle( "New pal!", 0 );
    save();
    show_wapuu();
  }
}

int pals_nearby() {
  int n = 0;
  for ( Pal& p : pals ) {
    if ( p.seen && millis() - p.seen < PAL_TIMEOUT ) n++;
  }
  return n;
}

/* ---------- Game ---------- */

#define SPRITE_ROWS(s) ( sizeof( s ) / sizeof( s[0] ) )

void draw_sprite( const char* const* rows, int h, int x0, int y0, bool flip_x, bool flip_y ) {
  int w = strlen( rows[0] );
  for ( int y = 0; y < h; y++ ) {
    for ( int x = 0; x < w; x++ ) {
      if ( rows[ flip_y ? h - 1 - y : y ][ flip_x ? w - 1 - x : x ] == '#' ) {
        oled.pixel( x0 + x, y0 + y );
      }
    }
  }
}

// Little labelled bar: one letter, then a box filled to value/1023.
void draw_bar( int y, char label, int value ) {
  oled.setCursor( 38, y );
  oled.write( label );
  oled.rect( 45, y + 1, 19, 5 );
  oled.rectFill( 46, y + 2, value * 17 / 1023, 3 );
}

void show_wapuu() {
  oled.clear( PAGE );
  oled.setFontType( 0 );

  // Top bar: attention flag, current menu item, nearby pals.
  oled.setCursor( 0, 0 );
  oled.print( wapuu.needs_attention() ? "!" : " " );
  oled.print( wapuu.is_dead() ? "B:egg" : MENU[ menu ] );
  int near = pals_nearby();
  if ( near ) {
    oled.setCursor( 52, 0 );
    oled.print( "*" + String( near ) );
  }
  oled.line( 0, 9, 64, 9 );

  if ( wapuu.get_stage() == EGG ) {
    // Wobble the egg side to side each second.
    draw_sprite( EGG_SPRITE, SPRITE_ROWS( EGG_SPRITE ), 20 + wapuu.get_age() % 2, 18, false, false );
  } else {
    // Dead Wapuu lies belly-up; otherwise it faces a new way now and then.
    bool flip = !wapuu.is_dead() && ( wapuu.get_age() / 7 ) % 3 == 0;
    draw_sprite( WAPUU_SPRITE, SPRITE_ROWS( WAPUU_SPRITE ), 0, 10, flip, wapuu.is_dead() );
  }

  if ( wapuu.get_stage() != EGG && !wapuu.is_dead() ) {
    draw_bar( 11, 'F', 1023 - wapuu.get_hunger() );
    draw_bar( 19, 'J', wapuu.get_happiness() );
    draw_bar( 27, 'H', wapuu.get_health() );
    oled.setCursor( 38, 36 );
    if ( wapuu.get_poops() ) oled.print( "P" + String( wapuu.get_poops() ) );
    if ( wapuu.is_sick() ) oled.print( "+" );
  }

  oled.display();
}

void show_stats() {
  oled.clear( PAGE );
  int mins = wapuu.get_age() / 60;
  print_line( 0, wapuu.get_stage_name() );
  print_line( 1, "Age " + ( mins < 120 ? String( mins ) + "m" : String( mins / 60 ) + "h" ) );
  print_line( 2, "Oops " + String( wapuu.get_care_mistakes() ) );
  print_line( 3, "Pals " + String( wapuu.get_friends() ) );
  print_line( 4, "Near " + String( pals_nearby() ) );
  oled.display();
  wapuu.report();
  delay( 3000 );
}

// Guess which way Wapuu will look. Best of 5.
void play_game() {
  int wins = 0;
  for ( int round = 1; round <= 5; round++ ) {
    oled.clear( PAGE );
    print_line( 0, "Round " + String( round ) );
    print_line( 2, "Which way?" );
    print_line( 4, "A:L    C:R" );
    oled.display();
    Serial.println( "[game] Round " + String( round ) + ": a = left, c = right" );

    char guess;
    while ( ( guess = wait_button() ) == 'b' ) {}
    bool right = random( 2 );
    bool won = ( guess == 'c' ) == right;
    wins += won;

    oled.clear( PAGE );
    draw_sprite( WAPUU_SPRITE, SPRITE_ROWS( WAPUU_SPRITE ), 14, 10, right, false );
    oled.display();
    beep( won ? 1568 : 196, 150 );
    delay( 800 );
    printTitle( won ? "Yay!" : ( right ? "Right..." : "Left..." ), 0 );
  }
  bool won = wins >= 3;
  wapuu.play( won );
  printTitle( String( wins ) + "/5 " + ( won ? "Win!" : "Aww" ), 0 );
}

void do_menu() {
  bool ok = true;
  switch ( menu ) {
    case 0: ok = wapuu.feed(); if ( ok ) printTitle( "Nom nom", 0 ); break;
    case 1: play_game(); break;
    case 2: ok = wapuu.clean_poop(); if ( ok ) printTitle( "Clean!", 0 ); break;
    case 3: ok = wapuu.give_medicine(); if ( ok ) printTitle( "Better!", 0 ); break;
    case 4: show_stats(); break;
  }
  if ( !ok ) {
    beep( 196, 200 );
    printTitle( "Nope", 0 );
  }
  wapuu.report();
}

bool was_needy = false;

void WapuuTick() {
  int stage = wapuu.get_stage();
  wapuu.tick();

  if ( wapuu.get_stage() != stage ) {
    // Sad low tone for death, happy chirp for growing up.
    if ( wapuu.is_dead() ) beep( 220, 800 ); else chirp();
    printTitle( wapuu.get_stage_name(), 0 );
    save();
  }

  // Call for attention when something's wrong, and every 5 minutes until it's fixed.
  bool needy = wapuu.needs_attention();
  if ( needy && ( !was_needy || wapuu.get_age() % 300 == 0 ) ) {
    beep( 1318, 100 ); delay( 150 ); beep( 1318, 100 );
  }
  was_needy = needy;

  if ( wapuu.get_age() % SAVE_EVERY == 0 ) save();
  if ( wapuu.get_age() % 10 == 0 ) wapuu.report();

  show_wapuu();
}

void read_serial() {
  while ( Serial.available() ) {
    char c = Serial.read();
    if ( c == 'a' || c == 'b' || c == 'c' ) {
      serial_button = c;
    } else if ( c == 'x' ) {
      Serial.println( "Fast-forwarding 10 minutes..." );
      for ( int i = 0; i < 600; i++ ) {
        int stage = wapuu.get_stage();
        wapuu.tick();
        if ( wapuu.get_stage() != stage ) Serial.println( String( "Became " ) + wapuu.get_stage_name() );
        yield();
      }
      wapuu.report();
    } else if ( c == 'r' ) {
      wapuu = Wapuu();
      save();
    } else if ( c == 's' ) {
      save();
    }
  }
}

void setup() {
  Serial.begin( 74880 );
  Serial.println();
  Serial.println( "Wapuugotchi! Mac Address: " + WiFi.macAddress() );

  EEPROM.begin( sizeof( SaveData ) );
  load();

  oled.begin();
  oled.clear( ALL );
  oled.display();

  pinMode( PIN_A, INPUT_PULLUP );
  bounce_a.attach( PIN_A );
  bounce_a.interval( 5 );
  pinMode( PIN_B, INPUT_PULLUP );
  bounce_b.attach( PIN_B );
  bounce_b.interval( 5 );
  pinMode( PIN_C, INPUT_PULLUP );
  bounce_c.attach( PIN_C );
  bounce_c.interval( 5 );

  randomSeed( RANDOM_REG32 );
  setup_radio();
  timer.setInterval( 1000, WapuuTick );
  wapuu.report();
  show_wapuu();
}

void loop() {
  timer.run();
  read_serial();
  handle_beacon();

  char b = read_button();
  if ( b == 'b' && wapuu.is_dead() ) {
    wapuu = Wapuu();
    printTitle( "New egg!", 0 );
    save();
  } else if ( b == 'a' ) {
    menu = ( menu + MENU_LEN - 1 ) % MENU_LEN;
    Serial.println( String( "[menu] " ) + MENU[ menu ] );
  } else if ( b == 'c' ) {
    menu = ( menu + 1 ) % MENU_LEN;
    Serial.println( String( "[menu] " ) + MENU[ menu ] );
  } else if ( b == 'b' ) {
    do_menu();
    save();
  }
  if ( b ) show_wapuu();
}
