/* InterfaceLib / MathLib imports called by the recompiled game.
 * Bridge wrappers call the classic-Mac Toolbox implementation in this runtime
 * with a temporary 68k-style argument frame matching PPC register arguments. */
#include <math.h>
#include "runtime.h"
#include "imports.h"


/* ---- legacy stack bridge ---------------------------------------------------- */
static uint32_t fake_sp = 0x0007FF00u;

static unsigned slot_size(char c) {
    return (c == 'L') ? 4u : 2u;
}

void ppc_bridge(void (*fn)(uint32_t), const char *sig, char ret) {
    int n = (int)strlen(sig);
    uint32_t total = 0;
    for (int i = 0; i < n; i++) total += slot_size(sig[i]);
    fake_sp -= 128;
    uint32_t base = fake_sp;
    for (int i = 0; i < n; i++) {
        uint32_t off = 0;
        for (int k = i + 1; k < n; k++) off += slot_size(sig[k]);
        uint32_t v = ppc.r[3 + i];
        char c = sig[i];
        if (c == 'L') WR32(base + off, v);
        else if (c == 'B') WR16(base + off, v ? 0x0100u : 0u);
        else WR16(base + off, v & 0xFFFFu);
    }
    uint32_t saved_a7 = cpu.a[7];
    cpu.a[7] = base;
    fn(0);
    if (ret == 'L') ppc.r[3] = RD32(cpu.a[7]);
    else if (ret == 'W') ppc.r[3] = (uint32_t)(int32_t)(int16_t)RD16(cpu.a[7]);
    else if (ret == 'B') ppc.r[3] = (RD16(cpu.a[7]) >> 8) ? 1u : 0u;
    else if (ret == 'C') ppc.r[3] = RD8(cpu.a[7]);
    cpu.a[7] = saved_a7;
    fake_sp += 128;
}

extern void t_HiliteWindow(uint32_t);
extern void t_InitGraf(uint32_t);
extern void t_SectRgn(uint32_t);
extern void t_LocalToGlobal(uint32_t);
extern void t_DeleteMenu(uint32_t);
extern void t_Pt2Rect(uint32_t);
extern void t_BeginUpdate(uint32_t);
extern void t_BackColor(uint32_t);
extern void t_CopyRgn(uint32_t);
extern void t_ExitToShell(uint32_t);
extern void t_HiliteMenu(uint32_t);
extern void t_SetPt(uint32_t);
extern void t_TextFont(uint32_t);
extern void t_RGBBackColor(uint32_t);
extern void t_SndDisposeChannel(uint32_t);
extern void t_DrawMenuBar(uint32_t);
extern void t_ClipRect(uint32_t);
extern void t_GetPicture(uint32_t);
extern void t_SelectWindow(uint32_t);
extern void t_EnableItem(uint32_t);
extern void t_MenuKey(uint32_t);
extern void t_SetCursor(uint32_t);
extern void t_GetMainDevice(uint32_t);
extern void t_GetClip(uint32_t);
extern void t_ParamText(uint32_t);
extern void t_SetClip(uint32_t);
extern void t_GetCIcon(uint32_t);
extern void t_DrawString(uint32_t);
extern void t_ClosePort(uint32_t);
extern void t_ModalDialog(uint32_t);
extern void t_SndNewChannel(uint32_t);
extern void t_KillControls(uint32_t);
extern void t_StringWidth(uint32_t);
extern void t_LineTo(uint32_t);
extern void t_TEDispose(uint32_t);
extern void t_GetMenuHandle(uint32_t);
extern void t_NewControl(uint32_t);
extern void t_SetGDevice(uint32_t);
extern void t_InsertMenu(uint32_t);
extern void t_RectRgn(uint32_t);
extern void t_GlobalToLocal(uint32_t);
extern void t_GetMenuItemText(uint32_t);
extern void t_OffsetRect(uint32_t);
extern void t_UseResFile(uint32_t);
extern void t_CharWidth(uint32_t);
extern void t_PtInRect(uint32_t);
extern void t_GetBackColor(uint32_t);
extern void t_DisposeRgn(uint32_t);
extern void t_SystemClick(uint32_t);
extern void t_OpenPort(uint32_t);
extern void t_SetEmptyRgn(uint32_t);
extern void t_ShowHide(uint32_t);
extern void t_DisposeControl(uint32_t);
extern void t_StillDown(uint32_t);
extern void t_TickCount(uint32_t);
extern void t_FrameRect(uint32_t);
extern void t_HiliteControl(uint32_t);
extern void t_GetGDevice(uint32_t);
extern void t_GetMenu(uint32_t);
extern void t_InvalRgn(uint32_t);
extern void t_SectRect(uint32_t);
extern void t_GetDeviceList(uint32_t);
extern void t_UnionRgn(uint32_t);
extern void t_PlotCIcon(uint32_t);
extern void t_GetKeys(uint32_t);
extern void t_InitMenus(uint32_t);
extern void t_GetNewDialog(uint32_t);
extern void t_OpenCPort(uint32_t);
extern void t_TrackControl(uint32_t);
extern void t_DisableItem(uint32_t);
extern void t_DiffRgn(uint32_t);
extern void t_GetFontInfo(uint32_t);
extern void t_CopyMask(uint32_t);
extern void t_PaintRect(uint32_t);
extern void t_UnionRect(uint32_t);
extern void t_WaitNextEvent(uint32_t);
extern void t_FrameRgn(uint32_t);
extern void t_FillRect(uint32_t);
extern void t_GetResource(uint32_t);
extern void t_SetRect(uint32_t);
extern void t_TEInit(uint32_t);
extern void t_DragGrayRgn(uint32_t);
extern void t_GetMouse(uint32_t);
extern void t_FrontWindow(uint32_t);
extern void t_SetPort(uint32_t);
extern void t_EmptyRgn(uint32_t);
extern void t_ForeColor(uint32_t);
extern void t_ShowWindow(uint32_t);
extern void t_FindControl(uint32_t);
extern void t_PtInRgn(uint32_t);
extern void t_GetPort(uint32_t);
extern void t_TextSize(uint32_t);
extern void t_DisposeCIcon(uint32_t);
extern void t_CloseResFile(uint32_t);
extern void t_OffsetRgn(uint32_t);
extern void t_InitFonts(uint32_t);
extern void t_InitCursor(uint32_t);
extern void t_DisposeWindow(uint32_t);
extern void t_AppendResMenu(uint32_t);
extern void t_RGBForeColor(uint32_t);
extern void t_MoveWindow(uint32_t);
extern void t_HideWindow(uint32_t);
extern void t_EraseRect(uint32_t);
extern void t_SystemTask(uint32_t);
extern void t_DisposeDialog(uint32_t);
extern void t_ReleaseResource(uint32_t);
extern void t_InitWindows(uint32_t);
extern void t_ResError(uint32_t);
extern void t_InvalRect(uint32_t);
extern void t_SetRectRgn(uint32_t);
extern void t_MoveTo(uint32_t);
extern void t_SetWRefCon(uint32_t);
extern void t_EventAvail(uint32_t);
extern void t_CheckItem(uint32_t);
extern void t_NewRgn(uint32_t);
extern void t_PenNormal(uint32_t);
extern void t_CopyBits(uint32_t);
extern void t_FrameOval(uint32_t);
extern void t_BringToFront(uint32_t);
extern void t_DrawPicture(uint32_t);
extern void t_SndPlay(uint32_t);
extern void t_GetForeColor(uint32_t);
extern void t_PenPat(uint32_t);
extern void t_SndDoCommand(uint32_t);
extern void t_Button(uint32_t);
extern void t_InitDialogs(uint32_t);
extern void t_EndUpdate(uint32_t);
extern void t_MenuSelect(uint32_t);
extern void t_DrawChar(uint32_t);
extern void t_CurResFile(uint32_t);
extern void t_PenSize(uint32_t);
extern void t_SysBeep(uint32_t);
extern void t_InsetRect(uint32_t);
extern void t_FindWindow(uint32_t);
extern void t_TEUpdate(uint32_t);
extern void t_GetNextEvent(uint32_t);
extern void t_OpenDeskAcc(uint32_t);

static void wrap_HiliteWindow(void) { ppc_bridge(t_HiliteWindow, "LB", 'V'); }
static void wrap_InitGraf(void) { ppc_bridge(t_InitGraf, "L", 'V'); }
static void wrap_SectRgn(void) { ppc_bridge(t_SectRgn, "LLL", 'V'); }
static void wrap_LocalToGlobal(void) { ppc_bridge(t_LocalToGlobal, "L", 'V'); }
static void wrap_DeleteMenu(void) { ppc_bridge(t_DeleteMenu, "W", 'V'); }
static void wrap_Pt2Rect(void) { ppc_bridge(t_Pt2Rect, "LLL", 'V'); }
static void wrap_BeginUpdate(void) { ppc_bridge(t_BeginUpdate, "L", 'V'); }
static void wrap_BackColor(void) { ppc_bridge(t_BackColor, "L", 'V'); }
static void wrap_CopyRgn(void) { ppc_bridge(t_CopyRgn, "LL", 'V'); }
static void wrap_ExitToShell(void) { ppc_bridge(t_ExitToShell, "", 'V'); }
static void wrap_HiliteMenu(void) { ppc_bridge(t_HiliteMenu, "W", 'V'); }
static void wrap_SetPt(void) { ppc_bridge(t_SetPt, "LWW", 'V'); }
static void wrap_TextFont(void) { ppc_bridge(t_TextFont, "W", 'V'); }
static void wrap_RGBBackColor(void) { ppc_bridge(t_RGBBackColor, "L", 'V'); }
static void wrap_SndDisposeChannel(void) { ppc_bridge(t_SndDisposeChannel, "LB", 'W'); }
static void wrap_DrawMenuBar(void) { ppc_bridge(t_DrawMenuBar, "", 'V'); }
static void wrap_ClipRect(void) { ppc_bridge(t_ClipRect, "L", 'V'); }
static void wrap_GetPicture(void) { ppc_bridge(t_GetPicture, "W", 'L'); }
static void wrap_SelectWindow(void) { ppc_bridge(t_SelectWindow, "L", 'V'); }
static void wrap_EnableItem(void) { ppc_bridge(t_EnableItem, "LW", 'V'); }
static void wrap_MenuKey(void) { ppc_bridge(t_MenuKey, "C", 'L'); }
static void wrap_SetCursor(void) { ppc_bridge(t_SetCursor, "L", 'V'); }
static void wrap_GetMainDevice(void) { ppc_bridge(t_GetMainDevice, "", 'L'); }
static void wrap_GetClip(void) { ppc_bridge(t_GetClip, "L", 'V'); }
static void wrap_ParamText(void) { ppc_bridge(t_ParamText, "LLLL", 'V'); }
static void wrap_SetClip(void) { ppc_bridge(t_SetClip, "L", 'V'); }
static void wrap_GetCIcon(void) { ppc_bridge(t_GetCIcon, "W", 'L'); }
static void wrap_DrawString(void) { ppc_bridge(t_DrawString, "L", 'V'); }
static void wrap_ClosePort(void) { ppc_bridge(t_ClosePort, "L", 'V'); }
static void wrap_ModalDialog(void) { ppc_bridge(t_ModalDialog, "LL", 'V'); }
static void wrap_SndNewChannel(void) { ppc_bridge(t_SndNewChannel, "LWLL", 'W'); }
static void wrap_KillControls(void) { ppc_bridge(t_KillControls, "L", 'V'); }
static void wrap_StringWidth(void) { ppc_bridge(t_StringWidth, "L", 'W'); }
static void wrap_LineTo(void) { ppc_bridge(t_LineTo, "WW", 'V'); }
static void wrap_TEDispose(void) { ppc_bridge(t_TEDispose, "L", 'V'); }
static void wrap_GetMenuHandle(void) { ppc_bridge(t_GetMenuHandle, "W", 'L'); }
static void wrap_NewControl(void) { ppc_bridge(t_NewControl, "LLLBWWWWL", 'L'); }
static void wrap_SetGDevice(void) { ppc_bridge(t_SetGDevice, "L", 'V'); }
static void wrap_InsertMenu(void) { ppc_bridge(t_InsertMenu, "LW", 'V'); }
static void wrap_RectRgn(void) { ppc_bridge(t_RectRgn, "LL", 'V'); }
static void wrap_GlobalToLocal(void) { ppc_bridge(t_GlobalToLocal, "L", 'V'); }
static void wrap_GetMenuItemText(void) { ppc_bridge(t_GetMenuItemText, "LWL", 'V'); }
static void wrap_OffsetRect(void) { ppc_bridge(t_OffsetRect, "LWW", 'V'); }
static void wrap_UseResFile(void) { ppc_bridge(t_UseResFile, "W", 'V'); }
static void wrap_CharWidth(void) { ppc_bridge(t_CharWidth, "C", 'W'); }
static void wrap_PtInRect(void) { ppc_bridge(t_PtInRect, "LL", 'B'); }
static void wrap_GetBackColor(void) { ppc_bridge(t_GetBackColor, "L", 'V'); }
static void wrap_DisposeRgn(void) { ppc_bridge(t_DisposeRgn, "L", 'V'); }
static void wrap_SystemClick(void) { ppc_bridge(t_SystemClick, "LL", 'V'); }
static void wrap_OpenPort(void) { ppc_bridge(t_OpenPort, "L", 'V'); }
static void wrap_SetEmptyRgn(void) { ppc_bridge(t_SetEmptyRgn, "L", 'V'); }
static void wrap_ShowHide(void) { ppc_bridge(t_ShowHide, "LB", 'V'); }
static void wrap_DisposeControl(void) { ppc_bridge(t_DisposeControl, "L", 'V'); }
static void wrap_StillDown(void) { ppc_bridge(t_StillDown, "", 'B'); }
static void wrap_TickCount(void) { ppc_bridge(t_TickCount, "", 'L'); }
static void wrap_FrameRect(void) { ppc_bridge(t_FrameRect, "L", 'V'); }
static void wrap_HiliteControl(void) { ppc_bridge(t_HiliteControl, "LW", 'V'); }
static void wrap_GetGDevice(void) { ppc_bridge(t_GetGDevice, "", 'L'); }
static void wrap_GetMenu(void) { ppc_bridge(t_GetMenu, "W", 'L'); }
static void wrap_InvalRgn(void) { ppc_bridge(t_InvalRgn, "L", 'V'); }
static void wrap_SectRect(void) { ppc_bridge(t_SectRect, "LLL", 'B'); }
static void wrap_GetDeviceList(void) { ppc_bridge(t_GetDeviceList, "", 'L'); }
static void wrap_UnionRgn(void) { ppc_bridge(t_UnionRgn, "LLL", 'V'); }
static void wrap_PlotCIcon(void) { ppc_bridge(t_PlotCIcon, "LL", 'V'); }
static void wrap_GetKeys(void) { ppc_bridge(t_GetKeys, "L", 'V'); }
static void wrap_InitMenus(void) { ppc_bridge(t_InitMenus, "", 'V'); }
static void wrap_GetNewDialog(void) { ppc_bridge(t_GetNewDialog, "WLL", 'L'); }
static void wrap_OpenCPort(void) { ppc_bridge(t_OpenCPort, "L", 'V'); }
static void wrap_TrackControl(void) { ppc_bridge(t_TrackControl, "LLL", 'W'); }
static void wrap_DisableItem(void) { ppc_bridge(t_DisableItem, "LW", 'V'); }
static void wrap_DiffRgn(void) { ppc_bridge(t_DiffRgn, "LLL", 'V'); }
static void wrap_GetFontInfo(void) { ppc_bridge(t_GetFontInfo, "L", 'V'); }
static void wrap_CopyMask(void) { ppc_bridge(t_CopyMask, "LLLLLL", 'V'); }
static void wrap_PaintRect(void) { ppc_bridge(t_PaintRect, "L", 'V'); }
static void wrap_UnionRect(void) { ppc_bridge(t_UnionRect, "LLL", 'V'); }
static void wrap_WaitNextEvent(void) { ppc_bridge(t_WaitNextEvent, "WLLL", 'B'); }
static void wrap_FrameRgn(void) { ppc_bridge(t_FrameRgn, "L", 'V'); }
static void wrap_FillRect(void) { ppc_bridge(t_FillRect, "LL", 'V'); }
static void wrap_GetResource(void) { ppc_bridge(t_GetResource, "LW", 'L'); }
static void wrap_SetRect(void) { ppc_bridge(t_SetRect, "LWWWW", 'V'); }
static void wrap_TEInit(void) { ppc_bridge(t_TEInit, "", 'V'); }
static void wrap_DragGrayRgn(void) { ppc_bridge(t_DragGrayRgn, "LLLLWL", 'L'); }
static void wrap_GetMouse(void) { ppc_bridge(t_GetMouse, "L", 'V'); }
static void wrap_FrontWindow(void) { ppc_bridge(t_FrontWindow, "", 'L'); }
static void wrap_SetPort(void) { ppc_bridge(t_SetPort, "L", 'V'); }
static void wrap_EmptyRgn(void) { ppc_bridge(t_EmptyRgn, "L", 'B'); }
static void wrap_ForeColor(void) { ppc_bridge(t_ForeColor, "L", 'V'); }
static void wrap_ShowWindow(void) { ppc_bridge(t_ShowWindow, "L", 'V'); }
static void wrap_FindControl(void) { ppc_bridge(t_FindControl, "LLL", 'W'); }
static void wrap_PtInRgn(void) { ppc_bridge(t_PtInRgn, "LL", 'B'); }
static void wrap_GetPort(void) { ppc_bridge(t_GetPort, "L", 'V'); }
static void wrap_TextSize(void) { ppc_bridge(t_TextSize, "W", 'V'); }
static void wrap_DisposeCIcon(void) { ppc_bridge(t_DisposeCIcon, "L", 'V'); }
static void wrap_CloseResFile(void) { ppc_bridge(t_CloseResFile, "W", 'V'); }
static void wrap_OffsetRgn(void) { ppc_bridge(t_OffsetRgn, "LWW", 'V'); }
static void wrap_InitFonts(void) { ppc_bridge(t_InitFonts, "", 'V'); }
static void wrap_InitCursor(void) { ppc_bridge(t_InitCursor, "", 'V'); }
static void wrap_DisposeWindow(void) { ppc_bridge(t_DisposeWindow, "L", 'V'); }
static void wrap_AppendResMenu(void) { ppc_bridge(t_AppendResMenu, "LL", 'V'); }
static void wrap_RGBForeColor(void) { ppc_bridge(t_RGBForeColor, "L", 'V'); }
static void wrap_MoveWindow(void) { ppc_bridge(t_MoveWindow, "LWWB", 'V'); }
static void wrap_HideWindow(void) { ppc_bridge(t_HideWindow, "L", 'V'); }
static void wrap_EraseRect(void) { ppc_bridge(t_EraseRect, "L", 'V'); }
static void wrap_SystemTask(void) { ppc_bridge(t_SystemTask, "", 'V'); }
static void wrap_DisposeDialog(void) { ppc_bridge(t_DisposeDialog, "L", 'V'); }
static void wrap_ReleaseResource(void) { ppc_bridge(t_ReleaseResource, "L", 'V'); }
static void wrap_InitWindows(void) { ppc_bridge(t_InitWindows, "", 'V'); }
static void wrap_ResError(void) { ppc_bridge(t_ResError, "", 'W'); }
static void wrap_InvalRect(void) { ppc_bridge(t_InvalRect, "L", 'V'); }
static void wrap_SetRectRgn(void) { ppc_bridge(t_SetRectRgn, "LWWWW", 'V'); }
static void wrap_MoveTo(void) { ppc_bridge(t_MoveTo, "WW", 'V'); }
static void wrap_SetWRefCon(void) { ppc_bridge(t_SetWRefCon, "LL", 'V'); }
static void wrap_EventAvail(void) { ppc_bridge(t_EventAvail, "WL", 'B'); }
static void wrap_CheckItem(void) { ppc_bridge(t_CheckItem, "LWB", 'V'); }
static void wrap_NewRgn(void) { ppc_bridge(t_NewRgn, "", 'L'); }
static void wrap_PenNormal(void) { ppc_bridge(t_PenNormal, "", 'V'); }
static void wrap_CopyBits(void) { ppc_bridge(t_CopyBits, "LLLLWL", 'V'); }
static void wrap_FrameOval(void) { ppc_bridge(t_FrameOval, "L", 'V'); }
static void wrap_BringToFront(void) { ppc_bridge(t_BringToFront, "L", 'V'); }
static void wrap_DrawPicture(void) { ppc_bridge(t_DrawPicture, "LL", 'V'); }
static void wrap_SndPlay(void) { ppc_bridge(t_SndPlay, "LLB", 'W'); }
static void wrap_GetForeColor(void) { ppc_bridge(t_GetForeColor, "L", 'V'); }
static void wrap_PenPat(void) { ppc_bridge(t_PenPat, "L", 'V'); }
static void wrap_SndDoCommand(void) { ppc_bridge(t_SndDoCommand, "LLB", 'W'); }
static void wrap_Button(void) { ppc_bridge(t_Button, "", 'B'); }
static void wrap_InitDialogs(void) { ppc_bridge(t_InitDialogs, "L", 'V'); }
static void wrap_EndUpdate(void) { ppc_bridge(t_EndUpdate, "L", 'V'); }
static void wrap_MenuSelect(void) { ppc_bridge(t_MenuSelect, "L", 'L'); }
static void wrap_DrawChar(void) { ppc_bridge(t_DrawChar, "C", 'V'); }
static void wrap_CurResFile(void) { ppc_bridge(t_CurResFile, "", 'W'); }
static void wrap_PenSize(void) { ppc_bridge(t_PenSize, "WW", 'V'); }
static void wrap_SysBeep(void) { ppc_bridge(t_SysBeep, "W", 'V'); }
static void wrap_InsetRect(void) { ppc_bridge(t_InsetRect, "LWW", 'V'); }
static void wrap_FindWindow(void) { ppc_bridge(t_FindWindow, "LL", 'W'); }
static void wrap_TEUpdate(void) { ppc_bridge(t_TEUpdate, "LL", 'V'); }
static void wrap_GetNextEvent(void) { ppc_bridge(t_GetNextEvent, "WL", 'B'); }
static void wrap_OpenDeskAcc(void) { ppc_bridge(t_OpenDeskAcc, "L", 'W'); }

void ppc_custom_SndSoundManagerVersion(void);
void ppc_custom_HSetFInfo(void);
void ppc_custom_LMSetGrayRgn(void);
void ppc_custom_HGetFInfo(void);
void ppc_custom_InsTime(void);
void ppc_custom_OpenRgn(void);
void ppc_custom_FrameRoundRect(void);
void ppc_custom_AEInstallEventHandler(void);
void ppc_custom_TEStyleNew(void);
void ppc_custom_ActivatePalette(void);
void ppc_custom_InvertRgn(void);
void ppc_custom_SetPortBits(void);
void ppc_custom_GetNewCWindow(void);
void ppc_custom_SetDialogItem(void);
void ppc_custom_BlockMove(void);
void ppc_custom_HUnlock(void);
void ppc_custom_MaxApplZone(void);
void ppc_custom_LMGetGrayRgn(void);
void ppc_custom_TextFace(void);
void ppc_custom_PrOpen(void);
void ppc_custom_PrClose(void);
void ppc_custom_FSWrite(void);
void ppc_custom_PrCloseDoc(void);
void ppc_custom_ObscureCursor(void);
void ppc_custom_HasDepth(void);
void ppc_custom_PrOpenDoc(void);
void ppc_custom_FSpOpenDF(void);
void ppc_custom_SndDoImmediate(void);
void ppc_custom_SetControlValue(void);
void ppc_custom_GetResourceSizeOnDisk(void);
void ppc_custom_GetString(void);
void ppc_custom_PrPicFile(void);
void ppc_custom_GetNewPalette(void);
void ppc_custom_GetControlValue(void);
void ppc_custom_SetDepth(void);
void ppc_custom_AECountItems(void);
void ppc_custom_GetNewWindow(void);
void ppc_custom_FSpDelete(void);
void ppc_custom_GetPalette(void);
void ppc_custom_GetIntlResource(void);
void ppc_custom_TESetAlignment(void);
void ppc_custom_Get1Resource(void);
void ppc_custom_FSRead(void);
void ppc_custom_NewHandle(void);
void ppc_custom_PrintDefault(void);
void ppc_custom_AEDisposeDesc(void);
void ppc_custom_Delay(void);
void ppc_custom_GetDialogItem(void);
void ppc_custom_DisposePtr(void);
void ppc_custom_GetDialogItemText(void);
void ppc_custom_SetControlMaximum(void);
void ppc_custom_SetPalette(void);
void ppc_custom_PrimeTime(void);
void ppc_custom_AEProcessAppleEvent(void);
void ppc_custom_AEGetNthPtr(void);
void ppc_custom_TestDeviceAttribute(void);
void ppc_custom_CustomGetFile(void);
void ppc_custom_DisposeCCursor(void);
void ppc_custom_GetGrayRgn(void);
void ppc_custom_HCreate(void);
void ppc_custom_GetIndPattern(void);
void ppc_custom_AEGetParamDesc(void);
void ppc_custom_SetDialogItemText(void);
void ppc_custom_SetCurrentA5(void);
void ppc_custom_NewRoutineDescriptor(void);
void ppc_custom_NewPtrClear(void);
void ppc_custom_TEStyleInsert(void);
void ppc_custom_GetIndString(void);
void ppc_custom_FSpGetFInfo(void);
void ppc_custom_PrOpenPage(void);
void ppc_custom_PrValidate(void);
void ppc_custom_GetToolTrapAddress(void);
void ppc_custom_FSClose(void);
void ppc_custom_StringToNum(void);
void ppc_custom_HOpen(void);
void ppc_custom_LMSetMBarHeight(void);
void ppc_custom_IUDatePString(void);
void ppc_custom_SelectDialogItemText(void);
void ppc_custom_TEUseStyleScrap(void);
void ppc_custom_PrClosePage(void);
void ppc_custom_FSpCreate(void);
void ppc_custom_CloseRgn(void);
void ppc_custom_HGetState(void);
void ppc_custom_NewCWindow(void);
void ppc_custom_HSetState(void);
void ppc_custom_CloseCPort(void);
void ppc_custom_HDelete(void);
void ppc_custom_GetDateTime(void);
void ppc_custom_TEScroll(void);
void ppc_custom_FindDialogItem(void);
void ppc_custom_CustomPutFile(void);
void ppc_custom_FindFolder(void);
void ppc_custom_Gestalt(void);
void ppc_custom_MoreMasters(void);
void ppc_custom_TETextBox(void);
void ppc_custom_GetCCursor(void);
void ppc_custom_SetControlTitle(void);
void ppc_custom_StopAlert(void);
void ppc_custom_UprText(void);
void ppc_custom_GetEOF(void);
void ppc_custom_FlushEvents(void);
void ppc_custom_LMGetMBarHeight(void);
void ppc_custom_HandToHand(void);
void ppc_custom_PrJobDialog(void);
void ppc_custom_SetFPos(void);
void ppc_custom_SetCCursor(void);
void ppc_custom_RmvTime(void);
void ppc_custom_NumToString(void);
void ppc_custom_MemError(void);
void ppc_custom_GetDblTime(void);
void ppc_custom_DisposeHandle(void);
void ppc_custom_HLock(void);
void ppc_custom_PrError(void);
void ppc_custom_NewPtr(void);
void ppc_custom_atan(void);
void ppc_custom_cos(void);
void ppc_custom_sqrt(void);
void ppc_custom_sin(void);
void ppc_custom_atan2(void);

void ppc_import_impl(unsigned idx) {
    switch (idx) {
    case 0: /* SndSoundManagerVersion */ ppc_custom_SndSoundManagerVersion(); break;
    case 1: /* HiliteWindow */ wrap_HiliteWindow(); break;
    case 2: /* HSetFInfo */ ppc_custom_HSetFInfo(); break;
    case 3: /* InitGraf */ wrap_InitGraf(); break;
    case 4: /* SectRgn */ wrap_SectRgn(); break;
    case 5: /* LocalToGlobal */ wrap_LocalToGlobal(); break;
    case 6: /* LMSetGrayRgn */ ppc_custom_LMSetGrayRgn(); break;
    case 7: /* HGetFInfo */ ppc_custom_HGetFInfo(); break;
    case 8: /* DeleteMenu */ wrap_DeleteMenu(); break;
    case 9: /* Pt2Rect */ wrap_Pt2Rect(); break;
    case 10: /* BeginUpdate */ wrap_BeginUpdate(); break;
    case 11: /* InsTime */ ppc_custom_InsTime(); break;
    case 12: /* OpenRgn */ ppc_custom_OpenRgn(); break;
    case 13: /* FrameRoundRect */ ppc_custom_FrameRoundRect(); break;
    case 14: /* BackColor */ wrap_BackColor(); break;
    case 15: /* CopyRgn */ wrap_CopyRgn(); break;
    case 16: /* ExitToShell */ wrap_ExitToShell(); break;
    case 17: /* AEInstallEventHandler */ ppc_custom_AEInstallEventHandler(); break;
    case 18: /* HiliteMenu */ wrap_HiliteMenu(); break;
    case 19: /* SetPt */ wrap_SetPt(); break;
    case 20: /* TextFont */ wrap_TextFont(); break;
    case 21: /* RGBBackColor */ wrap_RGBBackColor(); break;
    case 22: /* TEStyleNew */ ppc_custom_TEStyleNew(); break;
    case 23: /* ActivatePalette */ ppc_custom_ActivatePalette(); break;
    case 24: /* InvertRgn */ ppc_custom_InvertRgn(); break;
    case 25: /* SndDisposeChannel */ wrap_SndDisposeChannel(); break;
    case 26: /* DrawMenuBar */ wrap_DrawMenuBar(); break;
    case 27: /* ClipRect */ wrap_ClipRect(); break;
    case 28: /* SetPortBits */ ppc_custom_SetPortBits(); break;
    case 29: /* GetNewCWindow */ ppc_custom_GetNewCWindow(); break;
    case 30: /* SetDialogItem */ ppc_custom_SetDialogItem(); break;
    case 31: /* GetPicture */ wrap_GetPicture(); break;
    case 32: /* SelectWindow */ wrap_SelectWindow(); break;
    case 33: /* BlockMove */ ppc_custom_BlockMove(); break;
    case 34: /* EnableItem */ wrap_EnableItem(); break;
    case 35: /* MenuKey */ wrap_MenuKey(); break;
    case 36: /* HUnlock */ ppc_custom_HUnlock(); break;
    case 37: /* MaxApplZone */ ppc_custom_MaxApplZone(); break;
    case 38: /* LMGetGrayRgn */ ppc_custom_LMGetGrayRgn(); break;
    case 39: /* TextFace */ ppc_custom_TextFace(); break;
    case 40: /* SetCursor */ wrap_SetCursor(); break;
    case 41: /* GetMainDevice */ wrap_GetMainDevice(); break;
    case 42: /* PrOpen */ ppc_custom_PrOpen(); break;
    case 43: /* PrClose */ ppc_custom_PrClose(); break;
    case 44: /* GetClip */ wrap_GetClip(); break;
    case 45: /* FSWrite */ ppc_custom_FSWrite(); break;
    case 46: /* PrCloseDoc */ ppc_custom_PrCloseDoc(); break;
    case 47: /* ParamText */ wrap_ParamText(); break;
    case 48: /* SetClip */ wrap_SetClip(); break;
    case 49: /* ObscureCursor */ ppc_custom_ObscureCursor(); break;
    case 50: /* GetCIcon */ wrap_GetCIcon(); break;
    case 51: /* DrawString */ wrap_DrawString(); break;
    case 52: /* ClosePort */ wrap_ClosePort(); break;
    case 53: /* ModalDialog */ wrap_ModalDialog(); break;
    case 54: /* SndNewChannel */ wrap_SndNewChannel(); break;
    case 55: /* KillControls */ wrap_KillControls(); break;
    case 56: /* StringWidth */ wrap_StringWidth(); break;
    case 57: /* HasDepth */ ppc_custom_HasDepth(); break;
    case 58: /* PrOpenDoc */ ppc_custom_PrOpenDoc(); break;
    case 59: /* LineTo */ wrap_LineTo(); break;
    case 60: /* TEDispose */ wrap_TEDispose(); break;
    case 61: /* GetMenuHandle */ wrap_GetMenuHandle(); break;
    case 62: /* FSpOpenDF */ ppc_custom_FSpOpenDF(); break;
    case 63: /* NewControl */ wrap_NewControl(); break;
    case 64: /* SndDoImmediate */ ppc_custom_SndDoImmediate(); break;
    case 65: /* SetGDevice */ wrap_SetGDevice(); break;
    case 66: /* InsertMenu */ wrap_InsertMenu(); break;
    case 67: /* SetControlValue */ ppc_custom_SetControlValue(); break;
    case 68: /* RectRgn */ wrap_RectRgn(); break;
    case 69: /* GlobalToLocal */ wrap_GlobalToLocal(); break;
    case 70: /* GetResourceSizeOnDisk */ ppc_custom_GetResourceSizeOnDisk(); break;
    case 71: /* GetMenuItemText */ wrap_GetMenuItemText(); break;
    case 72: /* GetString */ ppc_custom_GetString(); break;
    case 73: /* OffsetRect */ wrap_OffsetRect(); break;
    case 74: /* PrPicFile */ ppc_custom_PrPicFile(); break;
    case 75: /* GetNewPalette */ ppc_custom_GetNewPalette(); break;
    case 76: /* UseResFile */ wrap_UseResFile(); break;
    case 77: /* CharWidth */ wrap_CharWidth(); break;
    case 78: /* GetControlValue */ ppc_custom_GetControlValue(); break;
    case 79: /* PtInRect */ wrap_PtInRect(); break;
    case 80: /* SetDepth */ ppc_custom_SetDepth(); break;
    case 81: /* GetBackColor */ wrap_GetBackColor(); break;
    case 82: /* AECountItems */ ppc_custom_AECountItems(); break;
    case 83: /* GetNewWindow */ ppc_custom_GetNewWindow(); break;
    case 84: /* FSpDelete */ ppc_custom_FSpDelete(); break;
    case 85: /* GetPalette */ ppc_custom_GetPalette(); break;
    case 86: /* GetIntlResource */ ppc_custom_GetIntlResource(); break;
    case 87: /* TESetAlignment */ ppc_custom_TESetAlignment(); break;
    case 88: /* DisposeRgn */ wrap_DisposeRgn(); break;
    case 89: /* Get1Resource */ ppc_custom_Get1Resource(); break;
    case 90: /* FSRead */ ppc_custom_FSRead(); break;
    case 91: /* SystemClick */ wrap_SystemClick(); break;
    case 92: /* OpenPort */ wrap_OpenPort(); break;
    case 93: /* SetEmptyRgn */ wrap_SetEmptyRgn(); break;
    case 94: /* NewHandle */ ppc_custom_NewHandle(); break;
    case 95: /* ShowHide */ wrap_ShowHide(); break;
    case 96: /* PrintDefault */ ppc_custom_PrintDefault(); break;
    case 97: /* DisposeControl */ wrap_DisposeControl(); break;
    case 98: /* AEDisposeDesc */ ppc_custom_AEDisposeDesc(); break;
    case 99: /* Delay */ ppc_custom_Delay(); break;
    case 100: /* StillDown */ wrap_StillDown(); break;
    case 101: /* TickCount */ wrap_TickCount(); break;
    case 102: /* GetDialogItem */ ppc_custom_GetDialogItem(); break;
    case 103: /* FrameRect */ wrap_FrameRect(); break;
    case 104: /* HiliteControl */ wrap_HiliteControl(); break;
    case 105: /* GetGDevice */ wrap_GetGDevice(); break;
    case 106: /* GetMenu */ wrap_GetMenu(); break;
    case 107: /* InvalRgn */ wrap_InvalRgn(); break;
    case 108: /* SectRect */ wrap_SectRect(); break;
    case 109: /* DisposePtr */ ppc_custom_DisposePtr(); break;
    case 110: /* GetDeviceList */ wrap_GetDeviceList(); break;
    case 111: /* GetDialogItemText */ ppc_custom_GetDialogItemText(); break;
    case 112: /* SetControlMaximum */ ppc_custom_SetControlMaximum(); break;
    case 113: /* UnionRgn */ wrap_UnionRgn(); break;
    case 114: /* SetPalette */ ppc_custom_SetPalette(); break;
    case 115: /* PlotCIcon */ wrap_PlotCIcon(); break;
    case 116: /* PrimeTime */ ppc_custom_PrimeTime(); break;
    case 117: /* AEProcessAppleEvent */ ppc_custom_AEProcessAppleEvent(); break;
    case 118: /* AEGetNthPtr */ ppc_custom_AEGetNthPtr(); break;
    case 119: /* GetKeys */ wrap_GetKeys(); break;
    case 120: /* TestDeviceAttribute */ ppc_custom_TestDeviceAttribute(); break;
    case 121: /* InitMenus */ wrap_InitMenus(); break;
    case 122: /* GetNewDialog */ wrap_GetNewDialog(); break;
    case 123: /* CustomGetFile */ ppc_custom_CustomGetFile(); break;
    case 124: /* OpenCPort */ wrap_OpenCPort(); break;
    case 125: /* DisposeCCursor */ ppc_custom_DisposeCCursor(); break;
    case 126: /* GetGrayRgn */ ppc_custom_GetGrayRgn(); break;
    case 127: /* HCreate */ ppc_custom_HCreate(); break;
    case 128: /* TrackControl */ wrap_TrackControl(); break;
    case 129: /* DisableItem */ wrap_DisableItem(); break;
    case 130: /* GetIndPattern */ ppc_custom_GetIndPattern(); break;
    case 131: /* AEGetParamDesc */ ppc_custom_AEGetParamDesc(); break;
    case 132: /* DiffRgn */ wrap_DiffRgn(); break;
    case 133: /* GetFontInfo */ wrap_GetFontInfo(); break;
    case 134: /* CopyMask */ wrap_CopyMask(); break;
    case 135: /* SetDialogItemText */ ppc_custom_SetDialogItemText(); break;
    case 136: /* PaintRect */ wrap_PaintRect(); break;
    case 137: /* UnionRect */ wrap_UnionRect(); break;
    case 138: /* WaitNextEvent */ wrap_WaitNextEvent(); break;
    case 139: /* FrameRgn */ wrap_FrameRgn(); break;
    case 140: /* FillRect */ wrap_FillRect(); break;
    case 141: /* GetResource */ wrap_GetResource(); break;
    case 142: /* SetRect */ wrap_SetRect(); break;
    case 143: /* TEInit */ wrap_TEInit(); break;
    case 144: /* DragGrayRgn */ wrap_DragGrayRgn(); break;
    case 145: /* SetCurrentA5 */ ppc_custom_SetCurrentA5(); break;
    case 146: /* NewRoutineDescriptor */ ppc_custom_NewRoutineDescriptor(); break;
    case 147: /* NewPtrClear */ ppc_custom_NewPtrClear(); break;
    case 148: /* GetMouse */ wrap_GetMouse(); break;
    case 149: /* TEStyleInsert */ ppc_custom_TEStyleInsert(); break;
    case 150: /* GetIndString */ ppc_custom_GetIndString(); break;
    case 151: /* FSpGetFInfo */ ppc_custom_FSpGetFInfo(); break;
    case 152: /* FrontWindow */ wrap_FrontWindow(); break;
    case 153: /* PrOpenPage */ ppc_custom_PrOpenPage(); break;
    case 154: /* SetPort */ wrap_SetPort(); break;
    case 155: /* PrValidate */ ppc_custom_PrValidate(); break;
    case 156: /* GetToolTrapAddress */ ppc_custom_GetToolTrapAddress(); break;
    case 157: /* EmptyRgn */ wrap_EmptyRgn(); break;
    case 158: /* FSClose */ ppc_custom_FSClose(); break;
    case 159: /* ForeColor */ wrap_ForeColor(); break;
    case 160: /* ShowWindow */ wrap_ShowWindow(); break;
    case 161: /* StringToNum */ ppc_custom_StringToNum(); break;
    case 162: /* FindControl */ wrap_FindControl(); break;
    case 163: /* PtInRgn */ wrap_PtInRgn(); break;
    case 164: /* GetPort */ wrap_GetPort(); break;
    case 165: /* TextSize */ wrap_TextSize(); break;
    case 166: /* DisposeCIcon */ wrap_DisposeCIcon(); break;
    case 167: /* CloseResFile */ wrap_CloseResFile(); break;
    case 168: /* OffsetRgn */ wrap_OffsetRgn(); break;
    case 169: /* InitFonts */ wrap_InitFonts(); break;
    case 170: /* InitCursor */ wrap_InitCursor(); break;
    case 171: /* DisposeWindow */ wrap_DisposeWindow(); break;
    case 172: /* AppendResMenu */ wrap_AppendResMenu(); break;
    case 173: /* HOpen */ ppc_custom_HOpen(); break;
    case 174: /* RGBForeColor */ wrap_RGBForeColor(); break;
    case 175: /* LMSetMBarHeight */ ppc_custom_LMSetMBarHeight(); break;
    case 176: /* IUDatePString */ ppc_custom_IUDatePString(); break;
    case 177: /* SelectDialogItemText */ ppc_custom_SelectDialogItemText(); break;
    case 178: /* TEUseStyleScrap */ ppc_custom_TEUseStyleScrap(); break;
    case 179: /* PrClosePage */ ppc_custom_PrClosePage(); break;
    case 180: /* FSpCreate */ ppc_custom_FSpCreate(); break;
    case 181: /* MoveWindow */ wrap_MoveWindow(); break;
    case 182: /* CloseRgn */ ppc_custom_CloseRgn(); break;
    case 183: /* HGetState */ ppc_custom_HGetState(); break;
    case 184: /* HideWindow */ wrap_HideWindow(); break;
    case 185: /* NewCWindow */ ppc_custom_NewCWindow(); break;
    case 186: /* HSetState */ ppc_custom_HSetState(); break;
    case 187: /* EraseRect */ wrap_EraseRect(); break;
    case 188: /* SystemTask */ wrap_SystemTask(); break;
    case 189: /* DisposeDialog */ wrap_DisposeDialog(); break;
    case 190: /* CloseCPort */ ppc_custom_CloseCPort(); break;
    case 191: /* ReleaseResource */ wrap_ReleaseResource(); break;
    case 192: /* InitWindows */ wrap_InitWindows(); break;
    case 193: /* HDelete */ ppc_custom_HDelete(); break;
    case 194: /* GetDateTime */ ppc_custom_GetDateTime(); break;
    case 195: /* ResError */ wrap_ResError(); break;
    case 196: /* InvalRect */ wrap_InvalRect(); break;
    case 197: /* SetRectRgn */ wrap_SetRectRgn(); break;
    case 198: /* TEScroll */ ppc_custom_TEScroll(); break;
    case 199: /* FindDialogItem */ ppc_custom_FindDialogItem(); break;
    case 200: /* MoveTo */ wrap_MoveTo(); break;
    case 201: /* SetWRefCon */ wrap_SetWRefCon(); break;
    case 202: /* CustomPutFile */ ppc_custom_CustomPutFile(); break;
    case 203: /* FindFolder */ ppc_custom_FindFolder(); break;
    case 204: /* Gestalt */ ppc_custom_Gestalt(); break;
    case 205: /* MoreMasters */ ppc_custom_MoreMasters(); break;
    case 206: /* TETextBox */ ppc_custom_TETextBox(); break;
    case 207: /* EventAvail */ wrap_EventAvail(); break;
    case 208: /* CheckItem */ wrap_CheckItem(); break;
    case 209: /* GetCCursor */ ppc_custom_GetCCursor(); break;
    case 210: /* NewRgn */ wrap_NewRgn(); break;
    case 211: /* SetControlTitle */ ppc_custom_SetControlTitle(); break;
    case 212: /* StopAlert */ ppc_custom_StopAlert(); break;
    case 213: /* PenNormal */ wrap_PenNormal(); break;
    case 214: /* UprText */ ppc_custom_UprText(); break;
    case 215: /* CopyBits */ wrap_CopyBits(); break;
    case 216: /* GetEOF */ ppc_custom_GetEOF(); break;
    case 217: /* FrameOval */ wrap_FrameOval(); break;
    case 218: /* FlushEvents */ ppc_custom_FlushEvents(); break;
    case 219: /* BringToFront */ wrap_BringToFront(); break;
    case 220: /* DrawPicture */ wrap_DrawPicture(); break;
    case 221: /* SndPlay */ wrap_SndPlay(); break;
    case 222: /* GetForeColor */ wrap_GetForeColor(); break;
    case 223: /* PenPat */ wrap_PenPat(); break;
    case 224: /* SndDoCommand */ wrap_SndDoCommand(); break;
    case 225: /* LMGetMBarHeight */ ppc_custom_LMGetMBarHeight(); break;
    case 226: /* HandToHand */ ppc_custom_HandToHand(); break;
    case 227: /* PrJobDialog */ ppc_custom_PrJobDialog(); break;
    case 228: /* Button */ wrap_Button(); break;
    case 229: /* SetFPos */ ppc_custom_SetFPos(); break;
    case 230: /* InitDialogs */ wrap_InitDialogs(); break;
    case 231: /* SetCCursor */ ppc_custom_SetCCursor(); break;
    case 232: /* RmvTime */ ppc_custom_RmvTime(); break;
    case 233: /* EndUpdate */ wrap_EndUpdate(); break;
    case 234: /* MenuSelect */ wrap_MenuSelect(); break;
    case 235: /* DrawChar */ wrap_DrawChar(); break;
    case 236: /* NumToString */ ppc_custom_NumToString(); break;
    case 237: /* CurResFile */ wrap_CurResFile(); break;
    case 238: /* PenSize */ wrap_PenSize(); break;
    case 239: /* MemError */ ppc_custom_MemError(); break;
    case 240: /* SysBeep */ wrap_SysBeep(); break;
    case 241: /* GetDblTime */ ppc_custom_GetDblTime(); break;
    case 242: /* DisposeHandle */ ppc_custom_DisposeHandle(); break;
    case 243: /* HLock */ ppc_custom_HLock(); break;
    case 244: /* PrError */ ppc_custom_PrError(); break;
    case 245: /* InsetRect */ wrap_InsetRect(); break;
    case 246: /* FindWindow */ wrap_FindWindow(); break;
    case 247: /* TEUpdate */ wrap_TEUpdate(); break;
    case 248: /* GetNextEvent */ wrap_GetNextEvent(); break;
    case 249: /* OpenDeskAcc */ wrap_OpenDeskAcc(); break;
    case 250: /* NewPtr */ ppc_custom_NewPtr(); break;
    case 251: /* atan */ ppc_custom_atan(); break;
    case 252: /* cos */ ppc_custom_cos(); break;
    case 253: /* sqrt */ ppc_custom_sqrt(); break;
    case 254: /* sin */ ppc_custom_sin(); break;
    case 255: /* atan2 */ ppc_custom_atan2(); break;
    default:
        rt_fatal("unimplemented import %u", idx);
    }
}
