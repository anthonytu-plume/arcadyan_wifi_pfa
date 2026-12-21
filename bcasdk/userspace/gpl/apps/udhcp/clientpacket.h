#ifndef _CLIENTPACKET_H
#define _CLIENTPACKET_H

u_int32_t random_xid(void);
int send_discover(u_int32_t xid, unsigned long requested, unsigned long lease);
int send_selecting(u_int32_t xid, unsigned long server,
                   unsigned long requested, unsigned long lease);
int send_renew(u_int32_t xid, unsigned long server,
               unsigned long ciaddr, unsigned long lease);
int send_release(unsigned long server, unsigned long ciaddr);
int get_raw_packet(struct dhcpMessage *payload, int fd);

#endif
