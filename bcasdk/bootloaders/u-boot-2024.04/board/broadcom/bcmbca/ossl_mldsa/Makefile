L_SSL_PATH=$(srctree)/board/broadcom/bcmbca/ossl_mldsa
ccflags-y += -I$(L_SSL_PATH) -I$(L_SSL_PATH)/include -I$(L_SSL_PATH)/include/openssl -I$(L_SSL_PATH)/include/internal -I$(L_SSL_PATH)/sha -I$(L_SSL_PATH)/crypto -I$(L_SSL_PATH)/crypto/ml_dsa -I$(L_SSL_PATH)/crypto/evp -I$(L_SSL_PATH)/broadcom/include
ccflags-y += -DBCM_MLDSA_87 -DOPENSSL_NO_ENGINE -DOPENSSL_NO_QUIC -DOPENSSL_NO_CRYPTO_MDEBUG -DOPENSSL_NO_STDIO
obj-y += crypto/ml_dsa/ml_dsa_encoders.o crypto/ml_dsa/ml_dsa_key.o  crypto/ml_dsa/ml_dsa_key_compress.o \
	crypto/ml_dsa/ml_dsa_matrix.o crypto/ml_dsa/ml_dsa_ntt.o crypto/ml_dsa/ml_dsa_params.o crypto/ml_dsa/ml_dsa_sample.o\
	crypto/ml_dsa/ml_dsa_sign.o  sha/sha3.o sha/keccak1600.o packet.o cpuid.o buffer/buffer.o mem.o\
	broadcom/bcm_port.o

