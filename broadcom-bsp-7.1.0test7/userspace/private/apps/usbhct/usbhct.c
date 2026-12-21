/*****************************************************************************
 * Broadcom Proprietary and Confidential. (c)2023 Broadcom. All rights reserved.
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  This software is provided toenables compliance test modes for USB 2.0
 *  and USB 3.1+ testing.

 *  The software displays the following menu which offers choices most of
 *  which are typically required for the USB-IF electrical characterization
 *  of high speed devices. The main test mode choices are similar to what is
 *  offered in the Windows USB-IF test program USBHSET. A device for the
 *  speed under test must be connected to the port under test to identify
 *  the port under test.

 *  Build command: arm-linux-gcc -o usbhct usbhct.c
*****************************************************************************/

#include <asm/types.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <termios.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <linux/usb/ch11.h>
#include <limits.h>

#define VERSION	"v1.2"

#define DEVFILE_PATH	"/sys/kernel/debug/usb"
#define DEV_PATH	"/dev/bus/usb"
#define VER_FN		"/proc/version"
#define IOMEM_FN	"/proc/iomem"
#define XHCI_HCD_PATH	"/sys/bus/platform/drivers/xhci-hcd/"
#define BIND_FN		"/sys/bus/platform/drivers/xhci-hcd/bind"
#define UNBIND_FN	"/sys/bus/platform/drivers/xhci-hcd/unbind"
#define DT_PATH		"/proc/device-tree"
#define STB_MODEL_FN	DT_PATH"/model"
#define BOLT_NAME_FN	DT_PATH"/bolt/name"
#define KLOG_LOW_CMD	"dmesg -n 3"
#define KLOG_TYP_CMD	"dmesg -n 8"

enum {TYP_ANY, TYP_PORT, TYP_DEV, TYP_ROOT};
#define SPD_ANY		0
#define SPD_15		1
#define SPD_3X		9
#define SPD_FS		12
#define SPD_HS		480
#define SPD_SS		5000
#define SPD_SSP		10000

#define USB_CTRL_XFER_TO	100	/* mS */

#define DBG_SHOW_CTLMSG	0x00004000
#define DBG_SHOW_ERRS	0x00001000
#define DBG_SHOW_SCAN3	0x00000400
#define DBG_SHOW_SCAN2	0x00000200
#define DBG_SHOW_SCAN1	0x00000100
#define DBG_SHOW_MISC2	0x00000020
#define DBG_SHOW_PARMS	0x00000010
#define DBG_SHOW_DESC	0x00000002
#define DBG_SHOW_MISC	0x00000001

typedef struct tm_dev_s {
	int	bus;
	int	parent;
	int	port;
	int	hub;
	int	fd;
	char	fn[100];
} tm_dev_t;

static __u32 Chip_id;
static __u32 *xhci_regs;
static char xhci_handle_st[50];
static char xhci_ctrl_pn[100];
static FILE *bind_fp;
static FILE *unbind_fp;
static int Stb;
static __u32 Comp_restart_delay = 1;
static __u32 Dev_remove_period = 60;
static __u32 Debug;

char *TM[] = {  "Reserved",		/* 0 */
		"Test_J",		/* 1 */
		"Test_K",		/* 2 */
		"Test_SE0_NAK",		/* 3 */
		"Test_Packet",		/* 4 */
		"Test_Force_Enable",	/* 5 */
};

/****************************************************************************
  Set up termios to read one character with or without echo
 ****************************************************************************/
static struct termios old, current;

/* Initialize new terminal i/o settings */
void init_termios(int echo)
{
	tcgetattr(0, &old);	/* get curr terminal i/o settings */
	current = old;
	current.c_lflag &= ~ICANON; /* disable buffered i/o */
	if (echo)
		current.c_lflag |= ECHO;
	else
		current.c_lflag &= ~ECHO;
	tcsetattr(0, TCSANOW, &current); /* use new terminal i/o settings */
}

/* Restore old terminal i/o settings */
void reset_termios(void)
{
	tcsetattr(0, TCSANOW, &old);
}

/* Read 1 character - echo defines echo mode */
char _getch(int echo)
{
	char ch;

	init_termios(echo);
	ch = getchar();
	reset_termios();

	return ch;
}

/****************************************************************************
  Write string to sysfs file
 ****************************************************************************/
static void write_sysfs_str(FILE *fp, char *fn, char *st)
{
	int err;

	rewind(fp);
	err = fprintf(fp, "%s\n", st);
	if (err < 0) {
		perror("*** Error writing to sysfs file");
		printf(" - fn=<%s> err=%d\n", fn, err);
	} else
		fflush(fp);
}

/****************************************************************************
  Use USB controller's bind/unbind sysfs files to restart it
 ****************************************************************************/
static void restart_usb(int post_delay)
{
	int i;
	char syscmd[200];

	snprintf(syscmd, sizeof(syscmd), "[ -d %s ]", xhci_ctrl_pn);
	/* Unbind driver, wait for controller file to disappear */
	write_sysfs_str(unbind_fp, UNBIND_FN, xhci_handle_st);
	for (i = 5; (i && !system(syscmd)); --i)
		sleep(1);
	/* Bind driver, wait for controller file to disappear */
	write_sysfs_str(bind_fp, BIND_FN, xhci_handle_st);
	for (i = 5; (i && system(syscmd)); --i)
		sleep(1);
	sleep(post_delay);	/* wait for devices to get enumerated */
}

/****************************************************************************
  Use USBDEVFS to send control message to device
 ****************************************************************************/
static int usb_ctrl_msg(int fd,
			__u8 bRequestType,
			__u8 bRequest,
			__u16 wValue,
			__u16 wIndex,
			__u16 wLength,
			__u32 timeout,  /* in milliseconds */
			void *data,
			int showerr)
{
	int rc;
	struct usbdevfs_ctrltransfer ctrl;

	ctrl.bRequestType = bRequestType;
	ctrl.bRequest = bRequest;
	ctrl.wValue = wValue;
	ctrl.wIndex = wIndex;
	ctrl.wLength = wLength;
	ctrl.timeout = timeout;
	ctrl.data = data;
	if (Debug & DBG_SHOW_CTLMSG) {
		printf("\n- ctlmsg: brt=%02x br=%02x v=%04x i=%04x l=%04x (to=%d)\n",
			bRequestType, bRequest, wValue,
			wIndex, wLength, timeout);
	}
	rc = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
	if (showerr && (rc < 0))
		perror("*** Transfer error");

	return rc;
}

/****************************************************************************
  Parse USB devices file for device or port based on certain criteria
 ****************************************************************************/
static int find_dev(tm_dev_t *dev, int spd_typ, int dev_typ, int lev_typ,
					int f_open, int showerr)
{
	const char *filename = DEVFILE_PATH"/devices";
	char line[200], *st;
	FILE *fp;
	int res, match = 0;
	int bus, lev, parent, port, cnt, addr, spd, maxch;

	fp = fopen(filename, "r");
	if (fp == NULL) {
		perror("*** Error opening proc file");
		printf(" - %s", filename);
		return 0;
	}
	dev->port = 0;

	/* Scan through "devices" file for line with key info */
	while (fgets(line, sizeof(line), fp)) {
		if (line[0] == 'T') {
			res = sscanf(line,
				"T:  Bus=%d Lev=%d Prnt=%d Port=%d Cnt=%d Dev#=%d Spd=%d MxCh=%d",
				&bus, &lev, &parent, &port,
				&cnt, &addr, &spd, &maxch);
				if (Debug & DBG_SHOW_SCAN1)
					printf("%s", line);
				if (Debug & DBG_SHOW_SCAN2)
					printf("Tr: Bus=%d Lev=%d Prnt=%d Port=%d Cnt=%d Dev#=%d Spd=%d MxCh=%d\n",
						bus, lev, parent, port,
						cnt, addr, spd, maxch);
				if (Debug & DBG_SHOW_SCAN3)
					printf("styp %d dtyp %d ltyp %d",
						spd_typ, dev_typ, lev_typ);
			if (res < 7) {
				printf("*** Error scanning T line in proc file <%s> (cnt=%d)\n",
					 filename, res);
				fclose(fp);
				return 0;
			} else if (res == 7)	/* LS special case...Spd=1.5 */
				maxch = 0;
			if (lev >= lev_typ) {
				if ((maxch == 0) &&	/* look for device */
				    ((spd_typ == SPD_ANY) ||
				     (spd == spd_typ))) {
					match = 1;
				}
				if ((spd_typ == SPD_3X) && (spd >= SPD_SS))
					match = 2;
				if (dev_typ == TYP_ANY)	/* look for hub */
					match = 3;
			}
			if (Debug & DBG_SHOW_SCAN3)
				printf("; match %d\n", match);
			if (match)
				break;
		}
	}
	fclose(fp);
	if (match) {
		/* check if USB3.x XHCI with only USB 2.0 ports */
		if ((dev_typ == TYP_ROOT) && (maxch == 0))
			dev->port = 0;
		else
			if ( port  >= (INT_MAX -1) ) {
				perror("*** variable port was overflowed!");
				return -1;
			}
			else
				dev->port = port + 1;
	}
	if (f_open) {
		if (match) {
			dev->bus = bus;
			dev->parent = lev ? parent : 1;
			if (lev > 1)
				dev->hub = 1;
			snprintf(dev->fn, sizeof(dev->fn), "%s/%03d/%03d", DEV_PATH, bus,
				((dev_typ == TYP_DEV) ? addr : parent));
			if (Debug & DBG_SHOW_MISC) {
				printf("*** Found %s %s  (port %d)\n",
					((dev_typ == TYP_DEV) ? "dev" : "hub"),
					dev->fn, dev->port);
			}
			dev->fd = open(dev->fn, O_WRONLY);
			if (dev->fd < 0) {
				perror("*** Error opening device file");
				printf(" - %s\n", dev->fn);
				return -1;
			}
		} else if (showerr) {
			if (spd_typ == SPD_ANY)
				st = "";
			else
				st = (spd_typ == 480) ? "HS " : "SS(P) ";
			printf("*** No %sdevice was found to identify test port\n",
				st);
		}
	}

	return dev->port;
}

/****************************************************************************
  Set up USB 2.0 port in test mode
 ****************************************************************************/
static int set_testmode(int test)
{
	tm_dev_t dev, tmp;
	int rc, i;

	memset(&dev, 0, sizeof(dev));
	rc = find_dev(&dev, SPD_HS, TYP_PORT, 1, 1, 1);
	if (rc <= 0)
	{
		close(dev.fd);
		return rc;
	}
	printf("*** Remove device...");
	fflush(stdout);
	i = Dev_remove_period;
	while (find_dev(&tmp, SPD_HS, TYP_PORT, 1, 0, 1) && i) {
		sleep(1);
		--i;
	}
	if (i == 0) {
		printf("timed out!\n");
		close(dev.fd);
		return -1;
	}
	printf("\n");
	rc = usb_ctrl_msg(dev.fd, (USB_DIR_OUT | USB_RT_PORT),
			  USB_REQ_SET_FEATURE, USB_PORT_FEAT_TEST,
			  ((test << 8) | dev.port),
			  0, 0, NULL, 1);
	if (!rc && test)
		printf("Set %sport %d to test mode %d (%s)\n",
			(dev.hub ? "hub " : ""),
			dev.port, test, TM[test]);
	close(dev.fd);

	return 1;
}

/****************************************************************************
  Suspend or resume USB 2.0 port
 ****************************************************************************/
static int set_suspend(int on)
{
	tm_dev_t dev;
	int rc;

	memset(&dev, 0, sizeof(dev));
	rc = find_dev(&dev, SPD_HS, TYP_PORT, 1, 1, 1);
	if (rc <= 0)
	{
		close(dev.fd);
		return rc;
	}
	rc = usb_ctrl_msg(dev.fd, (USB_DIR_OUT | USB_RT_PORT),
			  (on ? USB_REQ_SET_FEATURE : USB_REQ_CLEAR_FEATURE),
			  USB_PORT_FEAT_SUSPEND,
			  dev.port, 0, 0, NULL, 1);
	if (!rc) {
		printf("Set %sport %d to %s\n",
			(dev.hub ? "hub " : ""), dev.port,
			(on ? "suspend" : "resume"));
	}
	close(dev.fd);

	return 1;
}

/****************************************************************************
  Reset USB 2.0 port
 ****************************************************************************/
static int reset_port(void)
{
	tm_dev_t dev;
	int rc;

	memset(&dev, 0, sizeof(dev));
	rc = find_dev(&dev, SPD_HS, TYP_DEV, 1, 1, 1);
	if (rc <= 0)
	{
		close(dev.fd);
		return rc;
	}
	printf("Resetting USB device...");
	rc = ioctl(dev.fd, USBDEVFS_RESET, 0);
	if (rc < 0) {
		perror("Error resetting port");
		close(dev.fd);
		return rc;
	}
	printf("%s\n", (rc ? "failed" : "done"));
	close(dev.fd);

	return 1;
}

/****************************************************************************
  Print USB descriptor
 ****************************************************************************/
static void print_desc(unsigned char *desc, int len)
{
	int i;

	printf(" -- got %d bytes", len);
	for (i = 0; i < len; ++i) {
		if (!(i % 16))
			printf("\n    ");
		printf("%02x ", desc[i]);
	}
	printf("\n");
}

/****************************************************************************
  Get USB device descriptor from device
 ****************************************************************************/
#define DEV_DESC_LEN	18
static int get_dev_desc(void)
{
	tm_dev_t dev;
	int rc;
	__u8 desc[DEV_DESC_LEN];

	memset(&dev, 0, sizeof(dev));
	rc = find_dev(&dev, SPD_ANY, TYP_DEV, 1, 1, 0);
	if (rc <= 0)
	{
		close(dev.fd);
		rc = find_dev(&dev, SPD_ANY, TYP_ANY, 1, 1, 1);
	}
	if (rc <= 0)
	{
		close(dev.fd);
		return rc;
	}
	printf("Getting Device Descriptor...");
	fflush(stdout);
	rc = usb_ctrl_msg(dev.fd, USB_DIR_IN,
			  USB_REQ_GET_DESCRIPTOR,
			  (USB_DT_DEVICE << 8), 0, DEV_DESC_LEN, 0, desc, 1);
	printf("%s\n", ((rc == DEV_DESC_LEN) ? "done" : "failed"));
	if ((rc > 0) && (Debug & DBG_SHOW_DESC))
		print_desc(desc, rc);
	close(dev.fd);

	return 1;
}

/****************************************************************************
  Set a USB device's configuration value
 ****************************************************************************/
static int set_config(void)
{
	tm_dev_t dev;
	int rc;

	memset(&dev, 0, sizeof(dev));
	rc = find_dev(&dev, SPD_ANY, TYP_DEV, 1, 1, 1);
	if (rc <= 0)
	{
		close(dev.fd);
		return rc;
	}
	printf("Setting Config...");
	fflush(stdout);
	rc = usb_ctrl_msg(dev.fd, USB_DIR_OUT,
			  USB_REQ_SET_CONFIGURATION, 1,
			  0, 0, 0, NULL, 1);
	printf("%s\n", (rc ? "failed" : "done"));
	close(dev.fd);

	return 1;
}

/****************************************************************************
  Enable USB 3.1+ Compliance Mode
 ****************************************************************************/
#define COMPLIANCE		0xa
static int enable_31_compliance_mode(void)
{
	tm_dev_t dev, tmp;
	int rc, i;

	memset(&dev, 0, sizeof(dev));
	rc = find_dev(&dev, SPD_3X, TYP_PORT, 1, 1, 1);
	if (rc <= 0)
	{
		close(dev.fd);
		return rc;
	}
	printf("*** Remove device...");
	fflush(stdout);
	i = Dev_remove_period;
	while (find_dev(&tmp, SPD_3X, TYP_PORT, 1, 0, 1) && i) {
		sleep(1);
		--i;
	}
	if (i == 0) {
		printf("timed out!\n");
		close(dev.fd);
		return -1;
	}
	printf("\n");
	close(dev.fd);
	restart_usb(Comp_restart_delay);
	dev.fd = open(dev.fn, O_WRONLY);
	if (dev.fd < 0) {
		perror("*** Error opening device file again");
		printf(" - %s\n", dev.fn);
		return -1;
	}
	printf("Enabling USB 3.1 Link Compliance mode on SS %sport %d...",
		(dev.hub ? "hub " : ""), dev.port);
	fflush(stdout);
	rc = usb_ctrl_msg(dev.fd, (USB_DIR_OUT | USB_RT_PORT),
			  USB_REQ_SET_FEATURE,
			  USB_PORT_FEAT_LINK_STATE,
			  ((COMPLIANCE << 8) | dev.port), 0, 0, NULL, 0);
	printf("%s\n", (rc ? "failed" : "done"));
	if (rc < 0) {
		if (errno == EPIPE)
			printf("*** Connected hub may not be USB3.1+\n");
		else
			perror("*** Transfer error");
	} else {
		rc = dev.port;
		printf(" - Connect Compliance test equipment via test adapter\n"
		    " -  to enter Compliance mode and output test patterns\n");
	}
	close(dev.fd);

	return rc;
}

/****************************************************************************
  Get SS port status
 ****************************************************************************/
static __u32 usb30_ps(int port)
{
	int fd, id, np;
	__u32 *xhc, len = 0x1000, val;

	fd = open("/dev/mem", O_RDWR|O_SYNC);
	if (fd < 0) {
		perror("mem open");
		return fd;
	}
	xhc = mmap(0, len, (PROT_READ | PROT_WRITE), MAP_SHARED,
		   fd, (off_t) (uintptr_t)xhci_regs);
	if (xhc == MAP_FAILED) {
		perror("mmap");
		close(fd);
		return -1;
	}
	/* Set start of SS port based on number of XHCI ports (2.0 & 3.x) */
	np = xhc[1] >> 24;
	id = (np == 2) ? 0x430 : 0x440;
	id = (id + ((port - 1) * 16)) / 4;
	val = xhc[id];
	munmap(xhc, len);
	close(fd);

	return val;
}

/****************************************************************************
  Get Chip ID from device tree
 ****************************************************************************/
static __u32 find_chipid(void)
{
	char line[200];
	FILE *fp;
	__u32 id = 0;

	fp = fopen(STB_MODEL_FN, "r");
	if (fp != NULL) {
		if (fgets(line, sizeof(line), fp))
			if (sscanf(line, "BCM9%x", &id) == 0)
				if (sscanf(line, "bcm9%x", &id) != 1)
					id = 0;
		fclose(fp);
	}

	return id;
}

/****************************************************************************
  Get XHCI controller's device handle
 ****************************************************************************/
static int find_xhci_handle(void)
{
	char line[200], *p1, *p2;
	FILE *fp;
	int rc = 1;

	fp = fopen(IOMEM_FN, "r");
	if (fp == NULL) {
		perror("*** Error opening iomem proc file");
		return 0;
	}
	while (fgets(line, sizeof(line), fp)) {
		if (strstr(line, "xhci")) {
			if (sscanf(line, "%p", &xhci_regs) < 1) {
				printf("*** Error XHCI address in iomem proc file");
				fclose(fp);
				return 0;
			}
			p1 = strchr(line, ':');
			if (!p1) {
				printf("*** Error finding XHCI info in iomem proc file");
				fclose(fp);
				return 0;
			}
			p1 += 2;	/* skip to start of handle name */
			p2 = xhci_handle_st;
			while (*p1 && !isspace(*p1))
				*p2++ = *p1++;
			*p2 = 0;
			break;
		}
	}
	if (!Stb)	/* BCA follows different scheme */
		strcpy(xhci_handle_st, "xhci-hcd.0");

	fclose(fp);
	return rc;
}

/****************************************************************************
  Determine if Settop or BCA platform
 ****************************************************************************/
static int is_stb(void)
{
	FILE *fp;
	int res = 0;

	fp = fopen(BOLT_NAME_FN, "r");
	if (fp != NULL) {
		res = 1;
		fclose(fp);
	}

	return res;
}

/****************************************************************************
  Get kernel version
 ****************************************************************************/
static int kernel_version(void)
{
	char line[200];
	FILE *fp;
	int rc = -1, ma = 0, mi = 0;

	fp = fopen(VER_FN, "r");
	if (fp != NULL) {
		if (fgets(line, sizeof(line), fp)) {
			rc = sscanf(line, "Linux version %d.%d", &ma, &mi);
			if (rc != 2) {
				printf("*** Error scanning version file\n");
				fclose(fp);
				return -1;
			}
			rc = ((ma >= 5) || ((ma >= 4) && (mi >= 19))) ? 1 : 0;
			if (rc)
				printf("-- Kernel version %d.%d\n", ma, mi);
			else
				printf("*** Please use kernel version 4.19 or greater\n");
		}
		fclose(fp);
	} else
		perror("*** Error opening version proc file");

	return rc;
}

/****************************************************************************
  Get command line arguments
 ****************************************************************************/
static void read_args(int argc, char **argv)
{
	int ii = 1;

	if (argc > 1) {
		while (ii < argc) {
			sscanf(argv[ii], "--drp=%d", &Dev_remove_period);
			sscanf(argv[ii], "--crd=%d", &Comp_restart_delay);
			sscanf(argv[ii], "-d=%x", &Debug);
			++ii;
		}
	}
}

/****************************************************************************
  Initialize application and set up various global variables
 ****************************************************************************/
static int init_app(int argc, char **argv)
{
	printf("-- %s, %s %s\n", VERSION, __DATE__, __TIME__);
	if (kernel_version() <= 0)
		return -1;
	read_args(argc, argv);
	Stb = is_stb();
	if (Debug & DBG_SHOW_MISC2)
		printf("-- %s platform\n", (Stb ? "Settop" : "BCA"));
	Chip_id = find_chipid();
	if (Chip_id)
		printf("-- BCM%x\n", Chip_id);
	if (Debug & DBG_SHOW_PARMS) {
		printf("-- Device_remove_period=%d\n", Dev_remove_period);
		printf("-- Comp_restart_delay=%d\n", Comp_restart_delay);
		printf("-- Debug=%x\n", Debug);
	}
	if (!find_xhci_handle()) {
		printf("*** Error finding XHCI file handle\n");
		return -1;
	}
	bind_fp = fopen(BIND_FN, "w");
	if (bind_fp == NULL) {
		perror("*** Error opening <bind> sysfs file");
		printf(" - %s\n", BIND_FN);
		return -1;
	}
	unbind_fp = fopen(UNBIND_FN, "w");
	if (unbind_fp == NULL) {
		perror("*** Error opening <unbind> sysfs file");
		printf(" - %s\n", UNBIND_FN);
		return -1;
	}
	if (xhci_handle_st[0]) {
		if (Debug & DBG_SHOW_MISC2) {
			printf("-- xhci regs %p\n", xhci_regs);
			printf("-- xhci handle <%s>\n", xhci_handle_st);
		}
		strcpy(xhci_ctrl_pn, XHCI_HCD_PATH);
		strcat(xhci_ctrl_pn, xhci_handle_st);
		if (Debug & DBG_SHOW_MISC2)
			printf("-- xhci ctlr path <%s>\n", xhci_ctrl_pn);
	}

	return 0;
}

/****************************************************************************
  Display main menu
 ****************************************************************************/
static char show_test_menu(int usb_3x, int in_test)
{
	char ch;

	printf("\n    USB Electrical Compliance Test Modes\n");
	printf("      1) Test J-State\n");
	printf("      2) Test K-State\n");
	printf("      3) Test SE0-NAK\n");
	printf("      4) Test Packet\n");
	printf("      6) Suspend port\n");
	printf("      7) Resume port\n");
	printf("      8) Reset port\n");
	printf("      G) Get Device Descriptor\n");
	printf("      C) Set Config\n");
	if (usb_3x) {
		printf("      E) Enable USB3 port Compliance mode\n");
		if (in_test == 2)
			printf("      V) Verify if USB3 port is in Compliance mode\n");
	}
	printf("      I) Re-initialize USB\n");
	printf("      0) Exit\n");
	printf("\n      Enter choice - ");
	ch = _getch(1);
	printf("\n\n");

	return ch;
}


/*****************************************************************************/
int main(int argc, char **argv)
{
	int rc, done = 0, in_test = 0, in_suspend = 0;
	int usb_3x = 0, usb3_port, tmp;
	char ch;
	tm_dev_t dev;
	__u32 ps;

	rc = init_app(argc, argv);
	if (rc < 0)
		goto done;

	if ((Debug & DBG_SHOW_ERRS) == 0) {
		rc = system(KLOG_LOW_CMD);
		if (rc)
			printf("*** Unable to hide log errors\n");
	}
	if (find_dev(&dev, SPD_3X, TYP_ROOT, 0, 0, 0) == 1)
		usb_3x = 1;
	while (!done) {
		ch = show_test_menu(usb_3x, in_test);
		switch (ch) {
		case('1'):
		case('2'):
		case('3'):
		case('4'):
			if (in_test) {
				restart_usb(1);
				in_test = 0;
				in_suspend = 0;
			}
			if (set_testmode(ch - '0'))
				in_test = 1;
			break;
		case('6'):
			if (in_test) {
				restart_usb(1);
				in_test = 0;
				in_suspend = 0;
			}
			if (set_suspend(1)) {
				in_suspend = 1;
				in_test = 1;
			}
			break;
		case('7'):
			if (in_suspend) {
				set_suspend(0);
				in_suspend = 0;
				in_test = 0;
			} else
				printf("*** Port is not in suspend state!\n");
			break;
		case('8'):
			if (in_test) {
				restart_usb(1);
				in_test = 0;
				in_suspend = 0;
			}
			reset_port();
			break;
		case('G'):
			if (in_test) {
				restart_usb(1);
				in_test = 0;
				in_suspend = 0;
			}
			get_dev_desc();
			break;
		case('C'):
			if (in_test) {
				restart_usb(1);
				in_test = 0;
				in_suspend = 0;
			}
			set_config();
			break;
		case('E'):
			if (usb_3x) {
				if (in_test) {
					restart_usb(1);
					in_test = 0;
					in_suspend = 0;
				}
				usb3_port = enable_31_compliance_mode();
				if (usb3_port > 0)
					in_test = 2;
			}
			break;
		case('V'):
			if (in_test == 2) {
				ps = usb30_ps(usb3_port);
				tmp = ((ps & 0xfff) == 0x340);
				printf("*** Port %d is %sin Compliance mode (ps=%x)\n",
					usb3_port, (tmp ? "" : "NOT "), ps);
			}
			break;
		case('I'):
			printf("*** Restart USB\n");
			restart_usb(0);
			in_test = 0;
			in_suspend = 0;
			break;
		case('0'):
		case('q'):
			done = 1;
			break;
		default:
			break;
		}
	}
	if (in_test)
		restart_usb(1);
	rc = system(KLOG_TYP_CMD);
	if (rc)
		printf("*** Unable to restore logs\n");

done:
	if (bind_fp)
		fclose(bind_fp);
	if (unbind_fp)
		fclose(unbind_fp);

	return rc;
}

