#!/bin/sh

MODEL_LINK="/data/tcaml.model"
MODEL_DEC_LINK="/data/tcaml.dec_model"
CONFIG_LINK="/data/tcaml.model.config"

TFLITE_MODEL=__TFLITE_MODEL_FILE__
DEFAULT_MODEL=__MODEL_FILE__
MODEL_CONFIG=__MODEL_CONFIG__

MODE=`pspctl adump tcamldmode`
if [ "$MODE" = "sniffer" ]; then
    SNIF_ITF=`pspctl adump tcamlSniffPort`
    if [[ "$SNIF_ITF" =~ "tcamlSniffPort not found" ]]; then
        SNIF_ITF="eth0"
    fi
elif [ "$MODE" != "none" ]; then
    # set default
    MODE=runner
fi

if [ -e $CONFIG_LINK ]; then
    MODEL_CONFIG="$CONFIG_LINK"
fi

STDOUTFILE=`pspctl adump TcamlDebug`
if [[ "$STDOUTFILE" =~ "TcamlDebug not found" ]]; then
    STDOUTFILE="/dev/null"
fi

DECSERVER=`pspctl adump DecHub`
if [[ "$DECSERVER" =~ "DecHub not found" ]]; then
    DECSERVER="none"
fi

if [ "$DECSERVER" != "none" ]; then
    TCAML_OPTIONS="$TCAML_OPTIONS --server $DECSERVER"
    if [ -e $MODEL_DEC_LINK ]; then
        MODEL_PARAMS="-m $MODEL_DEC_LINK --model-config $MODEL_CONFIG"
    else
        MODEL_PARAMS="-m $TFLITE_MODEL --model-config $MODEL_CONFIG"
    fi
else
    if [ -e $MODEL_LINK ]; then
        MODEL_PARAMS="-m $MODEL_LINK --model-config $MODEL_CONFIG"
    else
        MODEL_PARAMS="-m $DEFAULT_MODEL --model-config $MODEL_CONFIG"
    fi
fi

if [ -e /var/run/qoed.pid ]; then
    TCAML_OPTIONS="$TCAML_OPTIONS --ipc"
else
    TCAML_OPTIONS="$TCAML_OPTIONS --wl"
fi

case "$1" in
        start)
            shift

            case "$MODE" in
                sniffer)
                    echo "Starting tcamld in sniffer mode. Disabling flow cache"
                    fc disable
                    /bin/tcamld --daemon -o /tmp/tcaml_read sniffer --interface $SNIF_ITF $MODEL_PARAMS --summary-csv /tmp/tcaml.summary.csv $TCAML_OPTIONS "$@"
                    ;;
                runner)
                    echo "Starting tcamld in runner mode"
                    /bin/setsid /bin/tcamld-nft.sh $MODEL_PARAMS --summary-csv /tmp/tcaml.summary.csv $TCAML_OPTIONS "$@" < /dev/null &> $STDOUTFILE &
                    ;;
                none)
                    echo "Skipping tcamld"
                    ;;
                *)
                    echo "$0: unknown scratchpad tcamldmode setting : $MODE"
                    exit 1
                    ;;
            esac
            exit 0
            ;;

        stop)
            if [ "$MODE" != "none" ]; then
                echo "Stopping tcamld"
                killall tcamld
                if [ "$MODE" = "sniffer" ]; then
                    echo "Reenabling flow cache"
                    fc enable
                    fc config --hw-accel 1
                    fc config --accel-mode 1
                fi
            fi
            exit 0
            ;;

        version)
            /bin/tcamld --version
            echo "Model version: $(grep VERSION $CONFIG_LINK | awk -F'"' '{print $2}')"
            exit 0
            ;;

        *)
                echo "$0: unrecognized option $1"
                exit 1
                ;;

esac

