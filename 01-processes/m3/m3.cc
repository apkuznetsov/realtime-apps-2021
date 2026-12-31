#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <mqueue.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

/* Lab 1 (POSIX port): P21/P31 (module m3) connect to the parent queue, ask
   for the P1 queue name, then send "P?1 loaded" to P1 and wait for the
   acknowledgement before printing "P?1 OK". Analog of m3_qnx.cc: the QNX
   pid+chid pair is replaced by the P1 queue name (mqueue addressing needs no
   pid). */

struct request { // our request: reply-to queue + text
	char reply_mq[64];
	char text[64];
};
struct reply { // variant payload: p1_mq from the parent or ack from P1
	char p1_mq[64];
};

int main(int argc, char *argv[]) {
	if (argc < 3) {
		std::cout << "usage: m3 <parent_mq> <number>" << std::endl;
		return EXIT_FAILURE;
	}

	std::string parentMq = argv[1];
	std::string pnum = argv[2];
	std::string pname = "P" + pnum + "1";
	std::cout << pname << " running" << std::endl;

	// Reply queue for both exchanges (replies never interleave: the second
	// request is sent only after the first reply is consumed).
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

	/* Request to the parent process (MsgSend with reply buffer). */
	request req{};
	std::snprintf(req.reply_mq, sizeof req.reply_mq, "%s", myq.c_str());
	std::snprintf(req.text, sizeof req.text, "%s sending request",
			pname.c_str());

	mqd_t parent = mq_open(parentMq.c_str(), O_WRONLY);
	if (parent == (mqd_t) -1) {
		std::cout << pname << " connection error" << std::endl;
		mq_close(q);
		mq_unlink(myq.c_str());
		return EXIT_FAILURE;
	}
	if (mq_send(parent, (const char *) &req, sizeof req, 0) == -1) {
		std::cout << pname << " msg send error" << std::endl;
		mq_close(parent);
		mq_close(q);
		mq_unlink(myq.c_str());
		return EXIT_FAILURE;
	}
	mq_close(parent);

	/* Waiting for the answer: P1 queue name.
	   NOTE: Linux mq_receive requires msg_len >= the queue's mq_msgsize
	   attribute (else EMSGSIZE) — the buffer is the full request size. */
	request rp{};
	if (mq_receive(q, (char *) &rp, sizeof rp, nullptr) < 0) {
		std::cout << pname << " msg receive error" << std::endl;
		mq_close(q);
		mq_unlink(myq.c_str());
		return EXIT_FAILURE;
	}
	std::string p1q(rp.reply_mq);
	std::cout << pname << " server responded with P1 mq = " << p1q
			<< std::endl;

	/* "P?1 loaded" to P1, waiting for the acknowledgement. */
	request req2{};
	std::snprintf(req2.reply_mq, sizeof req2.reply_mq, "%s", myq.c_str());
	std::snprintf(req2.text, sizeof req2.text, "%s loaded", pname.c_str());

	mqd_t p1 = mq_open(p1q.c_str(), O_WRONLY);
	if (p1 == (mqd_t) -1) {
		std::cout << pname << " connection error" << std::endl;
		mq_close(q);
		mq_unlink(myq.c_str());
		return EXIT_FAILURE;
	}
	if (mq_send(p1, (const char *) &req2, sizeof req2, 0) == -1) {
		std::cout << pname << " msg send error" << std::endl;
		mq_close(p1);
		mq_close(q);
		mq_unlink(myq.c_str());
		return EXIT_FAILURE;
	}
	mq_close(p1);

	request ack{};
	if (mq_receive(q, (char *) &ack, sizeof ack, nullptr) < 0) {
		std::cout << pname << " ack receive error" << std::endl;
		mq_close(q);
		mq_unlink(myq.c_str());
		return EXIT_FAILURE;
	}

	std::cout << pname << " OK" << std::endl;

	mq_close(q);
	mq_unlink(myq.c_str());
	return EXIT_SUCCESS;
}
