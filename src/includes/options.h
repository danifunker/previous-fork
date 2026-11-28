/*
  Previous - options.h

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.
*/

#ifndef PREV_OPTIONS_H
#define PREV_OPTIONS_H

#include <stdbool.h>

extern bool Opt_ParseParameters(int argc, const char * const argv[]);
extern bool Opt_InitLogging(int argc, const char * const argv[]);

#endif /* PREV_OPTIONS_H */
