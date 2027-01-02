// dxt-scaler.h

// Enable or disable automatic scaling (requires SCALER_SETUP_HOOKS too)
// Thread will not spawn if this is false
#define SCALER_DO_AUTOMATIC_SCALING 1

// Set up hooking of AvSetDisplayMode in the running XBE. Required for automatic scaling most of the time. (This option exists so the memory usage stays the same)
#define SCALER_SETUP_HOOKS 1

// Default title options
#define SCALER_DEFAULT_HOOK_AVSETDISPLAYMODE 1
#define SCALER_DEFAULT_HOOK_EXQUERYNONVOLATILESETTING 1
#define SCALER_DEFAULT_FORCE_WIDESCREEN_BY_EEPROM 0
#define SCALER_DEFAULT_THREAD_DELAY 2000


#ifdef __cplusplus
extern "C" {
#endif

#include <mi.h>
#include <xbeimage.h>
#include <xtl.h>
#include <xbdm.h>

#ifdef __cplusplus
}
#endif

// dxt-scaler.cpp functions
unsigned long hookedAvSetDisplayMode(void* RegisterBase, unsigned long Step, unsigned long Mode, unsigned long Format, unsigned long Pitch, unsigned long FrameBuffer);
NTSTATUS hookedExQueryNonVolatileSetting(ULONG ValueIndex, ULONG* Type, VOID* Value, ULONG ValueLength, ULONG* ResultLength);

VOID NTAPI DelayedScalingThread(PKSTART_ROUTINE StartRoutine, PVOID StartContext);
void Sleep(DWORD dwMilliseconds);
DWORD SleepEx(DWORD dwMilliseconds, BOOL f);

// scaler.cpp functions
BOOL DoScaling(ULONG initialAVMode);

// hooks.cpp functions
DWORD NTAPI ScalerNotificationCallback(ULONG Notification, DWORD Parameter);


typedef struct titleConfigOptions_s{
	ULONG titleID;
	BOOL enableScaling;
	BOOL hookAvSetDisplayMode;
	BOOL hookExQueryNonVolatileSetting;
	BOOL forceWidescreen;
	UINT scalingDelay;
} titleConfigOptions;

#define titleConfigs_SIZE 7
const titleConfigOptions titleConfigs[titleConfigs_SIZE] = {
	{0x4541005B, true, false, true, false, 60000},         // 4541005B EA-091	Burnout 3: Takedown
	{0x4541084B, true, false, true, false, 60000},         // 4541084B EA-2123	Burnout 3: Takedown
	{0x4D530064, true, true, true, true, 0},        // 4D530064 MS-100  Halo 2
	//{0x00CB2013, false, false, false, false, 0},    // 00CB2013 HDTV Test App 2
	{0x9E115330, false, false, false, false, 0},    // 9E115330 UnleashX						Hangs, seems to crash XBDM
	{0xFFFF0002, true, false, false, false, 1000},  // FFFF0002 NXDK generic title
	{0xFFFF0071, false, false, false, false, 0},    // FFFF0071 HDTV Test Application v1.3
	{0xFFFFFFFF, false, false, false, false, 0},    // Dummy entry
};

#define AV_QUERY_AV_CAPABILITIES          6
#define AV_OPTION_QUERY_MODE              13
#define AV_QUERY_ENCODER_TYPE             16
#define AV_OPTION_WIDESCREEN              19

#define AV_ENCODER_CONEXANT               0
#define AV_ENCODER_FOCUS                  1
#define AV_ENCODER_XCALIBUR               2

#define CONEXANT_ENCODER_ID         0x8A
#define FOCUS_ENCODER_ID            0xD4
#define XCALIBUR_ENCODER_ID         0xE0

#define XC_VIDEO_FLAGS 8
