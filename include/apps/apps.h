/** Entrypoints into programs of the system */

#ifndef _APPS_H_
#define _APPS_H_

#define EXIT_SUCCESS 0

/** The entrypoint of the helloworld program */
int helloworld_main(int argc, char **argv);

/** The entrypoint of the echo program, which prints its arguments */
int echo_main(int argc, char **argv);

/** The entrypoint of the crash program, which breaks a rule on purpose to show how sos stops it */
int crash_main(int argc, char **argv);

/** The entrypoint of the memtest program, which checks that nothing else changes its memory */
int memtest_main(int argc, char **argv);

/** The entrypoint of the spin program, which never ends */
int spin_main(int argc, char **argv);

/** The entrypoint of the uptime program, which prints how long ago sos started */
int uptime_main(int argc, char **argv);

#endif