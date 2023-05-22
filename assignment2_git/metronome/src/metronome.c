struct Mtrnattr_s;
#define IOFUNC_ATTR_T struct Mtrnattr_s
struct Mtrnocb_s;
#define IOFUNC_OCB_T struct Mtrnocb_s
#include <stdlib.h>
#include <stdio.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <sys/netmgr.h>
#include <sys/neutrino.h>
#define NumDevices 2
#define METRONOME 0
#define METRONOME_HELP 1
#define MY_PULSE_CODE 0
#define START_PULSE_CODE 1
#define STOP_PULSE_CODE 2
#define SET_PULSE_CODE 3
#define PAUSE_PULSE_CODE 4
#define QUIT_PULSE_CODE 5

IOFUNC_OCB_T* metronome_ocb_calloc(resmgr_context_t *ctp, IOFUNC_ATTR_T *mattr);
void metronome_ocb_free(IOFUNC_OCB_T *mocb);

char *devnames[NumDevices] = { "/dev/local/metronome",
		"/dev/local/metronome-help" };
typedef struct Mtrnattr_s {
	iofunc_attr_t attr;
	int device;
} Mtrnattr_t;
typedef struct Mtrnocb_s {
	iofunc_ocb_t ocb;
	char buffer[365];
} Mtrnocb_t;

Mtrnattr_t mtrnattrs[NumDevices];

char data[255];
int metronome_coid;
int b, tsT, tsB;
char meas[15];
int interval_timer, numIntervals;
name_attach_t *attach;

typedef union {
	struct _pulse pulse;
	char msg[255];
} my_message_t;

void* metronome_thread() {
	int rcvid;
	int prio;
	char newMeas[15];
	int newInterval, newNumIntervals;
	int beat = 0;
	float bpm = 0, tsTop = 0, tsBottom = 0;
	int isSet = 0;
	struct sigevent sevp;
	timer_t timerid;
	struct sched_param scheduling_params;
	struct itimerspec itime;
	my_message_t message;

	int t[8][3] = { { 2, 4, 4 }, { 3, 4, 6 }, { 4, 4, 8 }, { 5, 4, 10 }, { 3, 8,
			6 }, { 6, 8, 6 }, { 9, 8, 9 }, { 12, 8, 12 } };
	char* measures[8] = { "|1&2&", "|1&2&3&", "|1&2&3&4&", "|1&2&3&4-5-",
			"|1-2-3-", "|1&a2&a", "|1&a2&a3&a", "|1&a2&a3&a4&a" };

	/* Get our priority. */
	if (SchedGet(0, 0, &scheduling_params) != -1) {
		prio = scheduling_params.sched_priority;
	} else {
		prio = SIGEV_PULSE_PRIO_INHERIT;
	}

	sevp.sigev_notify = SIGEV_PULSE;
	sevp.__sigev_un1.__sigev_coid = ConnectAttach(ND_LOCAL_NODE, 0,
			attach->chid, _NTO_SIDE_CHANNEL, 0);
	sevp.__sigev_un2.__st.__sigev_code = MY_PULSE_CODE;
	sevp.__sigev_un2.__st.__sigev_priority = prio;

	timer_create(CLOCK_REALTIME, &sevp, &timerid);
	itime.it_interval.tv_sec = 0;
	itime.it_interval.tv_nsec = interval_timer;
	itime.it_value.tv_sec = 0;
	itime.it_value.tv_nsec = itime.it_interval.tv_nsec;
	timer_settime(timerid, 0, &itime, NULL);

	while (1) {
		rcvid = MsgReceivePulse(attach->chid, &message.msg, sizeof(message.msg),
		NULL);
		if (rcvid == 0) {
			switch (message.pulse.code) {
			case MY_PULSE_CODE:
				if (beat == 0 || beat > numIntervals) {
					printf("\n%c%c", meas[0], meas[1]);
					beat = 2;
					if (isSet == 1) {
						for (int i = 0; i < strlen(newMeas); i++) {
							meas[i] = newMeas[i];
						}
						interval_timer = newInterval;
						numIntervals = newNumIntervals;
						itime.it_interval.tv_sec = 0;
						itime.it_interval.tv_nsec = interval_timer;
						itime.it_value.tv_sec = 0;
						itime.it_value.tv_nsec = interval_timer;
						timer_settime(timerid, 0, &itime, NULL);
						isSet = 0;
					}
				} else if (beat > 0 && beat <= numIntervals) {
					printf("%c", meas[beat]);
					beat++;
				} /*else if (beat > numIntervals) {
				 printf("\n");
				 beat = 0;
				 if (isSet == 1) {
				 for (int i = 0; i < strlen(newMeas); i++) {
				 meas[i] = newMeas[i];
				 }
				 interval_timer = newInterval;
				 numIntervals = newNumIntervals;
				 itime.it_interval.tv_sec = 0;
				 itime.it_interval.tv_nsec = interval_timer;
				 itime.it_value.tv_sec = 0;
				 itime.it_value.tv_nsec = interval_timer;
				 timer_settime(timerid, 0, &itime, NULL);
				 isSet = 0;
				 }
				 }*/
				fflush(stdout);
				break;
			case PAUSE_PULSE_CODE:
				itime.it_interval.tv_sec = 0;
				itime.it_interval.tv_nsec = interval_timer;
				itime.it_value.tv_sec = message.pulse.value.sival_int;
				itime.it_value.tv_nsec = 0;
				timer_settime(timerid, 0, &itime, NULL);

				break;
			case START_PULSE_CODE:
				printf("\n");
				fflush(stdout);
				beat = 0;
				if (isSet == 1) {
					for (int i = 0; i < strlen(newMeas); i++) {
						meas[i] = newMeas[i];
					}
					interval_timer = newInterval;
					numIntervals = newNumIntervals;
					itime.it_interval.tv_sec = 0;
					itime.it_interval.tv_nsec = interval_timer;
					itime.it_value.tv_sec = 0;
					itime.it_value.tv_nsec = interval_timer;
					timer_settime(timerid, 0, &itime, NULL);
					isSet = 0;
				} else {
					itime.it_interval.tv_sec = 0;
					itime.it_interval.tv_nsec = interval_timer;
					itime.it_value.tv_sec = 0;
					itime.it_value.tv_nsec = interval_timer;
					timer_settime(timerid, 0, &itime, NULL);
				}
				break;
			case STOP_PULSE_CODE:
				itime.it_interval.tv_sec = 0;
				itime.it_interval.tv_nsec = 0;
				itime.it_value.tv_sec = 0;
				itime.it_value.tv_nsec = 0;
				timer_settime(timerid, 0, &itime, NULL);
				break;
			case SET_PULSE_CODE:
				bpm = b;
				tsTop = tsT;
				tsBottom = tsB;

				for (int i = 0; i < 8; i++) {
					if (t[i][0] == tsTop && t[i][1] == tsBottom) {
						newInterval = (60 / bpm) * (tsTop) / (t[i][2])
								* (1000000000);
						newNumIntervals = t[i][2];
						strcpy(newMeas, measures[i]);
						break;
					}
				}
				isSet = 1;
				break;
			case QUIT_PULSE_CODE:
				fflush(stdout);
				timer_delete(timerid);
				name_detach(attach, 0);
				name_close(metronome_coid);
				exit(EXIT_SUCCESS);
			}
		}
	}
}

int io_read(resmgr_context_t *ctp, io_read_t *msg, Mtrnocb_t *mocb) {
	int nb;
	if (data == NULL)
		return 0;
	nb = strlen(data);

	if (mocb->ocb.attr->device == METRONOME) {
		sprintf(mocb->buffer,
				"[metronome: %d beats/min, time signature %d/%d, secs-per-beat: %.2f, nanoSecs: %d]\n",
				b, tsT, tsB, ((float) interval_timer / 1000000000),
				interval_timer);
		fflush(stdout);
	} else if (mocb->ocb.attr->device == METRONOME_HELP) {
		sprintf(mocb->buffer,
				"\nMetronome Resource Manager(ResMgr)\n\n"
						"Usage: metronome <bpm> <ts-top> <ts-bottom>\n"
						"Api:\n"
						"pause [1-9] 			-pause the metronome for 1-9 seconds\n"
						"quit				-quit the metronome\n"
						"set <bpm> <ts-top> <ts-bottom>	-set the metronome to <bpm> ts-top/ts-bottom\n"
						"start				-start the metronome from a stopped state\n"
						"stop				-stop the metronome; use 'start' to resume\n");
		fflush(stdout);
	}

	nb = strlen(mocb->buffer);

	//test to see if we have already sent the whole message
	if (mocb->ocb.offset == nb)
		return 0;

	//We will return which ever is smaller, the size of our data or the size of the buffer
	nb = min(nb, msg->i.nbytes);

	//Set the number of bytes we will return
	_IO_SET_READ_NBYTES(ctp, nb);

	//Copy data into reply buffer
	SETIOV(ctp->iov, mocb->buffer, nb);

	//update offset into our data used to determine start position for next read.
	mocb->ocb.offset += nb;

	//If we are going to send any bytes update the access time for this resource.
	if (nb > 0)
		mocb->ocb.attr->attr.flags |= IOFUNC_ATTR_ATIME;

	return (_RESMGR_NPARTS(1));
}

int io_write(resmgr_context_t *ctp, io_write_t *msg, Mtrnattr_t *mocb) {
	int nb = 0;

	if (ctp->id != METRONOME) {
		fprintf(stderr, "'metronome-help' cannot be written to.\n");
		return EXIT_FAILURE;
	} else {
		if (msg->i.nbytes == ctp->info.msglen - (ctp->offset + sizeof(*msg))) {
			/* have all the data */
			char *buf;
			//char *temp;
			char *pause_msg;
			int i, pauseValue;
			buf = (char *) (msg + 1);

			if (strstr(buf, "pause") != NULL) {
				for (i = 0; i < 2; i++) {
					pause_msg = strsep(&buf, " ");
				}
				pauseValue = atoi(pause_msg);
				if (pauseValue >= 1 && pauseValue <= 9) {
					//FIXME :: replace getprio() with SchedGet()
					MsgSendPulse(metronome_coid, SchedGet(0, 0, NULL),
					PAUSE_PULSE_CODE, pauseValue);
				} else {
					printf("Integer is not between 1 and 9.\n");
				}
			} else if (strstr(buf, "quit") != NULL) {
				MsgSendPulse(metronome_coid, SchedGet(0, 0, NULL),
				QUIT_PULSE_CODE, 0);
			} else if (strstr(buf, "start") != NULL) {
				MsgSendPulse(metronome_coid, SchedGet(0, 0, NULL),
				START_PULSE_CODE, 0);
			} else if (strstr(buf, "stop") != NULL) {
				MsgSendPulse(metronome_coid, SchedGet(0, 0, NULL),
				STOP_PULSE_CODE, 0);
			} else if (strstr(buf, "set") != NULL) {
				for (i = 0; i < 2; i++) {
					b = atoi(strsep(&buf, " "));
				}
				tsT = atoi(strsep(&buf, " "));
				tsB = atoi(strsep(&buf, " "));
				MsgSendPulse(metronome_coid, SchedGet(0, 0, NULL),
				SET_PULSE_CODE, 0);
			} else {
				fprintf(stderr, "Error - '%s' is not a valid command.\n", buf);
			}

			nb = msg->i.nbytes;
		}
		_IO_SET_WRITE_NBYTES(ctp, nb);

		if (msg->i.nbytes > 0)
			mocb->attr.flags |= IOFUNC_ATTR_MTIME | IOFUNC_ATTR_CTIME;
	}

	return (_RESMGR_NPARTS(0));
}

int io_open(resmgr_context_t *ctp, io_open_t *msg, Mtrnattr_t *handle,
		void *extra) {
	if ((metronome_coid = name_open("metronome", 0)) == -1) {
		perror("name_open failed.");
		return EXIT_FAILURE;
	}

	return (iofunc_open_default(ctp, msg, &handle->attr, extra));
}

int main(int argc, char *argv[]) {
	dispatch_t* dpp;
	resmgr_io_funcs_t io_funcs;
	resmgr_connect_funcs_t connect_funcs;
	//name_attach_t *attach;
	pthread_attr_t attr;
	pthread_t tid;
	dispatch_context_t *ctp; //free
	int t[8][3] = { { 2, 4, 4 }, { 3, 4, 6 }, { 4, 4, 8 }, { 5, 4, 10 }, { 3, 8,
			6 }, { 6, 8, 6 }, { 9, 8, 9 }, { 12, 8, 12 } };
	char* measures[8] = { "|1&2&", "|1&2&3&", "|1&2&3&4&", "|1&2&3&4-5-",
			"|1-2-3-", "|1&a2&a", "|1&a2&a3&a", "|1&a2&a3&a4&a" };
	float bpm;
	float tsTop;
	float tsBottom;

	if (argc != 4) {
		fprintf(stderr, "./metronome <bpm> <ts-top> <ts-bottom>\n\n");
		return EXIT_FAILURE;
	}

	bpm = atoi(argv[1]);
	b = bpm;
	tsTop = atoi(argv[2]);
	tsT = tsTop;
	tsBottom = atoi(argv[3]);
	tsB = tsBottom;

	iofunc_funcs_t mtrn_ocb_funcs = {
	_IOFUNC_NFUNCS, metronome_ocb_calloc, metronome_ocb_free };

	iofunc_mount_t mtrn_mount = { 0, 0, 0, 0, &mtrn_ocb_funcs };

	if ((dpp = dispatch_create()) == NULL) {
		fprintf(stderr, "%s:  Unable to allocate dispatch context.\n", argv[0]);
		return (EXIT_FAILURE);
	}
	iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs, _RESMGR_IO_NFUNCS,
			&io_funcs);
	connect_funcs.open = io_open;
	io_funcs.read = io_read;
	io_funcs.write = io_write;

	for (int i = 0; i < NumDevices; i++) {
		iofunc_attr_init(&mtrnattrs[i].attr, S_IFCHR | 0666, NULL, NULL);
		mtrnattrs[i].device = i;
		mtrnattrs[i].attr.mount = &mtrn_mount;
		resmgr_attach(dpp, NULL, devnames[i], _FTYPE_ANY, 0, &connect_funcs,
				&io_funcs, &mtrnattrs[i]);
	}

	printf(
			"The device is running as PID : %d\n[Status Update: Initial Startup]\n\n",
			getpid());
	ctp = dispatch_context_alloc(dpp);
	if ((attach = name_attach(NULL, "metronome", 0)) == NULL) {
		fprintf(stderr, "NameAttach Failed.\n\n");
		exit(EXIT_FAILURE);
	}
	for (int i = 0; i < 8; i++) {
		if (t[i][0] == tsTop && t[i][1] == tsBottom) {
			interval_timer = (60 / bpm) * (tsTop) / (t[i][2]) * (1000000000);
			numIntervals = t[i][2];
			strcpy(meas, measures[i]);
			break;
		}
	}

	pthread_attr_init(&attr);
	pthread_create(&tid, &attr, &metronome_thread, &metronome_coid);
	pthread_attr_destroy(&attr);
	while (1) {
		ctp = dispatch_block(ctp);
		dispatch_handler(ctp);
	}
	//Add ability to break loop and deallocate memory
	dispatch_context_free(ctp);
	name_close(metronome_coid);
	printf("Device Closed.\n\n");
	fflush(stdout);
	return EXIT_SUCCESS;
}

Mtrnocb_t * metronome_ocb_calloc(resmgr_context_t *ctp, Mtrnattr_t *mattr) {
	Mtrnocb_t *mocb;
	mocb = calloc(1, sizeof(Mtrnocb_t));
	mocb->ocb.offset = 0;
	return (mocb);
}

void metronome_ocb_free(Mtrnocb_t *mocb) {
	free(mocb);
}
