ifneq ($(strip $(BRCM_VOICE_APP_SIP)),)
LOCAL_OPTIONS  := -Wno-error -w

$(call add-ldflags, -lssl)
$(call add-inc, $(LOCAL_DIR))

$(info opensslwrap.mk $$LOCAL_LIB=$(LOCAL_LIB))

LOCAL_SRCS := bcm_openssl_wrap.cpp \
              Tls/CBrcmTlsSessionOpenSsl.cpp \
              Tls/CBrcmTlsOpenSsl.cpp \
              Tls/CBrcmAsyncTlsSocketOpenSsl.cpp \
              Tls/CBrcmAsyncTlsServerSocketOpenSsl.cpp \
              Crypto/CBrcmDiffieHellmanOpenSsl.cpp \
              Crypto/CBrcmPrivateKeyOpenSsl.cpp \
              Crypto/CBrcmPublicKeyOpenSsl.cpp \
              Crypto/CBrcmRsaOpenSsl.cpp \
              Crypto/CBrcmSecurePrngOpenSsl.cpp \
              Crypto/CBrcmSha2OpenSsl.cpp \
              Pki/CBrcmAlternateNameOpenSsl.cpp \
              Pki/CBrcmBasicConstraintsOpenSsl.cpp \
              Pki/CBrcmCertificateChainOpenSsl.cpp \
              Pki/CBrcmCertificateOpenSsl.cpp \
              Pki/CBrcmCertificateExtensionOpenSsl.cpp \
              Pki/CBrcmCertificateIssuerOpenSsl.cpp \
              Pki/CBrcmCertificateSubjectOpenSsl.cpp \
              Pki/CBrcmExtendedKeyUsageOpenSsl.cpp \
              Pki/CBrcmKeyUsageOpenSsl.cpp
endif
