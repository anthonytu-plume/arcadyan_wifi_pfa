#!/bin/sh

CARD_NAME=$(aplay -l 2>/dev/null | awk '/card [0-9]+:/ && /Maple(Tree|Leaf)/ { print $3; exit }')
[ -z "$CARD_NAME" ] && echo "No MapleTree or MapleLeaf sound card found." && exit 1

echo "Using sound card: $CARD_NAME"

case "$1" in
    start)
        echo "Power up $CARD_NAME sound card..."
        amixer -D hw:"$CARD_NAME" cset -q name='HPL Output Mixer L_DAC Switch' 1
        amixer -D hw:"$CARD_NAME" cset -q name='HPR Output Mixer R_DAC Switch' 1
        amixer -D hw:"$CARD_NAME" cset -q name='HP DAC Playback Switch' 1 1
        amixer -D hw:"$CARD_NAME" cset -q name='REF Power-up Cfg' 1
        exit 0
        ;;

    stop)
        echo "Power down $CARD_NAME sound card..."
        amixer -D hw:"$CARD_NAME" cset -q name='HPL Output Mixer L_DAC Switch' 0
        amixer -D hw:"$CARD_NAME" cset -q name='HPR Output Mixer R_DAC Switch' 0
        amixer -D hw:"$CARD_NAME" cset -q name='HP DAC Playback Switch' 0 0
        amixer -D hw:"$CARD_NAME" cset -q name='REF Power-up Cfg' 0
        exit 0
        ;;

    *)
        echo "$0: unrecognized option \"$1\""
        exit 1
        ;;
esac