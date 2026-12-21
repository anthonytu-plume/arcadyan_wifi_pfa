#!/bin/sh

# Trace mask definition - Easily adjustable if the top-bit marker changes
TRACE_MASK="0x8000000000000000"

# Parse optional arguments
FORCE_ALL=0
DIR="both"

while getopts "fdu" opt; do
    case ${opt} in
        f ) FORCE_ALL=1 ;;
        d ) DIR="down" ;;
        u ) DIR="up" ;;
        \? )
            echo "Usage: $0 [-f] [-d|-u] <port_name> [packet_count]"
            echo "Options:"
            echo "  -f : Force all packets (adds TC matchall rule)"
            echo "  -d : Trace downstream only"
            echo "  -u : Trace upstream only"
            echo "       (If neither -d nor -u is specified, traces both directions)"
            exit 1
            ;;
    esac
done
shift $((OPTIND -1))

# Ensure a port name is provided
if [ -z "$1" ]; then
    echo "Usage: $0 [-f] [-d|-u] <port_name> [packet_count]"
    echo "Example: $0 -f -u eth4 20"
    exit 1
fi

PORT="$1"

# When the input interface name is not "ethXX", force downstream trace only
if ! echo "$PORT" | grep -Eq '^eth[0-9]+$'; then
    DIR="down"
    echo "Note: Interface '$PORT' is not an ethXX interface. Forcing downstream trace only."
fi

# Default to a higher packet count if forcing matchall to avoid stopping on background noise
if [ "$FORCE_ALL" -eq 1 ] && [ -z "$2" ]; then
    MAX_PACKETS=15
else
    MAX_PACKETS="${2:-3}"
fi

# Detect PON interface
PON_IF=""
if [ -d /sys/class/net/epon0 ]; then    
    PON_IF="epon0"
elif [ -d /sys/class/net/gpondef ]; then
    PON_IF="gpondef"
fi

echo "=== Starting nft trace on port: $PORT for $MAX_PACKETS Trace Session(s) ==="
echo "=== Direction: $DIR | Detected PON interface: ${PON_IF:-None} ==="
if [ "$FORCE_ALL" -eq 1 ]; then
    echo "=== Auto-adding TC bcmmark rule (Priority 10) ==="
    echo "Note: Using 'matchall' captures background noise. Limit increased to $MAX_PACKETS."
fi
echo "Waiting for traffic to arrive (Press Ctrl+C to abort)..."
echo "------------------------------------------------------------------------------------------------------------------------"

# Temporary file used to signal when the target packet count is reached
FLAG_FILE="/tmp/nft_target_reached"
rm -f "$FLAG_FILE"

# Cleanup function to ensure tables, processes, and rules are deleted on exit
cleanup() {
    # Remove traps to prevent double-execution if multiple signals arrive
    trap - EXIT HUP INT QUIT TERM

    echo "------------------------------------------------------------------------------------------------------------------------"
    echo "--- Target reached. Cleaning up resources ---"
    
    kill $AWK_PID 2>/dev/null
    pkill -P $$ -f "nft monitor trace" 2>/dev/null
    
    nft delete table netdev bcm_pkt_trace 2>/dev/null
    nft delete table netdev pon_traces 2>/dev/null

    if [ "$FORCE_ALL" -eq 1 ]; then
        tc filter del dev "$PORT" ingress chain 0 pri 10 matchall 2>/dev/null
        if [ -n "$PON_IF" ]; then
            tc filter del dev "$PON_IF" ingress chain 0 pri 10 matchall 2>/dev/null
        fi
        
        # Clean up veipX tc rules
        VEIP_PARENTS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^veip[0-9]+$' || true)
        for vp in $VEIP_PARENTS; do
            tc filter del dev "$vp" ingress chain 0 pri 10 matchall 2>/dev/null
        done
        
        # Clean up uniX tc rules
        UNI_IFS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^uni[0-9]+$' || true)
        for uni in $UNI_IFS; do
            tc filter del dev "$uni" ingress chain 0 pri 10 matchall 2>/dev/null
        done
    fi
    
    rm -f "$FLAG_FILE"
    echo "=== Test finished and cleaned up successfully! ==="
    exit 0
}

# Trap SSH disconnects (HUP), Ctrl+C (INT), standard kills (TERM, QUIT), and generic exit (EXIT)
trap cleanup EXIT HUP INT QUIT TERM

# 1. Clean up any previous testing tables and rules
nft delete table netdev bcm_pkt_trace 2>/dev/null
nft delete table netdev pon_traces 2>/dev/null
if [ "$FORCE_ALL" -eq 1 ]; then
    tc filter del dev "$PORT" ingress chain 0 pri 10 matchall 2>/dev/null
    if [ -n "$PON_IF" ]; then
        tc filter del dev "$PON_IF" ingress chain 0 pri 10 matchall 2>/dev/null
    fi
    
    VEIP_PARENTS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^veip[0-9]+$' || true)
    for vp in $VEIP_PARENTS; do
        tc filter del dev "$vp" ingress chain 0 pri 10 matchall 2>/dev/null
    done
    
    UNI_IFS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^uni[0-9]+$' || true)
    for uni in $UNI_IFS; do
        tc filter del dev "$uni" ingress chain 0 pri 10 matchall 2>/dev/null
    done
fi

# 2. Create the netdev table and chain for the input port
if [ "$DIR" = "up" ] || [ "$DIR" = "both" ]; then
    nft add table netdev bcm_pkt_trace
    nft add chain netdev bcm_pkt_trace trace_port '{ type filter hook ingress device '"$PORT"' priority -300; }'
    nft add rule netdev bcm_pkt_trace trace_port 'bcmmark and '"$TRACE_MASK"' == '"$TRACE_MASK"' meta nftrace set 1'
fi

# 3. Conditionally add TC rules if -f flag is provided
if [ "$FORCE_ALL" -eq 1 ]; then
    if [ "$DIR" = "down" ] || [ "$DIR" = "both" ]; then
        if [ -n "$PON_IF" ]; then
            tc qdisc add dev "$PON_IF" ingress 2>/dev/null
            tc filter add dev "$PON_IF" ingress chain 0 pri 10 matchall action skbedit bcmmark ${TRACE_MASK}/${TRACE_MASK} continue
        fi
        
        VEIP_PARENTS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^veip[0-9]+$' || true)
        if [ -n "$VEIP_PARENTS" ]; then
            for vp in $VEIP_PARENTS; do
                tc qdisc add dev "$vp" ingress 2>/dev/null
                tc filter add dev "$vp" ingress chain 0 pri 10 matchall action skbedit bcmmark ${TRACE_MASK}/${TRACE_MASK} continue
            done
        fi
    fi
    
    if [ "$DIR" = "up" ] || [ "$DIR" = "both" ]; then
        tc qdisc add dev "$PORT" ingress 2>/dev/null
        tc filter add dev "$PORT" ingress chain 0 pri 10 matchall action skbedit bcmmark ${TRACE_MASK}/${TRACE_MASK} continue
        
        UNI_IFS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^uni[0-9]+$' || true)
        if [ -n "$UNI_IFS" ]; then
            for uni in $UNI_IFS; do
                tc qdisc add dev "$uni" ingress 2>/dev/null
                tc filter add dev "$uni" ingress chain 0 pri 10 matchall action skbedit bcmmark ${TRACE_MASK}/${TRACE_MASK} continue
            done
        fi
    fi
fi

# 4. Conditionally add pon_traces table ONLY if interface is epon0
if [ -n "$PON_IF" ]; then
    nft add table netdev pon_traces
    
    if [ "$DIR" = "down" ] || [ "$DIR" = "both" ]; then
        nft add chain netdev pon_traces trace_${PON_IF} '{ type filter hook ingress device '"${PON_IF}"' priority -300; }'
        nft add rule netdev pon_traces trace_${PON_IF} 'bcmmark and '"$TRACE_MASK"' == '"$TRACE_MASK"' meta nftrace set 1'
        
        VEIP_IFS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^veip[0-9]+\.[0-9]+$' || true)
        if [ -n "$VEIP_IFS" ]; then
            added_veips=""
            for veip in $VEIP_IFS; do
                X=$(echo "$veip" | sed -n 's/^veip\([0-9]*\)\..*/\1/p')
                if ! echo "$added_veips" | grep -wq "$X"; then
                    nft add chain netdev pon_traces trace_veip${X} '{ type filter hook ingress device veip'"${X}"' priority -300; }'
                    nft add rule netdev pon_traces trace_veip${X} 'bcmmark and '"$TRACE_MASK"' == '"$TRACE_MASK"' meta nftrace set 1'
                    added_veips="$added_veips $X"
                fi
            done
        fi
    fi
    
    if [ "$PON_IF" = "epon0" ]; then
        if [ "$DIR" = "up" ] || [ "$DIR" = "both" ]; then
            VEIP_IFS=$(ls /sys/class/net/ 2>/dev/null | grep -E '^veip[0-9]+\.[0-9]+$' || true)
            if [ -n "$VEIP_IFS" ]; then
                added_unis=""
                for veip in $VEIP_IFS; do
                    X=$(echo "$veip" | sed -n 's/^veip\([0-9]*\)\..*/\1/p')
                    if ! echo "$added_unis" | grep -wq "$X"; then
                        nft add chain netdev pon_traces trace_uni${X} '{ type filter hook ingress device uni'"${X}"' priority -300; }'
                        nft add rule netdev pon_traces trace_uni${X} 'bcmmark and '"$TRACE_MASK"' == '"$TRACE_MASK"' meta nftrace set 1'
                        added_unis="$added_unis $X"
                    fi
                done
            fi
        fi
    fi
fi

# 5. Run nft monitor trace in the background
nft monitor trace | awk -v max_pkts="$MAX_PACKETS" -v flag_file="$FLAG_FILE" '
BEGIN { 
    seq_cnt = 0; 
    if (max_pkts == "" || max_pkts + 0 == 0) { max_pkts = 3; } 
    else { max_pkts = max_pkts + 0; }
}

/packet:/ {
    id="none"; family="none"; table="none"; hook="none"; in_if="none"; out_if="none"; bcmmark="none";
    
    # Break immediately after the first "id" to avoid matching inner packet IDs
    for(i=1; i<=NF; i++) { 
        if($i=="id") { id=$(i+1); break; } 
    }
    
    if (!(id in seen_id)) {
        if (seq_cnt >= max_pkts) next; 
        seq_cnt++;
        seen_id[id] = seq_cnt;
        if (flag_file != "" && seq_cnt == max_pkts) { system("touch " flag_file); }
    }
    
    uid = seen_id[id];

    for(i=1; i<=NF; i++) {
        if($i=="iif") in_if=$(i+1);
        if($i=="oif") out_if=$(i+1);
        if($i=="bcmmark") bcmmark=$(i+1);
        if($i=="packet:" && i>=4) { hook=$(i-1); table=$(i-2); family=$(i-3); }
    }
    
    gsub(/"/, "", in_if);
    gsub(/"/, "", out_if);
    
    printf "[Seq-%-2s] [%-8s] %-6s %-16s %-26s | IN: %-8s -> OUT: %-8s | MARK: %s\n", uid, id, family, table, hook, in_if, out_if, bcmmark;
    fflush();
}

tolower($0) ~ /drop|reject/ {
    if ($0 ~ /packet:/) next;

    id="none"; family="none"; table="none"; hook="none"; bcmmark="none";
    
    for(i=1; i<=NF; i++) { 
        if($i=="id") { id=$(i+1); break; } 
    }
    
    if (id in seen_id) {
        uid = seen_id[id];
        for(i=1; i<=NF; i++) {
            if($i=="bcmmark") bcmmark=$(i+1);
            if($i=="rule" || $i=="policy") { hook=$(i-1); table=$(i-2); family=$(i-3); }
        }
        
        printf ">>> [Seq-%-2s] [%-8s] %-6s %-16s %-26s | *** DROPPED *** %-14s | MARK: %s\n", uid, id, family, table, hook, "", bcmmark;
        fflush();
    }
}' &

AWK_PID=$!

# 6. Wait for the awk process to flag that the target packet has arrived
while [ ! -f "$FLAG_FILE" ]; do
    if ! kill -0 $AWK_PID 2>/dev/null; then
        echo "Error: Background trace process died."
        cleanup
    fi
    sleep 1
done

# 7. Delay cleanup for full traversal logs
sleep 8

# 8. Proceed to cleanup
cleanup
