#!/bin/bash

# Run tee-supplicant

generate_key(){
    echo "01234567891bcdef01234567891bcdef" > /data/linux/aes_key
}

generate_plain_text(){
echo 'Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom'"'"'s express prior
written consent.' > /data/plaintext
}

clear_screen()
{
    line_num=1
    while [ $line_num -le $1 ]
    do
        echo ""
        line_num=$(( $line_num + 1 ))
    done
}

# Find all the process that needs to be killed
killall tee-supplicant 2> /dev/null
killall teec_sec_key 2> /dev/null
# Clean up the mess
rm -f /data/sec_fifo
rm -f /data/sec_fifo1
rm -f /data/tee/*
rm -fr /data/linux
mkdir /data/linux
sleep 1

# Run the necessary apps
/bin/tee-supplicant&
/bin/teec_sec_key&
sleep 1

generate_plain_text
clear_screen 50
echo "+--------------------------------------------------------------------------------------------------------------+"
echo "| INTRODUCTION                                                                                                 |"
echo "+-------------------------------------------------------+------------------------------------------------------+"
echo "|  - Crypto using Trusted Environment (Optee)           |  - Crypto using Linux (Openssl)                      |"
echo "|  - Keys are encrypted using secure device key         |  - Keys are visible in Linux                         |"
echo "|  - OPTEE performs encryption & decryption             |  - OpenSSL performs encryption & decryption          |"
echo "+-------------------------------------------------------+------------------------------------------------------+"
echo "| OPTEE generated files/keys will be inside /data/tee   | Linux generated files/keys willbe inside /data/linux |"
echo "+-------------------------------------------------------+------------------------------------------------------+"
read -p "Press enter to continue ..."
clear_screen 50
echo "+--------------------------------------------------------------------------------------------------------------+"
echo "| Key generation                                                                                               |"
echo "+-------------------------------------------------------+------------------------------------------------------+"
echo "| In OPTEE                                              | In Linux                                             |"
echo "|  - teec_sec_key -k keyref1 -gen-aes -l 128            |  - openssl enc -nosalt -aes-128-cbc -k hello -P      |"
echo "| Result                                                | Result                                               |"
echo "|  - Key and IV are NOT visible                         |  - Key and IV are visible                            |"
echo "|  - Key is given a reference: keyref1                  |  - key=5D41402ABC4B2A76B9719D911017C59228B...        |"
echo "|                                                       |  - iv =DE37085F7EDA3711FA2D9FE7E0FC29BE              |"
echo "+-------------------------------------------------------+------------------------------------------------------+"
sleep 1
echo "1 aes_key1" > /data/sec_fifo
sleep 2
echo "6 aes_key1 128" > /data/sec_fifo
generate_key
sleep 2
echo " "
echo "+-------------------------------------------------------+"
echo "|  Key and IV are accessible ONLY in OPTEE              |"
echo "|  - Files inside /data/tee are encrypted by OPTEE      |"
echo "+-------------------------------------------------------+"
cd /data/tee
pwd
ls -g /data/tee
read -p "Press enter to continue ..."
echo "+-------------------------------------------------------+"
echo "|  Key and IV are accessible in Linux                   |"
echo "|  - Files inside /data/linux are NOT encrypted         |"
echo "+-------------------------------------------------------+"
cd /data/linux
pwd
ls -g /data/linux
cat /data/linux/aes_key
read -p "Press enter to continue ..."
clear_screen 50
echo "+--------------------------------------------------------------------------------------------------------------+"
echo "| Plaintext encryption                                                                                         |"
echo "|  - plaintext.txt is a file containing text that we want to encrypt                                           |"
echo "+-------------------------------------------------------+"
echo "|  In OPTEE                                             |"
echo "|  - teec_sec_key -enc -in plaintext.txt -k keyref1     |"
echo "|  - Ciphertext is visible                              |"
echo "|  Result                                               |"
echo "|  - OPTEE side, we refer to the key using keyref1      |"
echo "|  - Ciphertext saved in /data/tee/ciphertext.bin.      |"
echo "+-------------------------------------------------------+"
sleep 1
echo "7 aes_key1 /data/plaintext /data/tee/ciphertext.bin" > /data/sec_fifo
sleep 1
cd /data/tee
pwd
ls -g /data/tee
read -p "Press enter to continue ..."
echo "+-------------------------------------------------------+"
echo "|  In Linux                                             |"
echo "|  - openssl enc -in plaintext.txt -K 5D4140..-i=DE.    |"
echo "|  - Ciphertext is visible                              |"
echo "|  Result                                               |"
echo "|  - Linux side, we pass the key & IV explicitly        |"
echo "|  - Ciphertext saved in /data/linux/ciphertext.bin.    |"
echo "+-------------------------------------------------------+"
read -r aes_key < /data/linux/aes_key
result=$(openssl enc -aes-128-ctr -in /data/plaintext -out /data/linux/ciphertext.bin -K $aes_key -iv 00000000000000000000000000000000)
cd /data/linux
pwd
ls -g /data/linux
# Find all the process that needs to be killed
read -p "Press enter to exit ..."
killall tee-supplicant
killall teec_sec_key
clear_screen 50

