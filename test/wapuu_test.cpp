// Run: g++ -std=c++11 -Itest test/wapuu_test.cpp Wapuu.cpp -o /tmp/wt && /tmp/wt
#include <cassert>
#include <cstdio>
#include "../Wapuu.h"

// Tend to every need, but only play once happiness drops below `play_below`.
static void raise( Wapuu& w, int ticks, int play_below ) {
  for ( int i = 0; i < ticks && !w.is_dead(); i++ ) {
    w.tick();
    if ( w.get_hunger() > 600 ) w.feed();
    w.clean_poop();
    w.give_medicine();
    if ( w.get_happiness() < play_below ) w.play( true );
  }
}

int main() {
  srand( 1 );

  Wapuu w;
  for ( int i = 0; i < 59; i++ ) w.tick();
  assert( w.get_stage() == EGG && w.get_hunger() == 512 && w.get_happiness() == 768 );  // eggs are inert
  assert( !w.needs_attention() );

  w.tick();
  assert( w.get_stage() == BABY );

  assert( w.feed() && w.get_hunger() == 413 );

  // A well-loved Wapuu grows into a nice adult.
  raise( w, 14400, 600 );
  assert( w.get_stage() == ADULT && !w.is_grumpy() && w.get_care_mistakes() == 0 );

  // Never played with for its first ~hour (3 care mistakes), then loved: still grumpy.
  Wapuu g;
  raise( g, 3900, -1 );
  assert( g.get_care_mistakes() >= 3 && !g.is_dead() );
  raise( g, 10500, 600 );
  assert( g.get_stage() == ADULT && g.is_grumpy() );

  // Visits cheer it up and count friends.
  int h = w.get_happiness();
  w.visit( false );
  assert( w.get_friends() == 1 && w.get_happiness() > h );

  // Neglect it until it dies, then make sure it stays dead.
  int guard = 0;
  while ( !w.is_dead() && guard++ < 200000 ) w.tick();
  assert( w.is_dead() && w.get_health() == 0 );
  int age = w.get_age();
  w.tick();
  assert( w.get_age() == age );

  w = Wapuu();
  assert( w.get_stage() == EGG && !w.is_dead() );

  puts( "ok" );
}
