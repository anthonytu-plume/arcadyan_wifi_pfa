#!/bin/sh

#
#

# A daemon for chipspec public processing

#set -x

# Init pon stats tokens.
function pon_stats_token_init()
{
    # mkfifo is not enabled in busybox, use mknod instead
    mknod $token_fifo_pon_stats p || (echo "ERR: pon stats token init, mkfifo"; exit 1)
    eval "exec $PS_FIFO_FD<> $token_fifo_pon_stats || (echo \"ERR: pon stats token init, bind fd\"; rm -f $token_fifo_pon_stats; exit 1)"
    echo "PS_FIFO_FD=$PS_FIFO_FD"
    trap "eval \"exec $PS_FIFO_FD>&-; exec $PS_FIFO_FD<&-; exit 0\"" SIGINT

    # only set a single token
	echo >& $PS_FIFO_FD
}

# Un-init pon stats tokens. Recommend to call this in trap EXIT.
function pon_stats_token_uninit()
{
    eval "exec $PS_FIFO_FD>&-; exec $PS_FIFO_FD<&-;"
    rm -f $token_fifo_pon_stats
}

function pon_stats_token_get()
{
    read -u$PS_FIFO_FD
}

function pon_stats_token_free()
{
    echo >& $PS_FIFO_FD
}

function main()
{
    trap 'pon_stats_token_uninit' EXIT

    wk_dir="/var/ctdiag/rxerrrate"

    rm -r ${wk_dir}
    mkdir -p ${wk_dir}

    wan_type=`pspctl dump RdpaWanType`
    wan_rate=`pspctl dump WanRate`
    wan_rate_ds=`echo ${wan_rate:0:2}`



    # 2. Enable rogue onu detection
    # it is enabled by default in GPON
    if [ "$wan_type" == "EPON" ]; then
        eponctl rogueonu 1 1 0xffff 1
    fi


    # 3. Link error stats monitor
    gpon_stats=${wk_dir}/"tmp_gpon_stats.txt"
    epon_stats=${wk_dir}/"tmp_epon_stats.txt"
    err_frames=${wk_dir}/"err_frames.txt"
    total_frames=${wk_dir}/"total_frames.txt"
    # pon_stats_token, used to prevent race condition when r/w ${err_frames} and ${total_frames}
    token_fifo_pon_stats=${wk_dir}/"token_fifo.pon_stats"
    # use a fixed fd number for tmp. TODO: change to dynamic
    PS_FIFO_FD=60


    pon_stats_token_init
    
    # Main loop, stats collecting
    k=1
    while true
    do
        if [ "$wan_type" == "EPON" ]; then
            # EPON
            eponctl dumprxfrmstats $wan_rate_ds > ${epon_stats}
            err_frame_num=`cat ${epon_stats} | grep "EPON Rx Error Frames" | awk -F ":" '{print $NF}'`
            total_frame_num=`cat ${epon_stats} | grep "EPON Rx Total Frames" | awk -F ":" '{print $NF}'`
        elif [ "$wan_type" == "GPON" ]; then
            # G.984.3 GPON
            gponctl getStats > ${gpon_stats}
            err_frame_num=`cat ${gpon_stats} | grep "BIP error counter" | awk -F " " '{print $NF}'`
            total_frame_num=`cat ${gpon_stats} | grep "total DS FS bytes" | awk -F " " '{print $NF}'`
        else
            # Other GPON
            # Note: the key words changed to "DS FS header HEC error count" starting from 504L04P2.
            gponctl getStats > ${gpon_stats}
            err_frame_num=`cat ${gpon_stats} | grep "XGTC HEC error count" | awk -F " " '{print $NF}'`
            total_frame_num=`cat ${gpon_stats} | grep "total (X)GTC frames" | awk -F " " '{print $NF}'`
        fi

        pon_stats_token_get
        
        echo $err_frame_num   >> ${err_frames}
        echo $total_frame_num >> ${total_frames}
        
        # If file line number reaches 1800(i.e. 1 hour), re-size the file, only keep the last 60 lines(2 min)
        if [ $k == "1800" ]; then 
          cat ${err_frames} | tail -n 60 > ${wk_dir}/tmp_err_frame.txt
          cat ${total_frames} | tail -n 60 > ${wk_dir}/tmp_total_frames.txt
          mv ${wk_dir}/tmp_err_frame.txt ${err_frames}
          mv ${wk_dir}/tmp_total_frames.txt ${total_frames}
          k=60
        fi
        
        pon_stats_token_free
        
        k=`expr $k + 1`
        
        sleep 2
    
    done
}

function cpu_usage_token_init()
{
    # mkfifo is not enabled in busybox, use mknod instead
    mknod $token_fifo_cpu_usage p || (echo "ERR: cpu usage token init, mkfifo"; exit 1)
    eval "exec $CU_FIFO_FD<> $token_fifo_cpu_usage || (echo \"ERR: cpu usage token init, bind fd\"; rm -f $token_fifo_cpu_usage; exit 1)"
    echo "CU_FIFO_FD=$CU_FIFO_FD"
    trap "eval \"exec $CU_FIFO_FD>&-; exec $CU_FIFO_FD<&-; exit 0\"" SIGINT

    # only set a single token
    echo >& $CU_FIFO_FD
}

function cpu_usage_token_uninit()
{
    eval "exec $CU_FIFO_FD>&-; exec $CU_FIFO_FD<&-;"
    rm -f $token_fifo_cpu_usage
}

function cpu_usage_token_get()
{
    read -u$CU_FIFO_FD
}

function cpu_usage_token_free()
{
    echo >& $CU_FIFO_FD
}

function cpu_usage()
{
    trap 'cpu_usage_token_uninit' EXIT

    cu_dir="/var/ctdiag/cpuusage"
    if [ -e ${cu_dir} ]; then
        rm -r ${cu_dir}
    fi
    mkdir -p ${cu_dir}

    # cpu_usage_token
    token_fifo_cpu_usage=${cu_dir}/"token_fifo.cpu_usage"

    cpu_usage_file0=${cu_dir}/"tmp_cpu_usage0.txt"
    cpu_usage_file=${cu_dir}/"tmp_cpu_usage.txt"
    # use a fixed fd number for tmp. TODO: change to dynamic
    CU_FIFO_FD=70

    cpu_usage_token_init
    while true
    do
        top -n 2 -d 1 | grep '^CPU:' |sed -n '2p'|awk -F ' ' '{print $8}' > ${cpu_usage_file0}
        cpu_usage_token_get
        cp ${cpu_usage_file0} ${cpu_usage_file}
        cpu_usage_token_free

        sleep 1
    done
}
case "$1" in
        start)
                main&
                cpu_usage&
                ;;

        *)
                echo "$0: unrecognized or unsupported option $1"
                exit 1
                ;;

esac
