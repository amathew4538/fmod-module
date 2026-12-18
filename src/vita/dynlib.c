/*
 * Copyright (C) 2021      Andy Nguyen
 * Copyright (C) 2021      Rinnegatamante
 * Copyright (C) 2022-2024 Volodymyr Atamanenko
 * Copyright (C) 2026      Ellie J Turner
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

/**
 * @file  dynlib.c
 * @brief Resolving dynamic imports of the .so.
 */

#include <stdint.h>
#include <psp2/kernel/clib.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <inttypes.h>
#include <malloc.h>
#include <math.h>
#include <netdb.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <zlib.h>
#include <locale.h>
#include <poll.h>
#include <utime.h>

#include <sys/stat.h>
#include <sys/unistd.h>
#include <sys/socket.h>
#include <sys/time.h>

#include "so_util/so_util.h"
#include "logger.h"

#ifdef USE_SCELIBC_IO
#include "libc_bridge/libc_bridge.h"
#endif

#include "reimpl/errno.h"
#include "reimpl/io.h"
#include "reimpl/log.h"
#include "reimpl/mem.h"
#include "reimpl/pthr.h"
#include "reimpl/sys.h"
#include "reimpl/time64.h"
#include "utils.h"
#include "generated_fmod_decls.h"


const unsigned int __page_size = PAGE_SIZE;

extern void * _ZNSt9exceptionD2Ev;
extern void * _ZSt17__throw_bad_allocv;
extern void * _ZSt9terminatev;
extern void * _ZdaPv;
extern void * _ZdlPv;
extern void * _Znaj;
extern void * __cxa_allocate_exception;
extern void * __cxa_begin_catch;
extern void * __cxa_end_catch;
extern void * __cxa_free_exception;
extern void * __cxa_rethrow;
extern void * __cxa_throw;
extern void * __gxx_personality_v0;
extern void *_ZNSt8bad_castD1Ev;
extern void *_ZTISt8bad_cast;
extern void *_ZTISt9exception;
extern void *_ZTVN10__cxxabiv117__class_type_infoE;
extern void *_ZTVN10__cxxabiv120__si_class_type_infoE;
extern void *_ZTVN10__cxxabiv121__vmi_class_type_infoE;
extern void *_Znwj;
extern void *__aeabi_atexit;
extern void *__aeabi_d2lz;
extern void *__aeabi_d2ulz;
extern void *__aeabi_dadd;
extern void *__aeabi_dcmpgt;
extern void *__aeabi_dcmplt;
extern void *__aeabi_ddiv;
extern void *__aeabi_dmul;
extern void *__aeabi_f2lz;
extern void *__aeabi_f2ulz;
extern void *__aeabi_i2d;
extern void *__aeabi_idiv;
extern void *__aeabi_idivmod;
extern void *__aeabi_l2d;
extern void *__aeabi_l2f;
extern void *__aeabi_ldivmod;
extern void *__aeabi_memclr;
extern void *__aeabi_memcpy;
extern void *__aeabi_memmove;
extern void *__aeabi_memset4;
extern void *__aeabi_memset8;
extern void *__aeabi_memset;
extern void *__aeabi_ui2d;
extern void *__aeabi_uidiv;
extern void *__aeabi_uidivmod;
extern void *__aeabi_ul2d;
extern void *__aeabi_ul2f;
extern void *__aeabi_uldivmod;
extern void *__aeabi_unwind_cpp_pr0;
extern void *__aeabi_unwind_cpp_pr1;
extern void *__cxa_atexit;
extern void *__cxa_call_unexpected;
extern void *__cxa_finalize;
extern void *__cxa_guard_acquire;
extern void *__cxa_guard_release;
extern void *__cxa_pure_virtual;
extern void *__gnu_ldivmod_helper;
extern void *__gnu_unwind_frame;
extern void *__srget;
extern void *__stack_chk_guard;
extern void *__swbuf;

extern const char *BIONIC_ctype_;
extern const short *BIONIC_tolower_tab_;
extern const short *BIONIC_toupper_tab_;

static FILE __sF_fake[3];

void *dlsym_soloader(void * handle, const char * symbol);

so_default_dynlib default_dynlib[] = {
        // Generated Dynlibs
        { "BIONIC_ctype_", (uintptr_t)&fmod_sym_BIONIC_ctype_ },
        { "BIONIC_tolower_tab_", (uintptr_t)&fmod_sym_BIONIC_tolower_tab_ },
        { "BIONIC_toupper_tab_", (uintptr_t)&fmod_sym_BIONIC_toupper_tab_ },
        { "FMOD_Debug_Initialize", (uintptr_t)&fmod_sym_FMOD_Debug_Initialize },
        { "FMOD_Memory_GetStats", (uintptr_t)&fmod_sym_FMOD_Memory_GetStats },
        { "FMOD_Studio_ParseID", (uintptr_t)&fmod_sym_FMOD_Studio_ParseID },
        { "_ZN4FMOD14ChannelControl11getDSPClockEPyS1_", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl11getDSPClockEPyS1_ },
        { "_ZN4FMOD14ChannelControl11setUserDataEPv", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl11setUserDataEPv },
        { "_ZN4FMOD14ChannelControl15get3DAttributesEP11FMOD_VECTORS2_", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl15get3DAttributesEP11FMOD_VECTORS2_ },
        { "_ZN4FMOD14ChannelControl15set3DAttributesEPK11FMOD_VECTORS3_", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl15set3DAttributesEPK11FMOD_VECTORS3_ },
        { "_ZN4FMOD14ChannelControl4stopEv", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl4stopEv },
        { "_ZN4FMOD14ChannelControl7getModeEPj", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl7getModeEPj },
        { "_ZN4FMOD14ChannelControl7setModeEj", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl7setModeEj },
        { "_ZN4FMOD14ChannelControl8getPitchEPf", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl8getPitchEPf },
        { "_ZN4FMOD14ChannelControl8setPitchEf", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl8setPitchEf },
        { "_ZN4FMOD14ChannelControl9getVolumeEPf", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl9getVolumeEPf },
        { "_ZN4FMOD14ChannelControl9isPlayingEPb", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl9isPlayingEPb },
        { "_ZN4FMOD14ChannelControl9setPausedEb", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl9setPausedEb },
        { "_ZN4FMOD14ChannelControl9setVolumeEf", (uintptr_t)&fmod_sym__ZN4FMOD14ChannelControl9setVolumeEf },
        { "_ZN4FMOD5Sound11setUserDataEPv", (uintptr_t)&fmod_sym__ZN4FMOD5Sound11setUserDataEPv },
        { "_ZN4FMOD5Sound15getSystemObjectEPPNS_6SystemE", (uintptr_t)&fmod_sym__ZN4FMOD5Sound15getSystemObjectEPPNS_6SystemE },
        { "_ZN4FMOD5Sound7releaseEv", (uintptr_t)&fmod_sym__ZN4FMOD5Sound7releaseEv },
        { "_ZN4FMOD6Studio13EventInstance11setCallbackEPF11FMOD_RESULTjP25FMOD_STUDIO_EVENTINSTANCEPvEj", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance11setCallbackEPF11FMOD_RESULTjP25FMOD_STUDIO_EVENTINSTANCEPvEj },
        { "_ZN4FMOD6Studio13EventInstance11setUserDataEPv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance11setUserDataEPv },
        { "_ZN4FMOD6Studio13EventInstance14setReverbLevelEif", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance14setReverbLevelEif },
        { "_ZN4FMOD6Studio13EventInstance15set3DAttributesEPK18FMOD_3D_ATTRIBUTES", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance15set3DAttributesEPK18FMOD_3D_ATTRIBUTES },
        { "_ZN4FMOD6Studio13EventInstance15setListenerMaskEj", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance15setListenerMaskEj },
        { "_ZN4FMOD6Studio13EventInstance16setParameterByIDE24FMOD_STUDIO_PARAMETER_IDfb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance16setParameterByIDE24FMOD_STUDIO_PARAMETER_IDfb },
        { "_ZN4FMOD6Studio13EventInstance18setParameterByNameEPKcfb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance18setParameterByNameEPKcfb },
        { "_ZN4FMOD6Studio13EventInstance19setTimelinePositionEi", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance19setTimelinePositionEi },
        { "_ZN4FMOD6Studio13EventInstance25setParameterByIDWithLabelE24FMOD_STUDIO_PARAMETER_IDPKcb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance25setParameterByIDWithLabelE24FMOD_STUDIO_PARAMETER_IDPKcb },
        { "_ZN4FMOD6Studio13EventInstance27setParameterByNameWithLabelEPKcS3_b", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance27setParameterByNameWithLabelEPKcS3_b },
        { "_ZN4FMOD6Studio13EventInstance4stopE21FMOD_STUDIO_STOP_MODE", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance4stopE21FMOD_STUDIO_STOP_MODE },
        { "_ZN4FMOD6Studio13EventInstance5startEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance5startEv },
        { "_ZN4FMOD6Studio13EventInstance6keyOffEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance6keyOffEv },
        { "_ZN4FMOD6Studio13EventInstance7releaseEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance7releaseEv },
        { "_ZN4FMOD6Studio13EventInstance8setPitchEf", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance8setPitchEf },
        { "_ZN4FMOD6Studio13EventInstance9setPausedEb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance9setPausedEb },
        { "_ZN4FMOD6Studio13EventInstance9setVolumeEf", (uintptr_t)&fmod_sym__ZN4FMOD6Studio13EventInstance9setVolumeEf },
        { "_ZN4FMOD6Studio16EventDescription14loadSampleDataEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio16EventDescription14loadSampleDataEv },
        { "_ZN4FMOD6Studio16EventDescription16unloadSampleDataEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio16EventDescription16unloadSampleDataEv },
        { "_ZN4FMOD6Studio16EventDescription19releaseAllInstancesEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio16EventDescription19releaseAllInstancesEv },
        { "_ZN4FMOD6Studio3Bus13stopAllEventsE21FMOD_STUDIO_STOP_MODE", (uintptr_t)&fmod_sym__ZN4FMOD6Studio3Bus13stopAllEventsE21FMOD_STUDIO_STOP_MODE },
        { "_ZN4FMOD6Studio3Bus7setMuteEb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio3Bus7setMuteEb },
        { "_ZN4FMOD6Studio3Bus9setPausedEb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio3Bus9setPausedEb },
        { "_ZN4FMOD6Studio3Bus9setVolumeEf", (uintptr_t)&fmod_sym__ZN4FMOD6Studio3Bus9setVolumeEf },
        { "_ZN4FMOD6Studio3VCA9setVolumeEf", (uintptr_t)&fmod_sym__ZN4FMOD6Studio3VCA9setVolumeEf },
        { "_ZN4FMOD6Studio4Bank14loadSampleDataEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio4Bank14loadSampleDataEv },
        { "_ZN4FMOD6Studio4Bank16unloadSampleDataEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio4Bank16unloadSampleDataEv },
        { "_ZN4FMOD6Studio4Bank6unloadEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio4Bank6unloadEv },
        { "_ZN4FMOD6Studio6System10initializeEijjPv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System10initializeEijjPv },
        { "_ZN4FMOD6Studio6System12loadBankFileEPKcjPPNS0_4BankE", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System12loadBankFileEPKcjPPNS0_4BankE },
        { "_ZN4FMOD6Studio6System15setNumListenersEi", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System15setNumListenersEi },
        { "_ZN4FMOD6Studio6System16setParameterByIDE24FMOD_STUDIO_PARAMETER_IDfb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System16setParameterByIDE24FMOD_STUDIO_PARAMETER_IDfb },
        { "_ZN4FMOD6Studio6System17getListenerWeightEiPf", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System17getListenerWeightEiPf },
        { "_ZN4FMOD6Studio6System17setListenerWeightEif", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System17setListenerWeightEif },
        { "_ZN4FMOD6Studio6System18flushSampleLoadingEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System18flushSampleLoadingEv },
        { "_ZN4FMOD6Studio6System18setParameterByNameEPKcfb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System18setParameterByNameEPKcfb },
        { "_ZN4FMOD6Studio6System21setListenerAttributesEiPK18FMOD_3D_ATTRIBUTESPK11FMOD_VECTOR", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System21setListenerAttributesEiPK18FMOD_3D_ATTRIBUTESPK11FMOD_VECTOR },
        { "_ZN4FMOD6Studio6System25setParameterByIDWithLabelE24FMOD_STUDIO_PARAMETER_IDPKcb", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System25setParameterByIDWithLabelE24FMOD_STUDIO_PARAMETER_IDPKcb },
        { "_ZN4FMOD6Studio6System27setParameterByNameWithLabelEPKcS3_b", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System27setParameterByNameWithLabelEPKcS3_b },
        { "_ZN4FMOD6Studio6System6createEPPS1_j", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System6createEPPS1_j },
        { "_ZN4FMOD6Studio6System6updateEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System6updateEv },
        { "_ZN4FMOD6Studio6System7releaseEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System7releaseEv },
        { "_ZN4FMOD6Studio6System9unloadAllEv", (uintptr_t)&fmod_sym__ZN4FMOD6Studio6System9unloadAllEv },
        { "_ZN4FMOD6System10loadPluginEPKcPjj", (uintptr_t)&fmod_sym__ZN4FMOD6System10loadPluginEPKcPjj },
        { "_ZN4FMOD6System11createSoundEPKcjP22FMOD_CREATESOUNDEXINFOPPNS_5SoundE", (uintptr_t)&fmod_sym__ZN4FMOD6System11createSoundEPKcjP22FMOD_CREATESOUNDEXINFOPPNS_5SoundE },
        { "_ZN4FMOD6System11mixerResumeEv", (uintptr_t)&fmod_sym__ZN4FMOD6System11mixerResumeEv },
        { "_ZN4FMOD6System12getFileUsageEPxS1_S1_", (uintptr_t)&fmod_sym__ZN4FMOD6System12getFileUsageEPxS1_S1_ },
        { "_ZN4FMOD6System12mixerSuspendEv", (uintptr_t)&fmod_sym__ZN4FMOD6System12mixerSuspendEv },
        { "_ZN4FMOD6System12unloadPluginEj", (uintptr_t)&fmod_sym__ZN4FMOD6System12unloadPluginEj },
        { "_ZN4FMOD6System13getDriverInfoEiPciP9FMOD_GUIDPiP16FMOD_SPEAKERMODES4_", (uintptr_t)&fmod_sym__ZN4FMOD6System13getDriverInfoEiPciP9FMOD_GUIDPiP16FMOD_SPEAKERMODES4_ },
        { "_ZN4FMOD6System13getNumDriversEPi", (uintptr_t)&fmod_sym__ZN4FMOD6System13getNumDriversEPi },
        { "_ZN4FMOD6System13set3DSettingsEfff", (uintptr_t)&fmod_sym__ZN4FMOD6System13set3DSettingsEfff },
        { "_ZN4FMOD6System13setFileSystemEPF11FMOD_RESULTPKcPjPPvS5_EPFS1_S5_S5_EPFS1_S5_S5_jS4_S5_EPFS1_S5_jS5_EPFS1_P18FMOD_ASYNCREADINFOS5_ESI_i", (uintptr_t)&fmod_sym__ZN4FMOD6System13setFileSystemEPF11FMOD_RESULTPKcPjPPvS5_EPFS1_S5_S5_EPFS1_S5_S5_jS4_S5_EPFS1_S5_jS5_EPFS1_P18FMOD_ASYNCREADINFOS5_ESI_i },
        { "_ZN4FMOD6System14registerOutputEPK23FMOD_OUTPUT_DESCRIPTIONPj", (uintptr_t)&fmod_sym__ZN4FMOD6System14registerOutputEPK23FMOD_OUTPUT_DESCRIPTIONPj },
        { "_ZN4FMOD6System16getDSPBufferSizeEPjPi", (uintptr_t)&fmod_sym__ZN4FMOD6System16getDSPBufferSizeEPjPi },
        { "_ZN4FMOD6System16setDSPBufferSizeEji", (uintptr_t)&fmod_sym__ZN4FMOD6System16setDSPBufferSizeEji },
        { "_ZN4FMOD6System17getSoftwareFormatEPiP16FMOD_SPEAKERMODES1_", (uintptr_t)&fmod_sym__ZN4FMOD6System17getSoftwareFormatEPiP16FMOD_SPEAKERMODES1_ },
        { "_ZN4FMOD6System17setOutputByPluginEj", (uintptr_t)&fmod_sym__ZN4FMOD6System17setOutputByPluginEj },
        { "_ZN4FMOD6System17setSoftwareFormatEi16FMOD_SPEAKERMODEi", (uintptr_t)&fmod_sym__ZN4FMOD6System17setSoftwareFormatEi16FMOD_SPEAKERMODEi },
        { "_ZN4FMOD6System19getAdvancedSettingsEP21FMOD_ADVANCEDSETTINGS", (uintptr_t)&fmod_sym__ZN4FMOD6System19getAdvancedSettingsEP21FMOD_ADVANCEDSETTINGS },
        { "_ZN4FMOD6System19setAdvancedSettingsEP21FMOD_ADVANCEDSETTINGS", (uintptr_t)&fmod_sym__ZN4FMOD6System19setAdvancedSettingsEP21FMOD_ADVANCEDSETTINGS },
        { "_ZN4FMOD6System19setSoftwareChannelsEi", (uintptr_t)&fmod_sym__ZN4FMOD6System19setSoftwareChannelsEi },
        { "_ZN4FMOD6System9getDriverEPi", (uintptr_t)&fmod_sym__ZN4FMOD6System9getDriverEPi },
        { "_ZN4FMOD6System9playSoundEPNS_5SoundEPNS_12ChannelGroupEbPPNS_7ChannelE", (uintptr_t)&fmod_sym__ZN4FMOD6System9playSoundEPNS_5SoundEPNS_12ChannelGroupEbPPNS_7ChannelE },
        { "_ZN4FMOD6System9setDriverEi", (uintptr_t)&fmod_sym__ZN4FMOD6System9setDriverEi },
        { "_ZNK4FMOD6Studio13EventInstance11getUserDataEPPv", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance11getUserDataEPPv },
        { "_ZNK4FMOD6Studio13EventInstance14getReverbLevelEiPf", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance14getReverbLevelEiPf },
        { "_ZNK4FMOD6Studio13EventInstance15get3DAttributesEP18FMOD_3D_ATTRIBUTES", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance15get3DAttributesEP18FMOD_3D_ATTRIBUTES },
        { "_ZNK4FMOD6Studio13EventInstance15getChannelGroupEPPNS_12ChannelGroupE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance15getChannelGroupEPPNS_12ChannelGroupE },
        { "_ZNK4FMOD6Studio13EventInstance15getListenerMaskEPj", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance15getListenerMaskEPj },
        { "_ZNK4FMOD6Studio13EventInstance16getParameterByIDE24FMOD_STUDIO_PARAMETER_IDPfS3_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance16getParameterByIDE24FMOD_STUDIO_PARAMETER_IDPfS3_ },
        { "_ZNK4FMOD6Studio13EventInstance16getPlaybackStateEP26FMOD_STUDIO_PLAYBACK_STATE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance16getPlaybackStateEP26FMOD_STUDIO_PLAYBACK_STATE },
        { "_ZNK4FMOD6Studio13EventInstance18getParameterByNameEPKcPfS4_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance18getParameterByNameEPKcPfS4_ },
        { "_ZNK4FMOD6Studio13EventInstance19getTimelinePositionEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance19getTimelinePositionEPi },
        { "_ZNK4FMOD6Studio13EventInstance7isValidEv", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance7isValidEv },
        { "_ZNK4FMOD6Studio13EventInstance8getPitchEPfS2_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance8getPitchEPfS2_ },
        { "_ZNK4FMOD6Studio13EventInstance9getPausedEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance9getPausedEPb },
        { "_ZNK4FMOD6Studio13EventInstance9getVolumeEPfS2_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance9getVolumeEPfS2_ },
        { "_ZNK4FMOD6Studio13EventInstance9isVirtualEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio13EventInstance9isVirtualEPb },
        { "_ZNK4FMOD6Studio16EventDescription10isSnapshotEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription10isSnapshotEPb },
        { "_ZNK4FMOD6Studio16EventDescription12getSoundSizeEPf", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription12getSoundSizeEPf },
        { "_ZNK4FMOD6Studio16EventDescription14createInstanceEPPNS0_13EventInstanceE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription14createInstanceEPPNS0_13EventInstanceE },
        { "_ZNK4FMOD6Studio16EventDescription15getInstanceListEPPNS0_13EventInstanceEiPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription15getInstanceListEPPNS0_13EventInstanceEiPi },
        { "_ZNK4FMOD6Studio16EventDescription15getUserPropertyEPKcP25FMOD_STUDIO_USER_PROPERTY", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription15getUserPropertyEPKcP25FMOD_STUDIO_USER_PROPERTY },
        { "_ZNK4FMOD6Studio16EventDescription15hasSustainPointEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription15hasSustainPointEPb },
        { "_ZNK4FMOD6Studio16EventDescription16getInstanceCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription16getInstanceCountEPi },
        { "_ZNK4FMOD6Studio16EventDescription17getMinMaxDistanceEPfS2_b", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription17getMinMaxDistanceEPfS2_b },
        { "_ZNK4FMOD6Studio16EventDescription20getUserPropertyCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription20getUserPropertyCountEPi },
        { "_ZNK4FMOD6Studio16EventDescription21getParameterLabelByIDE24FMOD_STUDIO_PARAMETER_IDiPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription21getParameterLabelByIDE24FMOD_STUDIO_PARAMETER_IDiPciPi },
        { "_ZNK4FMOD6Studio16EventDescription21getSampleLoadingStateEP25FMOD_STUDIO_LOADING_STATE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription21getSampleLoadingStateEP25FMOD_STUDIO_LOADING_STATE },
        { "_ZNK4FMOD6Studio16EventDescription22getUserPropertyByIndexEiP25FMOD_STUDIO_USER_PROPERTY", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription22getUserPropertyByIndexEiP25FMOD_STUDIO_USER_PROPERTY },
        { "_ZNK4FMOD6Studio16EventDescription23getParameterLabelByNameEPKciPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription23getParameterLabelByNameEPKciPciPi },
        { "_ZNK4FMOD6Studio16EventDescription24getParameterLabelByIndexEiiPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription24getParameterLabelByIndexEiiPciPi },
        { "_ZNK4FMOD6Studio16EventDescription27getParameterDescriptionByIDE24FMOD_STUDIO_PARAMETER_IDP33FMOD_STUDIO_PARAMETER_DESCRIPTION", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription27getParameterDescriptionByIDE24FMOD_STUDIO_PARAMETER_IDP33FMOD_STUDIO_PARAMETER_DESCRIPTION },
        { "_ZNK4FMOD6Studio16EventDescription28getParameterDescriptionCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription28getParameterDescriptionCountEPi },
        { "_ZNK4FMOD6Studio16EventDescription29getParameterDescriptionByNameEPKcP33FMOD_STUDIO_PARAMETER_DESCRIPTION", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription29getParameterDescriptionByNameEPKcP33FMOD_STUDIO_PARAMETER_DESCRIPTION },
        { "_ZNK4FMOD6Studio16EventDescription30getParameterDescriptionByIndexEiP33FMOD_STUDIO_PARAMETER_DESCRIPTION", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription30getParameterDescriptionByIndexEiP33FMOD_STUDIO_PARAMETER_DESCRIPTION },
        { "_ZNK4FMOD6Studio16EventDescription4is3DEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription4is3DEPb },
        { "_ZNK4FMOD6Studio16EventDescription5getIDEP9FMOD_GUID", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription5getIDEP9FMOD_GUID },
        { "_ZNK4FMOD6Studio16EventDescription7getPathEPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription7getPathEPciPi },
        { "_ZNK4FMOD6Studio16EventDescription7isValidEv", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription7isValidEv },
        { "_ZNK4FMOD6Studio16EventDescription8isStreamEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription8isStreamEPb },
        { "_ZNK4FMOD6Studio16EventDescription9getLengthEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription9getLengthEPi },
        { "_ZNK4FMOD6Studio16EventDescription9isOneshotEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio16EventDescription9isOneshotEPb },
        { "_ZNK4FMOD6Studio3Bus5getIDEP9FMOD_GUID", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3Bus5getIDEP9FMOD_GUID },
        { "_ZNK4FMOD6Studio3Bus7getMuteEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3Bus7getMuteEPb },
        { "_ZNK4FMOD6Studio3Bus7getPathEPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3Bus7getPathEPciPi },
        { "_ZNK4FMOD6Studio3Bus7isValidEv", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3Bus7isValidEv },
        { "_ZNK4FMOD6Studio3Bus9getPausedEPb", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3Bus9getPausedEPb },
        { "_ZNK4FMOD6Studio3Bus9getVolumeEPfS2_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3Bus9getVolumeEPfS2_ },
        { "_ZNK4FMOD6Studio3VCA5getIDEP9FMOD_GUID", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3VCA5getIDEP9FMOD_GUID },
        { "_ZNK4FMOD6Studio3VCA7getPathEPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3VCA7getPathEPciPi },
        { "_ZNK4FMOD6Studio3VCA7isValidEv", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3VCA7isValidEv },
        { "_ZNK4FMOD6Studio3VCA9getVolumeEPfS2_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio3VCA9getVolumeEPfS2_ },
        { "_ZNK4FMOD6Studio4Bank10getBusListEPPNS0_3BusEiPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank10getBusListEPPNS0_3BusEiPi },
        { "_ZNK4FMOD6Studio4Bank10getVCAListEPPNS0_3VCAEiPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank10getVCAListEPPNS0_3VCAEiPi },
        { "_ZNK4FMOD6Studio4Bank11getBusCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank11getBusCountEPi },
        { "_ZNK4FMOD6Studio4Bank11getVCACountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank11getVCACountEPi },
        { "_ZNK4FMOD6Studio4Bank12getEventListEPPNS0_16EventDescriptionEiPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank12getEventListEPPNS0_16EventDescriptionEiPi },
        { "_ZNK4FMOD6Studio4Bank13getEventCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank13getEventCountEPi },
        { "_ZNK4FMOD6Studio4Bank14getStringCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank14getStringCountEPi },
        { "_ZNK4FMOD6Studio4Bank15getLoadingStateEP25FMOD_STUDIO_LOADING_STATE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank15getLoadingStateEP25FMOD_STUDIO_LOADING_STATE },
        { "_ZNK4FMOD6Studio4Bank21getSampleLoadingStateEP25FMOD_STUDIO_LOADING_STATE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank21getSampleLoadingStateEP25FMOD_STUDIO_LOADING_STATE },
        { "_ZNK4FMOD6Studio4Bank5getIDEP9FMOD_GUID", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank5getIDEP9FMOD_GUID },
        { "_ZNK4FMOD6Studio4Bank7getPathEPciPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank7getPathEPciPi },
        { "_ZNK4FMOD6Studio4Bank7isValidEv", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio4Bank7isValidEv },
        { "_ZNK4FMOD6Studio6System11getCPUUsageEP21FMOD_STUDIO_CPU_USAGEP14FMOD_CPU_USAGE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System11getCPUUsageEP21FMOD_STUDIO_CPU_USAGEP14FMOD_CPU_USAGE },
        { "_ZNK4FMOD6Studio6System12getSoundInfoEPKcP22FMOD_STUDIO_SOUND_INFO", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System12getSoundInfoEPKcP22FMOD_STUDIO_SOUND_INFO },
        { "_ZNK4FMOD6Studio6System13getCoreSystemEPPNS_6SystemE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System13getCoreSystemEPPNS_6SystemE },
        { "_ZNK4FMOD6Studio6System16getParameterByIDE24FMOD_STUDIO_PARAMETER_IDPfS3_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System16getParameterByIDE24FMOD_STUDIO_PARAMETER_IDPfS3_ },
        { "_ZNK4FMOD6Studio6System18getParameterByNameEPKcPfS4_", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System18getParameterByNameEPKcPfS4_ },
        { "_ZNK4FMOD6Studio6System21getListenerAttributesEiP18FMOD_3D_ATTRIBUTESP11FMOD_VECTOR", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System21getListenerAttributesEiP18FMOD_3D_ATTRIBUTESP11FMOD_VECTOR },
        { "_ZNK4FMOD6Studio6System27getParameterDescriptionByIDE24FMOD_STUDIO_PARAMETER_IDP33FMOD_STUDIO_PARAMETER_DESCRIPTION", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System27getParameterDescriptionByIDE24FMOD_STUDIO_PARAMETER_IDP33FMOD_STUDIO_PARAMETER_DESCRIPTION },
        { "_ZNK4FMOD6Studio6System27getParameterDescriptionListEP33FMOD_STUDIO_PARAMETER_DESCRIPTIONiPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System27getParameterDescriptionListEP33FMOD_STUDIO_PARAMETER_DESCRIPTIONiPi },
        { "_ZNK4FMOD6Studio6System28getParameterDescriptionCountEPi", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System28getParameterDescriptionCountEPi },
        { "_ZNK4FMOD6Studio6System29getParameterDescriptionByNameEPKcP33FMOD_STUDIO_PARAMETER_DESCRIPTION", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System29getParameterDescriptionByNameEPKcP33FMOD_STUDIO_PARAMETER_DESCRIPTION },
        { "_ZNK4FMOD6Studio6System6getBusEPKcPPNS0_3BusE", (uintptr_t)&fmod_sym__ZNK4FMOD6Studio6System6getBusEPKcPPNS0_3BusE },
        { "_ZNSt8bad_castD1Ev", (uintptr_t)&_ZNSt8bad_castD1Ev },
        { "_ZNSt9exceptionD2Ev", (uintptr_t)&_ZNSt9exceptionD2Ev },
        { "_ZTISt8bad_cast", (uintptr_t)&_ZTISt8bad_cast },
        { "_ZTISt9exception", (uintptr_t)&_ZTISt9exception },
        { "__aeabi_dadd", (uintptr_t)&__aeabi_dadd },
        { "__aeabi_dcmpgt", (uintptr_t)&__aeabi_dcmpgt },
        { "__aeabi_dcmplt", (uintptr_t)&__aeabi_dcmplt },
        { "__aeabi_ddiv", (uintptr_t)&__aeabi_ddiv },
        { "__aeabi_dmul", (uintptr_t)&__aeabi_dmul },
        { "__aeabi_i2d", (uintptr_t)&__aeabi_i2d },
        { "__aeabi_memclr", (uintptr_t)&__aeabi_memclr },
        { "__aeabi_memmove", (uintptr_t)&__aeabi_memmove },
        { "__aeabi_memset", (uintptr_t)&__aeabi_memset },
        { "__aeabi_memset4", (uintptr_t)&__aeabi_memset4 },
        { "__aeabi_memset8", (uintptr_t)&__aeabi_memset8 },
        { "__aeabi_ui2d", (uintptr_t)&__aeabi_ui2d },
        { "__aeabi_unwind_cpp_pr0", (uintptr_t)&__aeabi_unwind_cpp_pr0 },
        { "__aeabi_unwind_cpp_pr1", (uintptr_t)&__aeabi_unwind_cpp_pr1 },
        { "__cxa_allocate_exception", (uintptr_t)&__cxa_allocate_exception },
        { "__cxa_atexit", (uintptr_t)&__cxa_atexit },
        { "__cxa_begin_catch", (uintptr_t)&__cxa_begin_catch },
        { "__cxa_call_unexpected", (uintptr_t)&__cxa_call_unexpected },
        { "__cxa_end_catch", (uintptr_t)&__cxa_end_catch },
        { "__cxa_finalize", (uintptr_t)&__cxa_finalize },
        { "__cxa_free_exception", (uintptr_t)&__cxa_free_exception },
        { "__cxa_rethrow", (uintptr_t)&__cxa_rethrow },
        { "__cxa_throw", (uintptr_t)&__cxa_throw },
        { "__gnu_basename", (uintptr_t)&fmod_sym___gnu_basename },
        { "__gnu_ldivmod_helper", (uintptr_t)&__gnu_ldivmod_helper },
        { "__gnu_unwind_frame", (uintptr_t)&__gnu_unwind_frame },
        { "__gxx_personality_v0", (uintptr_t)&__gxx_personality_v0 },
        { "__srget", (uintptr_t)&__srget },
        { "__stack_chk_guard", (uintptr_t)&__stack_chk_guard },
        { "__swbuf", (uintptr_t)&__swbuf },
        { "_vshKernelSearchModuleByName", (uintptr_t)&fmod_sym__vshKernelSearchModuleByName },
        { "adler32", (uintptr_t)&adler32 },
        { "arc4random", (uintptr_t)&arc4random },
        { "atol", (uintptr_t)&atol },
        { "atoll", (uintptr_t)&atoll },
        { "basename", (uintptr_t)&fmod_sym_basename },
        { "bsearch", (uintptr_t)&bsearch },
        { "btowc", (uintptr_t)&btowc },
        { "deflateInit_", (uintptr_t)&deflateInit_ },
        { "deflateReset", (uintptr_t)&deflateReset },
        { "difftime", (uintptr_t)&difftime },
        { "dup", (uintptr_t)&dup },
        { "fgetc", (uintptr_t)&fgetc },
        { "fminf", (uintptr_t)&fminf },
        { "freelocale", (uintptr_t)&freelocale },
        { "frexp", (uintptr_t)&frexp },
        { "frexpf", (uintptr_t)&frexpf },
        { "fsync", (uintptr_t)&fsync },
        { "fwide", (uintptr_t)&fwide },
        { "gethostbyaddr", (uintptr_t)&gethostbyaddr },
        { "gethostbyname", (uintptr_t)&gethostbyname },
        { "gethostname", (uintptr_t)&gethostname },
        { "getpeername", (uintptr_t)&getpeername },
        { "getservbyname", (uintptr_t)&getservbyname },
        { "getsockopt", (uintptr_t)&getsockopt },
        { "getwc", (uintptr_t)&getwc },
        { "gmtime", (uintptr_t)&gmtime },
        { "gzclose", (uintptr_t)&gzclose },
        { "gzgets", (uintptr_t)&gzgets },
        { "gzopen", (uintptr_t)&gzopen },
        { "inet_aton", (uintptr_t)&inet_aton },
        { "inet_ntoa", (uintptr_t)&inet_ntoa },
        { "inet_ntop", (uintptr_t)&inet_ntop },
        { "inet_pton", (uintptr_t)&inet_pton },
        { "inflateInit_", (uintptr_t)&inflateInit_ },
        { "inflateReset2", (uintptr_t)&inflateReset2 },
        { "isalnum", (uintptr_t)&isalnum },
        { "isblank", (uintptr_t)&isblank },
        { "iscntrl", (uintptr_t)&iscntrl },
        { "isgraph", (uintptr_t)&isgraph },
        { "islower", (uintptr_t)&islower },
        { "isprint", (uintptr_t)&isprint },
        { "ispunct", (uintptr_t)&ispunct },
        { "isupper", (uintptr_t)&isupper },
        { "iswalpha", (uintptr_t)&iswalpha },
        { "iswcntrl", (uintptr_t)&iswcntrl },
        { "iswctype", (uintptr_t)&iswctype },
        { "iswdigit", (uintptr_t)&iswdigit },
        { "iswlower", (uintptr_t)&iswlower },
        { "iswprint", (uintptr_t)&iswprint },
        { "iswpunct", (uintptr_t)&iswpunct },
        { "iswspace", (uintptr_t)&iswspace },
        { "iswupper", (uintptr_t)&iswupper },
        { "iswxdigit", (uintptr_t)&iswxdigit },
        { "kuKernelAllocMemBlock", (uintptr_t)&fmod_sym_kuKernelAllocMemBlock },
        { "kuKernelFlushCaches", (uintptr_t)&fmod_sym_kuKernelFlushCaches },
        { "kuKernelMemProtect", (uintptr_t)&fmod_sym_kuKernelMemProtect },
        { "localeconv", (uintptr_t)&localeconv },
        { "localtime", (uintptr_t)&localtime },
        { "lrand48", (uintptr_t)&lrand48 },
        { "lrint", (uintptr_t)&lrint },
        { "lround", (uintptr_t)&lround },
        { "lroundf", (uintptr_t)&lroundf },
        { "lseek", (uintptr_t)&lseek },
        { "mbrlen", (uintptr_t)&mbrlen },
        { "mbrtowc", (uintptr_t)&mbrtowc },
        { "mbsnrtowcs", (uintptr_t)&mbsnrtowcs },
        { "mbsrtowcs", (uintptr_t)&mbsrtowcs },
        { "mbstowcs", (uintptr_t)&mbstowcs },
        { "mbtowc", (uintptr_t)&mbtowc },
        { "memmem", (uintptr_t)&fmod_sym_memmem },
        { "memrchr", (uintptr_t)&fmod_sym_memrchr },
        { "mktemp", (uintptr_t)&mktemp },
        { "mktime", (uintptr_t)&mktime },
        { "newlocale", (uintptr_t)&newlocale },
        { "perror", (uintptr_t)&perror },
        { "pthread_attr_destroy", (uintptr_t)&fmod_sym_pthread_attr_destroy },
        { "pthread_attr_init", (uintptr_t)&fmod_sym_pthread_attr_init },
        { "pthread_attr_setdetachstate", (uintptr_t)&fmod_sym_pthread_attr_setdetachstate },
        { "pthread_attr_setstacksize", (uintptr_t)&fmod_sym_pthread_attr_setstacksize },
        { "pthread_cond_broadcast", (uintptr_t)&fmod_sym_pthread_cond_broadcast },
        { "pthread_cond_destroy", (uintptr_t)&fmod_sym_pthread_cond_destroy },
        { "pthread_cond_init", (uintptr_t)&fmod_sym_pthread_cond_init },
        { "pthread_cond_signal", (uintptr_t)&fmod_sym_pthread_cond_signal },
        { "pthread_cond_timedwait", (uintptr_t)&fmod_sym_pthread_cond_timedwait },
        { "pthread_cond_wait", (uintptr_t)&fmod_sym_pthread_cond_wait },
        { "pthread_condattr_destroy", (uintptr_t)&fmod_sym_pthread_condattr_destroy },
        { "pthread_condattr_init", (uintptr_t)&fmod_sym_pthread_condattr_init },
        { "pthread_detach", (uintptr_t)&fmod_sym_pthread_detach },
        { "pthread_equal", (uintptr_t)&fmod_sym_pthread_equal },
        { "pthread_exit", (uintptr_t)&fmod_sym_pthread_exit },
        { "pthread_getschedparam", (uintptr_t)&fmod_sym_pthread_getschedparam },
        { "pthread_getspecific", (uintptr_t)&fmod_sym_pthread_getspecific },
        { "pthread_key_create", (uintptr_t)&fmod_sym_pthread_key_create },
        { "pthread_key_delete", (uintptr_t)&fmod_sym_pthread_key_delete },
        { "pthread_kill", (uintptr_t)&fmod_sym_pthread_kill },
        { "pthread_mutexattr_destroy", (uintptr_t)&fmod_sym_pthread_mutexattr_destroy },
        { "pthread_mutexattr_gettype", (uintptr_t)&fmod_sym_pthread_mutexattr_gettype },
        { "pthread_mutexattr_init", (uintptr_t)&fmod_sym_pthread_mutexattr_init },
        { "pthread_mutexattr_settype", (uintptr_t)&fmod_sym_pthread_mutexattr_settype },
        { "pthread_setschedparam", (uintptr_t)&fmod_sym_pthread_setschedparam },
        { "pthread_setspecific", (uintptr_t)&fmod_sym_pthread_setspecific },
        { "putc", (uintptr_t)&putc },
        { "putchar", (uintptr_t)&putchar },
        { "puts", (uintptr_t)&puts },
        { "putwc", (uintptr_t)&putwc },
        { "readdir_r", (uintptr_t)&fmod_sym_readdir_r },
        { "realpath", (uintptr_t)&realpath },
        { "recvmsg", (uintptr_t)&recvmsg },
        { "remove", (uintptr_t)&remove },
        { "sbrk", (uintptr_t)&sbrk },
        { "scalbn", (uintptr_t)&scalbn },
        { "scalbnf", (uintptr_t)&scalbnf },
        { "sceClibAbort", (uintptr_t)&fmod_sym_sceClibAbort },
        { "sceClibMemcpy", (uintptr_t)&fmod_sym_sceClibMemcpy },
        { "sceClibMemset", (uintptr_t)&fmod_sym_sceClibMemset },
        { "sceClibSnprintf", (uintptr_t)&fmod_sym_sceClibSnprintf },
        { "sceClibVsnprintf", (uintptr_t)&fmod_sym_sceClibVsnprintf },
        { "sceIoGetstat", (uintptr_t)&fmod_sym_sceIoGetstat },
        { "sceIoLseek", (uintptr_t)&fmod_sym_sceIoLseek },
        { "sceIoRead", (uintptr_t)&fmod_sym_sceIoRead },
        { "sceKernelAllocMemBlock", (uintptr_t)&fmod_sym_sceKernelAllocMemBlock },
        { "sceKernelCreateLwMutex", (uintptr_t)&fmod_sym_sceKernelCreateLwMutex },
        { "sceKernelCreateSema", (uintptr_t)&fmod_sym_sceKernelCreateSema },
        { "sceKernelDeleteSema", (uintptr_t)&fmod_sym_sceKernelDeleteSema },
        { "sceKernelFreeMemBlock", (uintptr_t)&fmod_sym_sceKernelFreeMemBlock },
        { "sceKernelGetMemBlockBase", (uintptr_t)&fmod_sym_sceKernelGetMemBlockBase },
        { "sceKernelGetProcessTimeLow", (uintptr_t)&fmod_sym_sceKernelGetProcessTimeLow },
        { "sceKernelGetProcessTimeWide", (uintptr_t)&fmod_sym_sceKernelGetProcessTimeWide },
        { "sceKernelGetSemaInfo", (uintptr_t)&fmod_sym_sceKernelGetSemaInfo },
        { "sceKernelLockLwMutex", (uintptr_t)&fmod_sym_sceKernelLockLwMutex },
        { "sceKernelSignalSema", (uintptr_t)&fmod_sym_sceKernelSignalSema },
        { "sceKernelUnlockLwMutex", (uintptr_t)&fmod_sym_sceKernelUnlockLwMutex },
        { "sceKernelWaitSema", (uintptr_t)&fmod_sym_sceKernelWaitSema },
        { "sceRtcGetCurrentTick", (uintptr_t)&fmod_sym_sceRtcGetCurrentTick },
        { "sched_get_priority_max", (uintptr_t)&sched_get_priority_max },
        { "sched_get_priority_min", (uintptr_t)&sched_get_priority_min },
        { "sched_yield", (uintptr_t)&sched_yield },
        { "select", (uintptr_t)&select },
        { "sendmsg", (uintptr_t)&sendmsg },
        { "setvbuf", (uintptr_t)&setvbuf },
        { "shutdown", (uintptr_t)&shutdown },
        { "sincos", (uintptr_t)&fmod_sym_sincos },
        { "sincosf", (uintptr_t)&fmod_sym_sincosf },
        { "sinhf", (uintptr_t)&sinhf },
        { "sleep", (uintptr_t)&sleep },
        { "srand48", (uintptr_t)&srand48 },
        { "str_sha1sum", (uintptr_t)&fmod_sym_str_sha1sum },
        { "strcoll", (uintptr_t)&strcoll },
        { "strcspn", (uintptr_t)&strcspn },
        { "strlcat", (uintptr_t)&strlcat },
        { "strlcpy", (uintptr_t)&strlcpy },
        { "strpbrk", (uintptr_t)&strpbrk },
        { "strspn", (uintptr_t)&strspn },
        { "strtof", (uintptr_t)&strtof },
        { "strtoimax", (uintptr_t)&strtoimax },
        { "strtok", (uintptr_t)&strtok },
        { "strtold", (uintptr_t)&strtold },
        { "strtoll", (uintptr_t)&strtoll },
        { "strtoull", (uintptr_t)&strtoull },
        { "strtoumax", (uintptr_t)&strtoumax },
        { "strxfrm", (uintptr_t)&strxfrm },
        { "swprintf", (uintptr_t)&swprintf },
        { "system", (uintptr_t)&system },
        { "tmpfile", (uintptr_t)&tmpfile },
        { "tmpnam", (uintptr_t)&tmpnam },
        { "toupper", (uintptr_t)&toupper },
        { "towlower", (uintptr_t)&towlower },
        { "towupper", (uintptr_t)&towupper },
        { "truncate", (uintptr_t)&truncate },
        { "truncf", (uintptr_t)&truncf },
        { "ungetc", (uintptr_t)&ungetc },
        { "ungetwc", (uintptr_t)&ungetwc },
        { "uselocale", (uintptr_t)&uselocale },
        { "usleep", (uintptr_t)&usleep },
        { "utime", (uintptr_t)&utime },
        { "valloc", (uintptr_t)&valloc },
        { "vasprintf", (uintptr_t)&fmod_sym_vasprintf },
        { "vglGetProcAddress", (uintptr_t)&fmod_sym_vglGetProcAddress },
        { "vsprintf", (uintptr_t)&vsprintf },
        { "vsscanf", (uintptr_t)&vsscanf },
        { "vswprintf", (uintptr_t)&vswprintf },
        { "wcrtomb", (uintptr_t)&wcrtomb },
        { "wcscasecmp", (uintptr_t)&wcscasecmp },
        { "wcscoll", (uintptr_t)&wcscoll },
        { "wcsftime", (uintptr_t)&wcsftime },
        { "wcslcat", (uintptr_t)&wcslcat },
        { "wcslcpy", (uintptr_t)&wcslcpy },
        { "wcslen", (uintptr_t)&wcslen },
        { "wcsncasecmp", (uintptr_t)&wcsncasecmp },
        { "wcsncmp", (uintptr_t)&wcsncmp },
        { "wcsncpy", (uintptr_t)&wcsncpy },
        { "wcsnlen", (uintptr_t)&wcsnlen },
        { "wcsnrtombs", (uintptr_t)&wcsnrtombs },
        { "wcsstr", (uintptr_t)&wcsstr },
        { "wcstod", (uintptr_t)&wcstod },
        { "wcstof", (uintptr_t)&wcstof },
        { "wcstol", (uintptr_t)&wcstol },
        { "wcstoll", (uintptr_t)&wcstoll },
        { "wcstombs", (uintptr_t)&wcstombs },
        { "wcstoul", (uintptr_t)&wcstoul },
        { "wcstoull", (uintptr_t)&wcstoull },
        { "wcsxfrm", (uintptr_t)&wcsxfrm },
        { "wctob", (uintptr_t)&wctob },
        { "wctype", (uintptr_t)&wctype },
        { "wmemchr", (uintptr_t)&wmemchr },
        { "wmemcmp", (uintptr_t)&wmemcmp },
        { "wmemcpy", (uintptr_t)&wmemcpy },
        { "wmemmove", (uintptr_t)&wmemmove },
        { "wmemset", (uintptr_t)&wmemset },
};

size_t default_dynlib_size = sizeof(default_dynlib);

void *dlsym_soloader(void * handle, const char * symbol) {
    for (int i = 0; i < sizeof(default_dynlib) / sizeof(default_dynlib[0]); i++) {
        if (strcmp(symbol, default_dynlib[i].symbol) == 0) {
            return &default_dynlib[i].func;
        }
    }

    l_error("dlsym: Unknown symbol \"%s\".", symbol);
    return NULL;
}

void resolve_imports(so_module* mod) {
    __sF_fake[0] = *stdin;
    __sF_fake[1] = *stdout;
    __sF_fake[2] = *stderr;

    so_resolve(mod, default_dynlib, sizeof(default_dynlib), 0);
}