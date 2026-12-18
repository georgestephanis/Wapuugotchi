// Run: g++ -std=c++11 -Itest test/wapuu_test.cpp Wapuu.cpp -o /tmp/wt && /tmp/wt
#include <cassert>
#include <cstdio>
#include "../Wapuu.h"

int main() {
  Wapuu w;
  for ( int i = 0; i < 59; i++ ) w.tick();
  assert( w.get_stage() == 0 && w.get_hunger() == 512 );  // eggs don't get hungry

  w.tick();
  assert( w.get_stage() == 1 );  // hatched at 60

  w.feed();
  assert( w.get_hunger() == 413 );

  // Neglect it until it dies, then make sure it stays dead.
  int guard = 0;
  while ( !w.is_dead() && guard++ < 200000 ) w.tick();
  assert( w.is_dead() && w.get_health() == 0 );
  int age = w.get_age();
  w.tick();
  assert( w.get_age() == age );

  w = Wapuu();
  assert( w.get_stage() == 0 && !w.is_dead() );

  puts( "ok" );
}
