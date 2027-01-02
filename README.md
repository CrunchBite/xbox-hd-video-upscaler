# Introduction

The original Xbox uses a NVIDIA GPU based on the GeForce 3 NV20 architecture called the 'NV2A' which has several features that are unused on the Xbox. One of these features is the ability to scale the frame-buffer before output from the GPU.

With some clever tricks we can allow almost any game on the Xbox to be output in 720p (and maybe other resolutions soon) without patching the game, or requiring any special hardware. This method works on stock hardware, on games played from either disc or HDD, and supports all Xbox hardware revisions.

It is important to note that this method does not increase the rendering resolution of games. It provides 1280x720 progressive (720p) _output_ to your display with the game upscaled appropriately. Okay, why do we care then? Modern TVs are *absolutely terrible* at handling interlaced composite video (if your TV even has the input!) and their upscale processing often handles 480p content poorly. On 4K TVs, 720p is a perfect 3x integer upscale and the resulting picture _will look much better._

For optimal image quality, you should use an all-digital HDMI output modification like [OpenXHD](https://openxhd.org/) (which is specifically supported by this tool) but this is **not required**. You can also use analog component video output with the appropriate cable, or an external HDMI converter. Products like the [ElectronAnalog](https://electron-shepherd.com/collections/all/products/electronanalog), [ElectronXout](https://electron-shepherd.com/collections/all/products/electronxout), [XEDUSA](https://www.beharbros.com/product-page/xedusa-plus), Chimeric Systems HDMI adapter, etc are all supported.

# Using the upscaler

Using the upscaler is simple once you have it installed.   
1. Use a HDAV pack, component cable, or HDMI output.  
2. Enable 480p and 720p output modes in your Xbox dashboard (or via XBMC/UnleashX/EvoX/Prometheos etc). If you are going to play PAL region games, enable PAL-60 mode too.  
3. Start your game  
4. Magic occurs. Your Xbox is now outputting a 720p signal.

That's it!

# Installing the upscaler

The upscaler is implemented as a plugin for the Xbox Debug Monitor (XBDM) called a DXT. XBDM is a feature of development consoles, is always running along-side the game or dashboard, and can be installed on modded consoles. XBDM is supported by several custom BIOSes, and softmods via PBL with BFM BIOSes.

Supported BIOSes:  
- iND-BIOS  
- Cerbios  
- Official MS Debug BIOS

Enable XBDM on your console by following a guide such as [this one on ConsoleMods](https://consolemods.org/wiki/Xbox:Debug) though you really only need XBDM to be functional.

Copy the DXT file to your Xbox in the following directory **exactly**: \`E:\\DEVKIT\\dxt\\\` then reboot your console.

# Enabling and Disabling the upscaler

If you need to disable the upscaler, it can be done in 5 ways:  
- Use an AV cable that is **NOT** a HDAV, Component, or HDMI output. The upscaler will not activate.  
- Disable 480p and/or 720p in the dashboard. The upscaler will not activate.  
- Delete the DXT file then reboot  
- Delete xbdm.dll then reboot (Do not do this on an official debug unit!!)  
- Disable debug support in your BIOS configuration

If any of these changes are made, the upscaler will not be activated.

# How it works

Let's start with the basics. First we configure the AV encoder (the chip in the Xbox that outputs video signals) to send 720p. Then we configure the GPU by changing its register values.

#### How to scale 640x480 4:3 to 1280x720 720p 60Hz

1. Set the AV encoder output  to 720p  
2. Turn on PRAMDAC\_FP\_DEBUG\_0\_XSCALE\_ENABLE  
3. Turn on PRAMDAC\_FP\_DEBUG\_0\_XSCALE\_STEP\_AUTO  
4. Turn on PRAMDAC\_FP\_DEBUG\_0\_YSCALE\_ENABLE  
5. Disable PRAMDAC\_FP\_DEBUG\_6\_XSCALE\_VALUE\_NOSCALE  
6. Set PRAMDAC\_FP\_DEBUG\_6\_XSCALE\_VALUE to 0x0AAA6000  
7. Change PRAMDAC\_FP\_VSYNC\_START from 724 to 730  
8. Change PRAMDAC\_FP\_VVALID\_START from 0 to 8  
9. Change PRAMDAC\_FP\_HVALID\_START from 0 to 160  
10. Change PRAMDAC\_FP\_HVALID\_END from 1279 to 1119  
11. Change PRAMDAC\_FP\_TG\_CONTROL\_MODE\_CENTER to PRAMDAC\_FP\_TG\_CONTROL\_MODE\_SCALE  
12. Change PRAMDAC\_FP\_TG\_CONTROL\_CENTER\_NONE to PRAMDAC\_FP\_TG\_CONTROL\_CENTER\_BOTH

That's all there is to it! The Xbox is now upscaling a 640x480 4:3 framebuffer to 720p with black ‘pillar boxes’ on the sides.

But what do these values mean and how do we apply them?  
We will use the 720p GPU register values as our starting point. We don’t need to modify most of them.

| Register Address | Name | Value for 720p |
| :---- | :---- | :---- |
| 0x00680880 | PRAMDAC\_FP\_DEBUG\_0 | 0x21101100 |
| 0x00680898 | PRAMDAC\_FP\_DEBUG\_6 | 0x10000000 |
| 0x0068089C | PRAMDAC\_FP\_DEBUG\_7 | 0x10000000 |
| 0x006808C0 | PRAMDAC\_TVO\_SETUP | 0x00000000 |
| 0x006808C4 | PRAMDAC\_TVO\_BLANK\_COLOR | 0x40801080 |
| 0x0068084C | PRAMDAC\_FP\_INACTIVE\_PXL\_COLOR | 0x00801080 |
| 0x00680630 | PRAMDAC\_COMPOSITE | 0x00000003 |
| 0x00680800 | PRAMDAC\_FP\_VDISPLAY\_END | 0x000002CF |
| 0x00680804 | PRAMDAC\_FP\_VTOTAL | 0x000002ED |
| 0x00680808 | PRAMDAC\_FP\_VCRTC | 0x000002CF |
| 0x0068080C | PRAMDAC\_FP\_VSYNC\_START | 0x000002D4 |
| 0x00680810 | PRAMDAC\_FP\_VSYNC\_END | 0x000002D9 |
| 0x00680814 | PRAMDAC\_FP\_VVALID\_START | 0x00000000 |
| 0x00680818 | PRAMDAC\_FP\_VVALID\_END | 0x000002CF |
| 0x00680820 | PRAMDAC\_FP\_HDISPLAY\_END | 0x000004FF |
| 0x00680824 | PRAMDAC\_FP\_HTOTAL | 0x00000671 |
| 0x00680828 | PRAMDAC\_FP\_HCRTC | 0x000004FF |
| 0x0068082C | PRAMDAC\_FP\_HSYNC\_START | 0x00000545 |
| 0x00680830 | PRAMDAC\_FP\_HSYNC\_END | 0x00000595 |
| 0x00680834 | PRAMDAC\_FP\_HVALID\_START | 0x00000000 |
| 0x00680838 | PRAMDAC\_FP\_HVALID\_END | 0x000004FF |
| 0x00680848 | PRAMDAC\_FP\_TG\_CONTROL | 0x10100111 |
| 0x00680680 | PRAMDAC\_LGS\_HSYNC\_NUMERATOR | 0x00000672 |
| 0x00680684 | PRAMDAC\_LGS\_HSYNC\_DENOMINATOR | 0x00000001 |
| 0x00680688 | PRAMDAC\_LGS\_HSYNC\_HIGH | 0x0000014A |
| 0x0068068C | PRAMDAC\_LGS\_HSYNC\_HIGH\_VSYNC | 0x00000528 |
| 0x00680690 | PRAMDAC\_LGS\_SWITCHES | 0x00000001 |

The GPU registers are broken down further into individual settings. The registers are really a ginormous bitmask with thousands of options.

For 640x480 4:3 we care about these settings:

* PRAMDAC\_FP\_DEBUG\_0\_XSCALE  
* PRAMDAC\_FP\_DEBUG\_0\_XSCALE\_STEP\_AUTO  
* PRAMDAC\_FP\_DEBUG\_0\_YSCALE\_ENABLE  
* PRAMDAC\_FP\_DEBUG\_6\_XSCALE\_VALUE\_NOSCALE  
* PRAMDAC\_FP\_DEBUG\_6\_XSCALE\_VALUE  
* PRAMDAC\_FP\_VSYNC\_START  
* PRAMDAC\_FP\_VVALID\_START  
* PRAMDAC\_FP\_HVALID\_START  
* PRAMDAC\_FP\_HVALID\_END  
* PRAMDAC\_FP\_TG\_CONTROL\_MODE\_CENTER

These settings are part of these registers:

| Register Address | Register Name | Setting Name | Bitmask | Value | Initial 720p Value | Final Value |
| :---- | :---- | :---- | :---- | :---- | :---- | :---- |
| 0x00680880 | PRAMDAC\_FP\_DEBUG\_0 | PRAMDAC\_FP\_DEBUG\_0\_XSCALE | 0x00000001 | 0x00000001 |  |  |
| 0x00680880 | PRAMDAC\_FP\_DEBUG\_0 | PRAMDAC\_FP\_DEBUG\_0\_XSCALE\_STEP\_AUTO | 0x00000004 | 0x00000000 |  |  |
| 0x00680880 | PRAMDAC\_FP\_DEBUG\_0 | PRAMDAC\_FP\_DEBUG\_0\_YSCALE\_ENABLE | 0x00000010 | 0x00000010 | 0x21101100 | 0x21101115 |
| 0x00680898 | PRAMDAC\_FP\_DEBUG\_6 | PRAMDAC\_FP\_DEBUG\_6\_XSCALE\_VALUE\_NOSCALE | 0x10000000 | 0x00000000 |  |  |
| 0x00680898 | PRAMDAC\_FP\_DEBUG\_6 | PRAMDAC\_FP\_DEBUG\_6\_XSCALE\_VALUE | 0x1FFFF800 | 0x0AAA6000 | 0x10000000 | 0x0AAA6000 |
| 0x0068080C | PRAMDAC\_FP\_VSYNC\_START | PRAMDAC\_FP\_VSYNC\_START | 0x0000FFFF | 0x000002DA | 0x000002D4 | 0x000002DA |
| 0x00680814 | PRAMDAC\_FP\_VVALID\_START | PRAMDAC\_FP\_VVALID\_START | 0x0000FFFF | 0x00000008 | 0x00000000 | 0x00000008 |
| 0x00680834 | PRAMDAC\_FP\_HVALID\_START | PRAMDAC\_FP\_HVALID\_START | 0x0000FFFF | 0x000000A0 | 0x00000000 | 0x000000A0 |
| 0x00680838 | PRAMDAC\_FP\_HVALID\_END | PRAMDAC\_FP\_HVALID\_END | 0x0000FFFF | 0x0000045F | 0x000004FF | 0x0000045F |
| 0x00680848 | PRAMDAC\_FP\_TG\_CONTROL | PRAMDAC\_FP\_TG\_CONTROL\_MODE | 0x00000300 | 0x00000000 |  |  |
| 0x00680848 | PRAMDAC\_FP\_TG\_CONTROL | PRAMDAC\_FP\_TG\_CONTROL\_CENTER | 0x00003000 | 0x00003000 | 0x10100111 | 0x10103011 |

The final values are:

| Register Address | Name | Value for 720p | 640x480 4:3 scaled |
| :---- | :---- | :---- | :---- |
| 0x00680880 | PRAMDAC\_FP\_DEBUG\_0 | 0x21101100 | **0x21101115 \<** |
| 0x00680898 | PRAMDAC\_FP\_DEBUG\_6 | 0x10000000 | **0x0AAA6000 \<** |
| 0x0068089C | PRAMDAC\_FP\_DEBUG\_7 | 0x10000000 | 0x10000000 |
| 0x006808C0 | PRAMDAC\_TVO\_SETUP | 0x00000000 | 0x00000000 |
| 0x006808C4 | PRAMDAC\_TVO\_BLANK\_COLOR | 0x40801080 | 0x40801080 |
| 0x0068084C | PRAMDAC\_FP\_INACTIVE\_PXL\_COLOR | 0x00801080 | 0x00801080 |
| 0x00680630 | PRAMDAC\_COMPOSITE | 0x00000003 | 0x00000003 |
| 0x00680800 | PRAMDAC\_FP\_VDISPLAY\_END | 0x000002CF | 0x000002CF |
| 0x00680804 | PRAMDAC\_FP\_VTOTAL | 0x000002ED | 0x000002ED |
| 0x00680808 | PRAMDAC\_FP\_VCRTC | 0x000002CF | 0x000002CF |
| 0x0068080C | PRAMDAC\_FP\_VSYNC\_START | 0x000002D4 | **0x000002DA \<** |
| 0x00680810 | PRAMDAC\_FP\_VSYNC\_END | 0x000002D9 | 0x000002D9 |
| 0x00680814 | PRAMDAC\_FP\_VVALID\_START | 0x00000000 | **0x00000008 \<** |
| 0x00680818 | PRAMDAC\_FP\_VVALID\_END | 0x000002CF | 0x000002CF |
| 0x00680820 | PRAMDAC\_FP\_HDISPLAY\_END | 0x000004FF | 0x000004FF |
| 0x00680824 | PRAMDAC\_FP\_HTOTAL | 0x00000671 | 0x00000671 |
| 0x00680828 | PRAMDAC\_FP\_HCRTC | 0x000004FF | 0x000004FF |
| 0x0068082C | PRAMDAC\_FP\_HSYNC\_START | 0x00000545 | 0x00000545 |
| 0x00680830 | PRAMDAC\_FP\_HSYNC\_END | 0x00000595 | 0x00000595 |
| 0x00680834 | PRAMDAC\_FP\_HVALID\_START | 0x00000000 | **0x000000A0 \<** |
| 0x00680838 | PRAMDAC\_FP\_HVALID\_END | 0x000004FF | **0x0000045F \<** |
| 0x00680848 | PRAMDAC\_FP\_TG\_CONTROL | 0x10100111 | **0x10103011 \<** |
| 0x00680680 | PRAMDAC\_LGS\_HSYNC\_NUMERATOR | 0x00000672 | 0x00000672 |
| 0x00680684 | PRAMDAC\_LGS\_HSYNC\_DENOMINATOR | 0x00000001 | 0x00000001 |
| 0x00680688 | PRAMDAC\_LGS\_HSYNC\_HIGH | 0x0000014A | 0x0000014A |
| 0x0068068C | PRAMDAC\_LGS\_HSYNC\_HIGH\_VSYNC | 0x00000528 | 0x00000528 |
| 0x00680690 | PRAMDAC\_LGS\_SWITCHES | 0x00000001 | 0x00000001 |

We only change 7 values, but what is equally important to **what we send** is what we **DO NOT** change!

* The new register values are using the 720p registers as their base regardless of the original resolution  
* We modify the 720p values to enable scaling, and adjust the image framing  
* We send the entire set of registers, not just the difference since the GPU has previously been programmed for 640x480  
* We do not modify the frame buffer!  
* We do not modify the CRTC! (See http://www.osdever.net/FreeVGA/vga/crtcreg.htm)  
* The kernel does not know the AV encoder and GPU have been reconfigured!  
* Therefore, the game does not know either. (The game *should* be using D3D and kernel functions to query AV configuration.)

The values above are only relevant for a 640x480 4:3 framebuffer. Other resolutions use different values but the principle is the same.

# How this implementation works

XBDM plugins, known as DXT, are able to read and write main memory, interact with hardware via [Memory-mapped I/O](https://en.wikipedia.org/wiki/Memory-mapped_I/O_and_port-mapped_I/O), and use kernel functions. The perfect tool to implement a scaler :)

This DXT uses [hooking](https://en.wikipedia.org/wiki/Hooking) to replace the AvSetDisplayMode and ExQueryNonVolatileSetting kernel function exports within the running game. 

AvSetDisplayMode is used by the DirectX (D3D) library to change the video output configuration when the game asks for a new configuration. Games don’t use AvSetDisplayMode directly, but since Xbox games are static-linked there is a copy of the DirectX library inside the game executable.

ExQueryNonVolatileSetting is used to query EEPROM settings (later, the HDD config sector). We’re looking for the request for the video region and supported AV modes.

### Order of operations:

1. When the game launches XBDM reloads all DXT  
2. Our DXT gets loaded  
3. Check if 480p is enabled  
4. Check if 720p is enabled  
5. Check if a HDAV cable (or equivalent) is in use (required to output 720p)  
6. Set up the kernel function export hooks  
7. When the game uses DirectX to change resolution we intercept the call to AvSetDisplayMode. We call AvSetDisplayMode as DirectX requested to set up the framebuffer etc, then we immediately reconfigure the AV encoder and GPU to do scaling.

# Limitations and Known Issues

There are a few gotchas when scaling:

* Games that use XMV videos in their intros will have a black screen instead of the video if 480p is not enabled. This is why 480p is required to be on.  
* Some games hang or freeze when scaling is applied. I’ve got no idea why. This seems to mainly affect games made by EA.  
* The Unleash X dashboard freezes if scaling is applied. To avoid this problem Unleash X is specifically ignored and wont be scaled.
* Some games implement their own memory management and crash if XBDM is running on retail hardware
* AV mode 0x88110F01 (AV_MODE_640x480_FPAR_TO_480P) doesn't scale properly. This seems to be a fault of the GPU? A temporary workaround has been implmented in v1.01 to avoid the issue.

# Methodology

So how was this insanity developed? Through sheer stubbornness and determination over several months! Oh and the dozens of late nights reading ancient documentation while quietly cursing. 
Shout out to the developers of Nouveau, this wouldn't have been possible without your efforts!

- AV encoder register values were dumped from stock BIOSes (and CerBIOS and iND for comparison) via a Saleae logic analyzer wired to the SMBus
- GPU register values were dumped via the most cursed memcpy shenanigans you've ever seen. The NV2A is mapped to 0xFD000000 in main memory via MMIO.
- Conexant and Focus AV encoder programming understanding came from the Conexant CX25870/871 and Focus FS454 reference documentation
- Xcalibur AV encoder programming understanding was a lot of guess work and staring at logic analyzer output. I haven't the slightest idea what most of the configuration does but as long as you can set it to 720p you're golden!
- During development it was necessary to reconfigure the GPU on the fly. Another DXT, `mem.dxt` was written for this purpose which allowed me to read/write GPU registers via XBDM. This DXT is not currently public.
- 'HDTV Test Application 2.0' was used to be able to test every video mode. This version is not yet released.
- Scaling values like `0x0AAA6000` were determined by trial and error. Mostly error.

# Disclaimer

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

# Contributing

Contributions in the form of bug fixes and new features are welcome provided they are done in a maintainable manner, in good faith, and do not use 'AI' or LLM generated code. See the 'AI Policy' section below. Or fork the repo and release your own version, I'm not your mother.

## Building

In its current form this DXT must be built in a razzle environment. If you do not know what that is, or how to use it, then I can’t help you.

## AI Policy

Absolutely no 'AI' or LLM generated code is welcome in this repository. You are welcome to do whatever you want in your own repositories, but not here. Any opened pull-requests or issues that use AI / LLM output will be closed and ignored.

