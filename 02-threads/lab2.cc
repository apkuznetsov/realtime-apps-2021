#include <cstdlib>
#include <iostream>
#include <semaphore.h>
#include <string.h>
#include <pthread.h>

/* Lab 2: one process, three threads — M(main), T1(F1), T2(F2) jointly build
   "Text0, Text1, Text2.\n" using the three synchronization methods required
   by the assignment: unnamed semaphores, condition variable, join.

   Synchronization protocol (deadlock-free by construction):
   - SEM_START: M -> T1, "write your part" (posted once by M, waited by T1);
   - SEM_DONE : T1 -> M, "my part is finished" (posted once by T1, waited by M);
   - COND_VAR : T1 -> T2, "you may write" (single waiter T2, signaled once);
   - M joins (attaches to) T2, then to T1.
   The original version used one unnamed semaphore in both directions: the
   thread that posts immediately waits on the same object can consume its own
   post (lost rendezvous) — at -O2 this deadlocked reproducibly on Linux. */
sem_t SEM_START;
sem_t SEM_DONE;
pthread_mutex_t COND_MUTEX;
pthread_cond_t COND_VAR;
bool HAS_T1_FINISHED = false;

// Write index into the shared text.
int TEXT_INDEX_FOR_SYMBOL = 0;

// Simulated time of writing one symbol (volatile: survives optimization).
static const int FAKE_WRITE_DELAY = 1000;

// Append one symbol to the end of the shared text.
void append_symbol_to_text(char* text, char symbol) {
	volatile int burn = 0;
	for (int i = 0; i < FAKE_WRITE_DELAY; i++)
		burn += i;
	(void) burn;
	text[TEXT_INDEX_FOR_SYMBOL] = symbol;
}

void* t1_func(void* args) {
	char* text = (char*) args;
	const char T1_TEXT[] = "Text1, ";

	// T1 waits for the M permission to write its part.
	std::cout << "T1 waiting M" << std::endl;
	sem_wait(&SEM_START);

	// The mutex keeps the T2 condition protocol intact.
	pthread_mutex_lock(&COND_MUTEX);

	std::cout << "T1 writing" << std::endl;
	for (unsigned int i = 0; i < strlen(T1_TEXT); i++) {
		append_symbol_to_text(text, T1_TEXT[i]);
		TEXT_INDEX_FOR_SYMBOL++;
	}
	// T1 is done: tell M (second semaphore, one-way).
	sem_post(&SEM_DONE);

	// Release T2: flag under the mutex, then signal its single waiter.
	HAS_T1_FINISHED = true;
	pthread_cond_signal(&COND_VAR);
	pthread_mutex_unlock(&COND_MUTEX);

	std::cout << "T1 ending" << std::endl;
	return nullptr;
}

void* t2_func(void* args) {
	char* text = (char*) args;
	const char T2_TEXT[] = "Text2.\n";

	// T2 waits until T1 has written its part.
	std::cout << "T2 waiting T1" << std::endl;
	pthread_mutex_lock(&COND_MUTEX);
	while (!HAS_T1_FINISHED) {
		pthread_cond_wait(&COND_VAR, &COND_MUTEX);
	}

	std::cout << "T2 writing" << std::endl;
	for (unsigned int i = 0; i < strlen(T2_TEXT); i++) {
		append_symbol_to_text(text, T2_TEXT[i]);
		TEXT_INDEX_FOR_SYMBOL++;
	}
	// Terminator.
	append_symbol_to_text(text, '\0');
	TEXT_INDEX_FOR_SYMBOL++;

	pthread_mutex_unlock(&COND_MUTEX);

	std::cout << "T2 ending" << std::endl;
	return nullptr;
}

int main(void) {
	/* Shared text of the three threads: "Text0, Text1, Text2.\n\0" —
	   22 significant chars, the buffer is kept with a margin. */
	char text[100];

	sem_init(&SEM_START, 0, 0);
	sem_init(&SEM_DONE, 0, 0);
	pthread_mutex_init(&COND_MUTEX, NULL);
	pthread_cond_init(&COND_VAR, NULL);

	// Start T1 first, then T2 (as the method description states).
	pthread_t t1_thread;
	pthread_create(&t1_thread, // thread descriptor
			NULL,            // attributes
			t1_func,         // thread function
			(void*) text);   // function argument
	pthread_t t2_thread;
	pthread_create(&t2_thread, NULL, t2_func, (void*) text);

	// The characters the main thread writes itself: "Text0, ".
	const char M_TEXT[] = "Text0, ";
	std::cout << "M writing" << std::endl;
	for (unsigned int i = 0; i < strlen(M_TEXT); i++) {
		append_symbol_to_text(text, M_TEXT[i]);
		TEXT_INDEX_FOR_SYMBOL++;
	}
	// Permission for T1 to continue.
	sem_post(&SEM_START);

	// M waits for T1 to finish its part.
	std::cout << "M waiting T1" << std::endl;
	sem_wait(&SEM_DONE);

	// M attaches to T2 (and then to T1).
	void *value_ret;
	std::cout << "M waiting T2" << std::endl;
	pthread_join(t2_thread, &value_ret);
	pthread_join(t1_thread, &value_ret);

	// Result of the coordinated work of the three threads.
	std::cout << text << std::endl;
	std::cout << "M ending" << std::endl;

	// All threads are finished — destroy the synchronization objects.
	sem_destroy(&SEM_START);
	sem_destroy(&SEM_DONE);
	pthread_cond_destroy(&COND_VAR);
	pthread_mutex_destroy(&COND_MUTEX);
	return EXIT_SUCCESS;
}
