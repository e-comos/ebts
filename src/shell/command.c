/**
	* ebts - E-comOS Basic Terminal Shell
	* Copyright (C) 2025,2026 Saladin5101
	*/
#include "command.h"
#include "shell.h"
#include "console.h"
#include <string.h>

#include <slfd.h>
#include <eclib/service_ids.h>
#include <eclib/service_protocol.h>
#include <syscontrol_protocol.h>

#define MAX_COMMANDS 64

static command_entry_t command_registry[MAX_COMMANDS];
static int command_count = 0;
static uint32_t pm_sequence;
static ipc_message_t pm_message;

static uint32_t next_pm_sequence(void) {
	return __sync_add_and_fetch(&pm_sequence, 1u);
}

static int pm_lookup_syscontrol(uint32_t* thread_id) {
	service_lookup_request_t request = {
	    .service_id = SERVICE_PROCESS_MANAGER};
	uint32_t sequence = next_pm_sequence();
	memset(&pm_message, 0, sizeof(pm_message));
	pm_message.type = MSG_SERVICE_LOOKUP;
	pm_message.target = INIT_SERVICE_THREAD_ID;
	pm_message.sequence = sequence;
	pm_message.size = sizeof(request);
	memcpy(pm_message.data, &request, sizeof(request));
	int rc = sys_ipc_send(INIT_SERVICE_THREAD_ID, &pm_message);
	if (rc != 0)
		return rc;

	for (;;) {
		rc = sys_ipc_receive(&pm_message);
		if (rc != 0)
			return rc;
		if (pm_message.type != MSG_SERVICE_LOOKUP ||
		    pm_message.source != INIT_SERVICE_THREAD_ID ||
		    pm_message.sequence != sequence ||
		    pm_message.size < sizeof(service_lookup_reply_t))
			continue;

		service_lookup_reply_t reply;
		memcpy(&reply, pm_message.data, sizeof(reply));
		if (reply.result < 0)
			return reply.result;
		if (reply.thread_id == 0)
			return -ENOENT;
		*thread_id = reply.thread_id;
		return 0;
	}
}

static int pm_send_tid_action(uint32_t syscontrol_tid, uint32_t type,
								uint32_t pid) {
	syscontrol_tid_request_t request = {.tid = pid};
	uint32_t sequence = next_pm_sequence();
	memset(&pm_message, 0, sizeof(pm_message));
	pm_message.type = type;
	pm_message.target = syscontrol_tid;
	pm_message.sequence = sequence;
	pm_message.size = sizeof(request);
	memcpy(pm_message.data, &request, sizeof(request));
	int rc = sys_ipc_send(syscontrol_tid, &pm_message);
	if (rc != 0)
		return rc;

	for (;;) {
		rc = sys_ipc_receive(&pm_message);
		if (rc != 0)
			return rc;
		if (pm_message.type != MSG_SYS_REPLY ||
		    pm_message.source != syscontrol_tid ||
		    pm_message.sequence != sequence ||
		    pm_message.size != sizeof(syscontrol_reply_t))
			continue;

		syscontrol_reply_t reply;
		memcpy(&reply, pm_message.data, sizeof(reply));
		return reply.status;
	}
}

static int pm_send_signal(uint32_t syscontrol_tid, uint32_t pid,
							uint32_t signal) {
	syscontrol_signal_request_t request = {.tid = pid, .signal = signal};
	uint32_t sequence = next_pm_sequence();
	memset(&pm_message, 0, sizeof(pm_message));
	pm_message.type = MSG_SYS_SIGNAL;
	pm_message.target = syscontrol_tid;
	pm_message.sequence = sequence;
	pm_message.size = sizeof(request);
	memcpy(pm_message.data, &request, sizeof(request));
	int rc = sys_ipc_send(syscontrol_tid, &pm_message);
	if (rc != 0)
		return rc;

	for (;;) {
		rc = sys_ipc_receive(&pm_message);
		if (rc != 0)
			return rc;
		if (pm_message.type != MSG_SYS_REPLY ||
		    pm_message.source != syscontrol_tid ||
		    pm_message.sequence != sequence ||
		    pm_message.size != sizeof(syscontrol_reply_t))
			continue;

		syscontrol_reply_t reply;
		memcpy(&reply, pm_message.data, sizeof(reply));
		return reply.status;
	}
}

static const char* pm_state_name(syscontrol_process_state_t state) {
	switch (state) {
	case SYSCTRL_PROCESS_READY:
		return "ready";
	case SYSCTRL_PROCESS_RUNNING:
		return "running";
	case SYSCTRL_PROCESS_BLOCKED:
		return "blocked";
	case SYSCTRL_PROCESS_STOPPED:
		return "stopped";
	case SYSCTRL_PROCESS_TERMINATING:
		return "terminating";
	case SYSCTRL_PROCESS_TERMINATED:
		return "terminated";
	default:
		return "unknown";
	}
}

static int pm_list_processes(uint32_t syscontrol_tid) {
	uint32_t first_index = 0;
	console_print("PID\tPPID\tSTATE\tCREDIT\tLEVEL\n");
	while (first_index < SYSCTRL_MAX_PROCESSES) {
		syscontrol_list_request_t request = {.first_index = first_index};
		uint32_t sequence = next_pm_sequence();
		memset(&pm_message, 0, sizeof(pm_message));
		pm_message.type = MSG_SYS_LIST;
		pm_message.target = syscontrol_tid;
		pm_message.sequence = sequence;
		pm_message.size = sizeof(request);
		memcpy(pm_message.data, &request, sizeof(request));
		int rc = sys_ipc_send(syscontrol_tid, &pm_message);
		if (rc != 0)
			return rc;

		syscontrol_list_reply_t reply = {0};
		for (;;) {
			rc = sys_ipc_receive(&pm_message);
			if (rc != 0)
				return rc;
			if (pm_message.type != MSG_SYS_LIST_REPLY ||
			    pm_message.source != syscontrol_tid ||
			    pm_message.sequence != sequence)
				continue;

			size_t header_size = offsetof(syscontrol_list_reply_t, processes);
			if (pm_message.size < header_size ||
			    pm_message.size > sizeof(reply))
				return -EINVAL;
			memcpy(&reply, pm_message.data, pm_message.size);
			if (reply.count > SYSCTRL_LIST_PAGE_SIZE ||
			    pm_message.size != header_size +
			                           reply.count * sizeof(syscontrol_process_info_t))
				return -EINVAL;
			break;
		}

		if (reply.status != 0)
			return reply.status;
		if (reply.next_index <= first_index ||
		    reply.next_index > SYSCTRL_MAX_PROCESSES)
			return -EINVAL;
		for (uint32_t i = 0; i < reply.count; i++) {
			const syscontrol_process_info_t* process = &reply.processes[i];
			console_printf("%u\t%u\t%s\t%d\t%u\n", process->tid,
			               process->ptid, pm_state_name(process->state),
			               process->credit, process->privilege_level);
		}
		first_index = reply.next_index;
	}
	return 0;
}

static int pm_parse_positive_number(const char* text, uint32_t* value) {
	uint32_t parsed = 0;
	if (!text || !*text || !value)
		return -EINVAL;
	for (const char* p = text; *p; p++) {
		if (*p < '0' || *p > '9' ||
		    parsed > (UINT32_MAX - (uint32_t)(*p - '0')) / 10u)
			return -EINVAL;
		parsed = parsed * 10u + (uint32_t)(*p - '0');
	}
	if (parsed == 0)
		return -EINVAL;
	*value = parsed;
	return 0;
}

static char pm_upper(char c) {
	return c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
}

static int pm_name_equal(const char* left, const char* right) {
	while (*left && *right && pm_upper(*left) == pm_upper(*right)) {
		left++;
		right++;
	}
	return *left == '\0' && *right == '\0';
}

static int pm_parse_signal(const char* text, uint32_t* signal) {
	static const struct {
		const char* name;
		uint32_t number;
	} signals[] = {
	    {"HUP", PROCSIG_HUP},
	    {"SIGHUP", PROCSIG_HUP},
	    {"INT", PROCSIG_INT},
	    {"SIGINT", PROCSIG_INT},
	    {"QUIT", PROCSIG_QUIT},
	    {"SIGQUIT", PROCSIG_QUIT},
	    {"ILL", PROCSIG_ILL},
	    {"SIGILL", PROCSIG_ILL},
	    {"TRAP", PROCSIG_TRAP},
	    {"SIGTRAP", PROCSIG_TRAP},
	    {"ABRT", PROCSIG_ABRT},
	    {"SIGABRT", PROCSIG_ABRT},
	    {"BUS", PROCSIG_BUS},
	    {"SIGBUS", PROCSIG_BUS},
	    {"FPE", PROCSIG_FPE},
	    {"SIGFPE", PROCSIG_FPE},
	    {"KILL", PROCSIG_KILL},
	    {"SIGKILL", PROCSIG_KILL},
	    {"USR1", PROCSIG_USR1},
	    {"SIGUSR1", PROCSIG_USR1},
	    {"SEGV", PROCSIG_SEGV},
	    {"SIGSEGV", PROCSIG_SEGV},
	    {"USR2", PROCSIG_USR2},
	    {"SIGUSR2", PROCSIG_USR2},
	    {"PIPE", PROCSIG_PIPE},
	    {"SIGPIPE", PROCSIG_PIPE},
	    {"ALRM", PROCSIG_ALRM},
	    {"SIGALRM", PROCSIG_ALRM},
	    {"TERM", PROCSIG_TERM},
	    {"SIGTERM", PROCSIG_TERM},
	    {"CHLD", PROCSIG_CHLD},
	    {"SIGCHLD", PROCSIG_CHLD},
	    {"STOP", PROCSIG_STOP},
	    {"SIGSTOP", PROCSIG_STOP},
	    {"CONT", PROCSIG_CONT},
	    {"SIGCONT", PROCSIG_CONT},
	    {"TSTP", PROCSIG_TSTP},
	    {"SIGTSTP", PROCSIG_TSTP},
	};
	if (!text || !*text || !signal)
		return -EINVAL;
	for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); i++) {
		if (pm_name_equal(text, signals[i].name)) {
			*signal = signals[i].number;
			return 0;
		}
	}
	return pm_parse_positive_number(text, signal);
}

void command_system_init(void) {
	command_count = 0;
}
void command_system_cleanup(void) {
	command_count = 0;
}

int command_register(const char* name, command_handler_t fn,
						const char* desc, const char* help) {
	if (command_count >= MAX_COMMANDS) return -1;
	strncpy(command_registry[command_count].command_name, name, 49);
	command_registry[command_count].command_function = fn;
	strncpy(command_registry[command_count].command_describe, desc ? desc : "", 69);
	strncpy(command_registry[command_count].command_help, help ? help : "", 104);
	command_count++;
	return 0;
}

/* Parse input into argv, return argc */
static int parse_args(char* buf, char* argv[], int max_argc) {
	int argc = 0;
	char* p = buf;
	while (*p && argc < max_argc) {
		while (*p == ' ')
			p++;
		if (!*p) break;
		argv[argc++] = p;
		while (*p && *p != ' ')
			p++;
		if (*p) *p++ = '\0';
	}
	return argc;
}

error_code_t command_execute(shell_state_t* shell, const char* input) {
	char buf[MAX_INPUT_LENGTH];
	strncpy(buf, input, MAX_INPUT_LENGTH - 1);
	buf[MAX_INPUT_LENGTH - 1] = '\0';

	char* argv[MAX_COMMAND_ARGS];
	int argc = parse_args(buf, argv, MAX_COMMAND_ARGS);
	if (argc == 0) return EC_SUCCESS;

	for (int i = 0; i < command_count; i++) {
		if (strcmp(argv[0], command_registry[i].command_name) == 0)
			return command_registry[i].command_function(shell, argc, argv);
	}

	console_printf("Unknown command: %s\n", argv[0]);
	return EC_INVALID_COMMAND;
}

/* ------------------------------------------------------------------ */
/* 3S built-in commands                                                */
/* ------------------------------------------------------------------ */

error_code_t cmd_lookup(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	const char* path = (argc > 1) ? argv[1] : ".";
	fid_t dir = fs_opendir(path);
	if (dir < 0) {
		console_printf("lookup: cannot open %s\n", path);
		return EC_ERROR;
	}
	struct fs_dirent ent;
	while (fs_readdir(dir, &ent) > 0)
		console_printf("%s\n", ent.d_name);
	fs_closedir(dir);
	return EC_SUCCESS;
}

error_code_t cmd_goto(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: goto <path>\n");
		return EC_ERROR;
	}
	if (godir(argv[1]) != 0) {
		console_printf("goto: %s: no such directory\n", argv[1]);
		return EC_ERROR;
	}
	return EC_SUCCESS;
}

error_code_t cmd_where(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	(void)argc;
	(void)argv;
	char buf[256];
	if (getwd(buf, sizeof(buf)) == 0)
		console_printf("%s\n", buf);
	else
		console_print("where: error\n");
	return EC_SUCCESS;
}

error_code_t cmd_connect(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: connect <file...>\n");
		return EC_ERROR;
	}
	for (int i = 1; i < argc; i++) {
		fid_t f = open("f", "r", argv[i]);
		if (f < 0) {
			console_printf("connect: %s: not found\n", argv[i]);
			continue;
		}
		char chunk[256];
		ssize_t n;
		while ((n = read("f", f, chunk, sizeof(chunk))) > 0)
			write("d", 1, chunk, (size_t)n);
		close("f", f);
	}
	return EC_SUCCESS;
}

error_code_t cmd_del(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: del <path>\n");
		return EC_ERROR;
	}
	if (fs_unlink(argv[1]) != 0) {
		console_printf("del: %s: failed\n", argv[1]);
		return EC_ERROR;
	}
	return EC_SUCCESS;
}

error_code_t cmd_create_file(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: create.file <path>\n");
		return EC_ERROR;
	}

	struct stat info;
	int result = stat(argv[1], &info);
	if (result == 0) {
		console_printf("create.file: %s: already exists\n", argv[1]);
		return EC_ERROR;
	}
	if (result != -ENOENT) {
		console_printf("create.file: %s: stat failed (%d)\n", argv[1], result);
		return EC_ERROR;
	}

	fid_t file = open("f", "w", argv[1]);
	if (file < 0) {
		console_printf("create.file: %s: create failed (%d)\n", argv[1], file);
		return EC_ERROR;
	}
	if (close("f", file) != 0) {
		console_printf("create.file: %s: close failed\n", argv[1]);
		return EC_ERROR;
	}
	console_printf("create.file: %s: created\n", argv[1]);
	return EC_SUCCESS;
}

error_code_t cmd_create_dir(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: create.dir <path>\n");
		return EC_ERROR;
	}
	uint32_t attr = ULA_MAKE_ATTR(LV_GENERAL, LV_GENERAL, 0, ULA_TYPE_DIR);
	if (mkdir(argv[1], attr) != 0) {
		console_printf("create.dir: %s: failed\n", argv[1]);
		return EC_ERROR;
	}
	console_printf("(create.dir %s: created)\n", argv[1]);
	return EC_SUCCESS;
}

error_code_t cmd_del_dir(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: del.dir <path>\n");
		return EC_ERROR;
	}
	if (rmdir(argv[1]) != 0) {
		console_printf("del.dir: %s: failed\n", argv[1]);
		return EC_ERROR;
	}
	return EC_SUCCESS;
}

error_code_t cmd_pm(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc == 3 && strcmp(argv[1], "create") == 0) {
		console_print("pm create: executable loading is not implemented\n");
		return EC_ERROR;
	}

	int is_list = argc == 2 && strcmp(argv[1], "list") == 0;
	int is_signal = argc == 4 && strcmp(argv[1], "send-sig") == 0;
	uint32_t action = 0;
	if (argc == 3) {
		if (strcmp(argv[1], "kill") == 0)
			action = MSG_SYS_KILL;
		else if (strcmp(argv[1], "stop") == 0)
			action = MSG_SYS_STOP;
		else if (strcmp(argv[1], "start") == 0)
			action = MSG_SYS_START;
	}

	uint32_t pid = 0;
	uint32_t signal = 0;
	if (!is_list && !action && !is_signal) {
		console_print("Usage: pm list | create <PATH> | kill <PID> | stop <PID> | start <PID> | send-sig <PID> <SIG>\n");
		return EC_ERROR;
	}
	if (!is_list &&
	    pm_parse_positive_number(argv[2], &pid) != 0) {
		console_print("pm: PID must be a positive decimal number\n");
		return EC_ERROR;
	}
	if (is_signal && pm_parse_signal(argv[3], &signal) != 0) {
		console_print("pm: invalid signal (use a signal name or positive number)\n");
		return EC_ERROR;
	}

	uint32_t syscontrol_tid;
	int rc = pm_lookup_syscontrol(&syscontrol_tid);
	if (rc != 0) {
		if (rc == -ENOENT)
			console_print("pm: SysControl is not registered with init-service\n");
		else
			console_printf("pm: cannot find SysControl (%d)\n", rc);
		return EC_ERROR;
	}

	if (is_list) {
		rc = pm_list_processes(syscontrol_tid);
		if (rc != 0) {
			console_printf("pm list: failed (%d)\n", rc);
			return EC_ERROR;
		}
		return EC_SUCCESS;
	}

	if (is_signal)
		rc = pm_send_signal(syscontrol_tid, pid, signal);
	else
		rc = pm_send_tid_action(syscontrol_tid, action, pid);
	if (rc != 0) {
		console_printf("pm %s %u: failed (%d)\n", argv[1], pid, rc);
		return EC_ERROR;
	}
	console_printf("pm %s %u: done\n", argv[1], pid);
	return EC_SUCCESS;
}

error_code_t cmd_sysinfo(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	(void)argc;
	(void)argv;
	struct utsname u = {0};
	/* sys_info_sys via syscall 21 */
	extern long syscall(long, ...);
	syscall(21, (long)&u, 0, 0, 0, 0, 0);
	console_printf("%s %s %s\n", u.sysname, u.release, u.machine);
	return EC_SUCCESS;
}

error_code_t cmd_whoami(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	(void)argc;
	(void)argv;
	int lvl = whoami();
	const char* names[] = {"root", "user", "restricted", "service"};
	console_printf("%s\n", (lvl >= 0 && lvl <= 3) ? names[lvl] : "unknown");
	return EC_SUCCESS;
}

error_code_t cmd_info_of(shell_state_t* shell, int argc, char* argv[]) {
	(void)shell;
	if (argc < 2) {
		console_print("Usage: info-of <command>\n");
		return EC_ERROR;
	}
	for (int i = 0; i < command_count; i++) {
		if (strcmp(argv[1], command_registry[i].command_name) == 0) {
			console_printf("%s\n", command_registry[i].command_help);
			return EC_SUCCESS;
		}
	}
	console_printf("info-of: %s: not found\n", argv[1]);
	return EC_ERROR;
}
