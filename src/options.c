/*
  Previous - options.c

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.

  Functions for showing and parsing all of Previous' command line options.

  To add a new option:
  - Add option ID to the enum
  - Add the option information to PreviousOptions[]
  - Add required actions for that ID to switch in Opt_ParseParameters()
*/
const char Options_fileid[] = "Previous options.c";

#include <ctype.h>
#include <assert.h>

#include "main.h"
#include "options.h"
#include "configuration.h"
#include "control.h"
#include "dialog.h"
#include "file.h"
#include "filename.h"
#include "log.h"
#include "scc.h"
#include "str.h"
#include "debugui.h"
#ifdef WIN32
#include "gui-win/opencon.h"
#endif


/* Opt_StrCpy() option types.
 *
 * If both a dir/file string and a bool enabling given device are
 * provided, "" / "none" as dir/file string disables given device
 */
typedef enum {
	CHECK_NONE,	/* create file if it does not exist */
	CHECK_FILE,	/* given file needs to exist */
	CHECK_DIR	/* given dir needs to exist */
} fs_check_t;


/*  List of supported options. */
typedef enum {
	OPT_HEADER,      /* options section header */

	OPT_HELP,        /* general options */
	OPT_VERSION,
	OPT_CONFIRMQUIT,
	OPT_CONFIGFILE,
	OPT_DIALOGS,

	OPT_MACHINE,     /* system options */
	OPT_ROM,
	OPT_MEMSIZE,
	OPT_REALTIME,

	OPT_FULLSCREEN,  /* display options */
	OPT_WINDOW,
	OPT_STATUSBAR,
	OPT_SCRSHOT_DIR,

	OPT_SOUND,       /* sound options */

	OPT_BOOT,        /* boot options */

	OPT_SCSI,        /* scsi disk options */
	OPT_SCSI_RO,
	OPT_SCSI_CDROM,
	OPT_SCSI_FLP,
	OPT_SCSI_FLP_RO,

	OPT_MO,          /* mo disk options */
	OPT_MO_RO,

	OPT_FLOPPY,      /* floppy disk options*/
	OPT_FLOPPY_RO,

	OPT_ETHERNET,    /* network options */
	OPT_NFS,

	OPT_SCCA_IN,     /* serial port options */
	OPT_SCCA_OUT,
	OPT_SCCB_IN,
	OPT_SCCB_OUT,

	OPT_TRACE,       /* debug options */
	OPT_TRACEFILE,
	OPT_MSG_REPEAT,
	OPT_PARSE,
	OPT_SAVECONFIG,
	OPT_CONTROLSOCKET,
	OPT_CMDFIFO,
	OPT_LOGFILE,
	OPT_LOGLEVEL,
	OPT_ALERTLEVEL,

	OPT_TIMEOUT,     /* unattended run options */
	OPT_EXITWHEN,
	OPT_EXITON,

	/* needs to be after last valid option, to terminate options help */
	OPT_ERROR,
	OPT_CONTINUE
} opt_id_t;

typedef struct {
	opt_id_t id;		/* option ID */
	const char *chr;	/* short option */
	const char *str;	/* long option */
	const char *arg;	/* type name for argument, if any */
	const char *desc;	/* option description */
} opt_t;

/* These should be kept in the same order as the enums */
static const opt_t PreviousOptions[] = {

	{ OPT_HEADER, NULL, NULL, NULL, "General" },
	{ OPT_HELP,      "-h", "--help",
	  NULL, "Print this help text and exit" },
	{ OPT_VERSION,   "-v", "--version",
	  NULL, "Print version number and exit" },
	{ OPT_CONFIRMQUIT, NULL, "--confirm-quit",
	  "<bool>", "Whether Previous confirms quit" },
	{ OPT_CONFIGFILE, "-c", "--configfile",
	  "<file>", "Read (additional) configuration values from <file>" },
	{ OPT_DIALOGS, NULL, "--dialogs",
	  "<bool>", "Whether GUI dialogs may be shown (off for unattended runs)" },

	{ OPT_HEADER, NULL, NULL, NULL, "System" },
	{ OPT_MACHINE, NULL, "--machine",
	  "<x>", "Machine type (x=computer/cube/turbo-cube/station/turbo-station/color-station/turbo-color-station)" },
	{ OPT_ROM, NULL, "--rom",
	  "<file>", "Use ROM image <file> for the selected machine type" },
	{ OPT_MEMSIZE, NULL, "--memsize",
	  "<n>", "Memory size in MiB, split over the 4 banks (multiple of 4)" },
	{ OPT_REALTIME, NULL, "--realtime",
	  "<bool>", "Use realtime mode" },

	{ OPT_HEADER, NULL, NULL, NULL, "Display" },
	{ OPT_FULLSCREEN,"-f", "--fullscreen",
	  NULL, "Start emulator in fullscreen mode" },
	{ OPT_WINDOW,    "-w", "--window",
	  NULL, "Start emulator in windowed mode" },
	{ OPT_STATUSBAR, NULL, "--statusbar",
	  "<bool>", "Show statusbar (with disk activity etc)" },
	{ OPT_SCRSHOT_DIR, NULL, "--screenshot-dir",
	  "<dir>", "Save screenshots (and printer output) in the directory <dir>" },

	{ OPT_HEADER, NULL, NULL, NULL, "Sound" },
	{ OPT_SOUND,   NULL, "--sound",
	  "<bool>", "Enable/disable sound" },

	{ OPT_HEADER, NULL, NULL, NULL, "Boot" },
	{ OPT_BOOT, NULL, "--boot",
	  "<x>", "Boot device (x=scsi/mo/floppy/ethernet/none)" },

	{ OPT_HEADER, NULL, NULL, NULL, "SCSI disk" },
	{ OPT_SCSI, NULL, "--scsi",
	  "<n>=<file>", "Attach hard disk image <file> as SCSI target <n> (0-7)" },
	{ OPT_SCSI_RO, NULL, "--scsi-ro",
	  "<n>=<file>", "Same as --scsi, but write protected" },
	{ OPT_SCSI_CDROM, NULL, "--scsi-cdrom",
	  "<n>=<file>", "Attach CD-ROM image <file> as SCSI target <n> (0-7)" },
	{ OPT_SCSI_FLP, NULL, "--scsi-floppy",
	  "<n>=<file>", "Attach floppy image <file> as SCSI target <n> (0-7)" },
	{ OPT_SCSI_FLP_RO, NULL, "--scsi-floppy-ro",
	  "<n>=<file>", "Same as --scsi-floppy, but write protected" },

	{ OPT_HEADER, NULL, NULL, NULL, "Magneto-optical disk" },
	{ OPT_MO, NULL, "--mo",
	  "<n>=<file>", "Insert magneto-optical disk image <file> in drive <n> (0-1)" },
	{ OPT_MO_RO, NULL, "--mo-ro",
	  "<n>=<file>", "Same as --mo, but write protected" },

	{ OPT_HEADER, NULL, NULL, NULL, "Floppy disk" },
	{ OPT_FLOPPY, NULL, "--floppy",
	  "<n>=<file>", "Insert floppy image <file> in drive <n> (0-1)" },
	{ OPT_FLOPPY_RO, NULL, "--floppy-ro",
	  "<n>=<file>", "Same as --floppy, but write protected" },

	{ OPT_HEADER, NULL, NULL, NULL, "Network" },
	{ OPT_ETHERNET, NULL, "--ethernet",
	  "<bool>", "Connect ethernet" },
	{ OPT_NFS, NULL, "--nfs",
	  "<dir>", "Share <dir> with the guest via the internal NFS server (up to 4)" },

	{ OPT_HEADER, NULL, NULL, NULL, "Serial port" },
	{ OPT_SCCA_IN, NULL, "--scc-a-in",
	  "<file>", "Enable SCC channel A and use <file> as the input" },
	{ OPT_SCCA_OUT, NULL, "--scc-a-out",
	  "<file>", "Enable SCC channel A and use <file> as the output" },
	{ OPT_SCCB_IN, NULL, "--scc-b-in",
	  "<file>", "Enable SCC channel B and use <file> as the input" },
	{ OPT_SCCB_OUT, NULL, "--scc-b-out",
	  "<file>", "Enable SCC channel B and use <file> as the output" },

	{ OPT_HEADER, NULL, NULL, NULL, "Debug" },
	{ OPT_TRACE,   NULL, "--trace",
	  "<flags>", "Activate emulation tracing, see '--trace help'" },
	{ OPT_TRACEFILE, NULL, "--trace-file",
	  "<file>", "Save trace output to <file> (default=stderr)" },
	{ OPT_MSG_REPEAT, NULL, "--msg-repeat",
	  NULL, "Toggle log/trace message repeats (default=suppress)" },
	{ OPT_PARSE, NULL, "--parse",
	  "<file>", "Parse/execute debugger commands from <file>" },
	{ OPT_SAVECONFIG, NULL, "--saveconfig",
	  NULL, "Save current Previous configuration and exit" },
#if HAVE_UNIX_DOMAIN_SOCKETS
	{ OPT_CONTROLSOCKET, NULL, "--control-socket",
	  "<file>", "Previous connects to given socket for commands" },
	{ OPT_CMDFIFO, NULL, "--cmd-fifo",
	  "<file>", "Previous creates & reads commands from given fifo" },
#endif
	{ OPT_LOGFILE, NULL, "--log-file",
	  "<file>", "Save log output to <file> (default=stderr)" },
	{ OPT_LOGLEVEL, NULL, "--log-level",
	  "<x>", "Log output level (x=debug/todo/info/warn/error/fatal)" },
	{ OPT_ALERTLEVEL, NULL, "--alert-level",
	  "<x>", "Show dialog for log messages above given level" },

	{ OPT_HEADER, NULL, NULL, NULL, "Unattended run" },
	{ OPT_TIMEOUT, NULL, "--timeout",
	  "<n>", "Quit after <n> seconds (exit value 124)" },
	{ OPT_EXITWHEN, NULL, "--exit-when",
	  "<file>", "Quit as soon as <file> exists (exit value 0)" },
	{ OPT_EXITON, NULL, "--exit-on",
	  "<text>", "Quit as soon as the guest sends <text> on a serial port (exit value 0)" },

	{ OPT_ERROR, NULL, NULL, NULL, NULL }
};


/**
 * Show version string and license.
 */
static void Opt_ShowVersion(void)
{
#ifdef WIN32
	/* Opt_ShowVersion() is called for all info exit paths,
	 * so having this here should enable console for everything
	 * relevant on Windows.
	 */
	Win_ForceCon();
#endif
	printf("\n" PROG_NAME
	       " - the NeXT computer emulator.\n\n"
	       "Previous is free software licensed under the GNU General"
	       " Public License.\n\n");
}


/**
 * Calculate option + value len
 */
static unsigned int Opt_OptionLen(const opt_t *opt)
{
	unsigned int len;
	len = strlen(opt->str);
	if (opt->arg)
	{
		len += strlen(opt->arg);
		len += 1;
		/* with arg, short options go to another line */
	}
	else
	{
		if (opt->chr)
		{
			/* ' or -c' */
			len += 6;
		}
	}
	return len;
}


/**
 * Show single option
 */
static void Opt_ShowOption(const opt_t *opt, unsigned int maxlen)
{
	char buf[64];
	if (!maxlen)
	{
		maxlen = Opt_OptionLen(opt);
	}
	assert(maxlen < sizeof(buf));
	if (opt->arg)
	{
		sprintf(buf, "%s %s", opt->str, opt->arg);
		printf("  %-*s %s\n", maxlen, buf, opt->desc);
		if (opt->chr)
		{
			printf("    or %s %s\n", opt->chr, opt->arg);
		}
	}
	else
	{
		if (opt->chr)
		{
			sprintf(buf, "%s or %s", opt->str, opt->chr);
			printf("  %-*s %s\n", maxlen, buf, opt->desc);
		}
		else
		{
			printf("  %-*s %s\n", maxlen, opt->str, opt->desc);
		}
	}
}

/**
 * Show options for section starting from 'start_opt',
 * return next option after this section.
 */
static const opt_t *Opt_ShowHelpSection(const opt_t *start_opt)
{
	const opt_t *opt, *last;
	unsigned int len, maxlen = 0;
	const char *previous = NULL;

	/* find longest option name and check option IDs */
	for (opt = start_opt; opt->id != OPT_HEADER && opt->id != OPT_ERROR; opt++)
	{
		len = Opt_OptionLen(opt);
		if (len > maxlen)
		{
			maxlen = len;
		}
	}
	last = opt;

	/* output all options */
	for (opt = start_opt; opt != last; opt++)
	{
		if (previous != opt->str)
		{
			Opt_ShowOption(opt, maxlen);
		}
		previous = opt->str;
	}
	return last;
}


/**
 * Show help text.
 */
static void Opt_ShowHelp(void)
{
	const opt_t *opt = PreviousOptions;

	Opt_ShowVersion();
	printf("Usage:\n previous [options]\n");

	while(opt->id != OPT_ERROR)
	{
		if (opt->id == OPT_HEADER)
		{
			assert(opt->desc);
			printf("\n%s options:\n", opt->desc);
			opt++;
		}
		opt = Opt_ShowHelpSection(opt);
	}
	printf("\nSpecial option values:\n"
	       "<bool>  Disable by using 'n', 'no', 'off', 'false', or '0'\n"
	       "        Enable by using 'y', 'yes', 'on', 'true' or '1'\n"
	       "<file>  Setting the file to 'none' disables given device or disk\n"
	       "\nExit values:\n"
	       "        %d = ok, %d = bad option or configuration, %d = missing file,\n"
	       "        %d = cpu halted, %d = timeout reached\n",
	       QUIT_OK, QUIT_ERROR, QUIT_MISSING_FILE, QUIT_CPU_HALT, QUIT_TIMEOUT);
}


/**
 * Show Previous version and usage.
 * If 'error' given, show that error message.
 * If 'optid' != OPT_ERROR, tells for which option the error is,
 * otherwise 'value' is show as the option user gave.
 * Return false if error string was given, otherwise true
 */
static bool Opt_ShowError(int optid, const char *value, const char *error)
{
	const opt_t *opt;

	assert(optid > 0);  /* enum zero is OPT_HEADER */

	Opt_ShowVersion();
	printf("Usage:\n previous [options]\n\n"
	       "Try option \"-h\" or \"--help\" to display more information.\n");

	if (error)
	{
		if (optid == OPT_ERROR)
		{
			fprintf(stderr, "\nError: %s (%s)\n", error, value);
		}
		else
		{
			for (opt = PreviousOptions; opt->id != OPT_ERROR; opt++)
			{
				/* enum signedness is implementation dependent,
				 * only in C23 one could specify enum type
				 */
				if ((opt_id_t)optid == opt->id)
					break;
			}
			if (value != NULL)
			{
				fprintf(stderr,
					"\nError while parsing argument \"%s\" for option \"%s\":\n"
					"  %s\n", value, opt->str, error);
			}
			else
			{
				fprintf(stderr, "\nError (%s): %s\n", opt->str, error);
			}
			fprintf(stderr, "\nOption usage:\n");
			Opt_ShowOption(opt, 0);
		}
		return false;
	}
	return true;
}

/**
 * If 'conf' given, set it:
 * - true if given option 'arg' is y/yes/on/true/1
 * - false if given option 'arg' is n/no/off/false/0
 * Return false for any other value + show error, otherwise return true
 */
static bool Opt_Bool(const char *arg, opt_id_t optid, bool *conf)
{
	const char *enablers[] = { "y", "yes", "on", "true", "1", NULL };
	const char *disablers[] = { "n", "no", "off", "false", "0", NULL };
	const char **bool_str, *orig = arg;
	char *input, *str;

	input = strdup(arg);
	str = input;
	while (*str)
	{
		*str++ = tolower((unsigned char)*arg++);
	}
	for (bool_str = enablers; *bool_str; bool_str++)
	{
		if (strcmp(input, *bool_str) == 0)
		{
			free(input);
			if (conf)
			{
				*conf = true;
			}
			return true;
		}
	}
	for (bool_str = disablers; *bool_str; bool_str++)
	{
		if (strcmp(input, *bool_str) == 0)
		{
			free(input);
			if (conf)
			{
				*conf = false;
			}
			return true;
		}
	}
	free(input);
	return Opt_ShowError(optid, orig, "Not a <bool> value");
}

/**
 * Parse "<drive>=<value>". If single digit "<drive>" and/or '=' missing,
 * assume drive ID 0, and interpret whole arg as "<value>".
 * Return parsed "<value>", and set "<drive>".
 */
static const char *Opt_DriveValue(const char *arg, int *drive)
{
	if (strlen(arg) > 2 && isdigit((unsigned char)arg[0]) && arg[1] == '=')
	{
		*drive = arg[0] - '0';
		return arg + 2;
	}
	*drive = 0;
	return arg;
}


/**
 * checks str argument against options of type "--option<digit>".
 * If match is found, returns ID for that, otherwise OPT_CONTINUE
 * and OPT_ERROR for errors.
 */
static opt_id_t Opt_CheckBracketValue(const opt_t *opt, const char *str)
{
	const char *bracket, *optstr;
	size_t offset;
	int digit, i;

	if (!opt->str)
	{
		return OPT_CONTINUE;
	}
	bracket = strchr(opt->str, '<');
	if (!bracket)
	{
		return OPT_CONTINUE;
	}
	offset = bracket - opt->str;
	if (strncmp(opt->str, str, offset) != 0)
	{
		return OPT_CONTINUE;
	}
	digit = str[offset] - '0';
	if (digit < 0 || digit > 9)
	{
		return OPT_CONTINUE;
	}
	if (str[offset+1])
	{
		return OPT_CONTINUE;
	}
	optstr = opt->str;
	for (i = 0; opt->str == optstr; opt++, i++)
	{
		if (i == digit)
		{
			return opt->id;
		}
	}
	/* fprintf(stderr, "opt: %s (%d), str: %s (%d), digit: %d\n",
		opt->str, offset+1, str, strlen(str), digit);
	 */
	return OPT_ERROR;
}


/**
 * matches string under given index in the argv against all Previous
 * short and long options. If match is found, returns ID for that,
 * otherwise shows help and returns OPT_ERROR.
 *
 * If option is supposed to have argument, checks that there's one,
 * and increments index accordingly on success.
 */
static opt_id_t Opt_WhichOption(int argc, const char * const argv[], int *idx)
{
	const opt_t *opt;
	const char *str = argv[*idx];
	opt_id_t id;

	for (opt = PreviousOptions; opt->id != OPT_ERROR; opt++)
	{
		/* exact option name matches? */
		if (!((opt->str && !strcmp(str, opt->str)) ||
		      (opt->chr && !strcmp(str, opt->chr))))
		{
			/* no, maybe name<digit> matches? */
			id = Opt_CheckBracketValue(opt, str);
			if (id == OPT_CONTINUE)
			{
				continue;
			}
			if (id == OPT_ERROR)
			{
				break;
			}
		}
		/* matched, check args */
		if (opt->arg)
		{
			int argi = *idx + 1;
			if (argi >= argc)
			{
				Opt_ShowError(opt->id, NULL, "Missing argument");
				return OPT_ERROR;
			}
			*idx = argi;
		}
		return opt->id;
	}
	Opt_ShowError(OPT_ERROR, argv[*idx], "Unrecognized option");
	return OPT_ERROR;
}


/**
 * Copy option 'path' value to 'dst' string, unless 'check' is requested
 * and given item does not exist.
 *
 * If a pointer to (bool) 'enabled' variable is given, set that true,
 * unless 'path' is "" (or "none"), in which case 'dst' is left unmodified,
 * and  'enabled' (= bool enabling given device) is set to false.
 *
 * Return false if there were errors, otherwise true
 */
static bool Opt_StrCpy(opt_id_t optid, fs_check_t check, char *dst, const char *path, size_t dstlen, bool *enabled)
{
	const char *error = NULL;

	switch (check)
	{
	case CHECK_NONE:
		break;
	case CHECK_FILE:
		if (!File_Exists(path))
		{
			error = "Given file does not exist, or permissions prevent access to it!";
		}
		break;
	case CHECK_DIR:
		if (!File_DirExists(path))
		{
			error = "Given directory does not exist, or permissions prevent access to it!";
		}
		break;
	}

	if (enabled)
	{
		*enabled = false;
		if(!*path)
		{
			/* "" disables unconditionally */
			return true;
		}
		if (error)
		{
			/* "none" disables when item does not exist */
			if (strcasecmp(path, "none") == 0)
			{
				return true;
			}
			return Opt_ShowError(optid, path, error);
		}
		/* no error => enable device option */
		*enabled = true;
	}
	else if (error)
	{
		return Opt_ShowError(optid, path, error);
	}

	if (strlen(path) >= dstlen)
	{
		return Opt_ShowError(optid, path, "Path too long!");
	}
	strcpy(dst, path);
	return true;
}


/**
 * Select machine type, then let Configuration_SetSystemDefaults()
 * fill in the matching CPU, FPU, DSP, SCSI chip, RTC and memory.
 */
static bool Opt_SetMachine(const char *arg)
{
	static const struct {
		const char *name;
		MACHINETYPE type;
		bool turbo, color;
	} machines[] = {
		{ "computer",            NEXT_CUBE030, false, false },
		{ "cube",                NEXT_CUBE040, false, false },
		{ "turbo-cube",          NEXT_CUBE040, true,  false },
		{ "station",             NEXT_STATION, false, false },
		{ "color-station",       NEXT_STATION, false, true  },
		{ "turbo-station",       NEXT_STATION, true,  false },
		{ "turbo-color-station", NEXT_STATION, true,  true  }
	};
	int i;

	for (i = 0; i < ARRAY_SIZE(machines); i++)
	{
		if (strcasecmp(arg, machines[i].name) == 0)
		{
			ConfigureParams.System.nMachineType = machines[i].type;
			ConfigureParams.System.bTurbo = machines[i].turbo;
			ConfigureParams.System.bColor = machines[i].color;
			Configuration_SetSystemDefaults();
			return true;
		}
	}
	return Opt_ShowError(OPT_MACHINE, arg, "Unknown machine type");
}

/**
 * Return ROM path setting for the currently selected machine
 */
static char *Opt_RomSlot(void)
{
	if (ConfigureParams.System.nMachineType == NEXT_CUBE030)
		return ConfigureParams.Rom.szRom030FileName;
	if (ConfigureParams.System.bTurbo)
		return ConfigureParams.Rom.szRomTurboFileName;
	return ConfigureParams.Rom.szRom040FileName;
}

static bool Opt_SetScsi(int optid, const char *arg, SCSI_DEVTYPE type, bool ro)
{
	int id;
	const char *path = Opt_DriveValue(arg, &id);
	SCSIDISK *disk;

	if (id < 0 || id >= ESP_MAX_DEVS + 1)
	{
		return Opt_ShowError(optid, arg, "Invalid SCSI target ID");
	}
	disk = &ConfigureParams.SCSI.target[id];
	if (!Opt_StrCpy(optid, CHECK_FILE, disk->szImageName, path,
	                sizeof(disk->szImageName), &disk->bDiskInserted))
	{
		return false;
	}
	disk->nDeviceType = disk->bDiskInserted ? type : SD_NONE;
	disk->bWriteProtected = ro;
	return true;
}

static bool Opt_SetMO(int optid, const char *arg, bool ro)
{
	int n;
	const char *path = Opt_DriveValue(arg, &n);
	MODISK *disk;

	if (n < 0 || n >= MO_MAX_DRIVES)
	{
		return Opt_ShowError(optid, arg, "Invalid MO drive number");
	}
	disk = &ConfigureParams.MO.drive[n];
	if (!Opt_StrCpy(optid, CHECK_FILE, disk->szImageName, path,
	                sizeof(disk->szImageName), &disk->bDiskInserted))
	{
		return false;
	}
	if (disk->bDiskInserted)
		disk->bDriveConnected = true;
	disk->bWriteProtected = ro;
	return true;
}

static bool Opt_SetFloppy(int optid, const char *arg, bool ro)
{
	int n;
	const char *path = Opt_DriveValue(arg, &n);
	FLPDISK *disk;

	if (n < 0 || n >= FLP_MAX_DRIVES)
	{
		return Opt_ShowError(optid, arg, "Invalid floppy drive number");
	}
	disk = &ConfigureParams.Floppy.drive[n];
	if (!Opt_StrCpy(optid, CHECK_FILE, disk->szImageName, path,
	                sizeof(disk->szImageName), &disk->bDiskInserted))
	{
		return false;
	}
	if (disk->bDiskInserted)
		disk->bDriveConnected = true;
	disk->bWriteProtected = ro;
	return true;
}


/**
 * parse all Previous command line options and set Previous state accordingly.
 * Returns true if everything was OK, false otherwise.
 */
bool Opt_ParseParameters(int argc, const char * const argv[])
{
	const char *errstr, *arg;
	int ok = true;
	int nfs = 0;
	opt_id_t optid;
	int level;
	int i, val;

	for(i = 1; i < argc; i++)
	{
		/* WhichOption() checks also that there is an argument,
		 * for options that need one, so we don't need to check
		 * that below.  It also increments it automatically.
		 */
		optid = Opt_WhichOption(argc, argv, &i);
		arg = argv[i];

		switch(optid)
		{
			/* general options */
		case OPT_HELP:
			Opt_ShowHelp();
			return false;

		case OPT_VERSION:
			Opt_ShowVersion();
			return false;

		case OPT_CONFIRMQUIT:
			ok = Opt_Bool(arg, OPT_CONFIRMQUIT, &ConfigureParams.Log.bConfirmQuit);
			break;

		case OPT_CONFIGFILE:
			ok = Opt_StrCpy(OPT_CONFIGFILE, CHECK_FILE, sConfigFileName,
					arg, sizeof(sConfigFileName), NULL);
			if (ok)
			{
				Configuration_Load(NULL);
			}
			break;

		case OPT_DIALOGS:
			ok = Opt_Bool(arg, OPT_DIALOGS, &bSuppressDialogs);
			bSuppressDialogs = !bSuppressDialogs;
			break;

			/* system options */
		case OPT_MACHINE:
			ok = Opt_SetMachine(arg);
			break;

		case OPT_ROM:
			ok = Opt_StrCpy(OPT_ROM, CHECK_FILE, Opt_RomSlot(),
					arg, FILENAME_MAX, NULL);
			break;

		case OPT_MEMSIZE:
			val = atoi(arg);
			if (val <= 0 || val % 4)
			{
				return Opt_ShowError(OPT_MEMSIZE, arg, "Memory size must be a positive multiple of 4");
			}
			for (int b = 0; b < 4; b++)
			{
				ConfigureParams.Memory.nMemoryBankSize[b] = val / 4;
			}
			break;

		case OPT_REALTIME:
			ok = Opt_Bool(arg, OPT_REALTIME, &ConfigureParams.System.bRealtime);
			break;

			/* display options */
		case OPT_FULLSCREEN:
			ConfigureParams.Screen.bFullScreen = true;
			break;

		case OPT_WINDOW:
			ConfigureParams.Screen.bFullScreen = false;
			break;

		case OPT_STATUSBAR:
			ok = Opt_Bool(arg, OPT_STATUSBAR, &ConfigureParams.Screen.bShowStatusbar);
			break;

		case OPT_SCRSHOT_DIR:
			ok = Opt_StrCpy(OPT_SCRSHOT_DIR, CHECK_DIR, ConfigureParams.Printer.szPrintToFileName,
					arg, sizeof(ConfigureParams.Printer.szPrintToFileName), NULL);
			break;

			/* sound options */
		case OPT_SOUND:
			ok = Opt_Bool(arg, OPT_SOUND, &ConfigureParams.Sound.bEnableSound);
			break;

			/* boot options */
		case OPT_BOOT:
			if      (!strcasecmp(arg, "none"))     ConfigureParams.Boot.nBootDevice = BOOT_ROM;
			else if (!strcasecmp(arg, "scsi"))     ConfigureParams.Boot.nBootDevice = BOOT_SCSI;
			else if (!strcasecmp(arg, "mo"))       ConfigureParams.Boot.nBootDevice = BOOT_MO;
			else if (!strcasecmp(arg, "floppy"))   ConfigureParams.Boot.nBootDevice = BOOT_FLOPPY;
			else if (!strcasecmp(arg, "ethernet")) ConfigureParams.Boot.nBootDevice = BOOT_ETHERNET;
			else return Opt_ShowError(OPT_BOOT, arg, "Unknown boot device");
			break;

			/* disk options */
		case OPT_SCSI:
			ok = Opt_SetScsi(OPT_SCSI, arg, SD_HARDDISK, false);
			break;

		case OPT_SCSI_RO:
			ok = Opt_SetScsi(OPT_SCSI_RO, arg, SD_HARDDISK, true);
			break;

		case OPT_SCSI_CDROM:
			ok = Opt_SetScsi(OPT_SCSI_CDROM, arg, SD_CD, true);
			break;

		case OPT_SCSI_FLP:
			ok = Opt_SetScsi(OPT_SCSI_FLP, arg, SD_FLOPPY, false);
			break;

		case OPT_SCSI_FLP_RO:
			ok = Opt_SetScsi(OPT_SCSI_FLP_RO, arg, SD_FLOPPY, true);
			break;

		case OPT_MO:
			ok = Opt_SetMO(OPT_MO, arg, false);
			break;

		case OPT_MO_RO:
			ok = Opt_SetMO(OPT_MO_RO, arg, true);
			break;

		case OPT_FLOPPY:
			ok = Opt_SetFloppy(OPT_FLOPPY, arg, false);
			break;

		case OPT_FLOPPY_RO:
			ok = Opt_SetFloppy(OPT_FLOPPY_RO, arg, true);
			break;

			/* network options */
		case OPT_ETHERNET:
			ok = Opt_Bool(arg, OPT_ETHERNET, &ConfigureParams.Ethernet.bEthernetConnected);
			break;

		case OPT_NFS:
			if (nfs >= EN_MAX_SHARES)
			{
				return Opt_ShowError(OPT_NFS, arg, "Too many NFS shares");
			}
			ok = Opt_StrCpy(OPT_NFS, CHECK_DIR, ConfigureParams.Ethernet.nfs[nfs].szPathName,
					arg, sizeof(ConfigureParams.Ethernet.nfs[nfs].szPathName), NULL);
			if (ok)
			{
				nfs++;
				ConfigureParams.Ethernet.bEthernetConnected = true;
			}
			break;

			/* serial port options */
		case OPT_SCCA_IN:
			ok = Opt_StrCpy(OPT_SCCA_IN, CHECK_NONE, ConfigureParams.Serial.channel[0].szInputName,
					arg, sizeof(ConfigureParams.Serial.channel[0].szInputName),
					&ConfigureParams.Serial.channel[0].bEnabled);
			break;

		case OPT_SCCA_OUT:
			ok = Opt_StrCpy(OPT_SCCA_OUT, CHECK_NONE, ConfigureParams.Serial.channel[0].szOutputName,
					arg, sizeof(ConfigureParams.Serial.channel[0].szOutputName),
					&ConfigureParams.Serial.channel[0].bEnabled);
			break;

		case OPT_SCCB_IN:
			ok = Opt_StrCpy(OPT_SCCB_IN, CHECK_NONE, ConfigureParams.Serial.channel[1].szInputName,
					arg, sizeof(ConfigureParams.Serial.channel[1].szInputName),
					&ConfigureParams.Serial.channel[1].bEnabled);
			break;

		case OPT_SCCB_OUT:
			ok = Opt_StrCpy(OPT_SCCB_OUT, CHECK_NONE, ConfigureParams.Serial.channel[1].szOutputName,
					arg, sizeof(ConfigureParams.Serial.channel[1].szOutputName),
					&ConfigureParams.Serial.channel[1].bEnabled);
			break;

			/* debug options */
		case OPT_TRACE:
			errstr = Log_CheckTraceOptions(arg);
			if (errstr)
			{
				if (!errstr[0])
				{
					/* silent parsing termination */
					return false;
				}
				return Opt_ShowError(OPT_TRACE, arg, errstr);
			}
			Log_SetTraceOptions(arg);
			break;

		case OPT_TRACEFILE:
			ok = Opt_StrCpy(OPT_TRACEFILE, CHECK_NONE, ConfigureParams.Log.sTraceFileName,
					arg, sizeof(ConfigureParams.Log.sTraceFileName),
					NULL);
			break;

		case OPT_MSG_REPEAT:
			Log_ToggleMsgRepeat();
			break;

		case OPT_CONTROLSOCKET:
			errstr = Control_SetSocket(arg);
			if (errstr)
			{
				return Opt_ShowError(OPT_CONTROLSOCKET, arg, errstr);
			}
			break;

		case OPT_CMDFIFO:
			errstr = Control_SetFifo(arg);
			if (errstr)
			{
				return Opt_ShowError(OPT_CMDFIFO, arg, errstr);
			}
			break;

		case OPT_LOGFILE:
			ok = Opt_StrCpy(OPT_LOGFILE, CHECK_NONE, ConfigureParams.Log.sLogFileName,
					arg, sizeof(ConfigureParams.Log.sLogFileName),
					NULL);
			break;

		case OPT_PARSE:
			ok = DebugUI_AddParseFile(arg);
			break;

		case OPT_SAVECONFIG:
			Configuration_Save();
			exit(QUIT_OK);
			break;

		case OPT_LOGLEVEL:
			level = Log_ParseOptions(arg);
			if (level == LOG_NONE)
			{
				return Opt_ShowError(OPT_LOGLEVEL, arg, "Unknown log level!");
			}
			ConfigureParams.Log.nTextLogLevel = level;
			Log_SetLevels();
			break;

		case OPT_ALERTLEVEL:
			ConfigureParams.Log.nAlertDlgLogLevel = Log_ParseOptions(arg);
			if (ConfigureParams.Log.nAlertDlgLogLevel == LOG_NONE)
			{
				return Opt_ShowError(OPT_ALERTLEVEL, arg, "Unknown alert level!");
			}
			Log_SetLevels();
			break;

			/* unattended run options */
		case OPT_TIMEOUT:
			val = atoi(arg);
			if (val <= 0)
			{
				return Opt_ShowError(OPT_TIMEOUT, arg, "Timeout must be a positive number of seconds");
			}
			Main_SetRunTimeout(val);
			break;

		case OPT_EXITWHEN:
			{
				char path[FILENAME_MAX];
				ok = Opt_StrCpy(OPT_EXITWHEN, CHECK_NONE, path, arg, sizeof(path), NULL);
				if (ok)
					Main_SetExitFile(path);
			}
			break;

		case OPT_EXITON:
			if (!arg[0])
			{
				return Opt_ShowError(OPT_EXITON, arg, "Text must not be empty");
			}
			SCC_Host_SetExitText(arg);
			break;

		case OPT_ERROR:
			/* unknown option or missing option parameter */
			return false;

		default:
			return Opt_ShowError(OPT_ERROR, arg, "Internal Previous error, unhandled option");
		}
		if (!ok)
		{
			/* Opt_Bool() or Opt_StrCpy() failed */
			return false;
		}
	}

	return true;
}

/**
 * parse Previous command line options for setting up logging / tracing
 * before Previous is properly initialized. Returns false for
 * unrecognized options and invalid trace / log settings.
 */
bool Opt_InitLogging(int argc, const char * const argv[])
{
	const char *errstr, *arg;
	bool ok = true;
	opt_id_t optid;
	int i, level;

	for(i = 1; i < argc; i++)
	{
		/* end of options? */
		if (argv[i][0] != '-')
			return true;

		/* WhichOption() checks also that there is an argument,
		 * for options that need one, so we don't need to check
		 * that below.  It also increments it automatically.
		 */
		optid = Opt_WhichOption(argc, argv, &i);
		arg = argv[i];

		switch(optid)
		{
		case OPT_TRACE:
			errstr = Log_CheckTraceOptions(arg);
			if (errstr)
			{
				if (!errstr[0])
				{
					/* silent parsing termination? */
					return false;
				}
				return Opt_ShowError(OPT_TRACE, arg, errstr);
			}
			Log_SetTraceOptions(arg);
			break;

		case OPT_TRACEFILE:
			ok = Opt_StrCpy(OPT_TRACEFILE, CHECK_NONE, ConfigureParams.Log.sTraceFileName,
					arg, sizeof(ConfigureParams.Log.sTraceFileName),
					NULL);
			break;

		case OPT_LOGFILE:
			ok = Opt_StrCpy(OPT_LOGFILE, CHECK_NONE, ConfigureParams.Log.sLogFileName,
					arg, sizeof(ConfigureParams.Log.sLogFileName),
					NULL);
			break;

		case OPT_LOGLEVEL:
			level = Log_ParseOptions(arg);
			if (level == LOG_NONE)
			{
				return Opt_ShowError(OPT_LOGLEVEL, arg, "Unknown log level!");
			}
			ConfigureParams.Log.nTextLogLevel = level;
			Log_SetLevels();
			break;

		case OPT_ERROR:
			/* unknown option or missing option parameter */
			return false;

		default:
			continue;
		}

		if (!ok)
		{
			/* Opt_*() check function failed */
			return false;
		}
	}
	
	return true;
}
