/*
 * wl_linux.c exported functions and definitions
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: wl_linux.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _wl_linux_h_
#define _wl_linux_h_

#include <wlc_types.h>
#include <wlc_pub.h>
#include <wl_export.h>
#include <bcm_pktlist.h>

#include <bcm_intstats_priv.h>

#ifdef AVS
#include <wl_avs.h>
#endif

#if defined(BAS_WLHAL)
#include <bas_wlhal.h>
#endif

struct d3fwd_wlif;
struct bcm_dump_iter;

/* contortion to call functions at safe time */
/* In 2.6.20 kernels work functions get passed a pointer to the struct work, so things
 * will continue to work as long as the work structure is the first component of the task structure.
 */
typedef struct wl_task {
	struct work_struct work;
	void *context;
} wl_task_t;

/* This becomes netdev->priv and is the link between netdev and wlif struct */
typedef struct priv_link {
	wl_if_t *wlif;
} priv_link_t;

#define WL_DEV_IF(dev)		((wl_if_t*)((priv_link_t*)DEV_PRIV(dev))->wlif)

/* dev to wl_info_t */
#define WL_INFO_GET(dev)	((WL_DEV_IF(dev)) ? ((wl_info_t*)(WL_DEV_IF(dev)->wl)) : NULL)

#ifdef CONFIG_SMP
#define WL_CONFIG_SMP()		TRUE
#else
#define WL_CONFIG_SMP()		FALSE
#endif /* CONFIG_SMP */

/* With WFD max interfaces supported should not exceed WIFI_MW_MAX_NUM_IF */
#define WL_MAX_IFS 16U

#define WL_IFTYPE_BSS	1 /**< iftype subunit for BSS */
#define WL_IFTYPE_WDS	2 /**< iftype subunit for WDS */
#define WL_IFTYPE_MON	3 /**< iftype subunit for MONITOR */

struct wl_if {
#ifdef BCM_NBUFF_WLMCAST_IPV6
	void *(*nic_hook_fn)(int cmd, void *p, void *p2);
#endif
	struct wl_if *next;
	struct wl_info *wl;		/**< back pointer to main wl_info_t */
	struct net_device *dev;		/**< virtual netdevice */
	struct wlc_if *wlcif;		/**< wlc interface handle */
	uint subunit;			/**< assigned in wl_add_if(), index of the wlif if any,
					 * not necessarily corresponding to bsscfg._idx or
					 * AID2PVBMAP(scb).
					 */
	bool dev_registered;	/**< netdev registed done */
	int  if_type;			/**< WL_IFTYPE */
	char name[IFNAMSIZ];		/**< netdev may not be alloced yet, so store the name
					 * here temporarily until the netdev comes online
					 */
	struct net_device_stats stats;  /**< stat counter reporting structure */
	uint    stats_id;               /**< the current set of stats */
	struct net_device_stats stats_watchdog[2]; /**< ping-pong stats counters updated */
	                                           /* by Linux watchdog */

#if defined(BCM_PKTFWD)
	struct d3fwd_wlif   *d3fwd_wlif;
#endif
	int wds_index; /* wds interface indexing */
#ifdef CMWIFI_EROUTER
	bool erouter_if_added;
#endif /* CMWIFI_EROUTER */
#if defined(WL_MLO) && !defined(DONGLEBUILD)
	uint16		mlo_bcmc_seq;
#endif /* WL_MLO && !DONGLEBUILD */
#if defined(WL_MSGBUF)
	uint32 cumm_ctr;
#endif /* WL_MSGBUF */
};

struct rfkill_stuff {
	struct rfkill *rfkill;
	char rfkill_name[32];
	char registered;
};

#ifdef WL_FIS_DUMP
/* struct with fis dump parameters obtained from nvram */
struct fis_dump_params {
	bool disabled;
	bool prepared;
	bool dump_before;
	int core_type;
	int trig_type;
};
#endif /* WL_FIS_DUMP */

enum wl_state_e {
	WL_STATE_IDLE = 0,		/**< in either 'up' or 'down' */
	WL_STATE_GOING_UP = 1,
	WL_STATE_GOING_DOWN = 2,
	WL_STATE_STARTED_WL_REMOVE = 3,	/**< wl_remove() was called */
	WL_STATE_STARTED_WL_FREE = 4,	/**< wl_free() was called */
};

typedef struct wl_ioctl_request {
	struct {
		struct completion done;	/**< waited on by ioctl invoker, completed by S3 */
		struct semaphore sem;	/**< used to serialize ioctls */
		atomic_t n_threads_in_common; /**< used to safely perform wl_free () */
	} ctrl;
	struct wl_ioctl_request_data {
		struct net_device *dev;
		struct ifreq *ifr;
		wl_ioctl_t ioc;		/**< ioctl params to be processed by worklet */
		void __user *data;	/**< accessible only to the context invoking ioctl */
		int cmd;		/**< same as ioc.cmd */
		int ret;		/**< worklet stores return code here */
		void *buf;		/**< ioctl input/output on the heap */
		uint32 buf_size;	/**< size of internal buf allocated */
		struct task_struct *caller_task; /**< ioctl-issuing task; */
	} req;
} wl_ioctl_request_t;

struct wl_info {
	uint		unit;		/**< device instance number */
	wlc_pub_t	*pub;		/**< pointer to public wlc state */
	wlc_info_t	*wlc;		/**< pointer to private common os-independent data */
	osl_t		*osh;		/**< pointer to os handler */
	struct net_device *dev;		/**< backpoint to device */
#if defined(WL_MSGBUF)
	void            *wl_msgbuf;     /**< pointer to wl msgbuf handler */
	void            *wl_flowring;   /**< pointer to wl flowring handler */
#endif /* WL_MSGBUF */

	struct semaphore sem;		/**< use semaphore to allow sleep */
	spinlock_t	lock;		/**< per-device perimeter lock */
	bool deny_perim_access;		/**< Deny perimeter (lock) access */
	bool system_shutdown;		/**< Set by wl_pci_shutdown(): system is shutting down */

#ifndef CM3390_TASKLET
	struct task_struct	*scheduler_thread;	/* Dedicated worklet scheduler thread */
	wait_queue_head_t	scheduler_waitq;	/* Worklet scheduler thread waitqueue */
#else
	struct tasklet_struct tasklet;	/**< dpc tasklet */
	bool		resched;	/**< dpc needs to be and is rescheduled */
#endif /* !CM3390_TASKLET */

	enum bustype_e	bcm_bustype;	/**< bus type */
	bool		piomode;	/**< set from insmod argument */
	wl_if_t *if_list;		/**< list of all interfaces */
	atomic_t callbacks;		/**< # outstanding callback functions */
	struct timer *timers;		/**< timer cleanup queue */
	struct tasklet_struct tx_tasklet; /**< tx tasklet */

	struct net_device *monitor_dev;	/**< monitor pseudo device */
	uint		monitor_type;	/**< monitor pseudo device type */
	uint32		monitor_rxcnt;	/**< monitor pseudo device rx count */
	uint		max_cpu_id;	/**< upper ID of CPU, i.e. nr of CPUs - 1 */
#ifdef LINUXSTA_PS
	uint32		pci_psstate[16];	/**< pci ps-state save/restore */
#endif

#define NUM_GROUP_KEYS 4
	struct lib80211_crypto_ops *tkipmodops;
	struct ieee80211_tkip_data  *tkip_ucast_data;
	struct ieee80211_tkip_data  *tkip_bcast_data[NUM_GROUP_KEYS];

	/* handle, lock, txq, workitem */
	bcm_pktlist_t	txq_pktlist;	/**< TX Q - Used for context switching in Tx path */
	bool		txq_dispatched;	/**< Avoid scheduling multiple tasks */
	spinlock_t	txq_lock;	/**< Lock for the queue */
	wl_task_t	txq_task;	/**< work queue for wl_start() */

	int processor_id; /* TP id for WLAN TX/RX */
	struct task_struct	*kthread;
	wait_queue_head_t	kthread_wqh;
	bool	rxq_dispatched;

#ifdef WL_ALL_PASSIVE
	wl_task_t	multicast_task;	/**< work queue for wl_set_multicast_list() */
	wl_task_t	wl_dpc_task;	/**< work queue for wl_dpc() */
	bool		passivemode;	/**< semaphore as perimeter lock */
#endif /* WL_ALL_PASSIVE */

#if defined(WL_CONFIG_RFKILL)
	struct rfkill_stuff wl_rfkill;
	mbool last_phyind;
#endif /* defined(WL_CONFIG_RFKILL) */

	uint processed;		/**< Number of rx frames processed */
	struct proc_dir_entry *proc_entry;
	struct pci_dev *pcie_dev;

#ifdef ANQPO
	wl_anqpo_info_t *anqpo;	/**< pointer to anqp offload info */
#endif /* ANQPO */
#if defined(ANQPO) || (defined(WL_MBO) && defined(MBO_AP))
	wl_gas_info_t	*gas;		/**< pointer to gas info */
#endif /* ANQPO || MBO_AP */
#if defined(WL_EVENTQ) || (defined(WL_MBO) && defined(MBO_AP))
	wl_eventq_info_t	*wlevtq;	/**< pointer to wl_eventq info */
#endif /* WL_EVENTQ */

#if defined(PLATFORM_INTEGRATED_WIFI) && defined(CONFIG_OF)
	struct wl_platform_info *plat_info;	/* platform device handler */
#endif /* PLATFORM_INTEGRATED_WIFI && CONFIG_OF */

#ifdef WL_ALL_PASSIVE
#if defined(BCM_PKTFWD)
	bool	txq_txchain_dispatched; /* dispatched flag for wl thread */
#endif /* BCM_PKTFWD */
#if defined(BCM_AWL)
	bool	awl_sp_rxq_dispatched;  /* dispatch flag for slow path rx packets */
#endif /* BCM_AWL */
#endif /* WL_ALL_PASSIVE */

#ifdef BCM_WFD
	int wfd_idx;
#endif
	uint16 dev_id; /**< e.g. PCIe device ID */
	struct wl_core_priv *wlcore;

#ifdef AVS
	wl_avs_t		*avs;
#endif /* AVS */
	uint16 dump_signature;		/* dump filename signature */
	bool dump_asynchronous;		/* TRUE for asynchronous (=at a later time) macdbg dump */
	uint8 dtrace_cur_fidx;		/* dtrace current file index */
	uint32 dtrace_cur_fsz;		/* dtrace durrent file byte size */
#if defined(CPUDBG_XFER)
	uint32 cpudbg_trace_lines;	/* number of lines in current CPU DBG trace file */
	uint32 cpudbg_trace_fidx;	/* current CPU DBG trace file index */
	uint32 cpudbg_max_fidx;		/* max CPU DBG trace file index */
	bool  cpudbg_wk_scheduled;	/* TRUE=don't schedule new worker task */
#endif /* defined(CPUDBG_XFER) */
#if defined(BCM_PKTFWD)
	void *wl_pktfwd;
#endif /* BCM_PKTFWD */
#ifdef WL_CFG80211
	struct wiphy *wiphy;
#endif
#if defined(CONFIG_BCM_WLAN_DPDCTL)
	char pciname[32];
#endif /* CONFIG_BCM_WLAN_DPDCTL */
	int ifidx_bitmap;
#ifdef CMWIFI_EROUTER
	bool erouter_started;
#endif /* CMWIFI_EROUTER */
	int irq_d11mac;			/* IRQ for D11 core */
	int irq_m2mdma0;		/* IRQ for M2M core 0 */
	char irq_m2mdma0_name[32];	/* IRQ name for M2M core 0 */
#if defined(BCM_VPCIE_WIFI_CORE_INFO)
	/* next set of IRQ handlers is for 11BE chips and later only */
	int irq_m2mdma1;		/* IRQ for M2M core 1, if present */
	char irq_m2mdma1_name[32];	/* IRQ name for M2M core 1, if present */
	int irq_mlc;			/* IRQ for MLC core, if present */
	char irq_mlc_name[32];		/* IRQ name for MLC core, if present */
	int irq_phy;			/* IRQ for PHY core, if present */
	char irq_phy_name[32];		/* IRQ name for PHY core, if present */
#endif /* BCM_VPCIE_WIFI_CORE_INFO */
#ifdef MLO_IPC
	void            *wl_mlo_ipc;
	bool		mlo_bh_halt;
#endif /* MLO_IPC */
#ifdef BCM_IOCV_MEM_LOG
	void* dld;
#endif /* BCM_IOCV_MEM_LOG */
#if defined(BCMDBG)
	struct {
		uint count;		/* Total IRQ count */
		uint chain_count;	/* IRQ chaining count */
		uint chain_count_max;	/* IRQ chaining count maximum */
		uint error_disabled;	/* IRQ while intrs disabled count */
		uint error_notasserted;	/* IRQ while none asserted count */
	} irq_stats;
#endif /* BCMDBG */
	bool irq_msi_enabled;		/* Message Signaled Interrupts enabled flag */
	bool irq_shared;		/* Shared IRQ line */
	bool irq_panic_disabled;	/* Host IRQ disabled during panic */
#if defined(BCM_WLHDR)
	bool wlhdr_support;		/* LLCSNAP insertion supported by FWD */
#endif /* BCM_WLHDR */
#ifdef EVENT_LOG_NIC
	struct eldbg_cmn*dbg;		/* Debugability module handle */
#endif /* EVENT_LOG_NIC */
	enum wl_state_e	state;
#if defined(BAS_WLHAL)
	bas_wlhal_t *bas_wlhal;
#endif
	bool is_aux_force_down;		/* For 6711 aux */
	bool is_aux_not_force_up_down;	/* For 6711 aux */
#if defined(CONFIG_BCM_WLAN_DGASP)
	bool dgasp;			/* true if DyingGasp in progress */
#endif /* CONFIG_BCM_WLAN_DGASP */
	struct bcm_dump_iter *dbg_dump;
#ifdef WL_FIS_DUMP
	struct fis_dump_params fis_params;
#endif
	worklet_t	*ioctl_worklet;		/**< worklet for NIC ioctl handling */
	wl_ioctl_request_t ioctl_request;	/**< parameters used by the ioctl worklet */
	atomic_t n_perim_lock_tmp_lifts;	/**< inc'd by WL_LOCK_LIFT() */
	atomic_t reschedule;
};

#if defined(WL_ALL_PASSIVE_ON)
#define WL_ALL_PASSIVE_ENAB(wl)	1
#else
#ifdef WL_ALL_PASSIVE
#define WL_ALL_PASSIVE_ENAB(wl)	(wl)->passivemode
#else
#define WL_ALL_PASSIVE_ENAB(wl)	0
#endif /* WL_ALL_PASSIVE */
#endif /* !WL_ALL_PASSIVE_ON */

#if defined(BCM_WLHDR)
#define WLHDR_SUPPORT(wl) (wl)->wlhdr_support
#else /* ! BCM_WLHDR */
#define WLHDR_SUPPORT(wl) 0
#endif /* ! BCM_WLHDR */

/* Perimeter lock */
#define WL_LOCK(wl)			wl_lock(wl)
#define WL_UNLOCK(wl)			wl_unlock(wl, FALSE)
#define WL_LOCK_LIFT(wl)		wl_unlock(wl, TRUE)
#define WL_LOCK_UNLIFT(wl)		wl_lock_try(wl, TRUE) /** preceeded by a WL_LOCK_LIFT() */

extern bool wl_lock_try(struct wl_info *wl, bool relock);
#define WL_LOCK_TRY(wl)			wl_lock_try(wl, FALSE)

extern bool wl_unlock_try(struct wl_info *wl);
#define WL_UNLOCK_TRY(wl)		wl_unlock_try(wl)

/* handle forward declaration */
typedef struct wl_info wl_info_t;

#ifndef PCI_D0
#define PCI_D0		0
#endif

#ifndef PCI_D3hot
#define PCI_D3hot	3
#endif

/* exported functions */
extern irqreturn_t wl_isr(int irq, void *dev_id);
extern int wl_pktc_tx(wl_info_t *wl, wl_if_t *wlif, void *pkt);
#ifdef WL_ALL_PASSIVE
void wl_dpc_rxwork(struct wl_task *task);
void wl_start_txqwork(struct wl_task *task);
#endif /* WL_ALL_PASSIVE */

extern int __devinit wl_pci_probe(struct pci_dev *pdev, const struct pci_device_id *ent);
extern void wl_free(wl_info_t *wl);
extern int  wl_ioctl(struct net_device *dev, struct ifreq *ifr, int cmd);
extern int  wl_ioctl_entry_local(struct net_device *dev, wl_ioctl_t *ioc, int cmd);
extern struct net_device * wl_netdev_get(wl_info_t *wl);
extern wlc_bsscfg_t * wl_bsscfg_find(wl_if_t *wlif);
extern void wl_free_netdev(struct net_device *ndev);

#ifdef DSLCPE
extern void wl_shutdown_handler(wl_info_t *wl);
#endif /* DSLCPE */

#if !defined(DONGLEBUILD)
extern uint32 wl_backplane_read(void *context, uint32 addr_pa);
extern void wl_backplane_write(void *context, uint32 addr_pa, uint32 value);
#endif /* !DONGLEBUILD */
extern uint32 wl_pmu_access(void *context, uint32 addr_pa, uint32 mask, uint32 value);

#if defined(PLATFORM_INTEGRATED_WIFI) && defined(CONFIG_OF)
struct wl_platform_info {
	struct platform_device *pdev;
	void __iomem *regs;	/* Base ioremap address for platform device */
	int irq;
	uint16 deviceid;
	void	*plat_priv;
};
#endif /* PLATFORM_INTEGRATED_WIFI && CONFIG_OF */

extern bool wl_intrabss_forward(wl_info_t *wl, struct net_device *net_device, void *pkt);
extern bool wl_check_wlif_intrabss_capable(wl_info_t *wl, wl_if_t *wlif, bool *spc_reset);
extern bool wl_check_is_dest_intrabss(wl_info_t *wl, wlc_bsscfg_t *bsscfg,
	struct ether_addr *da);

#if defined(BCM_NBUFF_PKT)
extern void *wl_attach_pnbuff(struct wl_info *wl, osl_pkt_ctx_t * pkt_ctx);
#endif /* BCM_NBUFF_PKT */

#if defined(BCM_WKB)
extern void wl_sendup_flowmiss(wl_info_t *wl, struct net_device *net_device, void *pkt);
#else /*!  BCM_WKB */

#if (defined(CMWIFI) && defined(CMWIFI_EROUTER))
extern void wl_sendup_ex(wl_info_t *wl, wl_if_t *wlif, void *pkt);
#else
extern void wl_sendup_ex(wl_info_t *wl, void *pkt);
#endif /* CMWIFI && CMWIFI_EROUTER */
#endif /* BCM_WKB */

#if defined(DWDS)
int wlc_get_wlif_wdsindex(struct wl_if *wlif);
#endif

#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING) && defined(BCM_BLOG)
void * wl_bsscfg_get_netdev(wlc_bsscfg_t *bsscfg);
#endif

#if defined(WL_USE_STB_THREAD)
extern int wl_thread_attach(struct wl_info *wl);
extern void wl_thread_detach(struct wl_info *wl);
extern void wl_thread_schedule_work(struct wl_info *wl);
#endif /* WL_USE_STB_THREAD */

/* Buffer len used in hc_txstall_ts.txt file creation */
#define DUMP_FILENAME_SZ		100

#if defined(HEALTH_CHECK)
/* HC-Health check related definitions */
#define HC_LOG_BASE_PATH                "/tmp/hc"
#define HC_CRASH_LOG_PREFIX             "debug-hc-"
#endif
#define DEBUG_MONITOR_NS                "debug_monitor"

#ifdef WL_FIS_DUMP
extern int wl_fis_asm_dump(wl_info_t *wl);
extern int wl_fis_data_dump(wl_info_t *wl);
#endif /* WL_FIS_DUMP */
int32 wl_txq_xmit(wl_info_t *wl, void *pkt);

#if defined(WL_MSGBUF)
extern wl_if_t *wl_idx2wlif(wl_info_t *wl, uint subunit);
#endif /* WL_MSGBUF */
#endif /* _wl_linux_h_ */
