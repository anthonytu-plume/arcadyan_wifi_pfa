#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <strings.h>
#include <netinet/ip.h>
#include <netinet/ip6.h>
#include <netinet/tcp.h>
#include <linux/netfilter.h>
#include <libnetfilter_queue/libnetfilter_queue.h>
#include <syslog.h>
#include "filter.h"
#include "genutil_bcmstdlib_s.h"

#define BUFSIZE 2048

// turn on the urlfilterd debug message.
// #define UFD_DEBUG 1

typedef enum
{
	PKT_ACCEPT,
	PKT_DROP
}pkt_decision_enum;

struct nfq_handle *h;
struct nfq_q_handle *qh;
char listtype[32];

void add_entry(char *website, char *folder)
{
	PURL new_entry, current, prev;
	new_entry = (PURL) malloc (sizeof(URL));
	if (new_entry == NULL)
	{
		return;
	}
	strlcpy(new_entry->website, website, sizeof(new_entry->website));
	strlcpy(new_entry->folder, folder, sizeof(new_entry->folder));
	new_entry->next = NULL;

	if (purl == NULL)
	{
		purl = new_entry;
	}
	else 
	{
		current = purl;
		while (current) 
		{
			prev = current;
			current = current->next;
		}
		prev->next = new_entry;
	}
}

int get_url_info()
{
	char temp[MAX_WEB_LEN + MAX_FOLDER_LEN], *temp1, *temp2, web[MAX_WEB_LEN], folder[MAX_FOLDER_LEN];
	int i;
			
	FILE *f = fopen("/var/url_list", "r");
	if (f != NULL){
	   while ( (fgets(temp, sizeof(temp), f) != NULL) && (temp[0] != '\0'))
	   {
		if (strncasecmp(temp, "http://", 7) == 0)
		{
			temp1 = temp + 7;	
		}
		/*
		 * Strip "https://" prefix for input normalization. Although urlfilterd
		 * does not filter encrypted HTTPS traffic, users may paste full URLs
		 * starting with "https://" in the Web UI. Stripping it ensures the domain
		 * is parsed cleanly without breaking HTTP filtering on port 80.
		 */
		else if (strncasecmp(temp, "https://", 8) == 0)
		{
			temp1 = temp + 8;
		}
		else
		{
			temp1 = temp;	
		}

		if (strncasecmp(temp1, "www.", 4) == 0)
		{
			temp1 = temp1 + 4;
		}

		if ((temp2 = strchr(temp1, '\n')))
		{
			*temp2 = '\0';
		}
		if ((temp2 = strchr(temp1, '\r')))
		{
			*temp2 = '\0';
		}
		if (temp1[0] == '\0')
		{
			continue;
		}

		web[0] = '\0';
		folder[0] = '\0';

		temp2 = strchr(temp1, '/');
		if (temp2 != NULL)
		{
			*temp2 = '\0';
			strlcpy(folder, temp2 + 1, sizeof(folder));
		}
		strlcpy(web, temp1, sizeof(web));

		for (i = 0; web[i] != '\0'; i++)
		{
			if (web[i] >= 'A' && web[i] <= 'Z')
				web[i] = (char)(web[i] + 32);
		}

		if (web[0] != '\0')
		{
			add_entry(web, folder);
			list_count ++;
		}
	   }
	   fclose(f);
	}
#ifdef UFD_DEBUG
	else {
	   printf("/var/url_list isn't presented.\n");
	   return 1;
	}
#endif


	return 0;
}

static int updateOffset(uint8_t isIPv4, const char *data_p, int data_len)
{
	const struct tcphdr *tcp;
	int payload_offset;

#ifdef UFD_DEBUG
	printf("isIPv4<%d>\n", isIPv4);
#endif

	if (isIPv4)
	{
		const struct iphdr *iph;

		if (data_len < (int)sizeof(struct iphdr))
			return -1;

		iph = (const struct iphdr *)data_p;
		if (iph->ihl < 5)
			return -1;

		if (((iph->ihl) << 2) + (int)sizeof(struct tcphdr) > data_len)
			return -1;

		tcp = (const struct tcphdr *)(data_p + (iph->ihl << 2));
		if (tcp->doff < 5)
			return -1;

		payload_offset = ((iph->ihl) << 2) + (tcp->doff << 2);
		if (payload_offset > data_len)
			return -1;

#ifdef UFD_DEBUG
		printf("offset<%d>\n", payload_offset);
#endif
		return payload_offset;
	}
	else
	{
		const struct ip6_hdr *ip6h;
		const struct ip6_ext *ip_ext_p;
		uint8_t nextHdr;
		int count = 8;

		if (data_len < (int)sizeof(struct ip6_hdr))
			return -1;

		ip6h = (const struct ip6_hdr *)data_p;
		nextHdr = ip6h->ip6_nxt;
		ip_ext_p = (const struct ip6_ext *)(ip6h + 1);
		payload_offset = sizeof(struct ip6_hdr);

		do
		{
			if ( (payload_offset + (int)sizeof(struct tcphdr)) > data_len )
					return -1;

			if ( nextHdr == IPPROTO_TCP )
			{
					tcp = (const struct tcphdr *)ip_ext_p;
					if (tcp->doff < 5)
						return -1;

					payload_offset += tcp->doff << 2;
					if (payload_offset > data_len)
						return -1;

#ifdef UFD_DEBUG
					printf("offset<%d>\n", payload_offset);
#endif
					return payload_offset;
			}

			payload_offset += (ip_ext_p->ip6e_len + 1) << 3;
			nextHdr = ip_ext_p->ip6e_nxt;
			ip_ext_p = (const struct ip6_ext *)(data_p + payload_offset);
			count--; /* at most 8 extension headers */
		} while(count);
	}

	return -1;
}

static int extract_http_host(const char *payload, char *hostbuf, size_t hostbuf_size)
{
	const char *p = payload;
	const char *header_end;
	size_t idx = 0;

	if (hostbuf == NULL || hostbuf_size == 0)
		return -1;

	hostbuf[0] = '\0';

	/* Find the end of HTTP header block (\r\n\r\n or \n\n) */
	header_end = strstr(payload, "\r\n\r\n");
	if (header_end == NULL)
		header_end = strstr(payload, "\n\n");

	/* Scan lines for the Host header (case-insensitive) */
	while (p != NULL && (header_end == NULL || p < header_end))
	{
		/* Check if line starts with Host: (case-insensitive) */
		if (strncasecmp(p, "Host:", 5) == 0)
		{
			p += 5;
			/* Skip leading whitespace */
			while (*p == ' ' || *p == '\t')
				p++;

			/* Extract hostname until CRLF, whitespace, or buffer boundary */
			while (*p && *p != '\r' && *p != '\n' && *p != ' ' && *p != '\t' && idx < hostbuf_size - 1)
			{
				hostbuf[idx++] = (*p >= 'A' && *p <= 'Z') ? (char)(*p + 32) : *p;
				p++;
			}
			hostbuf[idx] = '\0';
			return 0; /* Successfully extracted */
		}

		/* Move to the beginning of the next line */
		p = strchr(p, '\n');
		if (p != NULL)
			p++; /* Skip '\n' */
	}

	return -1; /* Host header not found */
}

/* Match host against a configured rule: exact match, or a subdomain of it.
 * A port suffix and the trailing dot of the FQDN form both reach the same
 * origin, so they are stripped before comparing instead of being allowed to
 * evade the rule. Both sides are already lowercased by their producers. */
static int host_matches(const char *host, const char *rule)
{
	const char *colon = strchr(host, ':');
	size_t hlen = colon ? (size_t)(colon - host) : strlen(host);
	size_t rlen = strlen(rule);

	while (hlen > 0 && host[hlen - 1] == '.')
		hlen--;

	if (rlen == 0 || rlen > hlen)
		return 0;

	if (strncmp(host + hlen - rlen, rule, rlen) != 0)
		return 0;

	return (hlen == rlen) || (host[hlen - rlen - 1] == '.');
}

/*
 * Check whether the payload begins with a recognized HTTP request method.
 * Uses POSIX strncasecmp to anchored prefix match standard HTTP methods
 * defined by RFC 9110 / RFC 5789 / RFC 4918 in a case-insensitive manner.
 */
static int is_http_request(const char *payload)
{
	if (strncasecmp(payload, "GET ", 4) == 0 ||
	    strncasecmp(payload, "POST ", 5) == 0 ||
	    strncasecmp(payload, "HEAD ", 5) == 0 ||
	    strncasecmp(payload, "PUT ", 4) == 0 ||
	    strncasecmp(payload, "DELETE ", 7) == 0 ||
	    strncasecmp(payload, "OPTIONS ", 8) == 0 ||
	    strncasecmp(payload, "PATCH ", 6) == 0 ||
	    strncasecmp(payload, "CONNECT ", 8) == 0 ||
	    strncasecmp(payload, "TRACE ", 6) == 0 ||
	    strncasecmp(payload, "PROPFIND ", 9) == 0)
	{
		return 1;
	}

	return 0;
}

static int pkt_decision(struct nfq_data * payload)
{
	char *data;
	char *match, *folder;
	PURL current;
	int payload_offset, data_len;
	struct iphdr *iph;
	uint8_t isIPv4;
	char hostbuf[256] = "";
	char *he;
	match = folder = NULL;

	data_len = nfq_get_payload(payload, &data);
	if( data_len == -1 )
	{
#ifdef UFD_DEBUG
	printf("data_len == -1!!!!!!!!!!!!!!!, EXIT\n");
#endif
		exit(1);
	}
#ifdef UFD_DEBUG
	printf("data_len=%d ", data_len);
#endif

	if (data == NULL || data_len < (int)sizeof(struct iphdr))
	{
		return PKT_ACCEPT;
	}

	iph = (struct iphdr *)data;
	isIPv4 = (iph->version == 4)?1:0;
	payload_offset = updateOffset(isIPv4, data, data_len);

	if (payload_offset < 0 || payload_offset >= data_len)
	{
		/* always accept the packet if error happens */
		return PKT_ACCEPT;
	}

	match = (char *)(data + payload_offset);
	data[data_len - 1] = '\0';

	/*
	 * Gate inspection: if the payload neither starts with a recognized HTTP method
	 * nor contains a valid Host header, treat it as non-HTTP traffic and accept immediately.
	 */
	if (!is_http_request(match) && extract_http_host(match, hostbuf, sizeof(hostbuf)) != 0)
	{
#ifdef UFD_DEBUG
		printf("****NO HTTP INFORMATION!!!\n");
#endif
		return PKT_ACCEPT;
	}

#ifdef UFD_DEBUG
	printf("####payload = %s\n\n", match);
#endif

	/* Extract canonical Host header value (case-insensitive search, lowercased).
	 * If no Host header is present in this segment (e.g., HTTP/1.0 per RFC 1945,
	 * or large-header requests split across multiple TCP segments), hostbuf remains
	 * empty. In Include-list mode, it will naturally fall through to PKT_DROP
	 * (fail-closed); in Exclude-list mode, it will fall through to PKT_ACCEPT. */
	if (hostbuf[0] == '\0')
	{
		extract_http_host(match, hostbuf, sizeof(hostbuf));
	}

	/* Truncate match at the first line break so match contains only the HTTP
	 * request-line. Searching for "\r\n" would truncate too late on requests
	 * that terminate the request-line with a bare LF, letting later headers
	 * into the folder match. */
	he = strpbrk(match, "\r\n");
	if (he != NULL)
		*he = '\0';

	for (current = purl; current != NULL; current = current->next)
	{
		folder = NULL;
		if (current->folder[0] != '\0')
		{
			folder = strstr(match, current->folder);
		}

		if (host_matches(hostbuf, current->website))
		{
			if ( (folder != NULL) || (current->folder[0] == '\0') )
			{
				if (strcmp(listtype, "Exclude") == 0) 
				{
#ifdef UFD_DEBUG
					printf("####This page is blocked by Exclude list!\n");
#endif
					return PKT_DROP;
				}
				else 
				{
#ifdef UFD_DEBUG
					printf("####This page is accepted by Include list!\n");
#endif
					return PKT_ACCEPT;
				}
			}
			/* If website matched but folder did not, continue evaluating subsequent rules */
		}
	}

	if (strcmp(listtype, "Exclude") == 0) 
	{
#ifdef UFD_DEBUG
		printf("~~~~No Url hits!! This page is accepted by Exclude list!\n");
#endif
		return PKT_ACCEPT;
	}
	else 
	{
#ifdef UFD_DEBUG
		printf("~~~~No Url hits!! This page is blocked by Include list!\n");
#endif
		return PKT_DROP;
	}
}


/*
 * callback function for handling packets
 */
static int cb(struct nfq_q_handle *qh, struct nfgenmsg *nfmsg,
	      struct nfq_data *nfa, void *data)
{
	struct nfqnl_msg_packet_hdr *ph;
	int decision, id=0;

	ph = nfq_get_msg_packet_hdr(nfa);
	if (ph)
	{
		id = ntohl(ph->packet_id);
	}

	/* check if we should block this packet */
	decision = pkt_decision(nfa);
	if( decision == PKT_ACCEPT)
	{
		return nfq_set_verdict(qh, id, NF_ACCEPT, 0, NULL);
	}
	else
	{
		return nfq_set_verdict(qh, id, NF_DROP, 0, NULL);
	}
}


/*
 * Open a netlink connection and returns file descriptor
 */
int netlink_open_connection(void *data)
{
	struct nfnl_handle *nh;
	int v4_ok = 1, v6_ok = 1;
 
#ifdef UFD_DEBUG
	printf("opening library handle\n");
#endif
	h = nfq_open();
	if (!h) 
	{
		fprintf(stderr, "error during nfq_open()\n");
		exit(1);
	}

#ifdef UFD_DEBUG
	printf("unbinding existing nf_queue handler(if any)\n");
#endif
	if (nfq_unbind_pf(h, AF_INET) < 0) 
	{
		fprintf(stderr, "error during nfq_unbind_pf() for IPv4\n");
		v4_ok = 0;
	}

	if (nfq_unbind_pf(h, AF_INET6) < 0) 
	{
		fprintf(stderr, "error during nfq_unbind_pf() for IPv6\n");
		v6_ok = 0;
	}

	if ( !(v4_ok || v6_ok) )
	{
		fprintf(stderr, "error during nfq_unbind_pf()\n");
		exit(1);
	}

	v4_ok = v6_ok = 1;
#ifdef UFD_DEBUG
	printf("binding nfnetlink_queue as nf_queue handler\n");
#endif
	if (nfq_bind_pf(h, AF_INET) < 0) 
	{
		fprintf(stderr, "error during nfq_bind_pf() for IPv4\n");
		v4_ok = 0;
	}

	if (nfq_bind_pf(h, AF_INET6) < 0) 
	{
		fprintf(stderr, "error during nfq_bind_pf() for IPv6\n");
		v6_ok = 0;
	}

	if ( !(v4_ok || v6_ok) )
	{
		fprintf(stderr, "error during nfq_bind_pf()\n");
		exit(1);
	}

#ifdef UFD_DEBUG
	printf("binding this socket to queue '0'\n");
#endif
	qh = nfq_create_queue(h,  0, &cb, NULL);
	if (!qh) 
	{
		fprintf(stderr, "error during nfq_create_queue()\n");
		exit(1);
	}

#ifdef UFD_DEBUG
	printf("setting copy_packet mode\n");
#endif
	if (nfq_set_mode(qh, NFQNL_COPY_PACKET, 0xffff) < 0) 
	{
		fprintf(stderr, "can't set packet_copy mode\n");
		exit(1);
	}

	nh = nfq_nfnlh(h);
	return nfnl_fd(nh);
}


int main(int argc, char **argv)
{
	int fd, rv;
	char buf[BUFSIZE]; 

	strlcpy(listtype, argv[1], sizeof(listtype));
	if (get_url_info())
	{
	   printf("error during get_url_info()\n");
	   return 0;
	}

	memset(buf, 0, sizeof(buf));

	/* open a netlink connection to get packet from kernel */
	fd = netlink_open_connection(NULL);

	while (1)
	{
		/* Set maximum receive size to sizeof(buf) - 1 to ensure the buffer is null-terminated. */
		rv = recv(fd, buf, sizeof(buf)-1, 0); 
		if ( rv >= 0) 
		{
#ifdef UFD_DEBUG
		   printf("pkt received\n");
#endif
		   nfq_handle_packet(h, buf, rv);
		   memset(buf, 0, sizeof(buf));
		}
		else
		{
		   nfq_close(h);
#ifdef UFD_DEBUG
		   printf("nfq close done\n");
#endif
		   fd = netlink_open_connection(NULL);
#ifdef UFD_DEBUG
		   printf("need to rebind to netfilter queue 0\n");
#endif
		}
	}
#ifdef UFD_DEBUG
        printf("unbinding from queue 0\n");
#endif
	nfq_destroy_queue(qh);
	nfq_close(h);

	return 0;
}
