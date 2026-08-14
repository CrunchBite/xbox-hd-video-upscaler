// hooks.cpp

#include "dxt-scaler.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <ntos.h>
#include <mi.h>
#include <ldr.h>
#include <xbeimage.h>
#include <xtl.h>
#include <xbdm.h>

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a)/sizeof((a)[0]))
#endif

// See https://www.felixcloutier.com/x86/wbinvd
__inline VOID flushCache(VOID) {
    __asm {
        wbinvd
        push    ebx
        xor     eax, eax
        cpuid
        pop     ebx
    }
}

#ifdef __cplusplus
}
#endif

extern ULONG g_TitleID;
extern ULONG g_GameRegion;

BOOL g_targetXbeHasBeenLoaded = 0;
BOOL g_targetXbeBackgroundThreadStarted = 0;
BOOL g_targetXbe_3_AvSetDisplayMode_Hooked = 0;
BOOL g_targetXbe_24_ExQueryNonVolatileSetting_Hooked = 0;
const titleConfigOptions* g_pTargetXbeTitleConfigOptions = NULL;
extern titleConfigOptions g_defaultTitleConfig;

ULONG LookupOrdinalFromExportDirectory(ULONG ImageBase, PIMAGE_EXPORT_DIRECTORY ExportDirectory, ULONG AddressOfFunction) {
	ULONG Entry;
	PULONG AddressOfFunctions;

	AddressOfFunctions = (PULONG)(ImageBase + (ULONG)ExportDirectory->AddressOfFunctions);

	for (Entry = 0; Entry<ExportDirectory->NumberOfFunctions; Entry++) {
		if (AddressOfFunctions[Entry] == AddressOfFunction - (ULONG_PTR)PsNtosImageBase) {
			return Entry + 1;
		}
	}

	return ~0UL;
}

NTSTATUS SetUpHooks(PIMAGE_THUNK_DATA ImageThunkData) {
	PIMAGE_EXPORT_DIRECTORY ExportDirectory;
    ULONG ExportDirectorySize;
    PULONG AddressOfFunctions;
	ULONG OrdinalNumber;
	NTSTATUS Status;

	// Lookup the export directory from the export executable
	ExportDirectory = (PIMAGE_EXPORT_DIRECTORY)RtlImageDirectoryEntryToData(PsNtosImageBase, TRUE, IMAGE_DIRECTORY_ENTRY_EXPORT, &ExportDirectorySize);

	if (ExportDirectory == NULL) {
		return STATUS_ORDINAL_NOT_FOUND;
	}

	AddressOfFunctions = (PULONG)((ULONG)PsNtosImageBase + (ULONG)ExportDirectory->AddressOfFunctions);
	
	// Loop over the image thunks and look up the ordinal number
	while (ImageThunkData->u1.Function != 0) {
		OrdinalNumber = LookupOrdinalFromExportDirectory((ULONG)PsNtosImageBase, ExportDirectory, ImageThunkData->u1.Function);

		// 3 AvSetDisplayMode
		if (OrdinalNumber == 3 && (*g_pTargetXbeTitleConfigOptions).hookAvSetDisplayMode) {
			// Hook it!
			
			// Mark image thunk data read/write
			PVOID BaseAddress = (PVOID)&ImageThunkData->u1.Function;
			SIZE_T RegionSize = sizeof(ImageThunkData->u1.Function);
			ULONG OldProtect;

			Status = NtProtectVirtualMemory(&BaseAddress, &RegionSize, PAGE_READWRITE, &OldProtect);

			if (NT_SUCCESS(Status)) {
				ImageThunkData->u1.Function = (ULONG_PTR)hookedAvSetDisplayMode;
				flushCache();
				g_targetXbe_3_AvSetDisplayMode_Hooked = true;
			}	
		}
		
		// 24 ExQueryNonVolatileSetting
		if (OrdinalNumber == 24 && (*g_pTargetXbeTitleConfigOptions).hookExQueryNonVolatileSetting) {
			// Mark image thunk data read/write
			PVOID BaseAddress = (PVOID)&ImageThunkData->u1.Function;
			SIZE_T RegionSize = sizeof(ImageThunkData->u1.Function);
			ULONG OldProtect;

			Status = NtProtectVirtualMemory(&BaseAddress, &RegionSize, PAGE_READWRITE, &OldProtect);

			if (NT_SUCCESS(Status)) {
				ImageThunkData->u1.Function = (ULONG_PTR)hookedExQueryNonVolatileSetting;
				flushCache();
				g_targetXbe_24_ExQueryNonVolatileSetting_Hooked = true;
			}	
		}

		ImageThunkData++;
	}

	flushCache();

	return STATUS_SUCCESS;
}

// TODO: check for UNLOAD too so we can reset state?
DWORD NTAPI ScalerNotificationCallback(ULONG Notification, DWORD Parameter) {
	PDMN_MODLOAD Module = (PDMN_MODLOAD)Parameter;
	PXBEIMAGE_HEADER XbeImageHeader;
	PXBEIMAGE_CERTIFICATE XbeCertificate;
	HANDLE threadHandle;

	if (Notification != DM_MODLOAD) {
		return 0;
	}

	// Check is this is another DXT or an XBE by looking for an XBE header
	if (XeImageFileName->Length == 0 || XeImageFileName->Buffer == NULL) {
		return 0;
	}

	// Get XBE header
	XbeImageHeader = (PXBEIMAGE_HEADER)XBEIMAGE_STANDARD_BASE_ADDRESS;
	
	// Load the XBE Certificate
	if (XbeImageHeader->Signature == XBEIMAGE_SIGNATURE && XbeImageHeader->XboxKernelThunkData != NULL) {
		XbeCertificate = XbeImageHeader->Certificate;
		if (XbeCertificate != NULL) {
			g_TitleID = XbeCertificate->TitleID;
			g_GameRegion = XbeCertificate->GameRegion;
			g_targetXbeHasBeenLoaded = TRUE;
			
			// Does this title have config settings?
			g_pTargetXbeTitleConfigOptions = &g_defaultTitleConfig;
			for (UINT i = 0; i < titleConfigs_SIZE; i++) {
				// Find the right title ID and set the global
				if (titleConfigs[i].titleID == XbeCertificate->TitleID) {
					g_pTargetXbeTitleConfigOptions = &titleConfigs[i];
				}
			}
			
			// Is this an XBE we do not scale at all?
			if ((*g_pTargetXbeTitleConfigOptions).enableScaling == false) {
				return 0;
			}
			
			// Is this a NXDK compiled XBE?
			// Hooking NXDK XBEs fails for some reason and seems to crash XBDM? So lets not hook and instead we will spawn the background thread
			if (XbeImageHeader->NtCheckSum == 0 && XbeCertificate->LANKey[0] == 0 && XbeCertificate->LANKey[1] == 0 ) {
#if SCALER_DO_AUTOMATIC_SCALING
				// Spawn the thread regardless of other options
				NTSTATUS status = PsCreateSystemThreadEx(&threadHandle, 0, 1024, 0, NULL, NULL, (PVOID)g_pTargetXbeTitleConfigOptions, FALSE, TRUE, DelayedScalingThread);			
#endif // SCALER_DO_AUTOMATIC_SCALING
				return 0;
			}

			// Is this an XBE where we set up hooks? (Which hooks is decided later)
#if SCALER_SETUP_HOOKS
			if ((*g_pTargetXbeTitleConfigOptions).hookAvSetDisplayMode || (*g_pTargetXbeTitleConfigOptions).hookExQueryNonVolatileSetting) {
				// Do we have thunks? Then set up the hooks!
				if (XbeImageHeader->Signature == XBEIMAGE_SIGNATURE && XbeImageHeader->XboxKernelThunkData != NULL) {
					SetUpHooks(XbeImageHeader->XboxKernelThunkData);
					// Say hi to the logic analyzer
					//HalWriteSMBusByte(0xD6, 0x01, 0x01);
					//return 0;
				}
			}
#endif // SCALER_SETUP_HOOKS

			// No hook for AvSetDisplayMode? How about a scaler delay value?
			// Is this a title where we do not hook AvSetDisplayMode?
#if SCALER_DO_AUTOMATIC_SCALING
			if ((*g_pTargetXbeTitleConfigOptions).enableScaling && (*g_pTargetXbeTitleConfigOptions).hookAvSetDisplayMode == false && (*g_pTargetXbeTitleConfigOptions).scalingDelay > 0) {

				// Start the background thread then return without setting up hooks
				NTSTATUS status = PsCreateSystemThreadEx(&threadHandle, 0, 1024, 0, NULL, NULL, (PVOID)g_pTargetXbeTitleConfigOptions, FALSE, TRUE, DelayedScalingThread);
				return 0;
			}
#endif // SCALER_DO_AUTOMATIC_SCALING
		}
	}
	return 0;
}
