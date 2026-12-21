/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:proprietary:standard
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 ***********************************************************************/

#include "btpcie.h"
#include "ipc.h"
#include <linux/skbuff.h>

// #define CONFIG_SUPPORT_FDT_SHIM

/**
 * SPinel-specific definitions
 */
#define SPINEL_ESCAPE_BYTE	0x7D /* Escape Byte		*/
#define SPINEL_XON		0x11 /* XON			*/
#define SPINEL_XOFF		0x13 /* XOFF			*/
#define SPINEL_VENDOR_SPEC	0xF8 /* Vendor-Specific		*/
#define SPINEL_FRAME_MAX_SIZE	1300

static struct btdev *parent;
static inline void submit_packet(struct ue_device *udev, struct sk_buff *skb)
{
	__net_timestamp(skb);
	skb_queue_tail(&udev->tx_q, skb);
	queue_work(udev->workqueue, &udev->tx_work);
}

#if defined(CONFIG_SUPPORT_FDT_SHIM)
struct init_btpcit {
	int (*fopen)(struct inode *, struct file *, const char *);
	void (*recv)(const char *, int type, unsigned char *, int);
	void (*fclose)(struct inode *, struct file *, const char *);
};

static struct init_btpcit g_fdt_shim;
static bool g_test_mode;
static bool g_dma_test;

void initialize_btpcit(struct init_btpcit *shim)
{
	g_fdt_shim.fopen = shim->fopen;
	g_fdt_shim.recv = shim->recv;
	g_fdt_shim.fclose = shim->fclose;

	pr_debug("btpcie: Initializing btpcit\n");
	return;
}
EXPORT_SYMBOL(initialize_btpcit);

void btpci_update_test_mode(bool test_mode, bool dma_test)
{
	pr_debug("btpcie: Updating test mode = %d, dma_test = %d\n",
		test_mode, dma_test);
	g_test_mode = test_mode;
	g_dma_test = dma_test;
}
EXPORT_SYMBOL(btpci_update_test_mode);

ssize_t btpci_write_kernel_mode(struct file *filp,
				const char *buf,
				size_t count,
				loff_t *off)
{
	struct ue_device *udev = filp->private_data;
	struct sk_buff *skb;

	if (g_dma_test) {
		skb = bt_skb_alloc(count - 5, GFP_ATOMIC);
		if (!skb)
			return -ENOMEM;

		skb_put_data(skb, buf + 5, count - 5);

		hci_skb_pkt_type(skb) = PREFIX_DMA_LOOPBACK;
	} else {
		skb = bt_skb_alloc(count, GFP_ATOMIC);
		if (!skb)
			return -ENOMEM;

		skb_put_data(skb, buf, count);

		hci_skb_pkt_type(skb) = skb->data[0];
		skb_pull(skb, 1);
	}

	BUG_ON(hci_skb_pkt_type(skb) == HCI_COMMAND_PKT);

	submit_packet(udev, skb);

	return count;
}
EXPORT_SYMBOL(btpci_write_kernel_mode);

static int fdt_shim_open(struct ue_device *udev, struct inode *inode,
			 struct file *filp)
{
	const char *name;

	if (!g_fdt_shim.fopen)
		return -ENODEV;

	name = kobject_name(&udev->mdev.this_device->kobj);
	return g_fdt_shim.fopen(inode, filp, name);
}

static void fdt_shim_stop(struct ue_device *udev, struct inode *inode,
			  struct file *filp)
{
	const char *name;

	if (!g_fdt_shim.fclose)
		return;

	name = kobject_name(&udev->mdev.this_device->kobj);
	g_fdt_shim.fclose(inode, filp, name);
}

static void fdt_shim_recv(struct ue_device *udev, struct sk_buff *skb)
{
	struct device *dev;
	const char *name;
	u8 pfx;

	if (!g_fdt_shim.recv)
		return;

	dev = udev->mdev.this_device;

	if (!g_dma_test)
		pfx = hci_skb_pkt_type(skb);
	else {
		dev = udev->mdev.this_device;
		/* DMA test Using tr id of Rx data instead of prefix */
		pfx = RB_ID_ACLD2H;
		dev_dbg(dev, " Received loopback data on tr %d, size : %d\n",
			pfx, skb->len);
	}
	name = kobject_name(&udev->mdev.this_device->kobj);
	g_fdt_shim.recv(name, pfx, skb->data + 1, skb->len - 1);
}
#else
static int fdt_shim_open(struct ue_device *udev, struct inode *inode,
			 struct file *filp)
{
	/* return -ENOTSUPP; */
	return 0;
}
static void fdt_shim_stop(struct ue_device *udev, struct inode *inode,
			  struct file *filp)
{}
static void fdt_shim_recv(struct ue_device *udev, struct sk_buff *skb)
{
}
#endif


static inline int skb_data_from_user(struct sk_buff *skb,
				     const char __user *buff,
				     unsigned int len)
{
	void *tmp = skb_put(skb, len);

	return copy_from_user(tmp, buff, len);
}

static inline int skb_data_to_user(char __user *buf, struct sk_buff *skb,
				   unsigned int len)
{
	void *tmp = skb->data;

	skb_pull(skb, len);
	return copy_to_user(buf, tmp, len);
}

static inline struct hci_command_hdr *hci_command_hdr(struct sk_buff *skb)
{
	return (struct hci_command_hdr *)(skb->data);
}

#if (LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)) && (LINUX_VERSION_CODE <= KERNEL_VERSION(6, 8, 3))
static inline struct hci_iso_hdr *hci_iso_hdr(struct sk_buff *skb)
{
	return (struct hci_iso_hdr *)(skb->data);
}
#endif

static u16 expected_header_size(struct sk_buff *skb)
{
	u16 ret = 0;

	switch (hci_skb_pkt_type(skb)) {
	case HCI_COMMAND_PKT:
		ret = HCI_COMMAND_HDR_SIZE;
		break;
	case HCI_ACLDATA_PKT:
		ret = HCI_ACL_HDR_SIZE;
		break;
	case HCI_SCODATA_PKT:
		ret = HCI_SCO_HDR_SIZE;
		break;
#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
	case HCI_ISODATA_PKT:
		ret = HCI_ISO_HDR_SIZE;
		break;
#endif
#ifdef BTPCIE_SUPPORT_VENDOR_PKT
	case HCI_VENDOR_PKT:
		ret = ???;
		break;
#endif
	}
	return ret;
}

static u16 expected_pkt_size(struct sk_buff *skb)
{
	u16 ret = 0;

	switch (hci_skb_pkt_type(skb)) {
	case HCI_COMMAND_PKT:
		ret = hci_command_hdr(skb)->plen;
		break;
	case HCI_ACLDATA_PKT:
		ret = hci_acl_hdr(skb)->dlen;
		break;
	case HCI_SCODATA_PKT:
		ret = hci_sco_hdr(skb)->dlen;
		break;
#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
	case HCI_ISODATA_PKT:
		ret = hci_iso_hdr(skb)->dlen;
		break;
#endif
#ifdef BTPCIE_SUPPORT_VENDOR_PKT
	case HCI_VENDOR_PKT:
		ret = ???;
		break;
#endif
	}
	return ret;
}

static ssize_t ue_read_accu(struct file *file, char __user *buf, size_t count,
			    loff_t *offset)
{
	struct ue_device *udev = file->private_data;
	ssize_t remains = count;
	unsigned long flags;
	struct sk_buff *skb;
	int rc = 0;

	if (unlikely(udev == NULL))
		return -EINVAL;

	if (skb_queue_empty(&udev->rx_q) && count > 0) {
		if (!!(O_NONBLOCK & file->f_flags))
			return -EAGAIN;

		wait_event_interruptible(udev->waitq,
					 !skb_queue_empty(&udev->rx_q));
	}

	spin_lock_irqsave(&udev->lock, flags);
	while (remains > 0 && !skb_queue_empty(&udev->rx_q)) {
		int len;

		skb = skb_peek(&udev->rx_q);
		if (!skb)
			break;

		len = min_t(int, skb->len, remains);
		if (skb_data_to_user(buf + (count - remains), skb, len)) {
			rc = -EFAULT;
			break;
		}
		remains -= len;

		if (!skb->len) {
			skb_dequeue(&udev->rx_q);
			kfree_skb(skb);
		}
	}
	spin_unlock_irqrestore(&udev->lock, flags);

	return (!rc) ? (count - remains) : rc;
}

static __poll_t ue_poll(struct file *filp, poll_table *p_pt)
{
	struct ue_device *udev = filp->private_data;
	unsigned int mask = 0;

	if (unlikely(udev == NULL))
		return -EINVAL;

	poll_wait(filp, &udev->waitq, p_pt);

	mask = POLLOUT | POLLWRNORM;

	if (!skb_queue_empty(&udev->rx_q))
		mask |= POLLIN | POLLRDNORM;

	return mask;
}

static int recv_hci_frame(struct btdev *btdev, u8 tag, u8 *buff, size_t size);
static int ue_hci_open(struct inode *inode, struct file *filp)
{
	struct ue_device *udev;
	struct device *dev;
	int rc = 0;

	if (unlikely(parent == NULL || parent->hci == NULL))
		return -EINVAL;

	udev = parent->hci;
	dev = udev->mdev.this_device;

	dev_dbg(dev, "+%s\n", __func__);

	rc = nonseekable_open(inode, filp);
	if (rc < 0) {
		dev_err(dev, "-%s fail to open %d\n", __func__, rc);
		return rc;
	}

	filp->private_data = udev;

	INIT_WORK(&udev->tx_work, ipc_tx_work);

	udev->recv_frame = recv_hci_frame;

	skb_queue_purge(&udev->tx_q);
	skb_queue_purge(&udev->rx_q);

	udev->pid = task_pid_nr(current);

	fdt_shim_open(udev, inode, filp);

	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

static int ue_hci_close(struct inode *inode, struct file *filp)
{
	struct ue_device *udev = filp->private_data;
	struct device *dev;

	if (unlikely(udev == NULL))
		return -EINVAL;

	dev = udev->mdev.this_device;
	dev_dbg(dev, "@%s\n", __func__);

	fdt_shim_stop(udev, inode, filp);

	if (udev->skb)
		kfree_skb(udev->skb);

	udev->recv_frame = NULL;

	skb_queue_purge(&udev->tx_q);
	skb_queue_purge(&udev->rx_q);
	flush_workqueue(udev->workqueue);

	filp->private_data = NULL;

	return 0;
}

static ssize_t ue_hci_write_accu(struct file *filp, const char __user *buf,
				 size_t count, loff_t *off)
{
	struct ue_device *udev = filp->private_data;
	struct device *dev;
	ssize_t remains = count;
	struct sk_buff *skb;
	unsigned long flags;
	int rc = 0;

	if (unlikely(udev == NULL))
		return -EINVAL;

	dev = udev->mdev.this_device;

	dev_dbg(dev, "+%s\n", __func__);

	spin_lock_irqsave(&udev->lock, flags);
	skb = udev->skb;

	while (remains > 0) {
		int len;

		if (!skb) {
			skb = bt_skb_alloc(HCI_MAX_FRAME_SIZE, GFP_ATOMIC);
			if (!skb) {
				rc = -ENOMEM;
				dev_err(dev, "-%s fail to allocate buffer %d\n",
					__func__, rc);
				break;
			}

			if (copy_from_user(&hci_skb_pkt_type(skb),
					   buf + (count - remains), 1)) {
				kfree_skb(skb);
				skb = NULL;

				rc = -EFAULT;
				dev_err(dev, "-%s fail to copy to user %d\n",
					__func__, rc);
				break;
			}

			remains--;
			hci_skb_expect(skb) = expected_header_size(skb);
		}

		len = min_t(uint, hci_skb_expect(skb), remains);
		if (skb_data_from_user(skb, buf + (count - remains), len)) {
			kfree_skb(skb);
			skb = NULL;

			rc = -EFAULT;
			dev_err(dev, "-%s fail to copy to user %d\n", __func__,
				rc);
			break;
		}

		remains -= len;
		hci_skb_expect(skb) -= len;

		if (skb->len == expected_header_size(skb)) {
			hci_skb_expect(skb) = expected_pkt_size(skb);
			if (skb_tailroom(skb) < hci_skb_expect(skb)) {
				kfree_skb(skb);
				skb = NULL;

				rc = -EILSEQ;
				dev_err(dev, "-%s not enough tailroom %d\n",
					__func__, rc);
				break;
			}
		}

		if (!hci_skb_expect(skb)) {
			submit_packet(udev, skb);
			skb = NULL;
		}
	}

	udev->skb = skb;
	spin_unlock_irqrestore(&udev->lock, flags);

	if (!rc)
		dev_dbg(dev, "-%s (%ld) %d\n", __func__, (count - remains), rc);
	return (!rc) ? (count - remains) : rc;
}

static int recv_hci_frame(struct btdev *btdev, u8 tag, u8 *buff, size_t size)
{
	int rc = 0;
	unsigned long flags;
	struct sk_buff *skb;
	struct ue_device *udev = btdev->hci;

	spin_lock_irqsave(&udev->lock, flags);

	do {
		skb = bt_skb_alloc(size + 1, GFP_ATOMIC);
		if (!skb) {
			rc = -ENOMEM;
			break;
		}

		hci_skb_pkt_type(skb) = tag;

		skb_put_u8(skb, tag);
		skb_put_data(skb, buff, size);

		__net_timestamp(skb);

		fdt_shim_recv(udev, skb);

		skb_queue_tail(&udev->rx_q, skb);
		wake_up_interruptible(&udev->waitq);

	} while (0);

	spin_unlock_irqrestore(&udev->lock, flags);

	return rc;
}

/**
 *
 */
static const struct file_operations hci_fops = {
	.owner		= THIS_MODULE,
	.open		= ue_hci_open,
	.release	= ue_hci_close,
	.poll		= ue_poll,
	.read		= ue_read_accu,
	.write		= ue_hci_write_accu,
	/* .unlocked_ioctl = bcmbt_hci_ioctl, */
};

static int recv_dbg_frame(struct btdev *btdev, u8 tag, u8 *buff, size_t size);
static int ue_dbg_open(struct inode *inode, struct file *filp)
{
	struct ue_device *udev;
	struct device *dev;
	int rc = 0;

	if (unlikely(parent == NULL || parent->dbg == NULL))
		return -EINVAL;

	udev = parent->dbg;
	dev = udev->mdev.this_device;

	dev_dbg(dev, "+%s filp %px udev %px\n", __func__, filp, udev);

	udev->recv_frame = recv_dbg_frame;

	skb_queue_purge(&udev->tx_q);
	skb_queue_purge(&udev->rx_q);

	rc = nonseekable_open(inode, filp);
	if (rc < 0) {
		dev_err(dev, "-%s fail to open %d\n", __func__, rc);
		return rc;
	}

	filp->private_data = udev;

	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

static int ue_dbg_close(struct inode *inode, struct file *filp)
{
	struct ue_device *udev = filp->private_data;
	struct device *dev;

	if (unlikely(udev == NULL))
		return -EINVAL;

	dev = udev->mdev.this_device;

	dev_dbg(dev, "@%s\n", __func__);

	if (udev->skb)
		kfree_skb(udev->skb);

	skb_queue_purge(&udev->rx_q);
	flush_workqueue(udev->workqueue);

	filp->private_data = NULL;

	return 0;
}

static __poll_t ue_dbg_poll(struct file *filp, poll_table *p_pt)
{
	struct ue_device *udev = filp->private_data;
	unsigned int mask = 0;

	if (unlikely(udev == NULL))
		return -EINVAL;

	poll_wait(filp, &udev->waitq, p_pt);

	if (!skb_queue_empty(&udev->rx_q))
		mask |= POLLIN | POLLRDNORM;

	return mask;
}

static int recv_dbg_frame(struct btdev *btdev, u8 tag, u8 *buff, size_t size)
{
	int rc = 0;
	unsigned long flags;
	struct sk_buff *skb;
	struct ue_device *udev = btdev->dbg;

	spin_lock_irqsave(&udev->lock, flags);

	do {
		skb = bt_skb_alloc(size, GFP_ATOMIC);
		if (!skb) {
			rc = -ENOMEM;
			break;
		}

		memcpy(skb_put(skb, size), buff, size);

		__net_timestamp(skb);

		skb_queue_tail(&udev->rx_q, skb);
		wake_up_interruptible(&udev->waitq);

	} while (0);

	spin_unlock_irqrestore(&udev->lock, flags);

	return rc;
}

/**
 *
 */
static const struct file_operations dbg_fops = {
	.owner		= THIS_MODULE,
	.open		= ue_dbg_open,
	.release	= ue_dbg_close,
	.read		= ue_read_accu,
	.poll		= ue_dbg_poll,
};

static int recv_thread_frame(struct btdev *btdev, u8 tag, u8 *buff, size_t size);
static int ue_thread_open(struct inode *inode, struct file *filp)
{
	struct ue_device *udev = filp->private_data;
	struct device *dev;
	int rc = 0;

	if (unlikely(parent == NULL || parent->thread == NULL))
		return -EINVAL;

	udev = parent->thread;
	dev = udev->mdev.this_device;

	dev_dbg(dev, "+%s\n", __func__);

	rc = nonseekable_open(inode, filp);
	if (rc < 0) {
		dev_err(dev, "-%s fail to open %d\n", __func__, rc);
		return rc;
	}

	filp->private_data = udev;

	INIT_WORK(&udev->tx_work, ipc_tx_work);

	udev->recv_frame = recv_thread_frame;

	skb_queue_purge(&udev->tx_q);
	skb_queue_purge(&udev->rx_q);

	udev->pid = task_pid_nr(current);

	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

static int ue_thread_close(struct inode *inode, struct file *filp)
{
	struct ue_device *udev = filp->private_data;

	if (unlikely(udev == NULL))
		return -EINVAL;

	if (udev->skb)
		kfree_skb(udev->skb);

	udev->recv_frame = NULL;

	skb_queue_purge(&udev->tx_q);
	skb_queue_purge(&udev->rx_q);
	flush_workqueue(udev->workqueue);

	filp->private_data = NULL;

	return 0;
}

static ssize_t ue_thread_write_accu(struct file *filp, const char __user *buf,
			       size_t count, loff_t *off)
{
	struct ue_device *udev = filp->private_data;
	ssize_t remains = count;
	struct sk_buff *skb;
	unsigned long flags;
	int rc = 0;

	if (unlikely(udev == NULL))
		return -EINVAL;

	spin_lock_irqsave(&udev->lock, flags);
	skb = udev->skb;

	while (remains > 0) {

		if (!skb) {
			skb = bt_skb_alloc(SPINEL_FRAME_MAX_SIZE, GFP_ATOMIC);
			if (!skb) {
				rc = -ENOMEM;
				break;
			}

			if (skb_data_from_user(skb, buf + (count - remains), 1)) {
				kfree_skb(skb);
				skb = NULL;

				rc = -EFAULT;
				break;
			}
			remains--;

			if (skb->data[0] != SPINEL_FRAME_DELIM) {
				kfree_skb(skb);
				skb = NULL;

				rc = -EILSEQ;
				break;
			}
		}

		if (skb_tailroom(skb) < 1) {
			kfree_skb(skb);
			skb = NULL;

			rc = -EILSEQ;
			break;
		}

		if (skb_data_from_user(skb, buf + (count - remains), 1)) {
			kfree_skb(skb);
			skb = NULL;

			rc = -EFAULT;
			break;
		}
		remains--;

		if (skb->len > 1 &&
		    skb->data[skb->len - 1] == SPINEL_FRAME_DELIM) {
			hci_skb_pkt_type(skb) = SPINEL_FRAME_DELIM;
			submit_packet(udev, skb);
			skb = NULL;
		}
	}

	udev->skb = skb;
	spin_unlock_irqrestore(&udev->lock, flags);

	return (!rc) ? (count - remains) : rc;
}

static int recv_thread_frame(struct btdev *btdev, u8 tag, u8 *buff, size_t size)
{
	int rc = 0;
	unsigned long flags;
	struct sk_buff *skb;
	struct ue_device *udev = btdev->thread;

	spin_lock_irqsave(&udev->lock, flags);

	do {
		skb = bt_skb_alloc(size, GFP_ATOMIC);
		if (!skb) {
			rc = -ENOMEM;
			break;
		}

		memcpy(skb_put(skb, size), buff, size);

		__net_timestamp(skb);

		fdt_shim_recv(udev, skb);

		skb_queue_tail(&udev->rx_q, skb);
		wake_up_interruptible(&udev->waitq);

	} while (0);

	spin_unlock_irqrestore(&udev->lock, flags);

	return rc;
}

/**
 *
 */
static const struct file_operations thread_fops = {
	.owner		= THIS_MODULE,
	.open		= ue_thread_open,
	.release	= ue_thread_close,
	.read		= ue_read_accu,
	.write		= ue_thread_write_accu,
	.poll		= ue_poll,
	/* .unlocked_ioctl = bcmbt_thread_ioctl, */
};

static const char *mk_misc_name(struct device *dev, const char *pfx)
{
	char *nm;

	nm = devm_kzalloc(dev, 128, GFP_KERNEL);
	if (!nm)
		return pfx;

	snprintf(nm, 128, "%s-%s", pfx, dev_name(dev));
	return nm;
}

static
struct ue_device *register_ue_device(struct btdev *btdev,
				     const char *name,
				     const struct file_operations *fops,
				     unsigned long flags)
{
	struct device *dev = btdev->dev;
	struct ue_device *udev;
	int rc = 0;

	dev_dbg(dev, "+%s\n", __func__);

	udev = devm_kzalloc(dev, sizeof(struct ue_device), GFP_KERNEL);
	if (udev == NULL)
		return NULL;

	udev->btdev = btdev;

	udev->mdev.parent = dev;
	udev->mdev.minor = MISC_DYNAMIC_MINOR;
	udev->mdev.name = mk_misc_name(dev, name);
	udev->mdev.fops = fops;
	udev->flags = flags;

	rc = misc_register(&udev->mdev);
	if (rc) {
		devm_kfree(dev, udev);
		dev_err(dev, "-%s fail to register %s interface %d\n",
			__func__, udev->mdev.name, rc);
		return NULL;
	}

	udev->workqueue = alloc_ordered_workqueue("%s", WQ_HIGHPRI, name);
	if (!udev->workqueue) {
		misc_deregister(&udev->mdev);
		devm_kfree(dev, udev);
		dev_err(dev, " %s unable to allocate workque %s %ld\n",
			__func__, name, PTR_ERR(udev->workqueue));
		return NULL;
	}

	init_waitqueue_head(&udev->waitq);
	spin_lock_init(&udev->lock);

	skb_queue_head_init(&udev->rx_q);
	skb_queue_head_init(&udev->tx_q);

	dev_dbg(dev, "-%s %px %d\n", __func__, udev, rc);
	return udev;
}

static void deregister_ue_device(struct btdev *btdev,
				 struct ue_device *udev)
{
	struct device *dev = btdev->dev;

	if (unlikely(udev == NULL))
		return;

	dev_dbg(dev, "@%s %s\n", __func__, udev->mdev.name);

	skb_queue_purge(&udev->tx_q);
	skb_queue_purge(&udev->rx_q);
	destroy_workqueue(udev->workqueue);
	misc_deregister(&udev->mdev);
	devm_kfree(dev, udev);
}

void deregister_upper_devices(struct btdev *btdev)
{
	struct device *dev;
	struct btpcie_endpoint *ep;

	if (unlikely(btdev == NULL))
		return;

	ep = btdev->ep;
	dev = btdev->dev;

	dev_dbg(dev, "@%s\n", __func__);

	if (ep->mflags.mode == MODE_DEV_TEST) {

		deregister_ue_device(btdev, btdev->hci);
		btdev->hci = NULL;

		deregister_ue_device(btdev, btdev->dbg);
		btdev->dbg = NULL;
	}

	deregister_ue_device(btdev, btdev->thread);
	btdev->thread = NULL;
}

int register_upper_devices(struct btdev *btdev)
{
	int rc = 0;
	struct device *dev = btdev->dev;
	struct btpcie_endpoint *ep;

	if (unlikely(btdev == NULL))
		return -EINVAL;

	ep = btdev->ep;
	parent = btdev;
	dev = btdev->dev;

	dev_dbg(dev, "+%s\n", __func__);

	if (ep->mflags.mode == MODE_DEV_TEST) {

		btdev->hci = register_ue_device(btdev, "btpci", &hci_fops, 0UL);
		if (btdev->hci == NULL) {
			rc = -ENOMEM;
			goto err_out;
		}

		btdev->dbg = register_ue_device(btdev, "btdbg", &dbg_fops, 0UL);
		if (btdev->dbg == NULL) {
			rc = -ENOMEM;
			goto err_cleanup;
		}
	}

	btdev->thread = register_ue_device(btdev, "thread", &thread_fops, 0UL);
	if (btdev->thread == NULL) {
		rc = -ENOMEM;
		goto err_cleanup;
	}

	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return 0;

err_cleanup:
	deregister_upper_devices(btdev);
err_out:
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

