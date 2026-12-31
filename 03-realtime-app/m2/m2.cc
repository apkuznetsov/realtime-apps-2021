#include <cerrno>
#include <climits>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <libgen.h>
#include <stdio.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* Lab 3 (POSIX port), module M2 = process P2: the real-time monitor.
   Creates the named shared memory (the original also fixed: M2 creates it
   before spawning M1 — audit p.19), spawns P1 (module m1), then samples the
   shared value with 0.2 s period (POSIX timer + sigwaitinfo instead of the
   QNX channel pulse) and appends "<p>\t<t>\n" trend lines. At t=57 s the
   time-over notification thread closes the file, removes the shm object and
   terminates both processes, as in m2_qnx.cc. */

static const int START_TIMER_CODE = -10;
static const int START_READ_CODE = -11;
static const char *SHM_NAME = "/sharemap";
static const double T_END = 57.0;
static const double SAMPLE_PERIOD = 0.2;

static FILE *trendFile;
static char *shmAddr = nullptr;
static size_t shmLen = 32;
static volatile sig_atomic_t timeOverActive = 0;

void terminateApp(union sigval arg)
{
	if (timeOverActive) // the original "immediately terminate everything"
		return;
	timeOverActive = 1;

	std::cout << "Terminate all processes" << std::endl;

	fflush(trendFile);
	fclose(trendFile);

	shm_unlink(SHM_NAME); // remove the named object before exiting

	kill(arg.sival_int, SIGKILL);	// kill M1
	kill(getpid(), SIGKILL);		// kill M2
}

void writeToTrendFile(const char *y, double x)
{
	fprintf(trendFile, "%s\t%f\n", y, x);
}

int main()
{
	std::cout << "M2 running" << std::endl;

	/* Control codes arrive as queued SIGRTMIN+1 (real-time signals do
	   not coalesce, unlike legacy SIGUSR1), the tick as SIGUSR2; block
	   both so sigwaitinfo() dequeues everything deterministically. */
	sigset_t waitSet;
	sigemptyset(&waitSet);
	sigaddset(&waitSet, SIGRTMIN + 1);
	sigaddset(&waitSet, SIGUSR2);
	sigprocmask(SIG_BLOCK, &waitSet, NULL);

	/* --- create the named memory (creator role, before spawning M1) --- */
	int sharedmemid = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0600);
	if (sharedmemid == -1)
	{
		std::cout << "The error occurred while creating share memory" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}
	if (ftruncate(sharedmemid, shmLen) == -1)
	{
		std::cout << "The error occurred while sizing share memory" << std::endl;
		return EXIT_FAILURE;
	}

	char *addr = (char *) mmap(0, shmLen, PROT_READ | PROT_WRITE, MAP_SHARED,
			sharedmemid, 0);
	if (addr == MAP_FAILED)
	{
		std::cout << "The error occurred while mapping shared memory" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}
	shmAddr = addr;

	/* --- spawn M1 next to this binary (dirname(argv[0]) analog of spawnl) --- */
	char self[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
	if (n <= 0)
	{
		std::cout << "The error occurred while resolving own path" << std::endl;
		return EXIT_FAILURE;
	}
	self[n] = '\0';
	std::string m1path = std::string(dirname(self)) + "/m1";

	pid_t m1pid = fork();
	if (m1pid == 0)
	{
		char *argv[] = { (char *) m1path.c_str(), (char *) SHM_NAME, nullptr };
		execv(m1path.c_str(), argv);
		_exit(127);
	}
	if (m1pid <= 0)
	{
		std::cout << "The error occurred while starting new process" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}

	/* --- sampling timer: 0.2 s SIGUSR2 (replaces the QNX pulse) --- */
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
	tickTimerProps.it_value.tv_nsec = (__syscall_slong_t) (SAMPLE_PERIOD * 1e9);
	tickTimerProps.it_interval.tv_sec = 0;
	tickTimerProps.it_interval.tv_nsec = (__syscall_slong_t) (SAMPLE_PERIOD * 1e9);

	/* --- time-over notification: thread, as in the original (T=57 s) --- */
	union sigval termVal;
	termVal.sival_int = m1pid;

	struct sigevent timeoverEvent;
	timeoverEvent.sigev_notify = SIGEV_THREAD;
	timeoverEvent.sigev_notify_function = terminateApp;
	timeoverEvent.sigev_value = termVal;
	timeoverEvent.sigev_notify_attributes = NULL;

	timer_t timeoverTimerid;
	if (timer_create(CLOCK_REALTIME, &timeoverEvent, &timeoverTimerid) == -1)
	{
		std::cout << "The error occurred while creating timer." << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}

	struct itimerspec timeoverTimerProps;
	timeoverTimerProps.it_value.tv_sec = (time_t) T_END;	// fires at T
	timeoverTimerProps.it_value.tv_nsec = 0;
	timeoverTimerProps.it_interval.tv_sec = 0;
	timeoverTimerProps.it_interval.tv_nsec = 0;

	/* trend next to the binary (instead of the QNX /home/host path) */
	std::string trendPath = m1path.substr(0, m1path.rfind('/')) + "/trend";
	trendFile = fopen(trendPath.c_str(), "wt");
	if (trendFile == NULL)
	{
		std::cout << "The error occurred while opening the trend file" << std::endl;
		std::cout << strerror(errno) << std::endl;
		return EXIT_FAILURE;
	}

	char y[64];
	double seconds = 0;
	bool timerStarted = false;
	bool readAllowed = false;

	/* --- event loop: START_TIMER arms the timers, START_READ allows reading
	   (the READY_TO_START_* flags of the original), SIGUSR2 samples --- */
	while (true)
	{
		siginfo_t info;
		int sig = sigwaitinfo(&waitSet, &info);
		if (sig == SIGRTMIN + 1 && info.si_code == SI_QUEUE)
		{
			switch (info.si_value.sival_int)
			{
			case START_TIMER_CODE:
				std::cout << "Received signal with code \"READY_TO_START_TIMER\"" << std::endl;
				timer_settime(tickTimerid, 0, &tickTimerProps, NULL);
				timer_settime(timeoverTimerid, 0, &timeoverTimerProps, NULL);
				timerStarted = true;
				break;
			case START_READ_CODE:
				std::cout << "Received signal with code \"READY_TO_START_READ\"" << std::endl;
				readAllowed = true;
				// first (t=0) sample right away, as the original loop does
				snprintf(y, sizeof y, "%s", addr);
				writeToTrendFile(y, seconds);
				break;
			default: // programmer-defined codes range -128..0
				std::cout << "Received signal with unknown code" << std::endl;
				break;
			}
		}
		else if (sig == SIGUSR2 && timerStarted && readAllowed)
		{
			seconds += SAMPLE_PERIOD;
			snprintf(y, sizeof y, "%s", addr);
			writeToTrendFile(y, seconds);
		}
	}

	return EXIT_SUCCESS;
}
