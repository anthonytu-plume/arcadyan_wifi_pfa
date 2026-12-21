ifneq ($(strip $(BRCM_VOICE_APP_SIP)),)
# Define the local library name and include paths
LOCAL_LIB      := libm5tua.$(PROFILE_ARCH).a
SAVED_LIB      := libm5tua.$(PROFILE_ARCH_PREBUILT).saved.a
LOCAL_OPTIONS  := -Wno-error -w -std=c++98
LOCAL_DEFS     := BOS_OS_LINUXUSER
LOCAL_INCLUDES := M5TTextMessageParser                  \
                  M5TFramework/Custom/Bos/BosSingleton  \
                  M5TXcapClient
#
# Add prefered compiler cc and ar version used to compile SIP stack
# comment out following lines will using default CC version
#
# MUSL build: FIXED_TOOLCHAIN_MUSL is set as MUSL toolchain (CC/AR)
ifeq ($(strip $(USER_LIBC)), musl)
  ifneq ($(strip $(FIXED_TOOLCHAIN_MUSL)),)
    LOCAL_CC       := $(FIXED_TOOLCHAIN_MUSL)-gcc
    LOCAL_AR       := $(FIXED_TOOLCHAIN_MUSL)-ar
  endif
else
# GCC build: FIXED_TOOLCHAIN is set as glibc toolchain (CC/AR)
  ifneq ($(strip $(FIXED_TOOLCHAIN)),)
    LOCAL_CC       := $(FIXED_TOOLCHAIN)-gcc
    LOCAL_AR       := $(FIXED_TOOLCHAIN)-ar
  endif
endif

$(call add-inc, $(LOCAL_DIR)/M5TSce)
$(call add-inc, $(LOCAL_DIR)/M5TSdp)
$(call add-inc, $(LOCAL_DIR)/M5TSipUa)
$(call add-inc, $(LOCAL_DIR)/M5TFramework)
$(call add-inc, $(LOCAL_DIR)/ThirdParty/regex)
$(call add-inc, $(LOCAL_DIR)/CustomConfig)

######################
# Determine the target
######################
ifneq ($(EXTRA_VOICE_TAG),)

  # dorel build is being run, use the saved library if it exists
  ifneq ($(wildcard $(LOCAL_DIR)/$(SAVED_LIB)),)
    # Saved lib exists, we must used the saved library
    LOCAL_LIB := $(SAVED_LIB)
  endif # $(wildcard $(SAVED_LIB))

else # $(EXTRA_VOICE_TAG)

  # Regular build.  Build from source if available.
  HAVE_SIP_SRC := $(strip $(wildcard $(LOCAL_DIR)/M5TFramework/Basic/*.cpp))
  ifeq ($(HAVE_SIP_SRC),)
    # No source, we must use the saved library
    LOCAL_LIB := $(SAVED_LIB)
  endif # $(HAVE_SIP_SRC)

endif # $(EXTRA_VOICE_TAG)

######################
# Build the target (if applicable)
######################
$(info m5tua.mk $$LOCAL_LIB=$(LOCAL_LIB), $$SAVED_LIB=$(SAVED_LIB))
ifneq ($(LOCAL_LIB), $(SAVED_LIB))

  # Build from source
  M5T_SRCS_CPP := M5TFramework/Basic/MxAssert.cpp                                   \
                  M5TFramework/Basic/MxDef.cpp                                      \
                  M5TFramework/Basic/MxEventNotifier.cpp                            \
                  M5TFramework/Basic/MxFault.cpp                                    \
                  M5TFramework/Basic/MxMacro.cpp                                    \
                  M5TFramework/Basic/MxStringFormat.cpp                             \
                  M5TFramework/Basic/MxTrace.cpp                                    \
                  M5TFramework/Basic/Result.cpp                                     \
                  M5TFramework/Basic/ResultIdMitosFw.cpp                            \
                  M5TFramework/Cap/CAATreeBase.cpp                                  \
                  M5TFramework/Cap/CBlob.cpp                                        \
                  M5TFramework/Cap/CBlockAllocator.cpp                              \
                  M5TFramework/Cap/CListBase.cpp                                    \
                  M5TFramework/Cap/CMarshaler.cpp                                   \
                  M5TFramework/Cap/CMemoryQueue.cpp                                 \
                  M5TFramework/Cap/CString.cpp                                      \
                  M5TFramework/Cap/CSubAllocator.cpp                                \
                  M5TFramework/Cap/CVectorBase.cpp                                  \
                  M5TFramework/Cap/CVersion.cpp                                     \
                  M5TFramework/Cap/CVListBase.cpp                                   \
                  M5TFramework/Crypto/CAesMitosFw.cpp                               \
                  M5TFramework/Crypto/CAsymmetricKeyMocanaSs.cpp                    \
                  M5TFramework/Crypto/CBase64.cpp                                   \
                  M5TFramework/Crypto/CCrc.cpp                                      \
                  M5TFramework/Crypto/CCrypto.cpp                                   \
                  M5TFramework/Crypto/CDiffieHellman.cpp                            \
                  M5TFramework/Crypto/CDiffieHellmanMocanaSs.cpp                    \
                  M5TFramework/Crypto/CDiffieHellmanOpenSsl.cpp                     \
                  M5TFramework/Crypto/CHMacMitosFw.cpp                              \
                  M5TFramework/Crypto/CMd5MitosFw.cpp                               \
                  M5TFramework/Crypto/CPrivateKeyMocanaSs.cpp                       \
                  M5TFramework/Crypto/CPrivateKeyOpenSsl.cpp                        \
                  M5TFramework/Crypto/CPublicKeyMocanaSs.cpp                        \
                  M5TFramework/Crypto/CPublicKeyOpenSsl.cpp                         \
                  M5TFramework/Crypto/CRsaMocanaSs.cpp                              \
                  M5TFramework/Crypto/CRsaOpenSsl.cpp                               \
                  M5TFramework/Crypto/CSecurePrngMitosFw.cpp                        \
                  M5TFramework/Crypto/CSecurePrngMocanaSs.cpp                       \
                  M5TFramework/Crypto/CSecureSeedMitosFw.cpp                        \
                  M5TFramework/Crypto/CSecureSeedMocanaSs.cpp                       \
                  M5TFramework/Crypto/CSecurePrngOpenSsl.cpp                        \
                  M5TFramework/Crypto/CSha1MitosFw.cpp                              \
                  M5TFramework/Crypto/CSha2MacMitosFw.cpp                           \
                  M5TFramework/Crypto/CSha2MacOpenSsl.cpp                           \
                  M5TFramework/Crypto/CSha2MitosFw.cpp                              \
                  M5TFramework/Crypto/CSha2OpenSsl.cpp                              \
                  M5TFramework/Crypto/CUuidGeneratorMitosFw.cpp                     \
                  M5TFramework/Custom/Bos/BosSingleton/CBosSingleton.cpp            \
                  M5TFramework/Custom/Resolver/CBosECosResolver.cpp                 \
                  M5TFramework/ECom/CEComUnknown.cpp                                \
                  M5TFramework/ECom/EComFactory.cpp                                 \
                  M5TFramework/ECom/EComUtils.cpp                                   \
                  M5TFramework/Kernel/CAliveObj.cpp                                 \
                  M5TFramework/Kernel/CFile.cpp                                     \
                  M5TFramework/Kernel/CFileTools.cpp                                \
                  M5TFramework/Kernel/CMemoryAllocator.cpp                          \
                  M5TFramework/Kernel/COsVersion.cpp                                \
                  M5TFramework/Kernel/CSemaphore.cpp                                \
                  M5TFramework/Kernel/CThread.cpp                                   \
                  M5TFramework/Kernel/CTimer.cpp                                    \
                  M5TFramework/Kernel/MxTraceKernel.cpp                             \
                  M5TFramework/Network/CAsyncSocketFactory.cpp                      \
                  M5TFramework/Network/CAsyncTcpServerSocket.cpp                    \
                  M5TFramework/Network/CAsyncTcpSocket.cpp                          \
                  M5TFramework/Network/CAsyncUdpSocket.cpp                          \
                  M5TFramework/Network/CMac.cpp                                     \
                  M5TFramework/Network/CPollRequestStatus.cpp                       \
                  M5TFramework/Network/CPollSocket.cpp                              \
                  M5TFramework/Network/CSocket.cpp                                  \
                  M5TFramework/Network/CSocketAddr.cpp                              \
                  M5TFramework/Network/CTcpServerSocket.cpp                         \
                  M5TFramework/Network/CTcpSocket.cpp                               \
                  M5TFramework/Network/CTcpSocketOptions.cpp                        \
                  M5TFramework/Network/CUdpSocket.cpp                               \
                  M5TFramework/Network/CUdpTracing.cpp                              \
                  M5TFramework/Network/MxTraceNetwork.cpp                           \
                  M5TFramework/Network/NetworkTools.cpp                             \
                  M5TFramework/Network/SocketErrors.cpp                             \
                  M5TFramework/Network/SocketOptions.cpp                            \
                  M5TFramework/Pki/CAlternateNameMocanaSs.cpp                       \
                  M5TFramework/Pki/CAlternateNameOpenSsl.cpp                        \
                  M5TFramework/Pki/CAuthorityKeyIdentifierMocanaSs.cpp              \
                  M5TFramework/Pki/CBasicConstraintsMocanaSs.cpp                    \
                  M5TFramework/Pki/CBasicConstraintsOpenSsl.cpp                     \
                  M5TFramework/Pki/CCertificate.cpp                                 \
                  M5TFramework/Pki/CCertificateBase.cpp                             \
                  M5TFramework/Pki/CCertificateChainBase.cpp                        \
                  M5TFramework/Pki/CCertificateChainMocanaSs.cpp                    \
                  M5TFramework/Pki/CCertificateChainOpenSsl.cpp                     \
                  M5TFramework/Pki/CCertificateChainValidationBase.cpp              \
                  M5TFramework/Pki/CCertificateChainValidationMocanaSs.cpp          \
                  M5TFramework/Pki/CCertificateChainValidationOpenSsl.cpp           \
                  M5TFramework/Pki/CCertificateDescriptorMocanaSs.cpp               \
                  M5TFramework/Pki/CCertificateExtensionMocanaSs.cpp                \
                  M5TFramework/Pki/CCertificateExtensionOpenSsl.cpp                 \
                  M5TFramework/Pki/CCertificateIssuerOpenSsl.cpp                    \
                  M5TFramework/Pki/CCertificateMocanaSs.cpp                         \
                  M5TFramework/Pki/CCertificateNameMocanaSs.cpp                     \
                  M5TFramework/Pki/CCertificateOpenSsl.cpp                          \
                  M5TFramework/Pki/CCertificateSubjectOpenSsl.cpp                   \
                  M5TFramework/Pki/CExtendedKeyUsageMocanaSs.cpp                    \
                  M5TFramework/Pki/CExtendedKeyUsageOpenSsl.cpp                     \
                  M5TFramework/Pki/CKeyUsageMocanaSs.cpp                            \
                  M5TFramework/Pki/CKeyUsageOpenSsl.cpp                             \
                  M5TFramework/Pki/CNetscapeCertificateType.cpp                     \
                  M5TFramework/Pki/CPkcs12.cpp                                      \
                  M5TFramework/Pki/CPkcs7.cpp                                       \
                  M5TFramework/Pki/CPki.cpp                                         \
                  M5TFramework/Pki/CSubjectKeyIdentifierMocanaSs.cpp                \
                  M5TFramework/RegExp/CRegExp.cpp                                   \
                  M5TFramework/Resolver/CAsyncResolver.cpp                          \
                  M5TFramework/Resolver/CDnsPacket.cpp                              \
                  M5TFramework/Resolver/CPortableResolver.cpp                       \
                  M5TFramework/Resolver/CResolver.cpp                               \
                  M5TFramework/Resolver/CResolverCache.cpp                          \
                  M5TFramework/Resolver/CResolverCore.cpp                           \
                  M5TFramework/Resolver/CUnixResolver.cpp                           \
                  M5TFramework/Resolver/CVxWorksResolver.cpp                        \
                  M5TFramework/Resolver/CWindowsResolver.cpp                        \
                  M5TFramework/Resolver/ResolverCompression.cpp                     \
                  M5TFramework/ServicingThread/CEventDriven.cpp                     \
                  M5TFramework/ServicingThread/CServicingThread.cpp                 \
                  M5TFramework/Startup/CFrameworkInitializer.cpp                    \
                  M5TFramework/Time/CSntpClient.cpp                                 \
                  M5TFramework/Time/CTime.cpp                                       \
                  M5TFramework/Time/CTimeZone.cpp                                   \
                  M5TFramework/Time/MxTraceTime.cpp                                 \
                  M5TFramework/Tls/CAsyncTlsServerSocketBase.cpp                    \
                  M5TFramework/Tls/CAsyncTlsServerSocketMocanaSs.cpp                \
                  M5TFramework/Tls/CAsyncTlsServerSocketOpenSsl.cpp                 \
                  M5TFramework/Tls/CAsyncTlsSocketBase.cpp                          \
                  M5TFramework/Tls/CAsyncTlsSocketFactoryCreationMgr.cpp            \
                  M5TFramework/Tls/CAsyncTlsSocketMocanaSs.cpp                      \
                  M5TFramework/Tls/CAsyncTlsSocketOpenSsl.cpp                       \
                  M5TFramework/Tls/CTls.cpp                                         \
                  M5TFramework/Tls/CTlsContext.cpp                                  \
                  M5TFramework/Tls/CTlsMocanaSs.cpp                                 \
                  M5TFramework/Tls/CTlsOpenSsl.cpp                                  \
                  M5TFramework/Tls/CTlsSession.cpp                                  \
                  M5TFramework/Tls/CTlsSessionMocanaSs.cpp                          \
                  M5TFramework/Tls/CTlsSessionOpenSsl.cpp                           \
                  M5TFramework/Xml/CXmlDocument.cpp                                 \
                  M5TFramework/Xml/CXmlElement.cpp                                  \
                  M5TFramework/Xml/CXmlGenericWriter.cpp                            \
                  M5TFramework/Xml/CXmlParser.cpp                                   \
                  M5TFramework/Xml/CXmlParserExpat.cpp                              \
                  M5TFramework/Xml/CXmlWriter.cpp                                   \
                  M5TSce/Custom/SceCoreComponents/CBrcmClientEventData.cpp          \
                  M5TSce/SceCore/CSceCoreConfig.cpp                                 \
                  M5TSce/SceCore/CSceGlobalConfig.cpp                               \
                  M5TSce/SceCore/CSceRequestDispatcher.cpp                          \
                  M5TSce/SceCore/CSceUserList.cpp                                   \
                  M5TSce/SceCore/SceCoreGlobals.cpp                                 \
                  M5TSce/SceCore/SceGlobalConfig.cpp                                \
                  M5TSce/SceCoreComponents/CSceBaseComponent.cpp                    \
                  M5TSce/SceCoreComponents/CSceCallerPreferences.cpp                \
                  M5TSce/SceCoreComponents/CSceDefaultHandler.cpp                   \
                  M5TSce/SceCoreComponents/CSceGenericEventInfo.cpp                 \
                  M5TSce/SceCoreComponents/CSceGruuConfig.cpp                       \
                  M5TSce/SceCoreComponents/CSceNotifier.cpp                         \
                  M5TSce/SceCoreComponents/CSceNotifierHandler.cpp                  \
                  M5TSce/SceCoreComponents/CSceOodRequestSender.cpp                 \
                  M5TSce/SceCoreComponents/CScePersistentConnectionList.cpp         \
                  M5TSce/SceCoreComponents/CScePublisher.cpp                        \
                  M5TSce/SceCoreComponents/CSceReferHandler.cpp                     \
                  M5TSce/SceCoreComponents/CSceReferrer.cpp                         \
                  M5TSce/SceCoreComponents/CSceServerEventData.cpp                  \
                  M5TSce/SceCoreComponents/CSceSipCallerPrefsSorter.cpp             \
                  M5TSce/SceCoreComponents/CSceSipFeatureSet.cpp                    \
                  M5TSce/SceCoreComponents/CSceSubscriber.cpp                       \
                  M5TSce/SceCoreComponents/CSceUaCapabilitiesConfig.cpp             \
                  M5TSce/SceCoreComponents/CSceUserAuthentication.cpp               \
                  M5TSce/SceCoreComponents/CSceUserConfig.cpp                       \
                  M5TSce/SceCoreComponents/CSceUserEventControl.cpp                 \
                  M5TSce/SceCoreComponents/CSceUserIdentityConfig.cpp               \
                  M5TSce/SceCoreComponents/CSceUserSecurityConfig.cpp               \
                  M5TSce/SceSipTypes/CSceSipCapabilities.cpp                        \
                  M5TSce/SceSipTypes/SceTypesConverter.cpp                          \
                  M5TSce/SceSipTypes/SipEventTypes.cpp                              \
                  M5TSce/SceSipTypes/SipFeatureTags.cpp                             \
                  M5TSce/SceSipTypes/SipMediaTypes.cpp                              \
                  M5TSce/SceSipTypes/SipMethodTypes.cpp                             \
                  M5TSce/SceSipTypes/SipOptionTags.cpp                              \
                  M5TSce/SceSipTypes/SipRequestDispositionDirective.cpp             \
                  M5TSce/SceStackServices/CSipGenericClientAuthenticationSvc.cpp    \
                  M5TSce/SceStackServices/CSipPacketObserverSvc.cpp                 \
                  M5TSce/SceStackServices/CSipTransportConfigurationSvc.cpp         \
                  M5TSce/SceUaImpp/CSceXcapPatchOperations.cpp                      \
                  M5TSce/SceUaImpp/CSceXmlPatchOperations.cpp                       \
                  M5TSce/SceUaImpp/CUaImppPageConfig.cpp                            \
                  M5TSce/SceUaImpp/CUaImppPageReceiver.cpp                          \
                  M5TSce/SceUaImpp/CUaImppPageReceiverHandler.cpp                   \
                  M5TSce/SceUaImpp/CUaImppPageSender.cpp                            \
                  M5TSce/SceUaImpp/CUaImppPresencePublisher.cpp                     \
                  M5TSce/SceUaImpp/CUaImppPresencePublisherConfig.cpp               \
                  M5TSce/SceUaImpp/CUaImppPresenceSubscriber.cpp                    \
                  M5TSce/SceUaImpp/CUaImppXcapConfig.cpp                            \
                  M5TSce/SceUaImpp/CUaImppXcapDocumentSubscriber.cpp                \
                  M5TSce/SceUaImpp/CUaImppXmlDocumentControl.cpp                    \
                  M5TSce/SceUaImpp/CUaImppXmlDocumentControlFactory.cpp             \
                  M5TSce/SceUaImppCpim/CCpimHeader.cpp                              \
                  M5TSce/SceUaImppCpim/CCpimHeaderList.cpp                          \
                  M5TSce/SceUaImppCpim/CCpimMessage.cpp                             \
                  M5TSce/SceUaImppCpim/CpimHeaderGrammar.cpp                        \
                  M5TSce/SceUaSsp/CUaSspBlindMwi.cpp                                \
                  M5TSce/SceUaSsp/CUaSspCall.cpp                                    \
                  M5TSce/SceUaSsp/CUaSspCallConfig.cpp                              \
                  M5TSce/SceUaSsp/CUaSspCallEventInfo.cpp                           \
                  M5TSce/SceUaSsp/CUaSspCallHandler.cpp                             \
                  M5TSce/SceUaSsp/CUaSspMwi.cpp                                     \
                  M5TSce/SceUaSsp/CUaSspMwiConfig.cpp                               \
                  M5TSce/SceUaSsp/CUaSspMwiHandler.cpp                              \
                  M5TSce/SceUaSsp/CUaSspRegistration.cpp                            \
                  M5TSce/SceUaSsp/CUaSspRegistrationConfig.cpp                      \
                  M5TSce/Startup/CSceCoreComponentsInitializer.cpp                  \
                  M5TSce/Startup/CSceCoreInitializer.cpp                            \
                  M5TSce/Startup/CSceStackServicesInitializer.cpp                   \
                  M5TSce/Startup/CSceUaImppInitializer.cpp                          \
                  M5TSce/Startup/CSceUaSspInitializer.cpp                           \
                  M5TSce/SceXml/CSceFilterDocument.cpp                              \
                  M5TSce/SceXml/CSceFilterElement.cpp                               \
                  M5TSce/SceXml/CScePidfDevice.cpp                                  \
                  M5TSce/SceXml/CScePidfDocument.cpp                                \
                  M5TSce/SceXml/CScePidfPerson.cpp                                  \
                  M5TSce/SceXml/CScePidfService.cpp                                 \
                  M5TSce/SceXml/CScePresenceAuthorizationDocument.cpp               \
                  M5TSce/SceXml/CScePresenceAuthorizationRule.cpp                   \
                  M5TSce/SceXml/CSceResourceList.cpp                                \
                  M5TSce/SceXml/CSceResourceListsDocument.cpp                       \
                  M5TSce/SceXml/CSceRlsServicesDocument.cpp                         \
                  M5TSce/SceXml/CSceXmlHelper.cpp                                   \
                  M5TSce/SceXml/CSceXmlPrivateHelper.cpp                            \
                  M5TSce/SceXml/ScePidfData.cpp                                     \
                  M5TSce/SceXml/ScePidfTypesConverter.cpp                           \
                  M5TSce/SceXml/UaImppXmlDictionary.cpp                             \
                  M5TSdp/SdpMgmt/CSdpCapabilitiesMgr.cpp                            \
                  M5TSdp/SdpMgmt/ResultIdSdpMgmt.cpp                                \
                  M5TSdp/SdpParser/CCryptoKeyParam.cpp                              \
                  M5TSdp/SdpParser/CCryptoKeyParamList.cpp                          \
                  M5TSdp/SdpParser/CCryptoSessionParam.cpp                          \
                  M5TSdp/SdpParser/CCryptoSessionParamList.cpp                      \
                  M5TSdp/SdpParser/CSdpFieldAttributeCrypto.cpp                     \
                  M5TSdp/SdpParser/CSdpFieldAttributeFillBitRemoval.cpp             \
                  M5TSdp/SdpParser/CSdpFieldAttributeFmtp.cpp                       \
                  M5TSdp/SdpParser/CSdpFieldAttributeGroup.cpp                      \
                  M5TSdp/SdpParser/CSdpFieldAttributeIceCandidate.cpp               \
                  M5TSdp/SdpParser/CSdpFieldAttributeIceOptions.cpp                 \
                  M5TSdp/SdpParser/CSdpFieldAttributeIcePwd.cpp                     \
                  M5TSdp/SdpParser/CSdpFieldAttributeIceRemoteCandidates.cpp        \
                  M5TSdp/SdpParser/CSdpFieldAttributeIceSingleTokenBase.cpp         \
                  M5TSdp/SdpParser/CSdpFieldAttributeIceUserFrag.cpp                \
                  M5TSdp/SdpParser/CSdpFieldAttributeKeyMgmt.cpp                    \
                  M5TSdp/SdpParser/CSdpFieldAttributeKeyMgmtMikey.cpp               \
                  M5TSdp/SdpParser/CSdpFieldAttributeMaxBitRate.cpp                 \
                  M5TSdp/SdpParser/CSdpFieldAttributeMaxDatagram.cpp                \
                  M5TSdp/SdpParser/CSdpFieldAttributeMid.cpp                        \
                  M5TSdp/SdpParser/CSdpFieldAttributeOther.cpp                      \
                  M5TSdp/SdpParser/CSdpFieldAttributePreCond.cpp                    \
                  M5TSdp/SdpParser/CSdpFieldAttributePreCondConf.cpp                \
                  M5TSdp/SdpParser/CSdpFieldAttributePreCondCurr.cpp                \
                  M5TSdp/SdpParser/CSdpFieldAttributePreCondDes.cpp                 \
                  M5TSdp/SdpParser/CSdpFieldAttributePtime.cpp                      \
                  M5TSdp/SdpParser/CSdpFieldAttributeRtcp.cpp                       \
                  M5TSdp/SdpParser/CSdpFieldAttributeAltc.cpp                       \
                  M5TSdp/SdpParser/CSdpFieldAttributeRtpmap.cpp                     \
                  M5TSdp/SdpParser/CSdpFieldAttributeSilenceSupp.cpp                \
                  M5TSdp/SdpParser/CSdpFieldAttributeT38ErrorControl.cpp            \
                  M5TSdp/SdpParser/CSdpFieldAttributeT38FacsimileMaxBuffer.cpp      \
                  M5TSdp/SdpParser/CSdpFieldAttributeT38FacsimileRateMgmnt.cpp      \
                  M5TSdp/SdpParser/CSdpFieldAttributeTranscoding.cpp                \
                  M5TSdp/SdpParser/CSdpFieldAttributeTranscodingJBIG.cpp            \
                  M5TSdp/SdpParser/CSdpFieldAttributeTranscodingMMR.cpp             \
                  M5TSdp/SdpParser/CSdpFieldAttributeVersion.cpp                    \
                  M5TSdp/SdpParser/CSdpFieldConnectionData.cpp                      \
                  M5TSdp/SdpParser/CSdpFieldMediaAnnouncement.cpp                   \
                  M5TSdp/SdpParser/CSdpFieldOrigin.cpp                              \
                  M5TSdp/SdpParser/CSdpFieldPhone.cpp                               \
                  M5TSdp/SdpParser/CSdpFieldProtocolVersion.cpp                     \
                  M5TSdp/SdpParser/CSdpFieldSessionName.cpp                         \
                  M5TSdp/SdpParser/CSdpFieldTime.cpp                                \
                  M5TSdp/SdpParser/CSdpFmtpG7221.cpp                                \
                  M5TSdp/SdpParser/CSdpFmtpH263.cpp                                 \
                  M5TSdp/SdpParser/CSdpFmtpH264.cpp                                 \
                  M5TSdp/SdpParser/CSdpFmtpIsac.cpp                                 \
                  M5TSdp/SdpParser/CSdpFmtpRedundancy.cpp                           \
                  M5TSdp/SdpParser/CSdpFmtpTelEvent.cpp                             \
                  M5TSdp/SdpParser/CSdpKeyManagementParameterMikey.cpp              \
                  M5TSdp/SdpParser/CSdpLevelMedia.cpp                               \
                  M5TSdp/SdpParser/CSdpLevelSession.cpp                             \
                  M5TSdp/SdpParser/CSdpPacket.cpp                                   \
                  M5TSdp/SdpParser/CSdpParser.cpp                                   \
                  M5TSdp/Startup/CSdpParserInitializer.cpp                          \
                  M5TSipUa/SipCore/CSipContext.cpp                                  \
                  M5TSipUa/SipCore/CSipCoreConfig.cpp                               \
                  M5TSipUa/SipCore/CSipCoreEventList.cpp                            \
                  M5TSipUa/SipCore/CSipDialogMatcherList.cpp                        \
                  M5TSipUa/SipCore/CSipEntity.cpp                                   \
                  M5TSipUa/SipCore/CSipForkedDialogGrouper.cpp                      \
                  M5TSipUa/SipCore/CSipNetworkInterfaceList.cpp                     \
                  M5TSipUa/SipCore/CSipReqCtxConnectionSvc.cpp                      \
                  M5TSipUa/SipCore/CSipReqCtxCoreSvc.cpp                            \
                  M5TSipUa/SipCore/CSipRequestContext.cpp                           \
                  M5TSipUa/SipCore/ResultIdSipCore.cpp                              \
                  M5TSipUa/SipCore/SipCoreGlobals.cpp                               \
                  M5TSipUa/SipCoreSvc/CServerLocator.cpp                            \
                  M5TSipUa/SipCoreSvc/CSipConnectionBlacklist.cpp                   \
                  M5TSipUa/SipCoreSvc/CSipConnectionBlacklistSvc.cpp                \
                  M5TSipUa/SipCoreSvc/CSipConnectionReuseReqCtxCoreSvc.cpp          \
                  M5TSipUa/SipCoreSvc/CSipConnectionReuseSvc.cpp                    \
                  M5TSipUa/SipCoreSvc/CSipCoreOutputControllingSvc.cpp              \
                  M5TSipUa/SipCoreSvc/CSipDestinationSelectionSvc.cpp               \
                  M5TSipUa/SipCoreSvc/CSipEnumRequestHandler.cpp                    \
                  M5TSipUa/SipCoreSvc/CSipEnumSvc.cpp                               \
                  M5TSipUa/SipCoreSvc/CSipOutboundConnectionSvc.cpp                 \
                  M5TSipUa/SipCoreSvc/CSipOutboundReqCtxCoreSvc.cpp                 \
                  M5TSipUa/SipCoreSvc/CSipPersistentConnectionList.cpp              \
                  M5TSipUa/SipCoreSvc/CSipPersistentConnectionSvc.cpp               \
                  M5TSipUa/SipCoreSvc/CSipReqCtxDestinationSelectionSvc.cpp         \
                  M5TSipUa/SipCoreSvc/CSipReqCtxServerLocationSvc.cpp               \
                  M5TSipUa/SipCoreSvc/CSipServerLocationSvc.cpp                     \
                  M5TSipUa/SipCoreSvc/CSipStatelessDigestServerAuthSvc.cpp          \
                  M5TSipUa/SipCoreSvc/CSipStatisticsContainer.cpp                   \
                  M5TSipUa/SipCoreSvc/CSipStatisticsReqCtxSvc.cpp                   \
                  M5TSipUa/SipCoreSvc/CSipStatisticsSvc.cpp                         \
                  M5TSipUa/SipCoreSvc/CSipSymmetricUdpSvc.cpp                       \
                  M5TSipUa/SipCoreSvc/CSipViaManagementSvc.cpp                      \
                  M5TSipUa/SipCoreSvc/ResultIdSipCoreSvc.cpp                        \
                  M5TSipUa/Custom/SipTransport/CBrcmTransportSvc.cpp                \
                  M5TSipUa/SipParser/Authentication.cpp                             \
                  M5TSipUa/SipParser/CAbsoluteUri.cpp                               \
                  M5TSipUa/SipParser/CDate.cpp                                      \
                  M5TSipUa/SipParser/CGenericParam.cpp                              \
                  M5TSipUa/SipParser/CGenParamList.cpp                              \
                  M5TSipUa/SipParser/CHeaderList.cpp                                \
                  M5TSipUa/SipParser/CHostPort.cpp                                  \
                  M5TSipUa/SipParser/CImUri.cpp                                     \
                  M5TSipUa/SipParser/CMailboxUri.cpp                                \
                  M5TSipUa/SipParser/CMessageSummary.cpp                            \
                  M5TSipUa/SipParser/CNameAddr.cpp                                  \
                  M5TSipUa/SipParser/CPresUri.cpp                                   \
                  M5TSipUa/SipParser/CQuotedString.cpp                              \
                  M5TSipUa/SipParser/CRawHeader.cpp                                 \
                  M5TSipUa/SipParser/CReginfo.cpp                                   \
                  M5TSipUa/SipParser/CRequestLine.cpp                               \
                  M5TSipUa/SipParser/CSipHeader.cpp                                 \
                  M5TSipUa/SipParser/CSipMessageBody.cpp                            \
                  M5TSipUa/SipParser/CSipPacketParser.cpp                           \
                  M5TSipUa/SipParser/CSipStatusLine.cpp                             \
                  M5TSipUa/SipParser/CSipUri.cpp                                    \
                  M5TSipUa/SipParser/CStringHelper.cpp                              \
                  M5TSipUa/SipParser/CTelUri.cpp                                    \
                  M5TSipUa/SipParser/CToken.cpp                                     \
                  M5TSipUa/SipParser/CUriFactory.cpp                                \
                  M5TSipUa/SipParser/HeaderDefinition.cpp                           \
                  M5TSipUa/SipParser/Method.cpp                                     \
                  M5TSipUa/SipParser/ResultIdSipParser.cpp                          \
                  M5TSipUa/SipParser/StatusCode.cpp                                 \
                  M5TSipUa/SipTransaction/CSipClientInviteTransaction.cpp           \
                  M5TSipUa/SipTransaction/CSipClientNonInviteTransaction.cpp        \
                  M5TSipUa/SipTransaction/CSipServerInviteTransaction.cpp           \
                  M5TSipUa/SipTransaction/CSipServerNonInviteTransaction.cpp        \
                  M5TSipUa/SipTransaction/CSipTransaction.cpp                       \
                  M5TSipUa/SipTransaction/CSipTransactionMgr.cpp                    \
                  M5TSipUa/SipTransaction/ResultIdSipTransaction.cpp                \
                  M5TSipUa/SipTransaction/SipTransactionGlobals.cpp                 \
                  M5TSipUa/SipTransport/CDeprecatedInstanceTracker.cpp              \
                  M5TSipUa/SipTransport/CInstanceTracker.cpp                        \
                  M5TSipUa/SipTransport/CSipAsyncSocketFactoryConfigurationMgr.cpp  \
                  M5TSipUa/SipTransport/CSipClientSocket.cpp                        \
                  M5TSipUa/SipTransport/CSipConnectionSvc.cpp                       \
                  M5TSipUa/SipTransport/CSipDefaultDataLogger.cpp                   \
                  M5TSipUa/SipTransport/CSipKeepAliveSvc.cpp                        \
                  M5TSipUa/SipTransport/CSipPacket.cpp                              \
                  M5TSipUa/SipTransport/CSipParserSvc.cpp                           \
                  M5TSipUa/SipTransport/CSipServerSocket.cpp                        \
                  M5TSipUa/SipTransport/CSipSpirallingSvc.cpp                       \
                  M5TSipUa/SipTransport/CSipTlsContextFactory.cpp                   \
                  M5TSipUa/SipTransport/CSipTransportMgr.cpp                        \
                  M5TSipUa/SipTransport/CSipTransportSvc.cpp                        \
                  M5TSipUa/SipTransport/CSipTransportTools.cpp                      \
                  M5TSipUa/SipTransport/ResultIdSipTransport.cpp                    \
                  M5TSipUa/SipTransport/SipTransportGlobals.cpp                     \
                  M5TSipUa/SipUserAgent/CSipAutomaticAnswererReqCtxSvc.cpp          \
                  M5TSipUa/SipUserAgent/CSipClientSvc.cpp                           \
                  M5TSipUa/SipUserAgent/CSipDigestClientAuthSvc.cpp                 \
                  M5TSipUa/SipUserAgent/CSipGenericReqCtxCoreSvc.cpp                \
                  M5TSipUa/SipUserAgent/CSipGenericSvc.cpp                          \
                  M5TSipUa/SipUserAgent/CSipGlareSvc.cpp                            \
                  M5TSipUa/SipUserAgent/CSipMwiSvc.cpp                              \
                  M5TSipUa/SipUserAgent/CSipNotifierSvc.cpp                         \
                  M5TSipUa/SipUserAgent/CSipPrivacySvc.cpp                          \
                  M5TSipUa/SipUserAgent/CSipPublishSvc.cpp                          \
                  M5TSipUa/SipUserAgent/CSipRedirectionSvc.cpp                      \
                  M5TSipUa/SipUserAgent/CSipRefereeSvc.cpp                          \
                  M5TSipUa/SipUserAgent/CSipReferrerSvc.cpp                         \
                  M5TSipUa/SipUserAgent/CSipRegistrationSvc.cpp                     \
                  M5TSipUa/SipUserAgent/CSipReliableProvisionalResponseSvc.cpp      \
                  M5TSipUa/SipUserAgent/CSipReplacesSvc.cpp                         \
                  M5TSipUa/SipUserAgent/CSipSessionSvc.cpp                          \
                  M5TSipUa/SipUserAgent/CSipSessionTimerSvc.cpp                     \
                  M5TSipUa/SipUserAgent/CSipSessionTransaction.cpp                  \
                  M5TSipUa/SipUserAgent/CSipSessionTransactionUacBye.cpp            \
                  M5TSipUa/SipUserAgent/CSipSessionTransactionUacInvite.cpp         \
                  M5TSipUa/SipUserAgent/CSipSessionTransactionUasBye.cpp            \
                  M5TSipUa/SipUserAgent/CSipSessionTransactionUasInvite.cpp         \
                  M5TSipUa/SipUserAgent/CSipSubscriberSvc.cpp                       \
                  M5TSipUa/SipUserAgent/CSipTransactionCompletionReqCtxConSvc.cpp   \
                  M5TSipUa/SipUserAgent/CSipTransactionCompletionSvc.cpp            \
                  M5TSipUa/SipUserAgent/CSipTransferSvc07.cpp                       \
                  M5TSipUa/SipUserAgent/CSipUaAssertedIdentitySvc.cpp               \
                  M5TSipUa/SipUserAgent/CSipUaForkedDialogGrouper.cpp               \
                  M5TSipUa/SipUserAgent/CSipUpdateSvc.cpp                           \
                  M5TSipUa/SipUserAgent/CSipUserAgentSvc.cpp                        \
                  M5TSipUa/SipUserAgent/ResultIdSipUserAgent.cpp                    \
                  M5TSipUa/Startup/CSipStackInitializer.cpp                         \
                  M5TTextMessageParser/MimeMessage/CMimeHeader.cpp                  \
                  M5TTextMessageParser/MimeMessage/CMimeHeaderList.cpp              \
                  M5TTextMessageParser/MimeMessage/CMimeObject.cpp                  \
                  M5TTextMessageParser/MimeMessage/MimeHeaderGrammar.cpp            \
                  M5TTextMessageParser/TextMessage/CTxtAbsoluteUri.cpp              \
                  M5TTextMessageParser/TextMessage/CTxtBasePacket.cpp               \
                  M5TTextMessageParser/TextMessage/CTxtHeader.cpp                   \
                  M5TTextMessageParser/TextMessage/CTxtHeaderList.cpp               \
                  M5TTextMessageParser/TextMessage/CTxtHostPort.cpp                 \
                  M5TTextMessageParser/TextMessage/CTxtNameAddr.cpp                 \
                  M5TTextMessageParser/TextMessage/CTxtParameter.cpp                \
                  M5TTextMessageParser/TextMessage/CTxtParameterList.cpp            \
                  M5TTextMessageParser/TextMessage/CTxtQuotedString.cpp             \
                  M5TTextMessageParser/TextMessage/CTxtToken.cpp                    \
                  M5TTextMessageParser/TextMessage/TxtHeaderGrammar.cpp             \
                  M5TTextMessageParser/TextMessage/TxtMessageTokens.cpp             \
                  M5TXcapClient/Http/CXcapCurlHttpClient.cpp                        \
                  M5TXcapClient/Http/CXcapHttpClient.cpp                            \
                  M5TXcapClient/Startup/CXcapClientInitializer.cpp                  \
                  M5TXcapClient/Xcap/CXcapClient.cpp

  M5T_SRCS_C := ThirdParty/regex/regexec.c   \
                ThirdParty/regex/regcomp.c   \
                ThirdParty/regex/regerror.c  \
                ThirdParty/regex/regfree.c

  $(eval $(call buildlib,$(LOCAL_LIB),$(M5T_SRCS_CPP) $(M5T_SRCS_C)))

endif # $(LOCAL_LIB), $(SAVED_LIB)

endif # $(BRCM_VOICE_APP_SIP)
