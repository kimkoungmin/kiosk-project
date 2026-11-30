#!/usr/bin/env python3
"""IAR EWARM 프로젝트 파일(Project.eww / .ewp / .ewd)을 만든다.
파일 목록을 바꾼 뒤 다시 실행: python3 tools/gen_iar_project.py  (TIME_TO_GO_IAR 폴더에서)
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEVICE = "STM32F103VE\tST STM32F103VE"
CORTEX_M3 = "38"

GROUPS = [
    ("App", ["app/app_TimeToGo.c", "app/ttg_core.c", "app/ttg_ui.c", "app/ttg_view.c", "app/ttg_font.c",
             "app/ttg_config.h", "app/ttg_core.h", "app/ttg_ui.h", "app/ttg_view.h", "app/ttg_text.h", "app/ttg_font.h"]),
    ("BSP", ["bsp/startup_iar.c", "bsp/bsp.c", "bsp/glcd.c", "bsp/clcd.c", "bsp/comm.c",
             "bsp/bsp.h", "bsp/includes.h", "bsp/stm32f10x_min.h", "bsp/stm32f103ve_iar.icf"]),
    ("uCOS-II", ["ucos/Source/os_core.c", "ucos/Source/os_flag.c", "ucos/Source/os_mbox.c", "ucos/Source/os_mem.c",
                 "ucos/Source/os_mutex.c", "ucos/Source/os_q.c", "ucos/Source/os_sem.c", "ucos/Source/os_task.c",
                 "ucos/Source/os_time.c", "ucos/Source/os_tmr.c",
                 "ucos/Port/os_cpu_c.c", "ucos/Port/IAR/os_cpu_a.asm", "ucos/Port/IAR/os_cpu.h",
                 "ucos/Cfg/os_cfg.h", "ucos/Cfg/app_cfg.h"]),
]
INCLUDES = ["app", "bsp", "ucos\\Source", "ucos\\Cfg", "ucos\\Port\\IAR"]


def opt(name, *states, version=None):
    v = "" if version is None else "                    <version>%s</version>\n" % version
    s = "".join("                    <state>%s</state>\n" % x for x in states) if states else "                    <state></state>\n"
    return "                <option>\n                    <name>%s</name>\n%s%s                </option>\n" % (name, v, s)


def settings(name, archive, version, options):
    return ("        <settings>\n            <name>%s</name>\n            <archiveVersion>%s</archiveVersion>\n"
            "            <data>\n                <version>%s</version>\n                <wantNonLocal>1</wantNonLocal>\n"
            "                <debug>1</debug>\n%s            </data>\n        </settings>\n") % (name, archive, version, "".join(options))


def ewp():
    inc = ["$PROJ_DIR$\\" + i for i in INCLUDES]
    general = settings("General", 3, 29, [
        opt("ExePath", "Debug\\Exe"), opt("ObjPath", "Debug\\Obj"), opt("ListPath", "Debug\\List"),
        opt("GEndianMode", "0"),
        opt("GBECoreSlave", CORTEX_M3, version=26),
        opt("CoreVariant", CORTEX_M3, version=26),
        opt("GFPUCoreSlave2", CORTEX_M3, version=26),
        opt("OGCoreOrChip", "1"),
        opt("OGChipSelectEditMenu", DEVICE),
        opt("GFPUDeviceSlave", DEVICE),
        opt("GRuntimeLibSelect", "1", version=0),
        opt("GRuntimeLibSelectSlave", "1", version=0),
        opt("RTConfigPath2", "$TOOLKIT_DIR$\\inc\\c\\DLib_Config_Normal.h"),
        opt("GenLowLevelInterface", "1"),
        opt("OGPrintfVariant", "1", version=0),
        opt("OGScanfVariant", "1", version=0),
        opt("FPU2", "0", version=0),
        opt("NrRegs", "0", version=0),
    ])
    iccarm = settings("ICCARM", 2, 34, [
        opt("CCDefines", "STM32F10X_HD"),
        opt("CCIncludePath2", *inc),
        opt("CCOptLevel", "1"), opt("CCOptLevelSlave", "1"),
        opt("CCLangSelect", "0"), opt("IccLang", "0"), opt("IccCDialect", "1"),
        opt("IccAllowVLA", "0"), opt("CCDebugInfo", "1"),
        opt("CCDiagSuppress", "Pa082,Pe550,Pe177"),
        opt("OutputFile", "$FILE_BNAME$.o"),
    ])
    aarm = settings("AARM", 2, 10, [
        opt("AUserIncludes", *inc),
        opt("ADebug", "1"),
        opt("AObjPrefix", "1"),
    ])
    objcopy = settings("OBJCOPY", 0, 1, [
        opt("OOCOutputFormat", "1", version=3),
        opt("OCOutputOverride", "0"),
        opt("OOCOutputFile", "TIME_TO_GO.hex"),
        opt("OOCCommandLineProducer", "1"),
        opt("OOCObjCopyEnable", "1"),
    ])
    ilink = settings("ILINK", 0, 20, [
        opt("IlinkOutputFile", "TIME_TO_GO.out"),
        opt("IlinkIcfOverride", "1"),
        opt("IlinkIcfFile", "$PROJ_DIR$\\bsp\\stm32f103ve_iar.icf"),
        opt("IlinkProgramEntryLabelSelect", "0"),
        opt("IlinkProgramEntryLabel", "__iar_program_start"),
        opt("IlinkMapFile", "1"),
        opt("IlinkLogFile", "0"),
        opt("IlinkDebugInfoEnable", "1"),
    ])
    groups = ""
    for name, files in GROUPS:
        groups += "    <group>\n        <name>%s</name>\n" % name
        for f in files:
            groups += "        <file>\n            <name>$PROJ_DIR$\\%s</name>\n        </file>\n" % f.replace("/", "\\")
        groups += "    </group>\n"
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<project>\n    <fileVersion>3</fileVersion>\n'
            "    <configuration>\n        <name>Debug</name>\n        <toolchain>\n            <name>ARM</name>\n"
            "        </toolchain>\n        <debug>1</debug>\n" + general + iccarm + aarm + objcopy + ilink +
            "    </configuration>\n" + groups + "</project>\n")


def ewd(driver):
    cspy = settings("C-SPY", 2, 28, [
        opt("CInput", "1"), opt("CEndian", "1"), opt("CProcessor", "1"), opt("OCVariant", "0"),
        opt("MacOverride", "0"), opt("MemOverride", "0"),
        opt("RunToEnable", "1"), opt("RunToName", "main"),
        opt("OCDownloadSuppressDownload", "0"), opt("OCDownloadVerifyAll", "1"),
        opt("OCDynDriverList", driver),
        opt("UseFlashLoader", "1"), opt("CLowLevel", "1"), opt("OCBE8Slave", "1"), opt("CDevice", "1"),
        opt("OverrideDefFlashBoard", "0"),
    ])
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<project>\n    <fileVersion>3</fileVersion>\n'
            "    <configuration>\n        <name>Debug</name>\n        <toolchain>\n            <name>ARM</name>\n"
            "        </toolchain>\n        <debug>1</debug>\n" + cspy + "    </configuration>\n</project>\n")


EWW = ('<?xml version="1.0" encoding="UTF-8"?>\n<workspace>\n    <project>\n'
       "        <path>$WS_DIR$\\Project.ewp</path>\n    </project>\n    <batchBuild/>\n</workspace>\n")

if __name__ == "__main__":
    for f in sum((g[1] for g in GROUPS), []):
        assert os.path.exists(os.path.join(ROOT, f)), "없는 파일: " + f
    with open(os.path.join(ROOT, "Project.ewp"), "w", newline="\r\n") as f:
        f.write(ewp())
    with open(os.path.join(ROOT, "Project.ewd"), "w", newline="\r\n") as f:
        f.write(ewd(os.environ.get("TTG_DEBUGGER", "STLINK_ID")))
    with open(os.path.join(ROOT, "Project.eww"), "w", newline="\r\n") as f:
        f.write(EWW)
    print("Project.eww / Project.ewp / Project.ewd 생성")
