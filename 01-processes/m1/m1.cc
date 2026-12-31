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

/* Lab 1 (POSIX port): P1 creates its message queue, spawns processes P2 and
   P3 (module m2) passing the queue name as argv[1] and the process number as
   argv[2], then receives two "loaded" messages, acknowledges each sender and
   terminates. QNX channels/MsgSend/MsgReceive/MsgReply are replaced with
   POSIX message queues (mqueue); the process topology is 1:1 with the
   original (see m1_qnx.cc). */

struct request { // client request: reply-to queue + text
	char reply_mq[64];
	char text[64];
};
struct ack { // server reply: echo of the request text
	char text[64];
};

/* Execv the sibling binary <name> from the directory of this executable,
   passing argv: <name>, queue, number (analog of QNX spawnl P_NOWAIT). */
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
		_exit(127); // exec failed
	}
	return pid;
}

int main() {
	std::string p1q = "/rt2021_p1_" + std::to_string(getpid());

	mq_attr attr;
	attr.mq_flags = 0;
	attr.mq_maxmsg = 8;
	attr.mq_msgsize = sizeof(request);
	attr.mq_curmsgs = 0;

	/* Creating the own queue. */
	mqd_t q1 = mq_open(p1q.c_str(), O_CREAT | O_RDWR, 0600, &attr);
	if (q1 == (mqd_t) -1) {
		std::cout << "P1 queue create error" << std::endl;
		return EXIT_FAILURE;
	}
	std::cout << "P1 running with mq " << p1q << std::endl;

	/* Launching the child processes P2 and P3 (module m2). */
	pid_t p2pid = spawn_sibling("m2", p1q, "2");
	if (p2pid <= 0)
		std::cout << "P2 spawn error" << std::endl;
	pid_t p3pid = spawn_sibling("m2", p1q, "3");
	if (p3pid <= 0)
		std::cout << "P3 spawn error" << std::endl;

	/* Receiving two messages and answering every request exactly once
	   (the MsgReceive/MsgReply loop of the original). */
	int msgCounter = 0;
	while (msgCounter < 2) {
		request req;
		ssize_t r = mq_receive(q1, (char *) &req, sizeof req, nullptr);
		if (r < 0) {
			std::cout << "P1 msg receive error" << std::endl;
			break;
		}
		std::cout << req.text << std::endl;

		mqd_t cr = mq_open(req.reply_mq, O_WRONLY);
		if (cr != (mqd_t) -1) {
			ack a{};
			std::snprintf(a.text, sizeof a.text, "%s", req.text);
			mq_send(cr, (const char *) &a, sizeof a, 0);
			mq_close(cr);
		}
		msgCounter++;
	}

	std::cout << "P1 OK" << std::endl;

	mq_close(q1);
	mq_unlink(p1q.c_str());
	return EXIT_SUCCESS;
}
