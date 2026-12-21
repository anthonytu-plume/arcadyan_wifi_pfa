#!/bin/bash -x

DEFAULT_WLIMPL=${DEFAULT_WLIMPL:-"55"}

# setup script support PROFILE input, PROFILE to machine can be M->1 mapping, the PROFILE_MACHINE_MAP array
# is defined to record this possible M->1 mapping, for 1-1 mapping, it does not need to be in this array.
# for example  96856GWO/96846GWO_XXX profiles all can use 968360BG machine.
# when new machine is added and it support multiple PROFILES(with different product ID), this array should be updated
declare -A PROFILE_MACHINE_MAP
PROFILE_MACHINE_MAP[968360]="96856"

#for different profile, certin feature may nor may not be supported, by this, we need to mask out its recipes,this map
#list the feature(key) and the global variables into local.conf.
declare -A FEATURE_CONFIG_MAP
FEATURE_CONFIG_MAP["BRCM_DRIVER_WIRELESS"]="BRCM_WIFI_SUPPORT"
FEATURE_CONFIG_MAP["BRCM_VOICE_SUPPORT"]="BRCM_VOICE_ENABLE"
FEATURE_CONFIG_MAP["BRCM_PKTCBL_SUPPORT"]="BRCM_PKTCBL_ENABLE"
FEATURE_CONFIG_MAP["BUILD_GPON"]="BUILD_GPON"
FEATURE_CONFIG_MAP["BUILD_EPON_DPOE_OAM"]="BUILD_EPON_DPOE_OAM"
FEATURE_CONFIG_MAP["BUILD_DSL"]="BUILD_DSL"
FEATURE_CONFIG_MAP["BRCM_DRIVER_TC"]="BRCM_DRIVER_TC"
FEATURE_CONFIG_MAP["BUILD_DPI"]="BUILD_DPI"
FEATURE_CONFIG_MAP["BUILD_BCM_BSTORM"]="BUILD_BCM_BSTORM"
FEATURE_CONFIG_MAP["BUILD_SERDES_VI"]="BUILD_SERDES_VI"
FEATURE_CONFIG_MAP["PROFILE_ARCH"]="PROFILE_ARCH"
FEATURE_CONFIG_MAP["PROFILE_KARCH"]="PROFILE_KARCH"
FEATURE_CONFIG_MAP["BCM_OPTEE"]="BCM_OPTEE"
FEATURE_CONFIG_MAP["BCM_MAX_GEM_PORTS"]="BCM_MAX_GEM_PORTS"
FEATURE_CONFIG_MAP["BRCM_DEFAULT_NUM_MBSS"]="BRCM_DEFAULT_NUM_MBSS"
FEATURE_CONFIG_MAP["BUILD_MTDUTILS"]="BUILD_MTDUTILS"

unset _MACHINE_ID

#indicate if need to clean the target profile
to_clean_target=0

function wifi_arch() {
    local profle=$1
    local wlarch=$(echo $profile|sed -En 's/.*_(WL[[:digit:]]+D[^_]*).*/\1/p')
    if [[ -z $wlarch && $profile =~ .*_WLTOB[^_]* ]]; then
        echo "WLTOB"
    else
        echo $wlarch
    fi
}

function create_machine() {
    local machine=$1
    local new_machine=$2
    local features=($(echo ${new_machine/$machine/} | tr '_' " "))
    local machine_conf=$(find meta-rdk-broadcom-bca-system -name "${machine}.conf")
    local profile="$(_rdk_get_profile $machine_conf)"
    if [[ ${#features[@]} -gt 0 ]]; then
        for feature in "${features[@]}"; do
            local wlarch
            wlarch=$(wifi_arch "$profile")
            if [[ ($feature =~ WL[0-9]+D[^_]* || $feature =~ WLTOB) && -n "$wlarch" ]]; then
                profile=$(echo "$profile" | sed "s/${wlarch}*/${feature}/")
            elif [[ "$feature" == "WLAN" ]]; then
                profile="${profile/G/GW}"
                profile="${profile}_RDKWIFI"
            elif [[ "$feature" == "BAS" ]]; then
                : # Do nothing
            elif [[ "$feature" == "32B" ]]; then
                profile="${profile/_64B/}"
            elif [[ "$feature" == "VOICE" ]]; then
                profile="${profile/_/V_}"
                profile="${profile}_TR104v2"
            else
                profile="${profile}_${feature}"
            fi
        done
    fi
    local new_machine_conf=${machine_conf/$machine/$new_machine}
    local target="$BCASDK_ROOT/targets/$profile"
    local invalid_profile=0
    if [[ ! -e $target ]];then
        cd  $BCASDK_ROOT/release
        ./maketargets $profile &>/dev/null
        cd - &>/dev/null
        if [[ ! -e $target ]];then
            invalid_profile=1
            echo -e "\nProfile:$profile is invalid\n"
            return 1
        fi
        to_clean_target=1
    fi
    if [[ $invalid_profile -eq 0  ]]; then
        cp $machine_conf $new_machine_conf
        sed -i 's/^BRCM_SOC_PROFILE.*=.*$/BRCM_SOC_PROFILE ??="'$profile'"/g' $new_machine_conf
        if [[ ${#features[@]} -gt 0  ]]; then
            for feature in ${features[@]}
            do
                sed -i '$a\DISTRO_FEATURES_append = " '$feature'"' $new_machine_conf
            done
        fi
        return 0
   fi
   PROFILE=$profile
   return 1
}

function search_machine() {
    local request_machine="$1";
    profile=$2;
    local _options=$(find meta-rdk-broadcom-bca-system -name "${request_machine}.conf" | LC_COLLATE=C sort -g |wc -l)
    if [ ${_options} -eq 0 ]; then
        local mm=(`echo $request_machine| sed 's/\(brcm.*\)\(_.*\)/\1 \2/'`)
        if [[ ${#mm[@]} -lt 2 ]]; then
            eval "$profile="
            return 1
        else
            search_machine ${mm[0]} $profile
            return $?
        fi
    else
        eval "$profile=$request_machine"
        return 0
    fi
}
# hanle input parameter PROFILE="xxx" and MACHINE="yyyy", check if there is machine machine defined and if
# profile and machine matches to each other. Two possible global varaibles: PROFILE and MAHCINE

function rdk_handle_args() {
    if [[ "${@}" =~ "help" ]]; then
        echo "help:"
        echo "   source meta-rdk-broadcom-bca-system/setup-environment-broadcom "
        echo "   optional paramenters:"
        echo "           [ MACHINE=brcmxxxxxx ] - select which mahcine to use"
        echo "           [ help ]"
        return 1
    fi
    for ARGUMENT in "$@"
    do
        local KEY=$(echo $ARGUMENT | cut -f1 -d=)
        local VALUE=$(echo $ARGUMENT | cut -f2 -d=)
        case "$KEY" in
            #PROFILE)
                #_PROFILE_INPUT=1
                #PROFILE=${VALUE} ;;
            MACHINE)
                _MACHINE_INPUT=1
                MACHINE=${VALUE} ;;
            *)
        esac
    done
    if [ ! -z $MACHINE ]; then
        local machine_found
        search_machine $MACHINE machine_found
        if [[ $? == 0 ]]; then
            local _MACHINE_ID_R=`echo $MACHINE | sed 's/brcm\([0-9]*\)\(.*\)/\1/'`
            _MACHINE_ID=$_MACHINE_ID_R
            if [[ ! $MACHINE == $machine_found ]]; then
                #if [ -e  $BCASDK_ROOT/metadata ]; then
                if [ true ]; then
                    create_machine $machine_found $MACHINE
                    if [[ $? -ne 0 ]]; then
                        return 1;
                    fi
                else
                    echo -e  "\n$MACHINE does not exists!\n"
                    return 1;
                fi
            fi
        else
            echo -e "\n There is no machine: $MACHINE supported!"
            return 1
        fi

        #if MACHINE defined and PROFILE not defined, to get PROFILE from machine conf
        if [ -z $PROFILE ]; then
            _options=$(find meta-rdk-broadcom-bca-system -name "${MACHINE}.conf")
            _PROFILE_INPUT=1
            PROFILE="$(_rdk_get_profile $_options)"
        fi
    fi

    if [ ! -z $PROFILE ]; then
        _PROFILE_CHIP_ID=`echo $PROFILE |sed -n "s/^\([[:digit:]]\+\).*$/\1/p" `
        for key in "${!PROFILE_MACHINE_MAP[@]}"; do
            if [[ ${PROFILE_MACHINE_MAP[$key]} =~ ${_PROFILE_CHIP_ID} ]]; then
                _MACHINE_ID=$key
            fi
        done
        if [ ! -z $_MACHINE_ID_R ] && [ "$_MACHINE_ID_R" != "$_MACHINE_ID" ]; then
            echo "Machine:$MACHINE and PROFILE:$PROFILE does not match!!"
            rdk_handle_var_cleanup
            return 1
        fi

        if [ -z $_MACHINE_ID ]; then
            _MACHINE_ID="$_PROFILE_CHIP_ID"
        fi

        local _options=$(find meta-rdk-broadcom-bca-system -name "brcm${_MACHINE_ID}*.conf" | LC_COLLATE=C sort -g |wc -l)
        if [ ${_options} -eq 0 ]; then
            echo -e "\n $PROFILE is not supported for now!"
            return 1
        fi
    fi
    if [ -z $_MACHINE_ID ]; then
        _MACHINE_ID="9"
    fi
    return 0
}

# Get configuration value from PROFILEs according to the key
# 1. Checks if the key exists (and is not commented).
# 2. If it does NOT exist, it prints the default value "n".
# 3. If it DOES exist, it gets the value after the '=',
#    trims whitespace, and prints that value (even if it's empty).
#
# $1: The key to search for (e.g., "ENABLE_WIFI")
# $2: The path to the profile file
# example:
# _get_value_from_key "BCM_MAX_GEM_PORTS" "$BCASDK_ROOT/targets/$PROFILE/$PROFILE"
_get_value_from_key() {
    local key="$1"
    local profile_file="$2"

    # Try to find the line that matches the key. A profile file may define
    # the same key more than once (e.g. a base default overridden later by
    # a feature-specific profile fragment) - take the last match so a single
    # value is returned instead of xargs joining multiple matches together
    # (e.g. "y y").
    local line_from_file=$(grep "^${key}[[:space:]]*=" "$profile_file" | tail -n1)

    # Check the exit code of grep ($?)
    # 0 = success (line was found)
    if grep -q "^${key}[[:space:]]*=" "$profile_file" 2>/dev/null; then
        # KEY WAS FOUND.
        # Get the value, trim whitespace, and print it.
        # This will correctly return "" if the line was "KEY="
        echo "$line_from_file" | cut -d'=' -f2- | xargs
    else
        # KEY WAS NOT FOUND.
        # Print the default value "n".
        echo "n"
    fi
}

# set feature global variables by check the profile
function rdk_set_features() {
    local target="$BCASDK_ROOT/targets/$PROFILE"

    if [ ! -e $target ];then
        cd  $BCASDK_ROOT/release
        ./maketargets $PROFILE >/dev/null
        to_clean_target=1
        cd - &>/dev/null
    fi

    local final_value
    for profile_key in "${!FEATURE_CONFIG_MAP[@]}"; do
        local rdkb_key="${FEATURE_CONFIG_MAP[$profile_key]}"
        local value_from_file=$(_get_value_from_key "$profile_key" "$target/$PROFILE")

        case "$value_from_file" in
            m|dynamic)
            final_value="y"
        ;;
        *)
            final_value="$value_from_file"
        ;;
        esac

        rdk_conf_write "$rdkb_key" "$final_value"
        eval "${rdkb_key}=\"${final_value}\""
        echo "${rdkb_key}=\"${final_value}\""
    done
}

#Get configuration from PROFILEs, now it returns two configuration:
#  1.wlimpl directory
#  2.brcm_chip

function rdk_profile_get_conf() {
    local target="$BCASDK_ROOT/targets/$PROFILE"
    if [ ! -e $target ];then
        cd  $BCASDK_ROOT/release
        ./maketargets $PROFILE >/dev/null
        to_clean_target=1
        cd -
    fi
    local wlimpl=($(awk -F"=" '/^BCM_WLIMPL\s*=.*$/{print $2}' $target/$PROFILE))
    if [ -z "$wlimpl" ]; then
        local impl="${DEFAULT_WLIMPL}"
    else
        #possible that there multiple BCM_WLIMPL defined in Profile, take the last one
        local impl=${wlimpl[-1]}
    fi

    local _brcm_chip=($(awk -F"=" '/^BRCM_CHIP\s*=.*$/{print $2}' $target/$PROFILE))
    if [ -z "$_brcm_chip" ]; then
        local _brcm_chip_id="bcm${_PROFILE_CHIP_ID}"
    else
        local _brcm_chip_id="bcm9${_brcm_chip[-1]}"
    fi
    echo "$BCASDK_ROOT/bcmdrivers/broadcom/net/wl/impl$impl $_brcm_chip_id $_brcm_chip"
}

#before bitbake build, patch wifi source files in a single step instead of
#doing it from different recipes, this will save patch generating time and easier
#for maintenance
function rdk_get_wifi_ver() {
    local wlimpl_dir=$1
    echo $(${BCASDK_ROOT}/patches/utility.sh "wlversion" ${wlimpl_dir})
}

function rdk_handle_patches() {
    #unzip all essential patches from patch directory
    local patch_dir="$RDK_ROOT_PATH/meta-rdk-broadcom-bca-system/patches/"
    if [[ -d $patch_dir ]]; then
        local patches=($(find $patch_dir  -maxdepth 1 -name *.tgz -o -name *.tar.gz))
        [[ -d $patch_dir/internal ]] &&
            patches+=($(find $patch_dir/internal -maxdepth 1 -name *.tgz -o -name *.tar.gz))
        if [[ -n $patches ]]; then
            for patch in ${patches[@]};
            do
                [[ ! -f ${BCASDK_ROOT}/patches/pp_package_repo/_$(basename ${patch}) ]] &&
                    tar xfz $patch -C $BCASDK_ROOT
            done
        fi
    fi
    pushd $BCASDK_ROOT  &>/dev/null
    local dopatch_tmpfile=$(mktemp /tmp/dopatch.XXXXXXXX)
    # apply the patches if any
    if [[ -f $BCASDK_ROOT/patches/pputil.sh && -n $1 ]]; then
        echo "Applying patches...."
        #for internal build with wifi.
        ./patches/utility.sh $BCASDK_ROOT $1 &> "$dopatch_tmpfile"
    else
        if [[ -n $(find ./ -name ".brcm_patch_version*") ]]; then
            echo "Applying patches...."
            ./dopatch apply $1  &> "$dopatch_tmpfile"
        fi
    fi

    if  grep -qE "has\s+failure,Please\s+check"  "$dopatch_tmpfile";  then
	echo "Patching has failure:"
	cat "$dopatch_tmpfile"
    else
	echo "Patches are applied successfully"
    fi
    rm -f "$dopatch_tmpfile"
    popd &>/dev/null
}

#write configuration variable to configuration file ./conf/local.conf,it enables multiple
#source without write same configuration into confrigration file

function rdk_conf_write() {
    local name=$1
    local value=$2
    local conf=$3
    local content="$name = \"$value\""
    if [ -z $conf ]; then
        conf="./conf/local.conf"
    fi
    if [ -e $conf ]; then
        if grep -q "^\s*$content" $conf; then
            return 0
        else
            if grep -q "^\s*$name\s*=" $conf; then
                sed -i "s;^\s*$name\s*=.*;$content;" $conf
                return 0
            fi
        fi
    fi
    echo $content >> $conf
}

# rdk_conf_add is used to modify configuration in conf file
# input:
#    1. content - what to add/remvoe from configuration file
#    2. [conf]  - configure file -default to ./conf/local.conf
#    3. [oper]  - what to do  "+y or -n" is to add and "+n or -y" is for remove,default fro add
function rdk_conf_add() {
    local content=$1
    local conf=$2
    local oper=$3
    if [ -z $conf ]; then
        conf="./conf/local.conf"
    fi
    if [ -z $oper ]; then
        oper='+y'
    fi
    content="${content#"${content%%[![:space:]]*}"}"
    content="${content%"${content##*[![:space:]]}"}"
    case $oper in
       '+y' | '-n')
            #add content to configuration file
            if [ -e "$conf" ] && grep -F -q "$content" "$conf"; then
                return 0;
            fi
            echo "$content" >> "$conf"
            ;;
        '-y' | '+n')
            #remove the content from configuraiton file
            if [ -e "$conf" ]; then
                sed -i "/${content//\//\\/}/d" "$conf"
            fi
            ;;
        *)
            ;;
    esac
}

#check if bcasdk exists or not. When handling release
#package, can add code here to handle released .tar.gz
#from downloads directory and get bcasdk ready. if keeping
#running without bcasdk check, it could cause wrong
#configuration or unexpeced behavior after script run.
function rdk_check_bcasdk() {
    if [ ! -e  $BCASDK_ROOT ]; then
        echo  "============================="
        echo  " !!! Missing bcasdk  !!!     "
        echo  " copy or link brcm sdk to:   "
        echo  " $BCASDK_ROOT                "
        echo  "============================="
        return 1
    else
        return 0
    fi
}

#BRCM SDK's uboot need to compiled with gcc version>6,check local gcc to be sure
function rdk_handle_gcc6() {
   if [ -z ${GCC6} ]; then
      _GCC6_INPUT=1
      GCC6=`which cc`
      if [ -z ${GCC6} ]; then
         echo  "============================="
         echo  "Host has no cc configured!!!"
         echo  "============================="
         return 1
      fi
      local hostccversion=`${GCC6} -dumpversion | cut -f1 -d.`
      echo "gcc version ${hostccversion}"
      if [ $hostccversion -lt 6 ]; then
         local BRCM_GCC6="/tools/oss/packages/x86_64-rhel6/gcc/6.3.0/bin/gcc"
         if [ ! -f ${BRCM_GCC6} ]; then
            echo "!!!!! Local GCC version is lower than 6,please specific GCC6!!!!"
         else
            GCC6=${BRCM_GCC6}
         fi
      fi
   fi
   return 0
}

# when MACHINE is not defined.Generate all the machine options for selection,
# it use global variable _MACHINE_ID generated from rdk_handle_args()
function rdk_process_machine_options() {
    _options=""
    if [ -z $MACHINE ];then
        local _options_=$(find meta-rdk-broadcom-bca-system -name "brcm${_MACHINE_ID}*.conf" | LC_COLLATE=C sort -g)
        for _opt in $_options_; do
            if [ -z ${PROFILE} ]; then
                local _machine=$(echo $_opt | sed 's|.*/\(.*\)\.conf|\1|')
                if [ -e "./build-$_machine/conf/local.conf" ]; then
                    _options+=" $_opt[$(_rdk_get_profile ./build-$_machine/conf/local.conf)]"
                else
                    _options+=" $_opt[$(_rdk_get_profile $_opt)]"
                fi
            else
                _options+=" $_opt[$PROFILE]"
            fi
        done
    fi
}

# Cleanup global variables during functions handling
function rdk_handle_var_cleanup() {

    if [ $to_clean_target -eq 1 ]; then
        rm -rf $BCASDK_ROOT/targets/$PROFILE
        rm -rf $BCASDK_ROOT/hostTools/scripts/lxdialog/*.o
        rm -rf $BCASDK_ROOT/hostTools/scripts/lxdialog/lxdialog
        rm -rf $BCASDK_ROOT/kernel/.menuconfig.log
        rm -rf $BCASDK_ROOT/kernel/.tmpconfig.h
    fi
    unset to_clean_target
    unset PROFILE


    if [ ! -z "$_PROFILE_INPUT" ]; then
        unset  PROFILE
        unset _PROFILE_INPUT
    fi
    if [ ! -z "$_MACHINE_INPUT" ]; then
        unset MACHINE
        unset _MACHINE_INPUT
    fi
    if [ ! -z "$_GCC6_INPUT" ]; then
        unset GCC6
        unset _MACHINE_INPUT
    fi
    unset _MACHINE_ID
    unset _PROFILE_CHIP_ID
    unset rdk_process_machine_options
    unset _rdk_get_profile
    unset rdk_handle_gcc6
    unset rdk_conf_write
    unset rdk_conf_add
    unset rdk_profile_get_conf
    unset rdk_handle_var_cleanup
    unset rdk_set_features
    unset rdk_check_bcasdk
    unset rdk_profile_confs
    unset rdk_handle_wifi_patch
    unset WIFI_SOURCE_VER
    for key in "${!FEATURE_CONFIG_MAP[@]}"; do
        eval "unset ${FEATURE_CONFIG_MAP[$key]}"
    done

    unset _MANIFEST_DIR project remote name name_index path path_index revision revision_index groups dummy org_3pip_name
    unset  target_3pip_name __build_dir __target_machine __auto_conf BCASDK_ROOT
}

#internal used function to get profile from machine configuration file
function _rdk_get_profile() {
    local _profile_=$(awk -F"=" '/^BRCM_SOC_PROFILE.*$/{print $2}' $1)
    echo "${_profile_//[\"\' ]/}"
}

function get_rdp_project_value() {
    local BRCM_CHIP="$(_get_value_from_key "BRCM_CHIP" "$BCASDK_ROOT/targets/$PROFILE/$PROFILE")"
    local BRCM_DRIVER_FPI="$(_get_value_from_key "BRCM_DRIVER_FPI" "$BCASDK_ROOT/targets/$PROFILE/$PROFILE")"
    local RDP_PROJECT=""

    if [ "$BRCM_CHIP" = "6858" ]; then
        RDP_PROJECT="PON_6858_FC"
    elif [ "$BRCM_CHIP" = "6813" ]; then
        if [ -n "$BRCM_DRIVER_FPI" ]; then
            RDP_PROJECT="BCM6813_FPI"
        else
            RDP_PROJECT="BCM6813"
        fi
    elif [ "$BRCM_CHIP" = "63158" ]; then
        RDP_PROJECT="DSL_63158"
    elif [ "$BRCM_CHIP" = "63146" ]; then
        RDP_PROJECT="BCM63146"
    elif [ "$BRCM_CHIP" = "4918" ]; then
        RDP_PROJECT="BCM4918"
    elif [ "$BRCM_CHIP" = "6856" ]; then
        RDP_PROJECT="PON_6856_FC"
    elif [ "$BRCM_CHIP" = "6888" ]; then
        RDP_PROJECT="PON_6888_B0_FC"
    elif [ "$BRCM_CHIP" = "68880" ]; then
        RDP_PROJECT="PON_6888_B0_FC"
    elif [ "$BRCM_CHIP" = "6837" ]; then
        RDP_PROJECT="PON_6837_FC"
    elif [ "$BRCM_CHIP" = "68375" ]; then
        RDP_PROJECT="PON_68375_FC"
    elif [ "$BRCM_CHIP" = "68850" ]; then
        RDP_PROJECT="PON_6885_FC"
    elif [ "$BRCM_CHIP" = "68565" ]; then
        RDP_PROJECT="PON_68565_FC"
    elif  [ "$BRCM_CHIP" = "68565B0" ]; then
        RDP_PROJECT="PON_68565B0_FC"
    else
        RDP_PROJECT="PON_6888_B0_FC"
    fi
    echo "$RDP_PROJECT"
}

