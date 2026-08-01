#ifndef EXAMPLES_C_GNUPLOT_H
#define EXAMPLES_C_GNUPLOT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>

#if defined(_WIN32)
#define GNUPLOT_POPEN _popen
#define GNUPLOT_PCLOSE _pclose
#ifndef GNUPLOT_CMD
#define GNUPLOT_CMD "\"C:\\Program Files\\gnuplot\\bin\\gnuplot.exe\" -persist"
#endif
#else
#define GNUPLOT_POPEN popen
#define GNUPLOT_PCLOSE pclose
#ifndef GNUPLOT_CMD
#define GNUPLOT_CMD "gnuplot -persist"
#endif
#endif

/* Opens a pipe to gnuplot and issues the boilerplate every example shares
 * (window size, title, grid, legend placement). Prints an error and returns
 * NULL if gnuplot could not be launched - see GNUPLOT_CMD above to point it
 * at a different install. */
static FILE *gnuplot_open(const char *title) {
  FILE *gp = GNUPLOT_POPEN(GNUPLOT_CMD, "w");
  if (!gp) {
    fprintf(stderr, "Could not launch gnuplot (tried: %s)\n", GNUPLOT_CMD);
    return NULL;
  }
  /* noenhanced: without it, gnuplot's default "enhanced text" mode treats
   * '_' as a subscript trigger, mangling any title containing one (e.g.
   * "PID_RelayOutput" renders as "PID" with a subscript "RelayOutput"). */
  fprintf(gp, "set term wxt size 900,600 noenhanced\n");
  fprintf(gp, "set title '%s'\n", title);
  fprintf(gp, "set xlabel 'step'\n");
  fprintf(gp, "set ylabel 'value'\n");
  fprintf(gp, "set grid\n");
  fprintf(gp, "set key outside right top\n");
  return gp;
}

#ifdef __cplusplus
}
#endif

#endif /* EXAMPLES_C_GNUPLOT_H */
