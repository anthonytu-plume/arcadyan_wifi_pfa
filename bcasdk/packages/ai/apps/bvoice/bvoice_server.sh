#!/bin/sh
# BVoice server startup script

case "$1" in
    start)
        echo "Starting BVoice server..."
        
        # Create necessary temporary directories for received audio
        mkdir -p /tmp/bvoice/received_audio
        
        # Set up environment variables as required by BVoice
        export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/lib
        export BVA_MODEL_PATH=/mnt/disk1_1/models
        export BVA_EXEC_PATH=/bin
        export BML_DIR=/tmp
        
        if [ -z "$ST_SERVER" ]; then
            export ST_SERVER=192.168.1.100
        fi
        
        # Check and run bvoice_server in background
        if [ -x /bin/bvoice_server ]; then
            cd /tmp
            echo "Launching /bin/bvoice_server..."
            /bin/bvoice_server &
        else
            echo "BVoice server executable not found in /bin!"
        fi
        ;;
    stop)
        echo "Stopping BVoice server..."
        killall bvoice_server 2>/dev/null
        ;;
    restart)
        $0 stop
        sleep 1
        $0 start
        ;;
    *)
        echo "Usage: $0 {start|stop|restart}"
        exit 1
        ;;
esac

exit 0
