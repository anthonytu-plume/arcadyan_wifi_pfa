do_install:append () {
    echo ${D}
    echo ${sysconfdir}

    # Broadcom will create /var/tmp when mount data
    rm -rf ${D}/var/tmp
    # Broadcom update for fstab
    if [ -e ${D}${sysconfdir}/fstab ]; then
        sed -i '/\/dev\/root/d' ${D}${sysconfdir}/fstab
        echo -e "tmpfs                /rdklogs             tmpfs      defaults               0  0" >> ${D}${sysconfdir}/fstab
        echo -e "tmpfs                /nvram2              tmpfs      defaults               0  0" >> ${D}${sysconfdir}/fstab
    fi

    sed -i '$a\# Broadcom specific' ${D}${sysconfdir}/profile
    sed -i '$a\PATH=$PATH:/opt/scripts' ${D}${sysconfdir}/profile
    # The Broadcom script mdev_tc.sh is triggered very early when bcmenet creates the eth interfaces.
    # The scripts needs /sbin in $PATH.
    sed -i '$a\PATH=$PATH:/usr/local/sbin:/usr/sbin:/sbin'  ${D}${sysconfdir}/profile

    # Custom shell prompt: only # for root, $ for non-root users
    install -d ${D}${sysconfdir}/profile.d
    cat > ${D}${sysconfdir}/profile.d/prompt.sh << 'EOF'
export PS1='\$ '
EOF
    chmod 0644 ${D}${sysconfdir}/profile.d/prompt.sh
}
