#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <libgen.h>
#include <mqueue.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

/* Lab 1 (POSIX port): P2/P3 (module m2) create their own queue, spawn the
   child process (module m3) passing the queue name, wait for the single
   request from the child, answer it with the P1 queue name, print "P? OK"
   and terminate. Analog of m2_qnx.cc with the same topology. */

struct request { // child request: reply-to queue + text
	char reply_mq[64];
	char text[64];
};
struct p1info { // answer to the child: P1 queue name
	char p1_mq[64];
};

static pid_t spawn_sibling(const char *name, const std::string &queue,
		const std::string &num) {
	char self[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
	if (n <= 0)
		return -1;
	self[n] = '\0';
	std::string path = std::string(dirname(self)) + "/" + name;

	pid_t pid = fork();
	if (pid == 0) {
		// execv: argv[0] is the program name itself (no QNX-style duplicate)
		char *argv[] = { (char *) path.c_str(), (char *) queue.c_str(),
				(char *) num.c_str(), nullptr };
		execv(path.c_str(), argv);
		_exit(127);
	}
	return pid;
}

int main(int argc, char *argv[]) {
	if (argc < 3) {
		std::cout << "usage: m2 <p1_mq> <number>" << std::endl;
		return EXIT_FAILURE;
	}

	std::string grandparentMq = argv[1]; // P1 queue name
	std::string pnum = argv[2];
	std::string pname = "P" + pnum;

	std::string myq = "/rt2021_" + pname + "_" + std::to_string(getpid());

	mq_attr attr;
	attr.mq_flags = 0;
	attr.mq_maxmsg = 8;
	attr.mq_msgsize = sizeof(request);
	attr.mq_curmsgs = 0;

	mqd_t q = mq_open(myq.c_str(), O_CREAT | O_RDWR, 0600, &attr);
	if (q == (mqd_t) -1) {
		std::cout << pname << " queue create error" << std::endl;
		return EXIT_FAILURE;
	}
	std::cout << pname << " running with mq " << myq << std::endl;

	/* Launching the child process (module m3). */
	pid_t childPid = spawn_sibling("m3", myq, pnum);
	if (childPid <= 0)
		std::cout << pname << "1 spawn error" << std::endl;

	/* Receiving the single request and answering with the P1 queue name
	   (the MsgReceive/MsgReply pair of the original). */
	request req;
	bool got = false;
	for (int attempt = 0; attempt < 3 && !got; attempt++) {
		ssize_t r = mq_receive(q, (char *) &req, sizeof req, nullptr);
		if (r >= 0) {
			got = true;
			std::cout << req.text << std::endl;

			mqd_t cr = mq_open(req.reply_mq, O_WRONLY);
			if (cr != (mqd_t) -1) {
				p1info rp{};
				std::snprintf(rp.p1_mq, sizeof rp.p1_mq, "%s",
									grandparentMq.c_str());
				mq_send(cr, (const char *) &rp, sizeof rp, 0);
				mq_close(cr);
			}
		}
	}

	std::cout << pname << " OK" << std::endl;

	mq_close(q);
	mq_unlink(myq.c_str());
	return got ? EXIT_SUCCESS : EXIT_FAILURE;
}
