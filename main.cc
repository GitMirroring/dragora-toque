/*  Toque - A source builder based on recipes.
    Copyright (C) 2012, 2013, 2014 Antonio Diaz Diaz.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
/*
    Exit status: 0 for a normal exit, 1 for environmental problems
    (file not found, invalid flags, I/O errors, etc), 2 to indicate a
    corrupt or invalid input file, 3 for an internal consistency error
    (eg, bug) which caused toque to panic.
*/

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <fcntl.h>
#include <unistd.h>

#include "arg_parser.h"
#include "toque.h"
#include "rc.h"
#include "recipe.h"


namespace {

const char * const     Program_name = "Toque";
const char * const     program_name = "toque";
const char * const config_file_name = "toquerc";
const char * const     program_year = "2014";
const char * invocation_name = 0;


void show_help()
  {
  std::printf( "%s - A source builder based on recipes.\n", Program_name );
  std::printf( "\nUsage: %s [options] [variables] recipe_names\n", invocation_name );
  std::printf( "  'variables' are definitions in the form 'name=value'.\n"
               "\nOptions:\n"
               "  -h, --help             display this help and exit\n"
               "  -V, --version          output version information and exit\n"
               "  -k, --keep             keep (don't delete) srcdir and destdir\n"
               "  -n, --nopkg            don't create a .tlz package\n"
               "  -N, --no-rcfile        don't read runtime configuration file\n"
               "  -o, --outdir=<dir>     directory where packages are written\n"
               "  -q, --quiet            suppress all messages\n"
               "  -s, --strip=<what>     types of symbols to be stripped from object files\n"
               "  -t, --tmpdir=<dir>     temporary directory for compilation\n"
               "  -v, --verbose          be verbose (a 2nd -v gives more)\n"
               "\nExit status: 0 for a normal exit, 1 for environmental problems (file\n"
               "not found, invalid flags, I/O errors, etc), 2 to indicate a corrupt or\n"
               "invalid input file, 3 for an internal consistency error (eg, bug) which\n"
               "caused toque to panic.\n"
/*               "\nReport bugs to toque-bug@nongnu.org\n"
               "Toque home page: http://www.nongnu.org/toque/toque.html\n"*/ );
  }


void show_version()
  {
  std::printf( "%s %s\n", Program_name, PROGVERSION );
  std::printf( "Copyright (C) %s Antonio Diaz Diaz.\n", program_year );
  std::printf( "License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html>\n"
               "This is free software: you are free to change and redistribute it.\n"
               "There is NO WARRANTY, to the extent permitted by law.\n" );
  }


void internal_error( const char * const msg )
  {
  if( verbosity >= 0 )
    std::fprintf( stderr, "%s: internal error: %s.\n", program_name, msg );
  std::exit( 3 );
  }


bool use_it_anyway( const std::string & name )
  {
  if( !isatty( fileno( stdin ) ) ) return false;
  std::fprintf( stderr, "There are errors in '%s'. Use it anyway (y/N)? ",
                name.c_str() );
  std::fflush( stderr );
  return ( std::tolower( std::fgetc( stdin ) ) == 'y' );
  }


void process_config_file()
  {
  if( verbosity >= 0 ) std::fprintf( stderr, "\n" );
  std::string name;
  const char * p = std::getenv( "HOME" ); if( p ) name = p;
  if( name.size() )
    {
    name += "/."; name += config_file_name;
    const int retval = RC::process_rcfile( name );
    if( retval == 0 || ( retval == 2 && use_it_anyway( name ) ) ) return;
    RC::reset();
    }
  name = SYSCONFDIR; name += '/'; name += config_file_name;
  const int retval = RC::process_rcfile( name );
  if( retval == 0 || ( retval == 2 && use_it_anyway( name ) ) ) return;
  RC::reset();
  if( verbosity >= 0 )
    std::fprintf( stderr, "Couldn't open '%s'\n", name.c_str() );
  }

} // end namespace


int verbosity = 0;
bool no_rcfile = false;


void show_error( const char * const msg, const int errcode,
                 const bool help )
  {
  if( verbosity >= 0 )
    {
    if( msg && msg[0] )
      {
      std::fprintf( stderr, "%s: %s", program_name, msg );
      if( errcode > 0 )
        std::fprintf( stderr, ": %s", std::strerror( errcode ) );
      std::fprintf( stderr, "\n" );
      }
    if( help )
      std::fprintf( stderr, "Try '%s --help' for more information.\n",
                    invocation_name );
    }
  }


std::string to_string( const long num, const unsigned width )
  {
  std::string s;
  long i = std::labs( num );

  do { s += '0' + ( i % 10 ); i /= 10; } while( i > 0 );
  if( num < 0 ) s += '-';
  if( width > s.size() ) s.append( width - s.size(), ' ' );
  std::reverse( s.begin(), s.end() );
  return s;
  }


int main( const int argc, const char * const argv[] )
  {
  invocation_name = argv[0];

  int retval = RC::read_options( argc, argv );
  if( retval )
    {
    if( retval == 'h' ) { show_help(); return 0; }
    if( retval == 'V' ) { show_version(); return 0; }
    return retval;
    }

  try {
    if( !no_rcfile ) process_config_file();
    retval = RC::process_options();
    if( retval ) return retval;

    for( unsigned i = 0; i < RC::recipe_names().size(); ++i )
      {
      if( verbosity >= 1 )
        std::fprintf( stderr, "\nprocessing recipe %d of %d (%s)\n",
                      i + 1, (int)RC::recipe_names().size(),
                      RC::recipe_names()[i].c_str() );
      Recipe recipe( RC::recipe_names()[i].c_str() );
      if( recipe.error() ) { retval = 2; ; break; }
      if( verbosity >= 1 ) recipe.print();
      retval = recipe.execute();
      if( retval ) break;
      }
    }
  catch( Error e ) { show_error( e.msg ); retval = 1; }
  return retval;
  }
