#!/bin/bash

config_file=$1
blob_file=$2

if [[ $# != 2 ]]; then
	echo "Usage: ./gen4_demo_ksb_blob.sh <cfg> <out>"
	echo " "
	echo "    Note:"
	echo "        This script is an example and it may be required to customize if needed"
	echo " "
	echo "    Description:"
	echo "        This script generate Key Store Box acording to specified Configuration"
	echo "        Should be executed from"
	echo "            SDK_root_directory/targets/keys/demo/GEN4/ksb"
	echo " "
	echo "    Example:"
	echo "        ./scripts/gen4_demo_ksb_blob.sh ./ksb.cfg ./ksb.bin"
	echo " "
	echo "    Key Store Blob Layout:"
	echo "        31                            0"
	echo "         ----------------------------- "
	echo "        | id                          |"
	echo "        | paired_id                   |"
	echo "        | type                        |"
	echo "        | properties                  |"
	echo "        | permissions                 |"
	echo "        | secret                      |"
	echo "        | size (auto-calculated)      |"
	echo "        | reserved                    |"
	echo "        | [                           |"
	echo "        |      key's materials        |"
	echo "        | ]                           |"
	echo "        | padding up to 544B          |"
	echo "        |-----------------------------|"
	echo "        | ...                         |"
	echo "        | ...                         |"
	echo "        | ....                        |"
	echo "        |-----------------------------|"
	echo "        | id                          |"
	echo "        | paired_id                   |"
	echo "        | type                        |"
	echo "        | properties                  |"
	echo "        | permissions                 |"
	echo "        | secret                      |"
	echo "        | size (auto-calculated)      |"
	echo "        | reserved                    |"
	echo "        | [                           |"
	echo "        |      key's materials        |"
	echo "        | ]                           |"
	echo "        | padding up to 544B          |"
	echo "         ----------------------------- "
	echo " "
	echo "    Results:"
	echo "        ksb.bin"
	echo " "
	echo "    Return Value:"
	echo "        0 - error"
	echo "        N - number of entries in the ksb.bin"
	echo " "
	echo "    Long Keys:"
	echo "        A Key Store entry holds up to 512B of crypto material, some keys are longer, for example"
	echo "        the ML-DSA public key (ML-DSA-44 1312B, ML-DSA-65 1952B, ML-DSA-87 2592B). Specify such a"
	echo "        key as ONE entry, with the whole key in 'materials' (see gen4_demo_ksb_keys.sh), for example"
	echo "            [Key]"
	echo "            id=md10                    (x4 characters, the last one must be '0')"
	echo "            paired_id=0x00000000"
	echo "            type=TYPE_MLDSA_87"
	echo "            ..."
	echo "            materials=md10-pub.bin"
	echo "        A material longer than 512B is divided by the script into the chain of entries"
	echo "        md10 -> md11 -> ... Each entry holds up to 512B and has the same type, properties and"
	echo "        permissions as the first one. The key can have up to 10 entries (md10 ... md19, 5120B),"
	echo "        TYPE_SECRET up to 20 entries (md10 ... md19, md1a ... md1j, 10240B). These ids are reserved"
	echo "        for the key, only the first id (md10) is used to refer to the key."
	echo " "
	echo "    Size of the material:"
	echo "        The size of the material file should match the key type (see KEY_SIZES in this script),"
	echo "        for example AES-256 32B (key) or 48B (key + IV), RSA-4096 512B, ML-DSA-87 2592B."
	echo "        TYPE_SECRET has no fixed size. The types combined with TYPE_SECRET (private keys) have no"
	echo "        size rule yet, the Secure Key Store firmware has to support such a key to assemble it."
	echo " "
	echo "    PAY ATTENTION !!!"
	echo "         This utility does not check key's validity and usage."
	echo " "
	exit
fi

if [ -f "$blob_file" ]; then
	rm $blob_file
fi

function clean_up() {
	rm -f *.tmp*
	exit 0
}

declare -A KEYS_TYPE
KEYS_TYPE["TYPE_AES_128"]="BIT0"
KEYS_TYPE["TYPE_AES_256"]="BIT1"
KEYS_TYPE["TYPE_RSA_2048"]="BIT2"
KEYS_TYPE["TYPE_RSA_4096"]="BIT3"
KEYS_TYPE["TYPE_SECRET"]="BIT4"
KEYS_TYPE["TYPE_MLDSA_44"]="BIT6"
KEYS_TYPE["TYPE_MLDSA_65"]="BIT7"
KEYS_TYPE["TYPE_MLDSA_87"]="BIT8"

declare -A KEYS_PROP
KEYS_PROP["PROP_OTP"]="BIT0"
KEYS_PROP["PROP_SKS"]="BIT1"
KEYS_PROP["PROP_ENCRYPT"]="BIT2"
KEYS_PROP["PROP_DECRYPT"]="BIT3"
KEYS_PROP["PROP_SIGN"]="BIT4"
KEYS_PROP["PROP_VERIFY"]="BIT5"

declare -A KEYS_PERM
KEYS_PERM["PERM_DESTROYABLE"]="BIT0"
KEYS_PERM["PERM_AUTOEXPORTABLE"]="BIT1"
KEYS_PERM["PERM_EXPORTABLE"]="BIT2"
KEYS_PERM["PERM_UPDATEABLE"]="BIT3"
KEYS_PERM["PERM_ROOT"]="BIT4"
KEYS_PERM["PERM_UNSEC_WORLD"]="BIT5"
KEYS_PERM["PERM_TRUSTED_WORLD"]="BIT6"

# $1 - string of settings separated by '|'
# $2 - name of map
function get_bitmask() {
	bitmask_by_settings=$1
	map_name=$2
	bitmask=0

	IFS='|' read -ra settings <<< "$bitmask_by_settings"
	for setting in "${settings[@]}"; do
		bit="undefined"
		if [ "$map_name" == "KEYS_TYPE" ]; then
			for setting_in_map in "${!KEYS_TYPE[@]}"; do
				if [ "$setting_in_map" == "$setting" ]; then
					bit="${KEYS_TYPE[$setting_in_map]}"
					break
				fi
			done
		elif [ "$map_name" == "KEYS_PROP" ]; then
			for setting_in_map in "${!KEYS_PROP[@]}"; do
				if [ "$setting_in_map" == "$setting" ]; then
					bit="${KEYS_PROP[$setting_in_map]}"
					break
				fi
			done
		elif [ "$map_name" == "KEYS_PERM" ]; then
			for setting_in_map in "${!KEYS_PERM[@]}"; do
				if [ "$setting_in_map" == "$setting" ]; then
					bit="${KEYS_PERM[$setting_in_map]}"
					break
				fi
			done
		fi
		if [ "$bit" == "undefined" ]; then
			echo "undefined setting $setting"
			clean_up
		fi
		bit_number=$(echo "$bit" | sed 's/BIT//')
		bit_mask=$((1 << bit_number))
		bitmask=$((bitmask | bit_mask))
	done
	printf "0x%08x\n" "$bitmask"
}

# $1 - file
function ks_entry_padding() {
	maxsize=$((544))
	filesize=$(stat -c "%s" $1)
	if (( filesize > maxsize )); then
		echo "ks entry size $filesize exceed limit $maxsize"
		clean_up
	fi
	padcount=$((maxsize - filesize))
	dd if=/dev/urandom ibs=1 count="$padcount" >> $1 2>/dev/null
	if [ $? -ne 0 ]; then
		clean_up
	fi
}

# Function to calculate material file size and return as hex
# $1 - material file path
function get_material_size() {
	local material_file="$1"
	if [ -f "$material_file" ]; then
		local size=$(stat -c "%s" "$material_file")
		printf "0x%08x" "$size"
	else
		echo "Error: Material file '$material_file' not found" >&2
		clean_up
	fi
}

# $1 - parameter line
# $2 - expected param
# $3 - ks file
# $4 - material file path (for size calculation)
function param_validate_and_store() {
	if [[ $1 == *=* ]]; then
		param=$(echo $1 | cut -d= -f1)
		value=$(echo $1 | cut -d= -f2)
		if [ "$param" == "$2" ]; then
			if [ "$param" == "materials" ]; then
				cat $value >> $3
			elif [ "$param" == "size" ]; then
				# Auto-calculate size from materials file
				if [ -n "$4" ]; then
					value=$(get_material_size "$4")
					echo "Auto-calculated size: $value for material: $4"
				else
					echo "Error: No material file specified for size calculation" >&2
					clean_up
				fi
				echo -n $value | fold -w2 | tac | tr -d "\n" | xxd -r -p >> $3
			else
				if [ "$param" == "id" ]; then
					value="0x$(echo -n "$value" | xxd -ps -c 8 | tr -d '\n')"
				elif [ "$param" == "paired_id" ] && [ "$value" != "0x00000000" ]; then
					value="0x$(echo -n "$value" | xxd -ps -c 8 | tr -d '\n')"
				elif [ "$param" == "type" ]; then
					value=$(get_bitmask $value "KEYS_TYPE")
				elif [ "$param" == "properties" ]; then
					value=$(get_bitmask $value "KEYS_PROP")
				elif [ "$param" == "permissions" ]; then
					value=$(get_bitmask $value "KEYS_PERM")
				fi
				echo -n $value | fold -w2 | tac | tr -d "\n" | xxd -r -p >> $3
			fi
		else
			clean_up
		fi
	else
		clean_up
	fi
}

#
# Long Keys
#
# Some keys (for example ML-DSA public key) are longer than the crypto material the Key Store entry
# can hold, so the user specifies the key as ONE entry and the key is divided here into the chain
# of entries. The size is taken from the material file:
#   - the first entry keeps the user's id, the next ones get the same id with the last character
#     replaced by the part number (md10, md11, md12, ...), linked by paired_id, the last one has 0
#     the part numbers 10 ... 19 are 'a' ... 'j' (md1a, md1b, ...)
#   - all the entries get the type, properties, permissions, secret and reserved of the first one
#   - the entries follow each other right after the first one (the lookup by type/properties/
#     permissions returns the first match, it has to be the first entry of the key)
#   - up to KS_MAX_PARTS entries, TYPE_SECRET (this type only) up to KS_MAX_PARTS_SECRET
#
# The size of the material should match the key type, see KEY_SIZES. The types which are not listed
# there (TYPE_SECRET and the types combined with it) have no size rule.
# The script does not check whether the Secure Key Store firmware is able to assemble a key of
# the specified type from the entries (see sks_get_compound_key_material_size in ba_sbi_sks.c).
#
KS_MATERIALS_MAX=512
KS_MAX_KEYS=64
KS_MAX_PARTS=10
KS_MAX_PARTS_SECRET=20
KS_PART_CHARS=0123456789abcdefghij
KS_EXPANDED_CFG=__ksb_expanded.tmp.cfg

# Valid sizes of the material of the key type, in bytes (crypto.h: kAES*_KEY_SIZE, kAES_IV_SIZE, kRSA*_KEY_SIZE,
# ML_DSA_*_KEY_SIZE). AES material is the key, or the key followed by the IV (gen4_demo_ksb_keys.sh)
declare -A KEY_SIZES
KEY_SIZES["TYPE_AES_128"]="16 32"
KEY_SIZES["TYPE_AES_256"]="32 48"
KEY_SIZES["TYPE_RSA_2048"]="256"
KEY_SIZES["TYPE_RSA_4096"]="512"
KEY_SIZES["TYPE_MLDSA_44"]="1312"
KEY_SIZES["TYPE_MLDSA_65"]="1952"
KEY_SIZES["TYPE_MLDSA_87"]="2592"

# $1 - type as it is specified in the configuration, types joined by '|' in any order
# Prints the types sorted, so TYPE_A|TYPE_B and TYPE_B|TYPE_A are the same
function type_norm() {
	echo "$1" | tr -d '[:space:]' | tr '|' '\n' | sort | paste -sd'|'
}

# $@ - error message
function expand_fail() {
	echo "ksbcfg: $*" >&2
	clean_up
}

# $1 - id, $2 - paired_id, $3 - type, $4 - properties, $5 - permissions, $6 - secret, $7 - reserved, $8 - materials
function expand_emit_entry() {
	{
		echo "[Key]"
		echo "id=$1"
		echo "paired_id=$2"
		echo "type=$3"
		echo "properties=$4"
		echo "permissions=$5"
		echo "secret=$6"
		echo "size=0x00000000"
		echo "reserved=$7"
		echo "materials=$8"
	} >> $KS_EXPANDED_CFG
}

# $1 - configuration file
# Writes the configuration, where each long key is divided into entries, to $KS_EXPANDED_CFG
function expand_cfg() {
	local cfg=$1
	local line n v name fsize nparts maxparts ntype size ok i part cid pid total
	local -A kv
	local -A ids_used
	local names=(id paired_id type properties permissions secret size reserved materials)

	# The lines of the configuration are parsed as is, the Windows line endings (CRLF) are not supported
	if grep -q $'\r' $cfg; then
		expand_fail "$cfg has Windows line endings (CRLF), convert it to Unix format (dos2unix $cfg)"
	fi

	: > $KS_EXPANDED_CFG

	# All the ids specified by the user, the ids generated for the parts should not overlap
	for v in $(sed -n 's/^[[:space:]]*id=\([^[:space:]]*\).*/\1/p' $cfg); do
		ids_used[$v]=1
	done

	while read line; do
		if [[ ${line::1} == "#" ]] || [[ $line != \[*\] ]]; then
			continue
		fi

		kv=()
		for name in "${names[@]}"; do
			read line || expand_fail "unexpected end of $cfg, '$name=' is expected"
			if [[ ${line%%=*} != $name ]]; then
				expand_fail "'$name=' is expected, found '$line'"
			fi
			v=${line#*=}
			kv[$name]=${v//[[:space:]]/}
		done

		if [ ! -f "${kv[materials]}" ]; then
			expand_fail "${kv[id]}: material file '${kv[materials]}' not found"
		fi
		fsize=$(stat -c "%s" "${kv[materials]}")

		# The size of the material should match the key type
		ntype=$(type_norm "${kv[type]}")
		maxparts=$KS_MAX_PARTS
		if [ "$ntype" == "TYPE_SECRET" ]; then
			maxparts=$KS_MAX_PARTS_SECRET
		elif [ -n "${KEY_SIZES[$ntype]+listed}" ]; then
			ok=0
			for size in ${KEY_SIZES[$ntype]}; do
				if (( fsize == size )); then
					ok=1
				fi
			done
			if (( ok == 0 )); then
				expand_fail "${kv[id]}: ${kv[materials]} is $fsize bytes, the material of ${kv[type]} should be ${KEY_SIZES[$ntype]// / or } bytes"
			fi
		fi

		# Material which fits the entry is stored as is
		if (( fsize <= KS_MATERIALS_MAX )); then
			expand_emit_entry "${kv[id]}" "${kv[paired_id]}" "${kv[type]}" "${kv[properties]}" "${kv[permissions]}" "${kv[secret]}" "${kv[reserved]}" "${kv[materials]}"
			continue
		fi

		if [[ ${kv[properties]} == *PROP_OTP* ]]; then
			expand_fail "${kv[id]}: PROP_OTP is not supported for the key divided into entries, only the keys which fit the entry can be stored in OTP"
		fi
		if [ "$(head -c 10 "${kv[materials]}")" == "-----BEGIN" ]; then
			echo "ksbcfg: ${kv[id]}: WARNING: ${kv[materials]} looks like PEM, the raw key is expected" >&2
		fi
		if [ -z "${KEY_SIZES[$ntype]+listed}" ] && [ "$ntype" != "TYPE_SECRET" ]; then
			echo "ksbcfg: ${kv[id]}: NOTE: no size rule for ${kv[type]}, only the limit of $maxparts entries is checked" >&2
		fi

		nparts=$(( (fsize + KS_MATERIALS_MAX - 1) / KS_MATERIALS_MAX ))
		if (( nparts > maxparts )); then
			expand_fail "${kv[id]}: ${kv[materials]} is $fsize bytes, it needs $nparts entries, up to $maxparts ($((maxparts * KS_MATERIALS_MAX)) bytes) are supported for ${kv[type]}"
		fi
		if [[ ! ${kv[id]} =~ ^[[:graph:]]{3}0$ ]]; then
			expand_fail "${kv[id]}: id of the key divided into entries should be x4 characters, the last one is '0' (the next ones are used for the parts of the key)"
		fi
		if [ "${kv[paired_id]}" != "0x00000000" ]; then
			expand_fail "${kv[id]}: paired_id of the key divided into entries should be 0x00000000, the chain is built by this script"
		fi

		for (( i = 1; i < nparts; i++ )); do
			cid=${kv[id]:0:3}${KS_PART_CHARS:$i:1}
			if [ -n "${ids_used[$cid]}" ]; then
				expand_fail "${kv[id]}: id $cid for the part $i of the key is already in use"
			fi
			ids_used[$cid]=1
		done

		split -b $KS_MATERIALS_MAX -d -a 2 "${kv[materials]}" __ksb_part_${kv[id]}.tmp.
		if [ $? -ne 0 ]; then
			expand_fail "${kv[id]}: failed to divide ${kv[materials]}"
		fi

		total=0
		for (( i = 0; i < nparts; i++ )); do
			cid=${kv[id]:0:3}${KS_PART_CHARS:$i:1}
			pid="0x00000000"
			if (( i < nparts - 1 )); then
				pid=${kv[id]:0:3}${KS_PART_CHARS:$((i + 1)):1}
			fi
			part=__ksb_part_${kv[id]}.tmp.$(printf "%02d" $i)
			mv $part $part.bin
			total=$((total + $(stat -c "%s" $part.bin)))
			expand_emit_entry "$cid" "$pid" "${kv[type]}" "${kv[properties]}" "${kv[permissions]}" "${kv[secret]}" "${kv[reserved]}" "$part.bin"
		done
		if (( total != fsize )); then
			expand_fail "${kv[id]}: parts of the key are $total bytes, expected $fsize"
		fi
		echo "ksbcfg: ${kv[id]}: ${kv[type]} key ($fsize bytes) divided into $nparts entries ${kv[id]} ... ${kv[id]:0:3}${KS_PART_CHARS:$((nparts - 1)):1}" >&2
	done < $cfg

	total=$(grep -c '^\[Key\]' $KS_EXPANDED_CFG)
	# Only a warning, the blob with more entries is needed to test the rejection (tests/ksb_test_65_splus.cfg)
	if (( total > KS_MAX_KEYS )); then
		echo "ksbcfg: WARNING: $total entries exceed the limit $KS_MAX_KEYS of the Key Store, the blob will be rejected on deployment" >&2
	fi
}

expand_cfg $config_file

KS_ENTRY_TEMP=__ks_entry.tmp

entry_counter=0
while read line; do
	if [[ ${line::1} == "#" ]]; then
		continue
	fi
	echo "ksbcfg: $line"
	if [[ $line == \[*\] ]]; then
		# Read all lines for this key entry first to get materials path
		read id_line
		read paired_id_line
		read type_line
		read properties_line
		read permissions_line
		read secret_line
		read size_line
		read reserved_line
		read materials_line

		# Extract material file path for size calculation
		material_file=$(echo $materials_line | cut -d= -f2)

		# Process all parameters
		param_validate_and_store "$id_line" "id" $KS_ENTRY_TEMP
		echo "ksbcfg: $id_line"
		param_validate_and_store "$paired_id_line" "paired_id" $KS_ENTRY_TEMP
		echo "ksbcfg: $paired_id_line"
		param_validate_and_store "$type_line" "type" $KS_ENTRY_TEMP
		echo "ksbcfg: $type_line"
		param_validate_and_store "$properties_line" "properties" $KS_ENTRY_TEMP
		echo "ksbcfg: $properties_line"
		param_validate_and_store "$permissions_line" "permissions" $KS_ENTRY_TEMP
		echo "ksbcfg: $permissions_line"
		param_validate_and_store "$secret_line" "secret" $KS_ENTRY_TEMP
		echo "ksbcfg: $secret_line"
		param_validate_and_store "$size_line" "size" $KS_ENTRY_TEMP "$material_file"
		echo "ksbcfg: $size_line"
		param_validate_and_store "$reserved_line" "reserved" $KS_ENTRY_TEMP
		echo "ksbcfg: $reserved_line"
		param_validate_and_store "$materials_line" "materials" $KS_ENTRY_TEMP
		echo "ksbcfg: $materials_line"

		ks_entry_padding $KS_ENTRY_TEMP
		cat $KS_ENTRY_TEMP >> $blob_file
		rm $KS_ENTRY_TEMP
		entry_counter=$((entry_counter+1))
	fi
done < $KS_EXPANDED_CFG

rm -f $KS_EXPANDED_CFG __ksb_part_*.tmp.*
echo "done"
exit $entry_counter
