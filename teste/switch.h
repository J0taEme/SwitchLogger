#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t s32; typedef int64_t s64; typedef u32 Result;
#define R_SUCCEEDED(r) ((r) == 0)
#define R_FAILED(r) ((r) != 0)
struct PdmPlayEvent { u8 b[0x38]; };
struct NacpLanguageEntry { char name[0x200]; char author[0x100]; };
struct NacpStruct { NacpLanguageEntry lang[16]; u8 r[0x1000]; };
struct NsApplicationControlData { NacpStruct nacp; u8 icon[0x20000]; };
enum NsApplicationControlSource { NsApplicationControlSource_Storage = 1 };
struct TimeCalendarTime { u16 year; u8 r[6]; };
struct TimeCalendarAdditionalInfo { u32 wday, yday; char timezoneName[8]; u32 DST; s32 offset; };
enum TimeType { TimeType_UserSystemClock = 0 };
enum { HidNpadStyleSet_NpadStandard = 31, PIXEL_FORMAT_RGBA_8888 = 1 };
enum AccountServiceType { AccountServiceType_System = 1 };
struct AccountUid { u64 uid[2]; };
struct AccountUserData { u8 r[0x80]; };
struct AccountProfile { int s; };
struct AccountProfileBase { AccountUid uid; u64 lastEditTimestamp; char nickname[0x20]; };
struct NWindow {};
struct Framebuffer { NWindow *win; void *mem; };
enum HidNpadButton : u64 { HidNpadButton_A = 1, HidNpadButton_B = 2, HidNpadButton_X = 4, HidNpadButton_Y = 8, HidNpadButton_L = 64, HidNpadButton_R = 128, HidNpadButton_ZL = 256, HidNpadButton_ZR = 512, HidNpadButton_Plus = 1024, HidNpadButton_Minus = 2048, HidNpadButton_AnyLeft = 4096, HidNpadButton_AnyUp = 8192, HidNpadButton_AnyRight = 16384, HidNpadButton_AnyDown = 32768 };
struct PadState { u64 b; };
void padConfigureInput(u32, u32); void padInitializeDefault(PadState *); void padUpdate(PadState *);
u64 padGetButtonsDown(const PadState *); u64 padGetButtons(const PadState *);
bool appletMainLoop(); void svcSleepThread(s64);
NWindow *nwindowGetDefault(); Result framebufferCreate(Framebuffer *, NWindow *, u32, u32, u32, u32); Result framebufferMakeLinear(Framebuffer *);
void *framebufferBegin(Framebuffer *, u32 *); void framebufferEnd(Framebuffer *); void framebufferClose(Framebuffer *);
struct HidTouchState { u32 x, y; }; struct HidTouchScreenState { s32 count; HidTouchState touches[16]; };
void hidInitializeTouchScreen(); size_t hidGetTouchScreenStates(HidTouchScreenState *, size_t);
Result setInitialize(); void setExit(); Result setGetSystemLanguage(u64 *);
Result pdmqryInitialize(); void pdmqryExit(); Result nsInitialize(); void nsExit(); Result romfsInit(); Result romfsExit();
Result accountInitialize(AccountServiceType); void accountExit(); Result accountGetProfile(AccountProfile *, AccountUid);
Result accountProfileGet(AccountProfile *, AccountUserData *, AccountProfileBase *); void accountProfileClose(AccountProfile *);
Result pdmqryGetAvailablePlayEventRange(s32 *, s32 *, s32 *); Result pdmqryQueryPlayEvent(s32, PdmPlayEvent *, s32, s32 *);
Result nsGetApplicationControlData(NsApplicationControlSource, u64, NsApplicationControlData *, size_t, u64 *);
Result nsIsAnyApplicationEntityInstalled(u64, bool *);
Result nacpGetLanguageEntry(NacpStruct *, NacpLanguageEntry **);
Result timeToCalendarTimeWithMyRule(u64, TimeCalendarTime *, TimeCalendarAdditionalInfo *); Result timeGetCurrentTime(TimeType, u64 *);
