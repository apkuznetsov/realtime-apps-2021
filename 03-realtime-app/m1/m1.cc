#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <iostream>
#include <mqueue.h>
#include <string>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* Lab 3 (POSIX port), module M1 = process P1: models the physical object
   parameter p=F(t), publishes each value into the named shared memory with
   0.05 s period (timer signal, as in m1_qnx.cc). The shared memory is
   CREATED by M2 before M1 is spawned; M1 only attaches (no O_CREAT/O_TRUNC
   race of the original pair — audit p.19). Signal codes travel in
   sigqueue's si_value via a real-time signal (SIGRTMIN+1): legacy signals
   do not queue, so the two codes sent back-to-back (-10, -11) would
   coalesce into a single pending instance. */

static const int START_TIMER_CODE = -10; // "timer may start"
static const int START_READ_CODE = -11;  // "first value published, reading allowed"

double f(double x)
{
	return 1.5 * (4.8 / x - (log(1.5 * x)) / (4.8 * 4.8));
}

int main(int argc, char *argv[])
{
	if (argc < 2) // the process must be launched by M2 with the shm name
	{
		std::cout << "Incorrect number of arguments" << std::endl;
		return EXIT_FAILURE;
	}

	std::cout << "M1 running" << std::endl;

	pid_t m2pid = getppid();

	int sharedmemid = shm_open(argv[1], O_RDWR, 0);
	if (sharedmemid == -1)
	{
		std::cout << "The error occurred while attaching share memory" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}
	size_t sharedmemLen = 32;

	char *addr = (char *) mmap(0, sharedmemLen, PROT_READ | PROT_WRITE,
			MAP_SHARED, sharedmemid, 0);
	if (addr == MAP_FAILED)
	{
		std::cout << "The error occurred while mapping shared memory" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}

	/* Own 0.05 s tick: SIGEV_SIGNAL + sigwait (QNX SIGEV_SIGNAL_INIT analog).
	   The tick signal is blocked so that sigwait can dequeue it. */
	int tickSigno;
	sigset_t tickSigset;
	sigemptyset(&tickSigset);
	sigaddset(&tickSigset, SIGUSR2);
	sigprocmask(SIG_BLOCK, &tickSigset, NULL);

	struct sigevent tickSigevent;
	tickSigevent.sigev_notify = SIGEV_SIGNAL;
	tickSigevent.sigev_signo = SIGUSR2;

	timer_t tickTimerid;
	if (timer_create(CLOCK_REALTIME, &tickSigevent, &tickTimerid) == -1)
	{
		std::cout << "The error occurred while creating timer" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}

	struct itimerspec tickTimerProps;
	tickTimerProps.it_value.tv_sec = 0;
	tickTimerProps.it_value.tv_nsec = 50000000;		// first notification
	tickTimerProps.it_interval.tv_sec = 0;
	tickTimerProps.it_interval.tv_nsec = 50000000;	// period

	union sigval code;

	double y = 0;
	char pub[32];
	double seconds = 0.0;
	bool readSignalSent = false;

	timer_settime(tickTimerid, 0, &tickTimerProps, NULL);

	code.sival_int = START_TIMER_CODE; // M2 may arm its reading timer
	if (sigqueue(m2pid, SIGRTMIN + 1, code) == -1)
	{
		std::cout << "The error occurred while sending START_TIMER signal" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}

	while (true)
	{
		y = f(seconds);
		/* publish like the original (local buffer + forward copy ending
		   with NUL): snprintf straight into the shm lets glibc put a NUL
		   at the buffer start first — readers then see an empty value */
		snprintf(pub, sizeof pub, "%f", y);
		memcpy(addr, pub, strlen(pub) + 1);

		if (!readSignalSent) // the value for t=0 is in place: reading allowed
		{
			code.sival_int = START_READ_CODE;
			if (sigqueue(m2pid, SIGRTMIN + 1, code) == -1)
			{
				std::cout << "The error occurred while sending READY_TO_START_READ signal" << std::endl;
				std::cout << strerror(errno) << std::endl;
				return EXIT_FAILURE;
			}
			readSignalSent = true;
		}

		sigwait(&tickSigset, &tickSigno); // wait the 0.05 s tick
		seconds += 0.05;
	}

	/* Reached only via SIGKILL from M2's time-over handler (as in the
	   original). */
	munmap(addr, sharedmemLen);
	return EXIT_SUCCESS;
}
