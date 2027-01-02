// dxt-scaler.cpp

#include "dxt-scaler.h"
#include <xconfig.h> // for ExQueryNonVolatileSetting


PDMN_SESSION g_DmSession;

HANDLE g_AvSetDisplayModeThreadHandle;
PETHREAD g_AvSetDisplayModeThreadObject;

ULONG g_TitleID = 0;
ULONG g_GameRegion = 0;
BOOL g_720pEnabled = false;
BOOL g_WidescreenEnabled = false;
ULONG g_AVEncoderType = 0;

titleConfigOptions g_defaultTitleConfig = {0, SCALER_DO_AUTOMATIC_SCALING, SCALER_DEFAULT_HOOK_AVSETDISPLAYMODE, SCALER_DEFAULT_HOOK_EXQUERYNONVOLATILESETTING, SCALER_DEFAULT_FORCE_WIDESCREEN_BY_EEPROM, SCALER_DEFAULT_THREAD_DELAY};

extern BOOL g_targetXbeHasBeenLoaded;
extern BOOL g_targetXbeBackgroundThreadStarted;
extern BOOL g_targetXbe_3_AvSetDisplayMode_Hooked;
extern BOOL g_targetXbe_24_ExQueryNonVolatileSetting_Hooked;

void Sleep(DWORD dwMilliseconds) {
    SleepEx(dwMilliseconds, FALSE);
}

DWORD SleepEx(DWORD dwMilliseconds, BOOL f) {
	LARGE_INTEGER li;
	NTSTATUS st;

	if (dwMilliseconds == -1) {
		li.LowPart = 0;
		li.HighPart = 0x80000000;
	}
	else {
		li.QuadPart = UInt32x32To64(dwMilliseconds, 10000);
		li.QuadPart *= -1;
	}

	do {
		st = KeDelayExecutionThread(UserMode, (BOOLEAN)f, &li);
	} while (f && STATUS_ALERTED == st);

	return st == STATUS_USER_APC ? WAIT_IO_COMPLETION : 0;
}

// This function replaces AvSetDisplayMode for hooked XBEs
unsigned long hookedAvSetDisplayMode(void* RegisterBase, unsigned long Step, unsigned long Mode, unsigned long Format, unsigned long Pitch, unsigned long FrameBuffer) {
	ULONG retVal = 0;
	UINT i = 0;
	
	// Lets just avoid that pesky 480p FPAR issue by forcing 480i 16x9 FPAR ;)
	if (Mode == 0x88110F01) {
		// Nope, not today
		Mode = 0x180F0D12;
	}

	// Call the real kernel function on behalf of the XBE
	retVal = AvSetDisplayMode(RegisterBase, Step, Mode, Format, Pitch, FrameBuffer);

#if SCALER_DO_AUTOMATIC_SCALING	

	if (retVal == 0) {
		// Proceed as normal
		Sleep(2);

		DoScaling(0);
	}
#endif // SCALER_DO_AUTOMATIC_SCALING
	
	return retVal;
}

NTSTATUS hookedExQueryNonVolatileSetting(ULONG valueIndex, ULONG* type, VOID* value, ULONG valueLength, ULONG* resultLength) {
	// Call the real function
	NTSTATUS ret = ExQueryNonVolatileSetting(valueIndex, type, value, valueLength, resultLength);
	
	// Was it a request for XC_VIDEO_FLAGS?
	if (valueIndex == XC_VIDEO_FLAGS) {
		// Force 480p to be disabled then!
		// off = 0x00070000
		// on =  0x000F0000
		*(DWORD*)value &= ~(1 << 19); // my head hurts
	}
	
	return ret;
}

VOID NTAPI DelayedScalingThread(PKSTART_ROUTINE startRoutine, PVOID startContext) {
	// startContext is actually a void pointer to a titleConfigOptions struct
	ULONG avpLastMode = 0;
	ULONG avpCurrentMode = 0;
	g_targetXbeBackgroundThreadStarted = true;
	
	UINT startupDelay = SCALER_DEFAULT_THREAD_DELAY;
	
	// Does this XBE have a specific delay?
	if (startContext != NULL && (*(titleConfigOptions*)startContext).scalingDelay > 0) {
		startupDelay = (*(titleConfigOptions*)startContext).scalingDelay;
	}
	
	// Delay as specified
	Sleep(startupDelay);
	
	while (1) {
		avpCurrentMode = 0;
		
		Sleep(250);

		// Get the current AV mode from the kernel
		AvSendTVEncoderOption(NULL, 13, 0, &avpCurrentMode);
		
		// Has the avmode changed?
		if (avpLastMode != avpCurrentMode) {
			// AV mode has changed!
			avpLastMode = avpCurrentMode;
			
#if SCALER_DO_AUTOMATIC_SCALING
			DoScaling(avpCurrentMode);
#endif // SCALER_DO_AUTOMATIC_SCALING
		}
	}
}

VOID NTAPI DxtEntry(ULONG *unloadDXT) {
	HRESULT hrSession;
	HRESULT hrNotify;
	
	// Initialize globals
	g_TitleID = 0;
	g_GameRegion = 0;
	g_AVEncoderType = 0;
	g_720pEnabled = 0;
	g_WidescreenEnabled = 0;
	
	// Before we continue, check if we can even output 720p (per the usual rules)
	// Assume we will fail, so be prepared to unload on return
	*unloadDXT = TRUE;
	
	// Are we using a HDTV AV pack?
	if (!(*HalBootSMCVideoMode & XC_AV_PACK_HDTV)) {
		// Nope
		return;
	}
	
	// What AV encoder is present in the system? Save it to the global
	AvSendTVEncoderOption(NULL, AV_QUERY_ENCODER_TYPE, 0, &g_AVEncoderType);
	
	// Is 720p enabled? (Check for 480p too to avoid the XMV player bug)
	ULONG type;
	DWORD dwVideoFlagsValue = NT_SUCCESS(ExQueryNonVolatileSetting(XC_VIDEO_FLAGS, &type, &dwVideoFlagsValue, sizeof(dwVideoFlagsValue), NULL)) ? ((dwVideoFlagsValue & AV_USER_FLAGS_MASK) >> AV_USER_FLAGS_BIT_SHIFT) : 0;
	if (dwVideoFlagsValue & XC_VIDEO_FLAGS_HDTV_720p && dwVideoFlagsValue & XC_VIDEO_FLAGS_HDTV_480p) {
		g_720pEnabled = true;
	}
	if (!g_720pEnabled) { // Look, it was like 2am ok?
		// Why are we even here man? Lets get outta here
		return;
	}

	// Is widescreen enabled?
	if (dwVideoFlagsValue & XC_VIDEO_FLAGS_WIDESCREEN) {
		g_WidescreenEnabled = true;
	}
	
	// Open a notification session with XBDM so we can be told about load/unload events
	hrSession = DmOpenNotificationSession(DM_PERSISTENT, &g_DmSession);
	
	// Set up notification for module and XBE load events
	if (SUCCEEDED(hrSession)) {
		hrNotify = DmNotify(g_DmSession, DM_MODLOAD, (PDM_NOTIFY_FUNCTION)ScalerNotificationCallback);
	}

	// Are Session and Notify OK?
	if (SUCCEEDED(hrSession) && SUCCEEDED(hrNotify)) {
		// Nope, bail out
		*unloadDXT = FALSE;
	}
}
