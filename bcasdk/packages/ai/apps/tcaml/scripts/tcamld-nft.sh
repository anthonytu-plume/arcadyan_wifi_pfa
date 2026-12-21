#!/bin/sh
DCP_FILE=/tmp/dcp-id.txt
rm -f "$DCP_FILE"
#echo tcamld-nft.sh: start tcamld
umask 0000
/bin/tcamld --dump-dcp "$DCP_FILE" "$@" &
pid=$! 
while [ ! -f "$DCP_FILE" ]; do
   if ! kill -0 $pid 2>/dev/null; then
      echo "tcamld-nft.sh: ERROR - tcamld process ($pid) exited before creating $DCP_FILE" >&2
      exit 1
   fi
   sleep 1
done
#echo tcamld-nft.sh: ready $pid
DCP_ID=`cat "$DCP_FILE"`
#echo tcamld-nft.sh: install rules
nft add rule ip_mangle Prerouting ip protocol { udp, tcp } score set-dcp "$DCP_ID" counter

nft add rule ip6 ip6_filter Input ct state related,established counter accept
nft add rule ip6 ip6_mangle Prerouting meta l4proto { udp, tcp } score set-dcp "$DCP_ID" counter

clean_rules()
{
   #echo tcamld-nft.sh: remove rules "$DCP_ID"
   HANDLE=`nft -a list chain ip_mangle Prerouting | grep "score set-dcp $DCP_ID" | awk '/handle/ {print $23}'`
   nft delete rule ip_mangle Prerouting handle "$HANDLE"
   HANDLE=`nft -a list chain ip6 ip6_filter Input | grep "ct state established,related" | awk '/handle/ {print $12}'`
   nft delete rule ip6 ip6_filter Input handle "$HANDLE"
   HANDLE=`nft -a list chain ip6 ip6_mangle Prerouting | grep "score set-dcp $DCP_ID" | awk '/handle/ {print $23}'`
   nft delete rule ip6 ip6_mangle Prerouting handle "$HANDLE"

   exit 0
}

# trap if this script gets killed
trap 'kill $pid; clean_rules' SIGTERM SIGHUP SIGINT
wait $pid
clean_rules
