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

namespace RC {

struct Options			// Global toque options
  {
  bool keep;

  Options()
    :
    keep( false ) {}

  void reset() { *this = Options(); }
  };


const Options & toque_options();
const std::vector< std::string > & recipe_names();

     // Returns true if 'name' is defined (even to the empty string).
bool get_value( const std::string & name, std::string & value,
                const Symbol_table * const symbol_tablep );

    // Returns 0 for success, 1 for file not found, 2 for syntax error.
int process_rcfile( const std::string & name );

    // Returns 0 if success, 1 if invalid option, 2 if a file can't be read.
int process_options();

int read_options( const int argc, const char * const argv[] );

void reset();

} // end namespace RC
