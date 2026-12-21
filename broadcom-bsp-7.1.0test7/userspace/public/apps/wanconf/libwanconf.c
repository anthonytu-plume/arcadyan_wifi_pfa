/***********************************************************************
 *
 * <:copyright-BRCM:2022:DUAL/GPL:standard
 *
 *    Copyright (c) 2022 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

#include <net/if.h>
#include <sys/ioctl.h>
#include <net_port.h>
#include <dirent.h>
#include <sched.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include "wanconf.h"
#include "sysutil_fs.h"
#include <bcmnet.h>
#include <bcm/bcmswapitypes.h>
#include "wanconf.h"
#include <net_port.h>
#include "genutil_bcmstdlib_s.h"


extern int rdpaCtl_time_sync_init();

#define TRX_MOD_FILE_LOCK         "/tmp/bcm_bootflag_load_trx_modules"
#define INSMOD_PARAM(module_name, param) insmod_param("/lib/modules/"KERNELVER"/extra/"module_name, param)
#define INSMOD_EXTRA(module_name) insmod("/lib/modules/"KERNELVER"/extra/"module_name)

static int remove_pon_modules(net_port_t *net_port);


static int bcm_port_op(int op, struct net_port_t *net_port)
{
    struct ifreq ifr = {0};
    int err, skfd;
    struct ethswctl_data ethswctl;

    if (!net_port)
        return -1;

    memset(&ethswctl, 0x0, sizeof(struct ethswctl_data));
    (void)memcpy_s(&(ethswctl.net_port), sizeof(ethswctl.net_port), net_port, sizeof(net_port_t));

    if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        wc_log_err("socket open error: %s\n", strerror(errno));
        return -1;
    }

    strlcpy(ifr.ifr_name, "bcmsw", sizeof(ifr.ifr_name));
    if ((err = ioctl(skfd, SIOCGIFINDEX, &ifr)) < 0)
    {
        wc_log_err("bcmsw interface does not exist: %s\n", strerror(errno));
        goto exit;
    }

    ifr.ifr_data = (void *)&ethswctl;
    ethswctl.op = op;
    err = ioctl(skfd, SIOCETHSWCTLOPS, &ifr);
    if (err < 0)
    {
        wc_log_err("Error %d (%s) bcmenet port\n", err, strerror(errno));
        goto exit;
    }

    if (op != ETHSWPORTDELETE)
        strlcpy(net_port->ifname, ethswctl.net_port.ifname, sizeof(net_port->ifname));

exit:
    close(skfd);
    return err;
}

static inline int bcm_port(int is_add, struct net_port_t *net_port)
{
    return bcm_port_op(is_add ? ETHSWPORTCREATE : ETHSWPORTDELETE, net_port);
}

int bcm_ifname_get(struct net_port_t *net_port)
{
    return bcm_port_op(ETHSWPORTSERDESNAME, net_port);
}

int bcm_port_propagate(void)
{
    int fd;
    const char cmd[] = "port_propagate\n";
    ssize_t written;
    int err = 0;

    fd = open("/proc/driver/enet/cmd", O_WRONLY | O_CLOEXEC);
    if (fd < 0)
    {
        wc_log_err("Failed to open /proc/driver/enet/cmd: %s\n", strerror(errno));
        return -1;
    }

    written = write(fd, cmd, sizeof(cmd) - 1);
    if (written < 0)
        err = errno;

    close(fd);

    if (written != (ssize_t)(sizeof(cmd) - 1))
    {
        wc_log_err("Failed to write to /proc/driver/enet/cmd: %s\n",
                   err ? strerror(err) : "short write");
        return -1;
    }

    return 0;
}

#if defined(AE_USE_PORT_PROPAGATE)
static int bcm_port_create_propagate(struct net_port_t *net_port)
{
    int rc;

    wc_log("AE mode: triggering port_propagate to create ethernet port\n");
    rc = bcm_port_propagate();
    if (rc)
    {
        wc_log_err("Failed to port_propagate (rc=%d)\n", rc);
        return -1;
    }

    rc = bcm_ifname_get(net_port);
    if (rc)
    {
        wc_log_err("Failed to get AE interface name (rc=%d)\n", rc);
        return -1;
    }

    return 0;
}
#endif

static int bcm_port_create(struct net_port_t *net_port)
{
#if defined(AE_USE_PORT_PROPAGATE)
    if (net_port && net_port->port == NET_PORT_AE)
        return bcm_port_create_propagate(net_port);
#endif
    return bcm_port(1, net_port);
}

static int bcm_port_delete(struct net_port_t *net_port)
{
    int rc;

    rc = bcm_port(0, net_port);
    if (rc)
    {
        wc_log_err("Failed to delete (port=%d rc=%d)\n", net_port->port, rc);
    }
    else
        wc_log("Port deleted (port=%d rc=%d)\n", net_port->port, rc);

    return rc;
}

static int insmod_param(char *driver, char *param)
{
    char cmd[128];
    int ret;

    snprintf(cmd, sizeof(cmd), "insmod %s %s", driver, param ? : "");
    ret = system(cmd);
    if (ret)
        wc_log_err("unable to load module: %s\n", cmd);

    return ret;
}

static int rmmod_param(char *driver, char *param)
{
    char cmd[128];
    int ret;

    snprintf(cmd, sizeof(cmd), "rmmod %s %s", driver, param ? : "");
    ret = system(cmd);
    if (ret)
        wc_log_err("unable to unload module: %s\n", cmd);

    return ret;
}

static int is_module_loaded(char *mod_name)
{
    FILE *fp;
    char mod_status_str[256];
    char cmd_line[128];
    int is_loaded = 0;

    snprintf(cmd_line, sizeof(cmd_line), "cat /proc/modules | grep \"^%s\"", mod_name);
    fp = popen(cmd_line, "r");
    if (!fp)
    {
        wc_log_err("Failed to run: %s\n", cmd_line);
        return 0;
    }

    if (fgets(mod_status_str, sizeof(mod_status_str), fp))
        is_loaded = strlen(mod_status_str) > 0;

    pclose(fp);

    return is_loaded;
}

static void trx_mod_lock(void)
{
#define TIME_OUT     120 /* sec */
#define INTERVAL     1   /* sec */
    int time = 0;

    while (time < TIME_OUT)
    {
        if (!sysUtil_isFilePresent(TRX_MOD_FILE_LOCK))
        {
            if ( system("touch "TRX_MOD_FILE_LOCK) != 0 )
            {
                wc_log_err("Failed to execute system() command.\n");
            }
            return;
        }
        sleep(INTERVAL);
        time += INTERVAL;
    }

    if (time >= TIME_OUT)
    {
        wc_log_err("Failed to lock trx mod: timeout!\n");
    }
}

static void trx_mod_unlock(void)
{
    if ( system("rm -f "TRX_MOD_FILE_LOCK) != 0 )
    {
        wc_log_err("Failed to execute system() command.\n");
    }
}

static int insmod_pondrv(int serdes)
{
    char param[128] = "";

    if (serdes >= 0)
        snprintf(param, sizeof(param), "serdes=%d", serdes);
    return INSMOD_PARAM("bcm_pondrv.ko", param);
}

int load_trx_modules(net_port_t *net_port)
{
    int rc = -1;

    trx_mod_lock();
    wc_log("%s ...\n", __FUNCTION__);

    if (!is_module_loaded("bcm_pondrv") && insmod_pondrv(net_port->port_group))
        goto exit;

#if defined(CONFIG_BCM_SMTC)
    if (!is_module_loaded("smtc"))
        INSMOD_EXTRA("smtc.ko");
#endif

#if defined(CONFIG_BCM_SYNCE_HOLDOVER)
    if (!is_module_loaded("synce_holdover") && INSMOD_EXTRA("synce_holdover.ko"))
        goto exit;
#endif

#if defined(CONFIG_BCM_LASER)
    if (!is_module_loaded("laser_dev") && INSMOD_EXTRA("laser_dev.ko"))
        goto exit;
#endif

    rc = 0;

exit:

    trx_mod_unlock();
    return rc;
}

int unload_trx_modules(void)
{
    int rc = -1;

    trx_mod_lock();
    wc_log("%s ...\n", __FUNCTION__);

#if defined(CONFIG_BCM_LASER)
    if (is_module_loaded("laser_dev") && rmmod("laser_dev.ko"))
        goto exit;
#endif

#if defined(CONFIG_BCM_SYNCE_HOLDOVER)
    if (is_module_loaded("synce_holdover") && rmmod("synce_holdover.ko"))
        goto exit;
#endif

#if defined(CONFIG_BCM_SMTC)
    if (is_module_loaded("smtc"))
        rmmod("smtc.ko");
#endif

    if (is_module_loaded("bcm_pondrv") && rmmod("bcm_pondrv.ko"))
        goto exit;

    rc = 0;

exit:

    trx_mod_unlock();
    return rc;
}

static int getPidByName(const char *name)
{
    DIR *dir;
    FILE *fp;
    struct dirent *dent;
    UBOOL8 found=FALSE;
    long pid;
    int  rc, p, i;
    int rval = -1;
    char filename[256];
    char processName[256];
    char *endptr;

    if (NULL == (dir = opendir("/proc")))
    {
        wc_log_err("could not open /proc\n");
        return -1;
    }

    while ( (!found) && (NULL != (dent = readdir(dir))) )
    {
        /*
         * Each process has its own directory under /proc, the name of the
         * directory is the pid number.
         */
        if (DT_DIR != dent->d_type)
            continue;

        errno = 0;
        pid = strtol(dent->d_name, &endptr, 10);
        if (errno == ERANGE || endptr == dent->d_name)
        {
            continue;  /* Invalid conversion, skip this entry */
        }
        {
            snprintf(filename, sizeof(filename), "/proc/%ld/stat", pid);
            if (NULL == (fp = fopen(filename, "r")))
            {
                wc_log_err("could not open %s\n", filename);
            }
            else
            {
                /* Get the process name, format: 913 (consoled) */
                memset(processName, 0, sizeof(processName));
                rc = fscanf(fp, "%d (%255s", &p, processName);
                fclose(fp);

                if (rc >= 2)
                {
                    i = strlen(processName);
                    if (i > 0)
                    {
                        /* strip out the trailing ) character */
                        if (')' == processName[i-1])
                            processName[i-1] = 0;
                    }
                }

                if (!strncmp(processName, name,strlen(name)))
                {
                    rval = pid;
                    found = TRUE;
                }
            }
        }
    }

    closedir(dir);

    return rval;
}

static int load_epon_modules(int launch_epon_app, int speed)
{
#define KTHREAD_NAME "EponMPCP"
    int pid;
    struct sched_param sp = { .sched_priority = 10 };
    char cmd[128];
    int rc;

    snprintf(cmd, sizeof(cmd), "insmod /lib/modules/"KERNELVER"/extra/bcmepon.ko epon_usr_init=%d xepon_mode=%d",
        launch_epon_app, speed);
    printf("load_epon_modules: %s\n\n", cmd);
    rc = system(cmd);
    if (rc)
    {
        wc_log("Failed to load epon modules (rc=%d)\n", rc);
        return rc;
    }

    if (!launch_epon_app)
        return 0;

    pid = getPidByName(KTHREAD_NAME);
    if (pid > 0)
    {
        if (sched_setscheduler(pid, SCHED_RR, &sp))
        {
            wc_log_err("failed to set kthread %s with scheduler RR\n", KTHREAD_NAME);
            return -1;
        }
    }
    else
    {
        wc_log_err("unable to find pid for kthread %s\n", KTHREAD_NAME);
    }

    return rc;
}

static int remove_epon_modules(void)
{
    return rmmod("bcmepon.ko");
}

static int load_gpon_modules(int sub_type)
{
    int rc;

    rc = INSMOD_EXTRA("gpontrx.ko");

    switch(sub_type)
    {
        case NET_PORT_SUBTYPE_GPON:
            rc = rc ? : INSMOD_EXTRA("gponstack.ko");
            break;
        case NET_PORT_SUBTYPE_HSP:
        case NET_PORT_SUBTYPE_25GS:
            rc = rc ? : INSMOD_EXTRA("hspstack.ko");
            break;
        default:
            rc = rc ? : INSMOD_EXTRA("ngponstack.ko");
    }

    rc = rc ? : INSMOD_EXTRA("bcmgpon.ko");

    rc = rc ? : system("cat /dev/rgs_logger &");

   return rc;
}

static int remove_gpon_modules(int sub_type)
{
    int rc;

    rc = system("kill $(ps | awk '/cat \\/dev\\/rgs_logger/ && !/awk/ {print $1}')");

    rc = rmmod("bcmgpon.ko");

    switch(sub_type)
    {
        case NET_PORT_SUBTYPE_GPON:
            rc = rc ? : rmmod("gponstack.ko");
            break;
        case NET_PORT_SUBTYPE_HSP:
        case NET_PORT_SUBTYPE_25GS:
            rc = rc ? : rmmod("hspstack.ko");
            break;
        default:
            rc = rc ? : rmmod("ngponstack.ko");
    }

    rc = rc ? : rmmod("gpontrx.ko");
    if (rc)
        wc_log("gpon module removed\n");

    return (rc) ? -1: 0;
}

static int load_pon_modules(net_port_t *net_port)
{
    switch (net_port->port)
    {
        case NET_PORT_GPON:
            if (load_gpon_modules(net_port->sub_type))
                return -1;
            break;
        case NET_PORT_AE:
#if defined(SUPPORT_EPON_AE)
            if (load_epon_modules(net_port->port == NET_PORT_EPON, net_port->speed))
                return -1;
#endif
            break;
        case NET_PORT_EPON:
            if (load_epon_modules(net_port->port == NET_PORT_EPON, net_port->speed))
                return -1;
            break;
    }

    return 0;
}

int wanconf_interface_create(net_port_t *net_port_p)
{
    int rc = 0;

#if defined(SUPPORT_EYESCOPE)
	{
		int __unused_ret __attribute__((unused));
		__unused_ret = system("eyescope nl");
	}
#endif

    if (load_pon_modules(net_port_p))
    {
        return -1;
    }

    if ((rc = bcm_port_create(net_port_p)))
    {
        wc_log_err("Failed to create port (port=%d sub_type=%d rc=%d)\n", net_port_p->port, net_port_p->sub_type, rc);
        remove_pon_modules(net_port_p);
        return -1;
    }

    if ((rc = rdpaCtl_time_sync_init()))
    {
        wc_log_err("Failed to call rdpaCtl_time_sync_init ioctl (rc=%d)\n", rc);
        return -1;
    }

    return 0;
}

static int pon_logger_dump_pid(void)
{
    FILE *p;
    int pid = -1;
    char buf[128];

    p = popen("ps | grep r[g]s_logger", "r");
    if (p == NULL)
    {
        wc_log_err("popen failed\n");
        return -1;
    }

    if (fscanf(p, "%127s", buf) == 0)
    {
        pid = -1; 
    }
    else
    {
        if (sscanf(buf, "%d", &pid) == 0)
        {
            pid = -1; 
        }
    }

    pclose(p);
    return pid;
}

static int stop_pon_logger_dump(void)
{
    char kill_cmd[128];
    int pid = pon_logger_dump_pid();
    int rc = -1;

    if (pid > 0)
    {
        /* Send kill signal; process will not die since it is still blocked */
        snprintf(kill_cmd, sizeof(kill_cmd), "kill -9 %d", pid);
        rc = system(kill_cmd);

        snprintf(kill_cmd, sizeof(kill_cmd), "bs /d/o testlogger 2>&1  > /dev/null");
        /*
            activate logger by 'testlogger' command, this will awake 'cat /dev/rgs_logger' process
            and it will be possible to kill it
        */
        rc = system(kill_cmd);
    }
    else
    {
        wc_log_err(" [cat /dev/rgs_logger] pid is zero\n");
    }

    return rc;
}

static int take_interface_down(char *if_name)
{
    int err;
    char cmd[128];

    snprintf(cmd, sizeof(cmd), "ifconfig %s down", if_name);
    if ((err = system(cmd)))
    {
        wc_log_err("system command failed: '%s' err=%d\n", cmd, err);
        return -1;
    }

    wc_log("system command: '%s' \n", cmd);
    sleep(2);

    return 0;
}

static int remove_pon_modules(net_port_t *net_port)
{
    switch (net_port->port)
    {
        case NET_PORT_GPON:
            if (remove_gpon_modules(net_port->sub_type))
                return -1;
            break;
        case NET_PORT_AE:
#if defined(SUPPORT_EPON_AE)
           if (remove_epon_modules())
                return -1; 
#endif
            break;
        case NET_PORT_EPON:
            if (remove_epon_modules())
                return -1;
            break;
    }

    return 0;
}

int wanconf_interface_destroy(net_port_t *net_port_p, char *ifname)
{
#if defined(SUPPORT_EYESCOPE)
    {
        int __unused_ret __attribute__((unused));
        __unused_ret = system("killall eyescope");
    }
#endif

    /* before deleting the interface, bring it down and wait until depended interfaces are down too.
     * if the interface is up and has vlan or ppp interfaces on top of it, the operation might get stuck
     * until the base interface is freed */
    if (take_interface_down(ifname))
    {
        wc_log_err("Failed to disable WAN network interface\n");
        return -1;
    }

    switch (net_port_p->port)
    {
        /* XXX: move this to remove_gpon_modules() somehow: but removing the port removes the cli api */
        case NET_PORT_GPON:
            stop_pon_logger_dump();
    }

    if (bcm_port_delete(net_port_p))
        return -1;

    return remove_pon_modules(net_port_p);
}

