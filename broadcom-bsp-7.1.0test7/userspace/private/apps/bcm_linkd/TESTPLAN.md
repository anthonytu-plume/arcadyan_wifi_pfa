# bcm_linkd Test Plan
　
## Test Environment

- 968880REF2 (XRDP platforms, BCM_PON_XRDP or BCM_DSL_XRDP)
- Ethernet port with configurable link speed (eth4). Note: Daemon only processes physical interfaces starting with "eth".
- `tmctl` commands available
- `ethswctl` commands available for link speed change

---

## Test Cases

### TC-01: Default Behavior - Boot Time Queue Configuration

| Item | Description |
|------|-------------|
| **Objective** | Verify daemon applies default queue size on boot |
| **Precondition** | No custom config file exists (`/var/bcm_linkd_qprofiles.json` not present) |
| **Steps** | 1. Boot device with eth4 connected at 2500M<br>2. Observe boot log<br>3. Verify queue configuration |
| **Expected** | Default queue size for 2500M (2728 pkt) applied to all queues |

**Expected boot log:**
```
bcm_linkd: eth4@2500M Q0-Q7 qsize_cfg: 2728 pkt
```

**Verification command:**
```sh
# tmctl getqcfg --devtype 0 --if eth4 --qid 0
    qid      : 0
    priority : 7
    qsize    : 2728
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.
```

---

### TC-02: Link Speed Change Detection

| Item | Description |
|------|-------------|
| **Objective** | Verify daemon detects link speed change and reconfigures queues |
| **Precondition** | bcm_linkd running, no custom config |
| **Steps** | 1. Change eth4 link speed to 1000M using command:<br>`ethswctl -c phymode -i eth4 -y 1000 -z 1`<br>2. Wait ~3 seconds<br>3. Observe daemon output<br>4. Verify queue configuration |
| **Expected** | Default queue size for 1000M (682 pkt) applied to all queues |

**Expected output:**
```
bcm_linkd: eth4@1000M Q0-Q7 qsize_cfg: 682 pkt
```

**Verification command:**
```sh
# tmctl getqcfg --devtype 0 --if eth4 --qid 0
    qid      : 0
    priority : 7
    qsize    : 682
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.
```

---

### TC-03: Custom Config File - SIGHUP Reload

| Item | Description |
|------|-------------|
| **Objective** | Verify daemon loads custom config via SIGHUP |
| **Precondition** | bcm_linkd running, eth4 at 1000M |
| **Steps** | 1. Create custom config file with 1000M and 2500M profiles<br>2. Send SIGHUP to reload<br>3. Verify new queue configuration |
| **Expected** | Custom queue size for 1000M (1000 pkt for Q0-Q6, 1007 pkt for Q7) applied |

**Create config file:**
```sh
cat > /var/bcm_linkd_qprofiles.json << 'EOF'
{
  "profiles": [
    {
      "link_speeds": [
        {
          "link_speed": 1000,
          "devices_queue_sizes": [
            {
              "device_type": 0,
              "priority_queues": [
                { "queue_size": 1000 },
                { "queue_size": 1000 },
                { "queue_size": 1000 },
                { "queue_size": 1000 },
                { "queue_size": 1000 },
                { "queue_size": 1000 },
                { "queue_size": 1000 },
                { "queue_size": 1007 }
              ]
            }
          ]
        },
        {
          "link_speed": 2500,
          "devices_queue_sizes": [
            {
              "device_type": 0,
              "priority_queues": [
                { "queue_size": 2500 },
                { "queue_size": 2500 },
                { "queue_size": 2500 },
                { "queue_size": 2500 },
                { "queue_size": 2500 },
                { "queue_size": 2500 },
                { "queue_size": 2500 },
                { "queue_size": 2507 }
              ]
            }
          ]
        }
      ]
    }
  ]
}
EOF
```

**Reload config:**
```sh
killall -HUP bcm_linkd
```

**Expected output:**
```
bcm_linkd: eth4@1000M Q0-Q7 qsize_cfg: [1000,1000,1000,1000,1000,1000,1000,1007] pkt
```

**Verification command:**
```sh
# tmctl getqcfg --devtype 0 --if eth4 --qid 0
    qid      : 0
    priority : 7
    qsize    : 1000
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.

#  tmctl getqcfg --devtype 0 --if eth4 --qid 1
    qid      : 1
    priority : 6
    qsize    : 1000
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.

#  tmctl getqcfg --devtype 0 --if eth4 --qid 7
    qid      : 7
    priority : 0
    qsize    : 1007
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.
```

---

### TC-04: Link Speed Change with Custom Config

| Item | Description |
|------|-------------|
| **Objective** | Verify custom config applied correctly when link speed changes |
| **Precondition** | bcm_linkd running with TC-03 custom config |
| **Steps** | 1. Change eth4 link speed to 2500M using command:<br>`ethswctl -c phymode -i eth4 -y 2500 -z 1`<br>2. Wait ~3 seconds<br>3. Observe daemon output<br>4. Verify queue configuration |
| **Expected** | Custom queue size for 2500M (2500 pkt for Q0-Q6, 2507 pkt for Q7) applied |

**Expected output:**
```
bcm_linkd: eth4@2500M Q0-Q7 qsize_cfg: [2500,2500,2500,2500,2500,2500,2500,2507] pkt
```

**Verification command:**
```sh
# tmctl getqcfg --devtype 0 --if eth4 --qid 0
    qid      : 0
    priority : 7
    qsize    : 2500
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.

#  tmctl getqcfg --devtype 0 --if eth4 --qid 1
    qid      : 1
    priority : 6
    qsize    : 2500
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.

#  tmctl getqcfg --devtype 0 --if eth4 --qid 7
    qid      : 7
    priority : 0
    qsize    : 2507
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.
```

---

### TC-05: Restore Default - Remove Config File

| Item | Description |
|------|-------------|
| **Objective** | Verify daemon reverts to default when config file removed |
| **Precondition** | bcm_linkd running with custom config from TC-03/TC-04 |
| **Steps** | 1. Remove config file<br>2. Send SIGHUP to reload<br>3. Verify default queue restored |
| **Expected** | Default queue size for 2500M (2728 pkt) restored |

**Remove config and reload:**
```sh
rm /var/bcm_linkd_qprofiles.json
killall -HUP bcm_linkd
```

**Expected output:**
```
bcm_linkd: eth4@2500M Q0-Q7 qsize_cfg: 2728 pkt
```

**Verification command:**
```sh
# tmctl getqcfg --devtype 0 --if eth4 --qid 0
    qid      : 0
    priority : 7
    qsize    : 2728
    weight   : 0
    minBufs  : 1
    schedMode: 1
    shaper   : (0, 0, 0)
ret code = 0.
```

---

## Summary

| TC | Description | Priority |
|----|-------------|----------|
| TC-01 | Default boot behavior | High |
| TC-02 | Link speed change detection | High |
| TC-03 | Custom config via SIGHUP | High |
| TC-04 | Link speed change with custom config | High |
| TC-05 | Restore default after config removal | High |

---

## Reference

### Queue Size Values

| Constant | Calculation | Value (packets) |
|----------|-------------|-----------------|
| TMCTL_DEF_Q_SIZE_1_MB | (1024 * 1024) / 1536 | 682 |
| TMCTL_DEF_Q_SIZE_4_MB | 4 * 682 | 2728 |

### Config File Location

- Default config: `/var/bcm_linkd_qprofiles.json`
- If config file not found, daemon uses built-in defaults

### Useful Commands

| Command | Purpose |
|---------|---------|
| `ps \| grep bcm_linkd` | Check daemon status |
| `killall -HUP bcm_linkd` | Reload config |
| `killall bcm_linkd` | Stop daemon |
| `tmctl getqcfg --devtype 0 --if eth4 --qid 0` | Get queue config |
| `/etc/init.d/bcm_linkd.sh start\|stop\|restart\|reload` | Init script control |
| `ethswctl -c phymode -i eth4 -y 1000 -z 1` | Change eth4 link speed to 1000M |
| `ethswctl -c phymode -i eth4 -y 2500 -z 1` | Change eth4 link speed to 2500M |
