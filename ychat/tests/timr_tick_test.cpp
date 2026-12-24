// Regression test for timr::tick(): a tick that the event loop delivers late
// must still do the work of every minute boundary it skipped, exactly once.
//
// Compiles the real timr.cpp against the fakes below, so it needs no server, no
// database and no waiting. Run it with "make -C tests" from ychat/.

#include <cstdlib>
#include <ctime>
#include <vector>

#define WRAP_H // keep the real wrap.h (chat, sockets, database) out
#include "../src/tool/tool.h"

// Stands in for all singletons behind wrap:: and counts the periodic work.
struct fakes
{
  int i_sweeps, i_pings, i_ipcache, i_garbage;

  string get_elem( string ) { return "0"; }
  void check_timeout( int* ) { ++i_sweeps; }
  void msg_post( string* ) { ++i_pings; }
  void clean_ipcache() { ++i_ipcache; }
  void remove_garbage() { ++i_garbage; }
  void update_rusage_history() {}
  void check_data_con_timeout() {}
};

static fakes work;

struct wrap
{
  static fakes *CONF, *CHAT, *SOCK, *GCOL, *STAT, *DATA;
  static void system_message( string ) {}
};

fakes *wrap::CONF = &work, *wrap::CHAT = &work, *wrap::SOCK = &work,
      *wrap::GCOL = &work, *wrap::STAT = &work, *wrap::DATA = &work;

string tool::int2string( int i_int ) { return to_string( i_int ); }
int tool::string2int( string s_digit ) { return atoi( s_digit.c_str() ); }

// Replaces libc's time(), so that timr.cpp sees the simulated clock.
static time_t clock_fake;

extern "C" time_t
time( time_t *p_clock ) noexcept
{
  if ( p_clock != NULL )
    *p_clock = clock_fake;
  return clock_fake;
}

#include "../src/time/timr.cpp"

// 2026-12-24 in the test's time zone, UTC+5:30. Its hours start at half past in
// UTC, so the hourly work only passes if it follows the local clock.
static time_t
at( int i_hour, int i_min, int i_sec )
{
  return 20811 * 86400L - 19800 + i_hour * 3600 + i_min * 60 + i_sec;
}

static int i_failed = 0;

// Creates the timer at the first of the given times, ticks at the others and
// compares how often the per-minute, ten-minute and hourly work was done.
static void
check( const char *c_name, vector<time_t> vec_times, int i_minute, int i_ten, int i_hour )
{
  work = fakes();
  clock_fake = vec_times[0];
  timr timer;

  for ( size_t i = 1; i < vec_times.size(); ++i )
  {
    clock_fake = vec_times[i];
    timer.tick();
  }

  bool b_ok = work.i_sweeps == i_minute && work.i_pings == i_minute
              && work.i_ipcache == i_ten && work.i_garbage == i_hour;
  if ( ! b_ok )
    ++i_failed;

  cout << ( b_ok ? "ok   " : "FAIL " ) << c_name << ": sweeps/pings/ipcache/garbage "
       << work.i_sweeps << "/" << work.i_pings << "/" << work.i_ipcache << "/" << work.i_garbage
       << ", want " << i_minute << "/" << i_minute << "/" << i_ten << "/" << i_hour << endl;
}

int
main()
{
  setenv( "TZ", "TST-5:30", 1 );

  check( "late tick skips 12:10:00", { at(12,9,58), at(12,9,59), at(12,10,1) }, 1, 1, 0 );
  check( "late tick skips 13:00:00", { at(12,59,58), at(12,59,59), at(13,0,2) }, 1, 1, 1 );
  check( "late tick skips 12:00 to 13:00", { at(11,59,58), at(11,59,59), at(13,0,1) }, 61, 7, 2 );
  check( "late first tick", { at(12,9,59), at(12,10,1) }, 1, 1, 0 );

  // Nothing may run twice, or without a boundary.
  check( "punctual ticks", { at(12,9,58), at(12,9,59), at(12,10,0), at(12,10,1) }, 1, 1, 0 );
  check( "two ticks within 12:10:00", { at(12,9,59), at(12,10,0), at(12,10,0) }, 1, 1, 0 );
  check( "late tick within a minute", { at(12,10,0), at(12,10,1), at(12,10,59) }, 0, 0, 0 );

  // Setting the clock must neither pause the work nor replay years of it.
  check( "clock set back an hour", { at(12,10,30), at(11,10,30), at(11,11,0) }, 1, 0, 0 );
  check( "clock set from 1970", { 1, at(12,10,30) }, 1440, 144, 24 );

  return i_failed == 0 ? 0 : 1;
}
