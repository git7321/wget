# Microsoft Developer Studio Project File - Name="wget" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=wget - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "WGET.MAK".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "WGET.MAK" CFG="wget - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "wget - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe
# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "."
# PROP BASE Intermediate_Dir "."
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "."
# PROP Intermediate_Dir "."
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MD /W3 /Gy /I "..\openssl\inc32" /D "WIN32" /D "NDEBUG" /D WINVER=0x0400 /D "_CONSOLE" /D "_MBCS" /D "HAVE_OPENSSL" /D "WIN32_LEAN_AND_MEAN" /FD /Oxs /GF /GL /c
# ADD CPP /nologo /MD /W3 /Gy /I "..\openssl\inc32" /D "WIN32" /D "NDEBUG" /D WINVER=0x0400 /D "_CONSOLE" /D "_MBCS" /D "HAVE_OPENSSL" /D "WIN32_LEAN_AND_MEAN" /FD /Oxs /GF /GL /c
# ADD BASE RSC /l 0x409 /c 1252 /d "NDEBUG"
# ADD RSC /l 0x409 /c 1252 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ..\zlib\zlib.lib kernel32.lib wsock32.lib ..\openssl\out32dll\libeay32.lib ..\openssl\out32dll\ssleay32.lib msvcrt.lib /nologo /base:"0x78620000" /version:5.2 /debug /machine:I386 /osversion:5.2 /nodefaultlib /subsystem:console,4.0 /opt:ref,icf,nowin98 /release /ltcg
# ADD LINK32 ..\zlib\zlib.lib kernel32.lib wsock32.lib ..\openssl\out32dll\libeay32.lib ..\openssl\out32dll\ssleay32.lib msvcrt.lib /nologo /base:"0x78620000" /version:5.2 /debug /machine:I386 /osversion:5.2 /nodefaultlib /subsystem:console,4.0 /opt:ref,icf,nowin98 /release /ltcg
# Begin Target

# Name "wget - Win32 Release"
# Begin Source File

SOURCE=.\cmpt.c
# End Source File
# Begin Source File

SOURCE=.\connect.c
# End Source File
# Begin Source File

SOURCE=.\connect.h
# End Source File
# Begin Source File

SOURCE=.\convert.c
# End Source File
# Begin Source File

SOURCE=.\convert.h
# End Source File
# Begin Source File

SOURCE=.\cookies.c
# End Source File
# Begin Source File

SOURCE=.\cookies.h
# End Source File
# Begin Source File

SOURCE=".\ftp-basic.c"
# End Source File
# Begin Source File

SOURCE=".\ftp-ls.c"
# End Source File
# Begin Source File

SOURCE=".\ftp-opie.c"
# End Source File
# Begin Source File

SOURCE=.\ftp.c
# End Source File
# Begin Source File

SOURCE=.\ftp.h
# End Source File
# Begin Source File

SOURCE=".\gen-md5.c"
# End Source File
# Begin Source File

SOURCE=".\gen-md5.h"
# End Source File
# Begin Source File

SOURCE=.\getopt.c
# End Source File
# Begin Source File

SOURCE=.\getopt.h
# End Source File
# Begin Source File

SOURCE=.\hash.c
# End Source File
# Begin Source File

SOURCE=.\hash.h
# End Source File
# Begin Source File

SOURCE=.\host.c
# End Source File
# Begin Source File

SOURCE=.\host.h
# End Source File
# Begin Source File

SOURCE=".\html-parse.c"
# End Source File
# Begin Source File

SOURCE=".\html-parse.h"
# End Source File
# Begin Source File

SOURCE=".\html-url.c"
# End Source File
# Begin Source File

SOURCE=".\http-ntlm.c"
# End Source File
# Begin Source File

SOURCE=".\http-ntlm.h"
# End Source File
# Begin Source File

SOURCE=.\http.c
# End Source File
# Begin Source File

SOURCE=.\http.h
# End Source File
# Begin Source File

SOURCE=.\init.c
# End Source File
# Begin Source File

SOURCE=.\init.h
# End Source File
# Begin Source File

SOURCE=.\log.c
# End Source File
# Begin Source File

SOURCE=.\log.h
# End Source File
# Begin Source File

SOURCE=.\main.c
# End Source File
# Begin Source File

SOURCE=.\mswindows.c
# End Source File
# Begin Source File

SOURCE=.\mswindows.h
# End Source File
# Begin Source File

SOURCE=.\netrc.c
# End Source File
# Begin Source File

SOURCE=.\netrc.h
# End Source File
# Begin Source File

SOURCE=".\openssl.c"
# End Source File
# Begin Source File

SOURCE=.\options.h
# End Source File
# Begin Source File

SOURCE=.\progress.c
# End Source File
# Begin Source File

SOURCE=.\progress.h
# End Source File
# Begin Source File

SOURCE=.\ptimer.c
# End Source File
# Begin Source File

SOURCE=.\ptimer.h
# End Source File
# Begin Source File

SOURCE=.\recur.c
# End Source File
# Begin Source File

SOURCE=.\recur.h
# End Source File
# Begin Source File

SOURCE=.\res.c
# End Source File
# Begin Source File

SOURCE=.\res.h
# End Source File
# Begin Source File

SOURCE=.\retr.c
# End Source File
# Begin Source File

SOURCE=.\retr.h
# End Source File
# Begin Source File

SOURCE=".\safe-ctype.c"
# End Source File
# Begin Source File

SOURCE=".\safe-ctype.h"
# End Source File
# Begin Source File

SOURCE=.\spider.c
# End Source File
# Begin Source File

SOURCE=.\spider.h
# End Source File
# Begin Source File

SOURCE=".\ssl.h"
# End Source File
# Begin Source File

SOURCE=.\sysdep.h
# End Source File
# Begin Source File

SOURCE=.\url.c
# End Source File
# Begin Source File

SOURCE=.\url.h
# End Source File
# Begin Source File

SOURCE=.\utils.c
# End Source File
# Begin Source File

SOURCE=.\utils.h
# End Source File
# Begin Source File

SOURCE=.\version.c
# End Source File
# Begin Source File

SOURCE=.\wget.h
# End Source File
# Begin Source File

SOURCE=.\wget.rc
# End Source File
# Begin Source File

SOURCE=.\xmalloc.c
# End Source File
# Begin Source File

SOURCE=.\xmalloc.h
# End Source File
# End Target
# End Project
